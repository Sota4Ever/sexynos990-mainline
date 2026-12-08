// SPDX-License-Identifier: GPL-2.0-only
/*
 * Copyright 2026 Linaro Ltd.
 *
 * Exynos ACPM-based CPUFreq DVFS driver.
 *
 * The CPU frequencies are managed by the firmware through the ACPM
 * interface. Route the frequency requests to it directly to allow the
 * fast-switch path: going through the clock framework would make the
 * transitions serialize on its mutexes.
 */

#include <linux/clk.h>
#include <linux/cpu.h>
#include <linux/cpufreq.h>
#include <linux/err.h>
#include <linux/firmware/samsung/exynos-acpm-protocol.h>
#include <linux/module.h>
#include <linux/of.h>
#include <linux/platform_device.h>
#include <linux/pm_opp.h>
#include <linux/slab.h>
#include <linux/units.h>

/**
 * struct acpm_cpufreq_soc_data - SoC-specific configuration.
 * @mbox_chan_id:	ACPM channel used for the DVFS requests.
 */
struct acpm_cpufreq_soc_data {
	unsigned int mbox_chan_id;
};

static const struct acpm_cpufreq_soc_data acpm_cpufreq_default = {
	.mbox_chan_id = 0,
};

/**
 * struct acpm_cpufreq_data - per-policy data.
 * @cpu_dev:	CPU device of the policy.
 * @soc_data:	SoC-specific configuration.
 * @handle:	ACPM handle used for the DVFS requests.
 * @clk:	ACPM clock of the CPU cluster, used to read the current rate.
 * @acpm_chan_id: ACPM channel used for the DVFS requests.
 * @clk_id:	ACPM clock ID of the CPU cluster.
 */
struct acpm_cpufreq_data {
	struct device *cpu_dev;
	const struct acpm_cpufreq_soc_data *soc_data;
	struct acpm_handle *handle;
	struct clk *clk;
	unsigned int acpm_chan_id;
	unsigned int clk_id;
};

/**
 * struct acpm_cpufreq_drv_data - Data shared by all the policies.
 * @soc_data:	SoC-specific configuration.
 * @handle:	ACPM handle used for the DVFS requests.
 */
struct acpm_cpufreq_drv_data {
	const struct acpm_cpufreq_soc_data *soc_data;
	struct acpm_handle *handle;
};

static struct platform_device *acpm_pdev;

static unsigned int acpm_cpufreq_get_rate(unsigned int cpu)
{
	struct cpufreq_policy *policy = cpufreq_cpu_get_raw(cpu);
	struct acpm_cpufreq_data *priv;
	unsigned long rate;

	if (unlikely(!policy))
		return 0;

	priv = policy->driver_data;

	if (priv->clk) {
		rate = clk_get_rate(priv->clk);
		if (rate)
			return rate / HZ_PER_KHZ;
	}

	return policy->cur;
}

static int acpm_cpufreq_set_target(struct cpufreq_policy *policy,
				   unsigned int index)
{
	struct acpm_cpufreq_data *priv = policy->driver_data;
	unsigned int freq = policy->freq_table[index].frequency;

	return priv->handle->ops->dvfs.set_rate(priv->handle, priv->acpm_chan_id,
						priv->clk_id, freq * HZ_PER_KHZ);
}

static unsigned int acpm_cpufreq_fast_switch(struct cpufreq_policy *policy,
					     unsigned int target_freq)
{
	struct acpm_cpufreq_data *priv = policy->driver_data;
	int ret;

	ret = priv->handle->ops->dvfs.set_rate_fast(priv->handle,
						    priv->acpm_chan_id,
						    priv->clk_id,
						    target_freq * HZ_PER_KHZ);
	if (ret)
		return 0;

	return target_freq;
}

