// SPDX-License-Identifier: GPL-2.0-only
/*
 * Copyright 2019 Samsung Electronics Co., Ltd.
 * Copyright 2025 Google LLC.
 * Copyright 2026 Linaro Ltd.
 */

#include <linux/cleanup.h>
#include <linux/clk.h>
#include <linux/compiler.h>
#include <linux/device/devres.h>
#include <linux/err.h>
#include <linux/firmware/samsung/exynos-acpm-protocol.h>
#include <linux/interrupt.h>
#include <linux/limits.h>
#include <linux/math.h>
#include <linux/minmax.h>
#include <linux/mod_devicetable.h>
#include <linux/module.h>
#include <linux/of.h>
#include <linux/platform_device.h>
#include <linux/pm_runtime.h>
#include <linux/regmap.h>
#include <linux/thermal.h>
#include <linux/units.h>

#include "../thermal_hwmon.h"

#define EXYNOS_TMU_SENSOR(i)		BIT(i)
#define EXYNOS_TMU_SENSORS_MAX_COUNT	16

#define GS101_CPUCL2_SENSOR_MASK (EXYNOS_TMU_SENSOR(0) |	\
				  EXYNOS_TMU_SENSOR(6) |	\
				  EXYNOS_TMU_SENSOR(7) |	\
				  EXYNOS_TMU_SENSOR(8) |	\
				  EXYNOS_TMU_SENSOR(9))
#define GS101_CPUCL1_SENSOR_MASK (EXYNOS_TMU_SENSOR(4) |	\
				  EXYNOS_TMU_SENSOR(5))
#define GS101_CPUCL0_SENSOR_MASK (EXYNOS_TMU_SENSOR(1) |	\
				  EXYNOS_TMU_SENSOR(2))

#define GS101_REG_INTPEND(i)		((i) * 0x50 + 0xf8)

#define ACPM_TMU_NUM_THRESHOLDS		8
/* Threshold 7 throttles the CPUs in hardware, regardless of the INTEN mask. */
#define ACPM_TMU_HW_TRIP_THRESHOLD	7
#define ACPM_TMU_INTPEND_RISE0		BIT(0)
#define ACPM_TMU_INTPEND_FALL0		BIT(16)

enum {
	P0_INTPEND,
	P1_INTPEND,
	P2_INTPEND,
	P3_INTPEND,
	P4_INTPEND,
	P5_INTPEND,
	P6_INTPEND,
	P7_INTPEND,
	P8_INTPEND,
	P9_INTPEND,
	P10_INTPEND,
	P11_INTPEND,
	P12_INTPEND,
	P13_INTPEND,
	P14_INTPEND,
	P15_INTPEND,
	REG_INTPEND_COUNT,
};

struct acpm_tmu_sensor_group {
	u16 mask;
	u8 id;
};

struct acpm_tmu_sensor {
	const struct acpm_tmu_sensor_group *group;
	struct thermal_zone_device *tzd;
	struct acpm_tmu_priv *priv;
	struct mutex lock; /* protects sensor state */
	enum thermal_device_mode mode;
	bool enabled;
	int fall_low; /* -INT_MAX while FALL[0] is parked */
	/* Protected by the thermal zone lock */
	int low;
	int high;
	int temp;
};

struct acpm_tmu_priv {
	struct regmap_field *regmap_fields[REG_INTPEND_COUNT];
	struct acpm_handle *handle;
	struct device *dev;
	struct clk *clk;
	unsigned int mbox_chan_id;
	unsigned int num_sensors;
	int irq;
	struct acpm_tmu_sensor sensors[] __counted_by(num_sensors);
};

struct acpm_tmu_driver_data {
	const struct reg_field *reg_fields;
	const struct acpm_tmu_sensor_group *sensor_groups;
	unsigned int num_sensor_groups;
	unsigned int mbox_chan_id;
};

#define ACPM_TMU_SENSOR_GROUP(_mask, _id)		\
	{					\
		.mask	= _mask,		\
		.id	= _id,			\
	}

