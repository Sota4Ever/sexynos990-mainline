// SPDX-License-Identifier: GPL-2.0
//
// Exynos Generic power domain support.
//
// Copyright (c) 2012 Samsung Electronics Co., Ltd.
//		http://www.samsung.com
//
// Implementation of Exynos specific power domain control which is used in
// conjunction with runtime-pm. Support for both device-tree and non-device-tree
// based power domain support is included.

#include <linux/arm-smccc.h>
#include <linux/delay.h>
#include <linux/err.h>
#include <linux/io.h>
#include <linux/mfd/syscon.h>
#include <linux/of.h>
#include <linux/of_address.h>
#include <linux/platform_device.h>
#include <linux/pm_domain.h>
#include <linux/pm_runtime.h>
#include <linux/regmap.h>
#include <linux/regulator/consumer.h>
#include <linux/slab.h>

#define EXYNOS_PD_CONFIG_REG		0x0
#define EXYNOS_PD_STATUS_REG		0x4
#define EXYNOS_SMC_CMD_PREPARE_PD_ONOFF		0x82000410
#define EXYNOS_GET_IN_PD_DOWN			0
#define EXYNOS_WAKEUP_PD_DOWN			1
#define EXYNOS_RUNTIME_PM_TZPC_GROUP		2

#define to_exynos_pd(gpd) container_of_const(gpd, struct exynos_pm_domain, pd)

struct exynos_pm_domain_config {
	/* Value for LOCAL_PWR_CFG and STATUS fields for each domain */
	u32 local_pwr_cfg;
	/* Register offset inside the D_TZPC used for save / restore */
	u32 smc_offset;
	/* Maximum time a domain may take to power on or off, in microseconds */
	u32 timeout_us;
	/* Non-zero when the domain registers live in the parent (PMU) regmap */
	u8 use_parent_regmap;
};

/*
 * Exynos specific wrapper around the generic power domain
 */
struct exynos_pm_domain {
	struct device *dev;
	struct regmap *regmap;
	struct regulator *supply;
	struct generic_pm_domain pd;
	const struct exynos_pm_domain_config *cfg;
	phys_addr_t dtzpc_pa;
	u32 configuration_reg;
	u32 status_reg;
};

static int exynos_pd_dtzpc_power(struct exynos_pm_domain *pd, bool power_on)
{
	struct arm_smccc_res res;

	if (!pd->dtzpc_pa || !pd->cfg->smc_offset)
		return 0;

	arm_smccc_smc(EXYNOS_SMC_CMD_PREPARE_PD_ONOFF,
		      power_on ? EXYNOS_WAKEUP_PD_DOWN : EXYNOS_GET_IN_PD_DOWN,
		      pd->dtzpc_pa + pd->cfg->smc_offset,
		      EXYNOS_RUNTIME_PM_TZPC_GROUP, 0, 0, 0, 0, &res);

	return (int)res.a0;
}

static int exynos_pd_power(struct generic_pm_domain *domain, bool power_on)
{
	struct exynos_pm_domain *pd = to_exynos_pd(domain);
	unsigned int timeout, val;
	u32 pwr;
	int err;

	if (!power_on) {
		err = exynos_pd_dtzpc_power(pd, false);
		if (err)
			goto err_report;
	}

	pwr = power_on ? pd->cfg->local_pwr_cfg : 0;

	err = regmap_update_bits(pd->regmap, pd->configuration_reg,
				 pd->cfg->local_pwr_cfg, pwr);
	if (err)
		goto err_report;

	/*
	 * Wait for the domain to report the requested state. Keep this loop
	 * open-coded on purpose: the power domain callbacks can run in atomic
	 * context, so a sleeping poll helper is not usable, and the atomic
	 * helpers do not reproduce the timeout accounting this hardware
	 * sequence needs.
	 */
	for (timeout = 0; timeout < pd->cfg->timeout_us; timeout += 100) {
		err = regmap_read(pd->regmap, pd->status_reg, &val);
		if (!err && (val & pd->cfg->local_pwr_cfg) == pwr)
			break;
		usleep_range(80, 100);
	}

	if (timeout >= pd->cfg->timeout_us)
		err = err ? : -ETIMEDOUT;
	if (err)
		goto err_report;

	if (power_on) {
		err = exynos_pd_dtzpc_power(pd, true);
		if (err)
			goto err_report;
	}

	return 0;

err_report:
	dev_err(pd->dev, "power domain %s %sable failed: %d\n",
		domain->name, power_on ? "en" : "dis", err);
	return err;
}

static int exynos_pd_regulator_enable(struct regulator *supply)
{
	return supply ? regulator_enable(supply) : 0;
}