static int acpm_cpufreq_init(struct cpufreq_policy *policy)
{
	struct acpm_cpufreq_drv_data *drv_data = cpufreq_get_driver_data();
	struct device *cpu_dev = get_cpu_device(policy->cpu);
	struct cpufreq_frequency_table *freq_table;
	struct acpm_cpufreq_data *priv;
	struct of_phandle_args args;
	unsigned int transition_latency;
	unsigned long rate;
	int ret;

	if (!cpu_dev)
		return -ENODEV;

	priv = kzalloc_obj(*priv, GFP_KERNEL);
	if (!priv)
		return -ENOMEM;

	priv->soc_data = drv_data->soc_data;
	priv->handle = drv_data->handle;

	ret = of_parse_phandle_with_args(cpu_dev->of_node, "clocks",
					 "#clock-cells", 0, &args);
	if (ret) {
		dev_err(cpu_dev, "Failed to parse clocks property\n");
		goto out_free_priv;
	}

	priv->acpm_chan_id = priv->soc_data->mbox_chan_id;
	priv->clk_id = args.args[0];
	of_node_put(args.np);

	priv->cpu_dev = cpu_dev;

	priv->clk = clk_get(cpu_dev, NULL);
	if (IS_ERR(priv->clk)) {
		dev_warn(cpu_dev, "Failed to get the ACPM clock: %pe\n",
			 priv->clk);
		priv->clk = NULL;
	}

	ret = dev_pm_opp_of_add_table(cpu_dev);
	if (ret) {
		dev_err(cpu_dev, "Failed to add OPP table: %d\n", ret);
		goto out_free_priv;
	}

	ret = dev_pm_opp_get_opp_count(cpu_dev);
	if (ret <= 0) {
		ret = -EPROBE_DEFER;
		goto out_remove_table;
	}

	ret = dev_pm_opp_of_get_sharing_cpus(cpu_dev, policy->cpus);
	if (ret) {
		dev_err(cpu_dev, "Failed to get sharing CPUs: %d\n", ret);
		goto out_remove_table;
	}

	ret = dev_pm_opp_init_cpufreq_table(cpu_dev, &freq_table);
	if (ret) {
		dev_err(cpu_dev, "Failed to init cpufreq table: %d\n", ret);
		goto out_remove_table;
	}

	policy->driver_data = priv;
	policy->freq_table = freq_table;

	transition_latency = dev_pm_opp_get_max_transition_latency(cpu_dev);
	if (!transition_latency)
		transition_latency = CPUFREQ_DEFAULT_TRANSITION_LATENCY_NS;

	policy->cpuinfo.transition_latency = transition_latency;
	policy->dvfs_possible_from_any_cpu = true;
	policy->fast_switch_possible = true;
	policy->suspend_freq = freq_table[0].frequency;

	/*
	 * Start from the lowest OPP; read the real rate from the ACPM clock
	 * when it is available (firmware get_rate on SoCs that implement it,
	 * cached or parent rate on the others).
	 */
	policy->cur = freq_table[0].frequency;
	if (priv->clk) {
		rate = clk_get_rate(priv->clk);
		if (rate)
			policy->cur = rate / HZ_PER_KHZ;
	}

	return 0;

out_remove_table:
	dev_pm_opp_of_remove_table(cpu_dev);
out_free_priv:
	if (priv->clk)
		clk_put(priv->clk);
	kfree(priv);
	return ret;
}

static void acpm_cpufreq_exit(struct cpufreq_policy *policy)
{
	struct acpm_cpufreq_data *priv = policy->driver_data;

	dev_pm_opp_free_cpufreq_table(priv->cpu_dev, &policy->freq_table);
	dev_pm_opp_of_remove_table(priv->cpu_dev);
	if (priv->clk)
		clk_put(priv->clk);
	kfree(priv);
}