static const struct acpm_tmu_sensor_group gs101_sensor_groups[] = {
	ACPM_TMU_SENSOR_GROUP(GS101_CPUCL2_SENSOR_MASK, 0),
	ACPM_TMU_SENSOR_GROUP(GS101_CPUCL1_SENSOR_MASK, 1),
	ACPM_TMU_SENSOR_GROUP(GS101_CPUCL0_SENSOR_MASK, 2),
};

static const struct reg_field gs101_reg_fields[REG_INTPEND_COUNT] = {
	[P0_INTPEND] = REG_FIELD(GS101_REG_INTPEND(0), 0, 31),
	[P1_INTPEND] = REG_FIELD(GS101_REG_INTPEND(1), 0, 31),
	[P2_INTPEND] = REG_FIELD(GS101_REG_INTPEND(2), 0, 31),
	[P3_INTPEND] = REG_FIELD(GS101_REG_INTPEND(3), 0, 31),
	[P4_INTPEND] = REG_FIELD(GS101_REG_INTPEND(4), 0, 31),
	[P5_INTPEND] = REG_FIELD(GS101_REG_INTPEND(5), 0, 31),
	[P6_INTPEND] = REG_FIELD(GS101_REG_INTPEND(6), 0, 31),
	[P7_INTPEND] = REG_FIELD(GS101_REG_INTPEND(7), 0, 31),
	[P8_INTPEND] = REG_FIELD(GS101_REG_INTPEND(8), 0, 31),
	[P9_INTPEND] = REG_FIELD(GS101_REG_INTPEND(9), 0, 31),
	[P10_INTPEND] = REG_FIELD(GS101_REG_INTPEND(10), 0, 31),
	[P11_INTPEND] = REG_FIELD(GS101_REG_INTPEND(11), 0, 31),
	[P12_INTPEND] = REG_FIELD(GS101_REG_INTPEND(12), 0, 31),
	[P13_INTPEND] = REG_FIELD(GS101_REG_INTPEND(13), 0, 31),
	[P14_INTPEND] = REG_FIELD(GS101_REG_INTPEND(14), 0, 31),
	[P15_INTPEND] = REG_FIELD(GS101_REG_INTPEND(15), 0, 31),
};

static const struct regmap_config gs101_regmap_config = {
	.reg_bits = 32,
	.reg_stride = 4,
	.val_bits = 32,
	.use_relaxed_mmio = true,
	.disable_locking = true,
	.max_register = GS101_REG_INTPEND(15),
};

static const struct acpm_tmu_driver_data acpm_tmu_gs101 = {
	.reg_fields = gs101_reg_fields,
	.sensor_groups = gs101_sensor_groups,
	.num_sensor_groups = ARRAY_SIZE(gs101_sensor_groups),
	.mbox_chan_id = 9,
};

static int acpm_tmu_op_tz_control(struct acpm_tmu_sensor *sensor, bool on)
{
	struct acpm_tmu_priv *priv = sensor->priv;
	struct acpm_handle *handle = priv->handle;
	const struct acpm_tmu_ops *ops = &handle->ops->tmu;
	int ret;

	ret = ops->tz_control(handle, priv->mbox_chan_id, sensor->group->id,
			      on);
	if (ret)
		return ret;

	WRITE_ONCE(sensor->enabled, on);

	return 0;
}

static int acpm_tmu_control(struct acpm_tmu_priv *priv, bool on)
{
	struct device *dev = priv->dev;
	int i, ret, err = 0;

	ret = pm_runtime_resume_and_get(dev);
	if (ret)
		return ret;

	for (i = 0; i < priv->num_sensors; i++) {
		struct acpm_tmu_sensor *sensor = &priv->sensors[i];

		/* Skip sensors that weren't found in DT */
		if (!sensor->tzd)
			continue;

		scoped_guard(mutex, &sensor->lock) {
			ret = 0;
			if (sensor->mode == THERMAL_DEVICE_ENABLED &&
			    sensor->enabled != on)
				ret = acpm_tmu_op_tz_control(sensor, on);
		}
		if (ret && !err)
			err = ret;
	}

	pm_runtime_put_autosuspend(dev);

	return err;
}