static int exynos_pd_regulator_disable(struct regulator *supply)
{
	return supply ? regulator_disable(supply) : 0;
}

static int exynos_pd_power_on(struct generic_pm_domain *domain)
{
	struct exynos_pm_domain *pd = to_exynos_pd(domain);
	int ret;

	ret = exynos_pd_regulator_enable(pd->supply);
	if (ret)
		return ret;

	ret = exynos_pd_power(domain, true);
	if (ret)
		exynos_pd_regulator_disable(pd->supply);

	return ret;
}

static int exynos_pd_power_off(struct generic_pm_domain *domain)
{
	struct exynos_pm_domain *pd = to_exynos_pd(domain);
	int ret;

	ret = exynos_pd_power(domain, false);
	if (ret)
		return ret;

	/* Ignore regulator errors - the domain was disabled after all. */
	exynos_pd_regulator_disable(pd->supply);

	return 0;
}

static const struct exynos_pm_domain_config exynos4210_cfg = {
	.local_pwr_cfg		= 0x7,
	.timeout_us		= 1000,
};

static const struct exynos_pm_domain_config exynos5433_cfg = {
	.local_pwr_cfg		= 0xf,
	.timeout_us		= 1000,
};

static const struct exynos_pm_domain_config gs101_cfg = {
	.local_pwr_cfg		= BIT(0),
	.smc_offset		= 0x0204,
	.timeout_us		= 1000,
	.use_parent_regmap	= 1,
};

static const struct exynos_pm_domain_config exynos990_cfg = {
	.local_pwr_cfg		= BIT(0),
	.smc_offset		= 0x0204,
	.timeout_us		= 2000,
	.use_parent_regmap	= 1,
};

static const struct of_device_id exynos_pm_domain_of_match[] = {
	{
		.compatible = "google,gs101-pd",
		.data = &gs101_cfg,
	}, {
		.compatible = "samsung,exynos4210-pd",
		.data = &exynos4210_cfg,
	}, {
		.compatible = "samsung,exynos5433-pd",
		.data = &exynos5433_cfg,
	}, {
		.compatible = "samsung,exynos990-pd",
		.data = &exynos990_cfg,
	},
	{ },
};

static const char *exynos_get_domain_name(struct device *dev,
					  struct device_node *node)
{
	const char *name;

	if (of_property_read_string(node, "label", &name) < 0)
		name = kbasename(node->full_name);
	return devm_kstrdup_const(dev, name, GFP_KERNEL);
}

static int exynos_pd_get_dtzpc(struct exynos_pm_domain *pd)
{
	struct device_node *np;
	struct resource res;
	int ret;

	np = of_parse_phandle(pd->dev->of_node, "samsung,dtzpc", 0);
	if (!np)
		return 0;

	ret = of_address_to_resource(np, 0, &res);
	of_node_put(np);
	if (ret)
		return dev_err_probe(pd->dev, ret,
				     "failed to get D_TZPC address\n");

	pd->dtzpc_pa = res.start;

	/*
	 * Not every domain implements the save / restore call. If it is not
	 * available the access permissions are lost on a power cycle, so keep
	 * such a domain always on instead of risking an SError on the first
	 * register access after it was powered off.
	 *
	 * Probe the call with the wake-up (restore) operation: it is safe on
	 * a live domain because it only re-applies the protection settings,
	 * while the save operation is defined to run right before a domain is
	 * powered down.
	 */
	ret = exynos_pd_dtzpc_power(pd, true);
	if (ret) {
		dev_dbg(pd->dev,
			"D_TZPC save is not supported (%d), keeping the domain always on\n",
			ret);
		pd->dtzpc_pa = 0;
		pd->pd.flags |= GENPD_FLAG_ALWAYS_ON;
	}

	return 0;
}