static struct cpufreq_driver acpm_cpufreq_driver = {
	.name		= "acpm-cpufreq",
	.flags		= CPUFREQ_HAVE_GOVERNOR_PER_POLICY |
			  CPUFREQ_NEED_INITIAL_FREQ_CHECK |
			  CPUFREQ_IS_COOLING_DEV,
	.verify		= cpufreq_generic_frequency_table_verify,
	.target_index	= acpm_cpufreq_set_target,
	.fast_switch	= acpm_cpufreq_fast_switch,
	.get		= acpm_cpufreq_get_rate,
	.init		= acpm_cpufreq_init,
	.exit		= acpm_cpufreq_exit,
	.register_em	= cpufreq_register_em_with_opp,
	.set_boost	= cpufreq_boost_set_sw,
	.suspend	= cpufreq_generic_suspend,
};

static const struct of_device_id acpm_cpufreq_match[] __initconst = {
	{ .compatible = "google,gs101", .data = &acpm_cpufreq_default },
	{ .compatible = "samsung,exynos850", .data = &acpm_cpufreq_default },
	{ .compatible = "samsung,exynos990", .data = &acpm_cpufreq_default },
	{ }
};

static int acpm_cpufreq_probe(struct platform_device *pdev)
{
	struct acpm_cpufreq_drv_data *drv_data;
	const struct of_device_id *match = dev_get_platdata(&pdev->dev);
	struct of_phandle_args args;
	struct device *cpu_dev;
	int ret;

	drv_data = devm_kzalloc(&pdev->dev, sizeof(*drv_data), GFP_KERNEL);
	if (!drv_data)
		return -ENOMEM;

	drv_data->soc_data = match->data;

	cpu_dev = get_cpu_device(0);
	if (!cpu_dev || !cpu_dev->of_node)
		return -ENODEV;

	ret = of_parse_phandle_with_args(cpu_dev->of_node, "clocks",
					 "#clock-cells", 0, &args);
	if (ret)
		return dev_err_probe(&pdev->dev, ret,
				     "Failed to parse clocks property\n");

	/*
	 * The ACPM handle is a resource of this driver's device, so it is
	 * released when the module is unloaded.
	 */
	drv_data->handle = devm_acpm_get_by_node(&pdev->dev, args.np);
	of_node_put(args.np);
	if (IS_ERR(drv_data->handle))
		return dev_err_probe(&pdev->dev, PTR_ERR(drv_data->handle),
				     "Failed to get the ACPM handle\n");

	acpm_cpufreq_driver.driver_data = drv_data;

	return cpufreq_register_driver(&acpm_cpufreq_driver);
}

static void acpm_cpufreq_remove(struct platform_device *pdev)
{
	cpufreq_unregister_driver(&acpm_cpufreq_driver);
}

static struct platform_driver acpm_cpufreq_platdrv = {
	.probe		= acpm_cpufreq_probe,
	.remove		= acpm_cpufreq_remove,
	.driver		= {
		.name	= "acpm-cpufreq",
	},
};

static int __init acpm_cpufreq_module_init(void)
{
	const struct of_device_id *match;
	int ret;

	match = of_machine_get_match(acpm_cpufreq_match);
	if (!match)
		return -ENODEV;

	ret = platform_driver_register(&acpm_cpufreq_platdrv);
	if (ret)
		return ret;

	acpm_pdev = platform_device_register_data(NULL, "acpm-cpufreq",
						  PLATFORM_DEVID_NONE, match,
						  sizeof(*match));
	ret = PTR_ERR_OR_ZERO(acpm_pdev);
	if (ret)
		platform_driver_unregister(&acpm_cpufreq_platdrv);

	return ret;
}
module_init(acpm_cpufreq_module_init);

static void __exit acpm_cpufreq_module_exit(void)
{
	platform_device_unregister(acpm_pdev);
	platform_driver_unregister(&acpm_cpufreq_platdrv);
}
module_exit(acpm_cpufreq_module_exit);

MODULE_AUTHOR("Alexey Klimov <alexey.klimov@linaro.org>");
MODULE_DESCRIPTION("ACPM-based CPUfreq DVFS driver");
MODULE_LICENSE("GPL");