static int acpm_tmu_get_temp(struct thermal_zone_device *tz, int *temp)
{
	struct acpm_tmu_sensor *sensor = thermal_zone_device_priv(tz);
	struct acpm_tmu_priv *priv = sensor->priv;
	struct acpm_handle *handle = priv->handle;
	const struct acpm_tmu_ops *ops = &handle->ops->tmu;
	struct device *dev = priv->dev;
	int acpm_temp = 0, ret;

	/*
	 * Fast path: check locklessly if the sensor is enabled to avoid
	 * expensive runtime PM operations when it is disabled. Any race with
	 * concurrent disabling is caught by the second check under the lock
	 * after PM resume.
	 */
	if (!READ_ONCE(sensor->enabled))
		return -ENODATA;

	ret = pm_runtime_resume_and_get(dev);
	if (ret)
		return ret;

	scoped_guard(mutex, &sensor->lock) {
		if (!sensor->enabled) {
			ret = -ENODATA;
		} else {
			ret = ops->read_temp(handle, priv->mbox_chan_id,
					     sensor->group->id, &acpm_temp);
		}
	}

	pm_runtime_put_autosuspend(dev);

	if (ret)
		return ret;

	*temp = acpm_temp * MILLIDEGREE_PER_DEGREE;
	sensor->temp = *temp;

	return 0;
}

static int acpm_tmu_get_trend(struct thermal_zone_device *tz,
			      const struct thermal_trip *trip,
			      enum thermal_trend *trend)
{
	struct acpm_tmu_sensor *sensor = thermal_zone_device_priv(tz);

	if (sensor->temp == THERMAL_TEMP_INVALID)
		return -EINVAL;

	/*
	 * Cluster temperatures swing faster than polling can track, so a
	 * two-sample delta is unreliable.
	 */
	*trend = sensor->temp >= trip->temperature ? THERMAL_TREND_RAISING :
						      THERMAL_TREND_DROPPING;

	return 0;
}

static int acpm_tmu_update_thresholds(struct acpm_tmu_sensor *sensor,
				      u8 thresholds[ACPM_TMU_NUM_THRESHOLDS],
				      u8 hysteresis[ACPM_TMU_NUM_THRESHOLDS],
				      u8 inten, int fall_low)
{
	struct acpm_tmu_priv *priv = sensor->priv;
	struct acpm_handle *handle = priv->handle;
	const struct acpm_tmu_ops *ops = &handle->ops->tmu;
	unsigned int mbox_chan_id = priv->mbox_chan_id;
	u8 acpm_sensor_id = sensor->group->id;
	bool was_enabled;
	int ret, restore_ret;

	guard(mutex)(&sensor->lock);

	was_enabled = sensor->enabled;

	if (was_enabled) {
		ret = acpm_tmu_op_tz_control(sensor, false);
		if (ret)
			return ret;
	}

	ret = ops->set_threshold(handle, mbox_chan_id, acpm_sensor_id,
				 thresholds, ACPM_TMU_NUM_THRESHOLDS);
	if (!ret)
		ret = ops->set_hysteresis(handle, mbox_chan_id, acpm_sensor_id,
					  hysteresis, ACPM_TMU_NUM_THRESHOLDS);
	if (!ret)
		ret = ops->set_interrupt_enable(handle, mbox_chan_id,
						acpm_sensor_id, inten);
	if (!ret)
		sensor->fall_low = fall_low;

	if (was_enabled) {
		restore_ret = acpm_tmu_op_tz_control(sensor, true);
		if (restore_ret)
			dev_err(priv->dev, "Failed to restore sensor state: %d\n",
				restore_ret);
		if (!ret)
			ret = restore_ret;
	}

	return ret;
}

struct acpm_tmu_trips {
	const struct thermal_trip *updated;
	int hot_temp;
	int hot_hyst;
	int passive_temp;
};