static int exynos_pd_probe(struct platform_device *pdev)
{
	const struct exynos_pm_domain_config *pm_domain_cfg;
	struct device *dev = &pdev->dev;
	struct device_node *np = dev->of_node;
	struct of_phandle_args child, parent;
	struct exynos_pm_domain *pd;
	const struct regmap_config reg_config = {
		.reg_bits = 32,
		.val_bits = 32,
		.reg_stride = 4,
		.use_relaxed_mmio = true,
		.use_raw_spinlock = true,
	};
	struct resource *res;
	void __iomem *base;
	unsigned int val;
	int on, ret;

	pm_domain_cfg = of_device_get_match_data(dev);
	pd = devm_kzalloc(dev, sizeof(*pd), GFP_KERNEL);
	if (!pd)
		return -ENOMEM;

	pd->dev = dev;
	pd->pd.name = exynos_get_domain_name(dev, np);
	if (!pd->pd.name)
		return -ENOMEM;

	res = platform_get_resource(pdev, IORESOURCE_MEM, 0);
	if (!res)
		return dev_err_probe(dev, -ENXIO, "missing IO resources\n");

	if (resource_size(res) < EXYNOS_PD_STATUS_REG + sizeof(u32))
		return dev_err_probe(dev, -EINVAL, "reg region too small\n");

	if (pm_domain_cfg->use_parent_regmap) {
		const struct resource *pres;

		/*
		 * The domain registers live inside the address space of the
		 * parent (the PMU), which already provides a regmap for it.
		 * Reuse that one and address the domain by its offset instead
		 * of creating a second mapping over the same registers.
		 */
		pres = platform_get_resource(to_platform_device(dev->parent),
					     IORESOURCE_MEM, 0);
		if (!pres)
			return dev_err_probe(dev, -ENXIO,
					     "missing parent IO resources\n");

		pd->regmap = syscon_node_to_regmap(dev->parent->of_node);
		if (IS_ERR(pd->regmap))
			return dev_err_probe(dev, PTR_ERR(pd->regmap),
					     "failed to get the PMU regmap\n");

		pd->configuration_reg = res->start - pres->start;
		pd->status_reg = pd->configuration_reg + EXYNOS_PD_STATUS_REG;
	} else {
		/*
		 * No regmap provider covers these registers: map them here.
		 */
		base = devm_ioremap(dev, res->start, resource_size(res));
		if (!base)
			return dev_err_probe(dev, -ENOMEM,
					     "failed to ioremap\n");

		pd->regmap = devm_regmap_init_mmio(dev, base, &reg_config);
		if (IS_ERR(pd->regmap))
			return dev_err_probe(dev, PTR_ERR(pd->regmap),
					     "failed to init regmap\n");

		pd->configuration_reg = EXYNOS_PD_CONFIG_REG;
		pd->status_reg = EXYNOS_PD_STATUS_REG;
	}

	pd->pd.power_off = exynos_pd_power_off;
	pd->pd.power_on = exynos_pd_power_on;
	pd->cfg = pm_domain_cfg;

	ret = exynos_pd_get_dtzpc(pd);
	if (ret)
		return ret;

	/* get the domain power supply if required */
	pd->supply = devm_regulator_get_optional(dev, "domain");
	if (IS_ERR(pd->supply)) {
		if (PTR_ERR(pd->supply) != -ENODEV)
			return dev_err_probe(dev, PTR_ERR(pd->supply),
					     "failed to get domain supply\n");

		pd->supply = NULL;
	}

	/*
	 * Some Samsung platforms with bootloaders turning on the splash-screen
	 * and handing it over to the kernel, requires the power-domains to be
	 * reset during boot.
	 */
	if (IS_ENABLED(CONFIG_ARM) &&
	    of_device_is_compatible(np, "samsung,exynos4210-pd"))
		exynos_pd_power_off(&pd->pd);

	ret = regmap_read(pd->regmap, pd->status_reg, &val);
	if (ret)
		return dev_err_probe(dev, ret, "failed to read status\n");

	on = val & pd->cfg->local_pwr_cfg;

	/*
	 * A domain that is already on at probe time never runs power_on(), so
	 * take the regulator reference here to keep enable/disable balanced.
	 */
	if (on && pd->supply) {
		ret = regulator_enable(pd->supply);
		if (ret)
			return dev_err_probe(dev, ret,
					     "failed to enable domain supply\n");
	}

	ret = pm_genpd_init(&pd->pd, NULL, !on);
	if (ret)
		goto err_regulator;

	ret = of_genpd_add_provider_simple(np, &pd->pd);
	if (ret) {
		pm_genpd_remove(&pd->pd);
		goto err_regulator;
	}

	if (of_parse_phandle_with_args(np, "power-domains",
				       "#power-domain-cells", 0, &parent) == 0) {
		child.np = np;
		child.args_count = 0;

		if (of_genpd_add_subdomain(&parent, &child))
			dev_warn(dev, "failed to add subdomain: %pOF\n",
				 parent.np);
		else
			dev_info(dev, "has as child subdomain: %pOF\n",
				 parent.np);
		of_node_put(parent.np);
	}

	pm_runtime_enable(dev);
	return 0;

err_regulator:
	if (on)
		exynos_pd_regulator_disable(pd->supply);
	return ret;
}

static struct platform_driver exynos_pd_driver = {
	.probe	= exynos_pd_probe,
	.driver	= {
		.name		= "exynos-pd",
		.of_match_table	= exynos_pm_domain_of_match,
		.suppress_bind_attrs = true,
	}
};

static __init int exynos4_pm_init_power_domain(void)
{
	return platform_driver_register(&exynos_pd_driver);
}
core_initcall(exynos4_pm_init_power_domain);