static int acpm_tmu_collect_trips(struct thermal_trip *trip, void *arg)
{
	struct acpm_tmu_trips *trips = arg;

	if (trip == trips->updated || trip->temperature == THERMAL_TEMP_INVALID)
		return 0;

	if (trip->type == THERMAL_TRIP_HOT &&
	    trip->temperature < trips->hot_temp) {
		trips->hot_temp = trip->temperature;
		trips->hot_hyst = trip->hysteresis;
	} else if (trip->type == THERMAL_TRIP_PASSIVE &&
		   trip->temperature < trips->passive_temp) {
		trips->passive_temp = trip->temperature;
	}

	return 0;
}

static int acpm_tmu_program_thresholds(struct thermal_zone_device *tz,
				       const struct thermal_trip *trip, int temp)
{
	struct acpm_tmu_sensor *sensor = thermal_zone_device_priv(tz);
	struct device *dev = sensor->priv->dev;
	struct acpm_tmu_trips trips = { trip, INT_MAX, 0, INT_MAX };
	u8 thresholds[ACPM_TMU_NUM_THRESHOLDS] = {};
	u8 hysteresis[ACPM_TMU_NUM_THRESHOLDS] = {};
	int low = sensor->low, high = sensor->high;
	int fall_low = -INT_MAX;
	u8 inten = 0;
	int ret;

	/* Exclude the trip being updated until the proposed value is considered. */
	for_each_thermal_trip(tz, acpm_tmu_collect_trips, &trips);
	if (trip && temp != THERMAL_TEMP_INVALID) {
		if (trip->type == THERMAL_TRIP_HOT && temp < trips.hot_temp) {
			trips.hot_temp = temp;
			trips.hot_hyst = trip->hysteresis;
		} else if (trip->type == THERMAL_TRIP_PASSIVE &&
			   temp < trips.passive_temp) {
			trips.passive_temp = temp;
		}
	}

	if (trips.hot_temp < INT_MAX) {
		u8 hot_c = clamp_val(trips.hot_temp / MILLIDEGREE_PER_DEGREE,
				     0, U8_MAX);

		thresholds[ACPM_TMU_HW_TRIP_THRESHOLD] = hot_c;
		hysteresis[ACPM_TMU_HW_TRIP_THRESHOLD] =
			clamp_val(trips.hot_hyst / MILLIDEGREE_PER_DEGREE,
				  0, hot_c);
	} else {
		thresholds[ACPM_TMU_HW_TRIP_THRESHOLD] = U8_MAX;
	}

	/*
	 * ACPM enables both RISE[i] and FALL[i] per bit in inten, and probes
	 * fire independently, so cooler probes trigger FALL at low while the
	 * zone is above it. Use FALL[0] while high is at or below the lowest
	 * passive trip, which covers all times the zone may not be polled.
	 * Otherwise park it at its minimum code with hysteresis = high.
	 */
	if (low >= 0 && high <= trips.passive_temp)
		fall_low = low;

	if (high < INT_MAX || fall_low > -INT_MAX) {
		u8 high_c = DIV_ROUND_UP(clamp(high, 0,
					       U8_MAX * MILLIDEGREE_PER_DEGREE),
					 MILLIDEGREE_PER_DEGREE);
		u8 fall_c = 0;

		/* FALL triggers below its threshold: floor(low / 1000) + 1 C */
		if (fall_low > -INT_MAX)
			fall_c = min(fall_low / MILLIDEGREE_PER_DEGREE + 1,
				     high_c);

		thresholds[0] = high_c;
		hysteresis[0] = high_c - fall_c;
		inten = BIT(0);
	}

	ret = pm_runtime_resume_and_get(dev);
	if (ret)
		return ret;

	ret = acpm_tmu_update_thresholds(sensor, thresholds, hysteresis, inten,
					 fall_low);

	pm_runtime_put_autosuspend(dev);

	return ret;
}

static int acpm_tmu_set_trips(struct thermal_zone_device *tz, int low, int high)
{
	struct acpm_tmu_sensor *sensor = thermal_zone_device_priv(tz);

	/* The core remembers this window even if programming fails. */
	sensor->low = low;
	sensor->high = high;

	return acpm_tmu_program_thresholds(tz, NULL, INT_MAX);
}

static int acpm_tmu_set_trip_temp(struct thermal_zone_device *tz,
				  const struct thermal_trip *trip, int temp)
{
	if (trip->type == THERMAL_TRIP_HOT) {
		if (temp != THERMAL_TEMP_INVALID &&
		    (temp < 0 || temp > U8_MAX * MILLIDEGREE_PER_DEGREE))
			return -EINVAL;
	} else if (trip->type != THERMAL_TRIP_PASSIVE) {
		return 0;
	}

	/*
	 * The core can skip .set_trips() when the window is unchanged and has
	 * not committed trip->temperature yet. Substitute the proposed value.
	 */
	return acpm_tmu_program_thresholds(tz, trip, temp);
}

static int acpm_tmu_change_mode(struct thermal_zone_device *tz,
				enum thermal_device_mode mode)
{
	struct acpm_tmu_sensor *sensor = thermal_zone_device_priv(tz);
	struct acpm_tmu_priv *priv = sensor->priv;
	struct device *dev = priv->dev;
	bool enable = (mode == THERMAL_DEVICE_ENABLED);
	int ret;

	ret = pm_runtime_resume_and_get(dev);
	if (ret)
		return ret;

	scoped_guard(mutex, &sensor->lock) {
		ret = 0;
		if (sensor->enabled != enable)
			ret = acpm_tmu_op_tz_control(sensor, enable);
		if (!ret)
			sensor->mode = mode;
	}

	pm_runtime_put_autosuspend(dev);

	return ret;
}

static const struct thermal_zone_device_ops acpm_tmu_sensor_ops = {
	.change_mode = acpm_tmu_change_mode,
	.get_temp = acpm_tmu_get_temp,
	.get_trend = acpm_tmu_get_trend,
	.set_trips = acpm_tmu_set_trips,
	.set_trip_temp = acpm_tmu_set_trip_temp,
};

static u32 acpm_tmu_clear_pending_irq(struct acpm_tmu_sensor *sensor)
{
	struct acpm_tmu_priv *priv = sensor->priv;
	const struct acpm_tmu_ops *ops = &priv->handle->ops->tmu;
	unsigned long mask = sensor->group->mask;
	u32 pending = 0;
	int i, ret;
	u32 val;

	guard(mutex)(&sensor->lock);

	for_each_set_bit(i, &mask, EXYNOS_TMU_SENSORS_MAX_COUNT) {
		ret = regmap_field_read(priv->regmap_fields[i], &val);
		if (ret)
			return 0;

		pending |= val;
	}

	if (!pending)
		return 0;

	ret = ops->clear_tz_irq(priv->handle, priv->mbox_chan_id,
				sensor->group->id);
	if (ret) {
		dev_err_ratelimited(priv->dev,
				    "Sensor %u: failed to clear IRQ (%d)\n",
				    sensor->group->id, ret);
		return 0;
	}

	return pending;
}

/*
 * Every probe raises FALL[0] on its own, also while the zone, which reads
 * as its hottest probe, is still above low.
 */
static bool acpm_tmu_below_low(struct acpm_tmu_sensor *sensor)
{
	struct acpm_tmu_priv *priv = sensor->priv;
	const struct acpm_tmu_ops *ops = &priv->handle->ops->tmu;
	int temp = 0, ret;

	guard(mutex)(&sensor->lock);

	if (sensor->fall_low == -INT_MAX || !sensor->enabled)
		return false;

	ret = ops->read_temp(priv->handle, priv->mbox_chan_id,
			     sensor->group->id, &temp);

	return ret || temp * MILLIDEGREE_PER_DEGREE <= sensor->fall_low;
}

static irqreturn_t acpm_tmu_thread_fn(int irq, void *id)
{
	struct acpm_tmu_priv *priv = id;
	struct device *dev = priv->dev;
	bool handled = false;
	int i, ret;

	ret = pm_runtime_resume_and_get(dev);
	if (ret) {
		dev_err_ratelimited(dev, "Failed to resume: %d\n", ret);
		return IRQ_NONE;
	}

	for (i = 0; i < priv->num_sensors; i++) {
		struct acpm_tmu_sensor *sensor = &priv->sensors[i];
		u32 pending;

		if (!sensor->tzd)
			continue;

		pending = acpm_tmu_clear_pending_irq(sensor);
		if (!pending)
			continue;

		handled = true;

		/* Ignore BIT(8) (forced enabled by firmware for slot 7). */
		if ((pending & ACPM_TMU_INTPEND_RISE0) ||
		    ((pending & ACPM_TMU_INTPEND_FALL0) &&
		     acpm_tmu_below_low(sensor)))
			thermal_zone_device_update(sensor->tzd,
						   THERMAL_EVENT_UNSPECIFIED);
	}

	pm_runtime_put_autosuspend(dev);

	return handled ? IRQ_HANDLED : IRQ_NONE;
}

static const struct of_device_id acpm_tmu_match[] = {
	{ .compatible = "google,gs101-tmu-top" },
	{ /* sentinel */ },
};
MODULE_DEVICE_TABLE(of, acpm_tmu_match);

static int acpm_tmu_probe(struct platform_device *pdev)
{
	const struct acpm_tmu_driver_data *data = &acpm_tmu_gs101;
	struct acpm_handle *acpm_handle;
	struct device *dev = &pdev->dev;
	struct acpm_tmu_priv *priv;
	struct regmap *regmap;
	void __iomem *base;
	int i, ret;

	acpm_handle = devm_acpm_get_by_phandle(dev);
	if (IS_ERR(acpm_handle))
		return dev_err_probe(dev, PTR_ERR(acpm_handle),
				     "Failed to get ACPM handle\n");

	priv = devm_kzalloc(dev,
			    struct_size(priv, sensors, data->num_sensor_groups),
			    GFP_KERNEL);
	if (!priv)
		return -ENOMEM;

	priv->dev = dev;
	priv->handle = acpm_handle;
	priv->mbox_chan_id = data->mbox_chan_id;
	priv->num_sensors = data->num_sensor_groups;

	platform_set_drvdata(pdev, priv);

	base = devm_platform_ioremap_resource(pdev, 0);
	if (IS_ERR(base))
		return dev_err_probe(dev, PTR_ERR(base), "Failed to ioremap resource\n");

	regmap = devm_regmap_init_mmio(dev, base, &gs101_regmap_config);
	if (IS_ERR(regmap))
		return dev_err_probe(dev, PTR_ERR(regmap), "Failed to init regmap\n");

	ret = devm_regmap_field_bulk_alloc(dev, regmap, priv->regmap_fields,
					   data->reg_fields, REG_INTPEND_COUNT);
	if (ret)
		return dev_err_probe(dev, ret,
				     "Failed to allocate regmap fields\n");

	priv->clk = devm_clk_get(dev, NULL);
	if (IS_ERR(priv->clk))
		return dev_err_probe(dev, PTR_ERR(priv->clk),
				     "Failed to get the clock\n");

	priv->irq = platform_get_irq(pdev, 0);
	if (priv->irq < 0)
		return priv->irq;

	pm_runtime_set_autosuspend_delay(dev, 100);
	pm_runtime_use_autosuspend(dev);

	ret = devm_pm_runtime_enable(dev);
	if (ret)
		return dev_err_probe(dev, ret, "Failed to enable runtime PM\n");

	ret = pm_runtime_resume_and_get(dev);
	if (ret)
		return dev_err_probe(dev, ret, "Failed to resume device\n");

	ret = acpm_handle->ops->tmu.init(acpm_handle, priv->mbox_chan_id);
	if (ret) {
		ret = dev_err_probe(dev, ret, "Failed to init TMU\n");
		goto out_pm_put;
	}

	for (i = 0; i < priv->num_sensors; i++) {
		struct acpm_tmu_sensor *sensor = &priv->sensors[i];
		struct thermal_zone_device *tzd;

		mutex_init(&sensor->lock);
		sensor->group = &data->sensor_groups[i];
		sensor->priv = priv;
		sensor->fall_low = -INT_MAX;
		sensor->low = -INT_MAX;
		sensor->high = INT_MAX;
		sensor->temp = THERMAL_TEMP_INVALID;

		tzd = devm_thermal_of_zone_register(dev, i, sensor,
						    &acpm_tmu_sensor_ops);
		if (IS_ERR(tzd)) {
			ret = PTR_ERR(tzd);
			if (ret == -ENODEV) {
				dev_dbg(dev, "Sensor %d not used in DT, skipping\n", i);
				continue;
			}

			ret = dev_err_probe(dev, ret, "Failed to register sensor %d\n", i);
			goto out_pm_put;
		}
		sensor->tzd = tzd;

		devm_thermal_add_hwmon_sysfs(dev, sensor->tzd);
	}

	ret = devm_request_threaded_irq(dev, priv->irq, NULL,
					acpm_tmu_thread_fn, IRQF_ONESHOT,
					dev_name(dev), priv);

out_pm_put:
	pm_runtime_put_autosuspend(dev);
	return ret;
}

static int acpm_tmu_suspend(struct device *dev)
{
	struct acpm_tmu_priv *priv = dev_get_drvdata(dev);
	struct acpm_handle *handle = priv->handle;
	const struct acpm_tmu_ops *ops = &handle->ops->tmu;
	int ret, restore_ret;

	disable_irq(priv->irq);

	ret = acpm_tmu_control(priv, false);
	if (ret)
		goto err_restore_sensors;

	/* APB clock not required for this specific msg */
	ret = ops->suspend(handle, priv->mbox_chan_id);
	if (ret)
		goto err_restore_sensors;

	ret = pm_runtime_force_suspend(dev);
	if (ret)
		goto err_resume_acpm;

	return 0;

err_resume_acpm:
	restore_ret = ops->resume(handle, priv->mbox_chan_id);
	if (restore_ret)
		dev_err(dev, "Failed to resume ACPM after force suspend failure: %d\n",
			restore_ret);

err_restore_sensors:
	restore_ret = acpm_tmu_control(priv, true);
	if (restore_ret)
		dev_err(dev, "Failed to re-enable TMU after suspend failure: %d\n",
			restore_ret);

	enable_irq(priv->irq);

	return ret;
}

static int acpm_tmu_resume(struct device *dev)
{
	struct acpm_tmu_priv *priv = dev_get_drvdata(dev);
	struct acpm_handle *handle = priv->handle;
	const struct acpm_tmu_ops *ops = &handle->ops->tmu;
	int ret;

	ret = pm_runtime_force_resume(dev);
	if (ret)
		goto out_enable_irq;

	/* APB clock not required for this specific msg */
	ret = ops->resume(handle, priv->mbox_chan_id);
	if (ret)
		goto out_enable_irq;

	ret = acpm_tmu_control(priv, true);

out_enable_irq:
	enable_irq(priv->irq);

	return ret;
}

static int acpm_tmu_runtime_suspend(struct device *dev)
{
	struct acpm_tmu_priv *priv = dev_get_drvdata(dev);

	clk_disable_unprepare(priv->clk);

	return 0;
}

static int acpm_tmu_runtime_resume(struct device *dev)
{
	struct acpm_tmu_priv *priv = dev_get_drvdata(dev);

	return clk_prepare_enable(priv->clk);
}

static const struct dev_pm_ops acpm_tmu_pm_ops = {
	SYSTEM_SLEEP_PM_OPS(acpm_tmu_suspend, acpm_tmu_resume)
	RUNTIME_PM_OPS(acpm_tmu_runtime_suspend, acpm_tmu_runtime_resume, NULL)
};

static struct platform_driver acpm_tmu_driver = {
	.driver = {
		.name   = "exynos-acpm-tmu",
		.pm     = pm_ptr(&acpm_tmu_pm_ops),
		.of_match_table = acpm_tmu_match,
	},
	.probe = acpm_tmu_probe,
};
module_platform_driver(acpm_tmu_driver);

MODULE_AUTHOR("Tudor Ambarus <tudor.ambarus@linaro.org>");
MODULE_DESCRIPTION("Samsung Exynos ACPM TMU Driver");
MODULE_LICENSE("GPL");
