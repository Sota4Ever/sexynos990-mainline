// SPDX-License-Identifier: GPL-2.0-only
/*
 * Copyright 2019 Samsung Electronics Co., Ltd.
 * Copyright 2025 Google LLC.
 * Copyright 2026 Linaro Ltd.
 */

#include <linux/bitfield.h>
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
#include <linux/mutex.h>
#include <linux/of.h>
#include <linux/platform_device.h>
#include <linux/pm_runtime.h>
#include <linux/regmap.h>
#include <linux/thermal.h>
#include <linux/units.h>

#include "../thermal_hwmon.h"

#define TYPE_TWO_POINT_TRIMMING		1

#define EXYNOS_TMU_SENSOR(i)		BIT(i)
#define EXYNOS_TMU_SENSORS_MAX_COUNT	16

#define EXYNOS850_INTPEND_RISE_MASK	GENMASK(8, 0)
#define EXYNOS850_INTPEND_FALL_MASK	GENMASK(23, 16)

#define EXYNOS850_GPU_SENSOR_MASK	(EXYNOS_TMU_SENSOR(3))
#define EXYNOS850_CPUCL1_SENSOR_MASK	(EXYNOS_TMU_SENSOR(2))
#define EXYNOS850_CPUCL0_SENSOR_MASK	(EXYNOS_TMU_SENSOR(1))

#define EXYNOS_TMU_REG_TRIMINFO		(0x0)
#define EXYNOS850_TMU_TRIMINFO_SHIFT	4
#define EXYNOS850_TMU_TRIMINFO_OFFSET(n)	\
	(EXYNOS_TMU_REG_TRIMINFO + (n) * EXYNOS850_TMU_TRIMINFO_SHIFT)

#define EXYNOS_FIRST_POINT_TRIM		25
#define EXYNOS_SECOND_POINT_TRIM	85

#define EXYNOS_TRIMINFO_CALIB_SEL_MASK	BIT(23)
#define EXYNOS_TRIMINFO_25_MASK		GENMASK(8, 0)
#define EXYNOS_TRIMINFO_85_MASK		GENMASK(17, 9)
#define EXYNOS850_TMU_BGRI_TRIM_SHIFT	20
#define EXYNOS850_TMU_BGRI_TRIM_MASK	0xf
#define EXYNOS850_TMU_VREF_TRIM_SHIFT	12
#define EXYNOS850_TMU_VREF_TRIM_MASK	0xf
#define EXYNOS850_TMU_VBEI_TRIM_SHIFT	8
#define EXYNOS850_TMU_VBEI_TRIM_MASK	0xf

#define EXYNOS850_TMU_CONTROL		(0x20)
#define EXYNOS850_TMU_CONTROL1		(0x24)
#define EXYNOS850_TMU_COUNTER_VALUE0	(0x30)
#define EXYNOS850_TMU_COUNTER_VALUE1	(0x34)
#define EXYNOS850_TMU_AVG_CONTROL	(0x38)
#define EXYNOS850_TMU_TRIM0		(0x3c)

#define EXYNOS_TMU_REG_INTPEND0		(0x118)
#define EXYNOS_TMU_REG_INTPEND5		(0x318)
#define EXYNOS_TMU_REG_INTPEND8		(0x658)

#define EXYNOS_TMU_REG_INTEN0		(0x110)
#define EXYNOS_TMU_REG_INTEN5		(0x310)
#define EXYNOS_TMU_REG_INTEN8		(0x650)
#define EXYNOS850_RISE_LEVEL1		BIT(1)
#define EXYNOS850_FALL_LEVEL1		BIT(17)

#define EXYNOS_TMU_REG_THD_TEMP0	(0x50)
#define EXYNOS_TMU_REG_THD_TEMP1	(0x170)
#define EXYNOS_TMU_REG_THD_TEMP8	(0x450)

#define EXYNOS850_REG_RISE1_0_OFFSET	(0xc)
#define EXYNOS850_REG_FALL1_0_OFFSET	(EXYNOS850_REG_RISE1_0_OFFSET + 0x10)
#define EXYNOS850_THD_LEVEL1_MASK	GENMASK(24, 16)

#define EXYNOS850_TMU_REG_THD(p)	((p == 0) ?				\
					EXYNOS_TMU_REG_THD_TEMP0 :		\
					((p < 8) ?				\
					(EXYNOS_TMU_REG_THD_TEMP1 + (p - 1) * 0x20) :	\
					(EXYNOS_TMU_REG_THD_TEMP8 + (p - 8) * 0x20)))

#define EXYNOS850_TMU_REG_INTEN(p)	((p < 5) ?				\
					(EXYNOS_TMU_REG_INTEN0 + p * 0x10) :	\
					((p < 8) ?				\
					(EXYNOS_TMU_REG_INTEN5 + (p - 5) * 0x10) :	\
					(EXYNOS_TMU_REG_INTEN8 + (p - 8) * 0x10)))

#define EXYNOS850_REG_INTPEND(p)	((p < 5) ?				\
					(EXYNOS_TMU_REG_INTPEND0 + p * 0x10) :	\
					((p < 8) ?				\
					(EXYNOS_TMU_REG_INTPEND5 + (p - 5) * 0x10) :	\
					(EXYNOS_TMU_REG_INTPEND8 + (p - 8) * 0x10)))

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

#define ACPM_TMU_THRESHOLD_COUNT		8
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
	/* Last requested window, protected by the thermal zone lock */
	int low;
	int high;
	/* Last temperature read, protected by the thermal zone lock */
	int temp;
	/* -INT_MAX while FALL[0] is parked; protected by sensor->lock */
	int fall_low;
	bool enabled;

	u32 efuse_value;
	u16 temp_error1, temp_error2;
};

struct acpm_tmu_priv {
	const struct acpm_tmu_driver_data *data;
	struct regmap *regmap;
	struct regmap_field *regmap_fields[REG_INTPEND_COUNT];
	struct acpm_handle *handle;
	struct device *dev;
	struct clk *clk;
	unsigned int mbox_chan_id;
	unsigned int num_sensors;
	int irq;
	u32 cal_type;
	struct acpm_tmu_sensor sensors[] __counted_by(num_sensors);
};

struct acpm_tmu_driver_data {
	const struct reg_field *reg_fields;
	const struct regmap_config *regmap_config;
	const struct acpm_tmu_sensor_group *sensor_groups;
	unsigned int num_sensor_groups;
	unsigned int mbox_chan_id;

	u8 hysteresis_cmd;
	/* SoC-specific TMU routines and values */
	u32 efuse_value;
	int (*tz_control)(struct acpm_tmu_sensor *sensor, bool on);
	u32 (*tmu_check_and_clear_irqs)(struct acpm_tmu_sensor *sensor);
	int (*tmu_init)(struct acpm_tmu_priv *priv);
	int (*tmu_update_thresholds)(struct acpm_tmu_sensor *sensor,
				     u8 thresholds[ACPM_TMU_THRESHOLD_COUNT],
				     u8 hysteresis[ACPM_TMU_THRESHOLD_COUNT],
				     u8 inten, int fall_low);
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

static const struct acpm_tmu_sensor_group exynos850_sensor_groups[] = {
	ACPM_TMU_SENSOR_GROUP(EXYNOS850_CPUCL0_SENSOR_MASK, 0),
	ACPM_TMU_SENSOR_GROUP(EXYNOS850_CPUCL1_SENSOR_MASK, 1),
	ACPM_TMU_SENSOR_GROUP(EXYNOS850_GPU_SENSOR_MASK, 2),
};

static const struct reg_field exynos850_reg_fields[REG_INTPEND_COUNT] = {
	[P0_INTPEND] =		REG_FIELD(EXYNOS850_REG_INTPEND(0), 0, 23),
	[P1_INTPEND] =		REG_FIELD(EXYNOS850_REG_INTPEND(1), 0, 23),
	[P2_INTPEND] =		REG_FIELD(EXYNOS850_REG_INTPEND(2), 0, 23),
	[P3_INTPEND] =		REG_FIELD(EXYNOS850_REG_INTPEND(3), 0, 23),
	[P4_INTPEND] =		REG_FIELD(EXYNOS850_REG_INTPEND(4), 0, 23),
	[P5_INTPEND] =		REG_FIELD(EXYNOS850_REG_INTPEND(5), 0, 23),
	[P6_INTPEND] =		REG_FIELD(EXYNOS850_REG_INTPEND(6), 0, 23),
	[P7_INTPEND] =		REG_FIELD(EXYNOS850_REG_INTPEND(7), 0, 23),
	[P8_INTPEND] =		REG_FIELD(EXYNOS850_REG_INTPEND(8), 0, 23),
	[P9_INTPEND] =		REG_FIELD(EXYNOS850_REG_INTPEND(9), 0, 23),
	[P10_INTPEND] =		REG_FIELD(EXYNOS850_REG_INTPEND(10), 0, 23),
	[P11_INTPEND] =		REG_FIELD(EXYNOS850_REG_INTPEND(11), 0, 23),
	[P12_INTPEND] =		REG_FIELD(EXYNOS850_REG_INTPEND(12), 0, 23),
	[P13_INTPEND] =		REG_FIELD(EXYNOS850_REG_INTPEND(13), 0, 23),
	[P14_INTPEND] =		REG_FIELD(EXYNOS850_REG_INTPEND(14), 0, 23),
	[P15_INTPEND] =		REG_FIELD(EXYNOS850_REG_INTPEND(15), 0, 23),
};

static const struct regmap_config exynos850_regmap_config = {
	.name = "e850_tmu_regs",
	.reg_bits = 32,
	.reg_stride = 4,
	.val_bits = 32,
	.use_relaxed_mmio = true,
	.max_register = EXYNOS850_REG_INTPEND(15),
};

static const struct acpm_tmu_sensor_group exynos990_top_sensor_groups[] = {
	ACPM_TMU_SENSOR_GROUP(0, 0),	/* BIG */
	ACPM_TMU_SENSOR_GROUP(0, 1),	/* MID */
	ACPM_TMU_SENSOR_GROUP(0, 2),	/* LITTLE */
};

static const struct acpm_tmu_sensor_group exynos990_sub_sensor_groups[] = {
	ACPM_TMU_SENSOR_GROUP(0, 3),	/* G3D */
	ACPM_TMU_SENSOR_GROUP(0, 4),	/* ISP */
	ACPM_TMU_SENSOR_GROUP(0, 5),	/* NPU */
};

static int gs101_tz_control(struct acpm_tmu_sensor *sensor, bool on)
{
	struct acpm_tmu_priv *priv = sensor->priv;
	struct acpm_handle *handle = priv->handle;

	return handle->ops->tmu.tz_control(handle, priv->mbox_chan_id,
					   sensor->group->id, on);
}

static DEFINE_MUTEX(acpm_tmu_fw_lock);
static struct acpm_handle *acpm_tmu_fw_handle;

static int acpm_tmu_fw_init(struct acpm_tmu_priv *priv)
{
	struct acpm_handle *handle = priv->handle;
	int ret;

	guard(mutex)(&acpm_tmu_fw_lock);

	if (acpm_tmu_fw_handle == handle)
		return 0;

	ret = handle->ops->tmu.init(handle, priv->mbox_chan_id);
	if (ret)
		return ret;

	acpm_tmu_fw_handle = handle;

	return 0;
}

static int exynos850_tz_control(struct acpm_tmu_sensor *sensor, bool on)
{
	struct acpm_tmu_priv *priv = sensor->priv;

	regmap_update_bits(priv->regmap, EXYNOS850_TMU_CONTROL,
			   BIT(0), on ? BIT(0) : 0);
	return 0;
}

static int exynos850_tmu_init(struct acpm_tmu_priv *priv)
{
	struct regmap *regmap = priv->regmap;
	unsigned int trim_info, trim;
	unsigned int t_buf_vref_sel, t_buf_slope_sel, avg_mode;
	unsigned int t_bgri_trim, t_vref_trim, t_vbei_trim;
	u32 trim0_mask, trim0_val;
	int i;

	/*
	 * Bootloader may partly initialise TMU or may not initialise it at all,
	 * regardless of that we do the full TMU initialisation here and
	 * collect calibration info.
	 */
	regmap_read(regmap, EXYNOS850_TMU_TRIMINFO_OFFSET(0), &trim_info);
	priv->cal_type = FIELD_GET(EXYNOS_TRIMINFO_CALIB_SEL_MASK, trim_info);

	for (i = 0; i < priv->num_sensors; i++) {
		struct acpm_tmu_sensor *sensor = &priv->sensors[i];
		unsigned long mask = sensor->group->mask;
		int t;
		u16 temp_error1, temp_error2;

		for_each_set_bit(t, &mask, EXYNOS_TMU_SENSORS_MAX_COUNT) {
			regmap_read(regmap, EXYNOS850_TMU_TRIMINFO_OFFSET(t), &trim_info);

			temp_error1 = FIELD_GET(EXYNOS_TRIMINFO_25_MASK, trim_info);
			temp_error2 = FIELD_GET(EXYNOS_TRIMINFO_85_MASK, trim_info);

			if (temp_error1)
				sensor->temp_error1 = temp_error1;
			else
				sensor->temp_error1 = FIELD_GET(EXYNOS_TRIMINFO_25_MASK,
								priv->data->efuse_value);

			if (priv->cal_type == TYPE_TWO_POINT_TRIMMING) {
				if (temp_error1)
					sensor->temp_error2 = temp_error2;
				else
					sensor->temp_error2 = FIELD_GET(EXYNOS_TRIMINFO_85_MASK,
									priv->data->efuse_value);
			}
		}
	}

	/* Read TRIMINFO 0, 1, 2 settings */
	regmap_read(regmap, EXYNOS850_TMU_TRIMINFO_OFFSET(0), &trim);
	t_buf_vref_sel = FIELD_GET(GENMASK(22, 18), trim);

	regmap_read(regmap, EXYNOS850_TMU_TRIMINFO_OFFSET(1), &trim);
	t_buf_slope_sel = FIELD_GET(GENMASK(21, 18), trim);

	regmap_read(regmap, EXYNOS850_TMU_TRIMINFO_OFFSET(2), &trim);
	avg_mode = FIELD_GET(GENMASK(20, 18), trim);

	/*
	 * Set BUF_VREF_SEL and BUF_SLOPE_SEL.
	 * Clear bit 12 -- disable thermal tripping for now.
	 * Clear bit 0 -- TMU core off
	 */
	regmap_update_bits(regmap, EXYNOS850_TMU_CONTROL,
			   GENMASK(28, 24) | BIT(12) | GENMASK(11, 8) | BIT(0),
			   FIELD_PREP(GENMASK(28, 24), t_buf_vref_sel) |
			   FIELD_PREP(GENMASK(11, 8), t_buf_slope_sel));

	/*
	 * Set NUM_PROBE equal to number of sensors.
	 * Disable LPI by clearing bit 10.
	 */
	regmap_update_bits(regmap, EXYNOS850_TMU_CONTROL1,
			   GENMASK(19, 16) | BIT(10),
			   FIELD_PREP(GENMASK(19, 16), priv->num_sensors));

	/* Set AVG_MODE (If avg_mode > 0, set bit 4 and insert avg_mode into bits [2:0]) */
	regmap_update_bits(regmap, EXYNOS850_TMU_AVG_CONTROL,
			   BIT(4) | GENMASK(2, 0),
			   avg_mode ? (BIT(4) | FIELD_PREP(GENMASK(2, 0), avg_mode)) : 0);

	/* Set COUNTER_VALUE 0 & 1 */
	regmap_update_bits(regmap, EXYNOS850_TMU_COUNTER_VALUE0,
			   GENMASK(15, 0), FIELD_PREP(GENMASK(15, 0), 0x028A));

	regmap_update_bits(regmap, EXYNOS850_TMU_COUNTER_VALUE1,
			   GENMASK(31, 16), FIELD_PREP(GENMASK(31, 16), 0x028A));

	/* Read TRIMINFO 3, 4, 5 for BGR_I/VREF/VBE_I */
	regmap_read(regmap, EXYNOS850_TMU_TRIMINFO_OFFSET(3), &trim);
	t_bgri_trim = FIELD_GET(GENMASK(21, 18), trim);

	regmap_read(regmap, EXYNOS850_TMU_TRIMINFO_OFFSET(4), &trim);
	t_vref_trim = FIELD_GET(GENMASK(21, 18), trim);

	regmap_read(regmap, EXYNOS850_TMU_TRIMINFO_OFFSET(5), &trim);
	t_vbei_trim = FIELD_GET(GENMASK(21, 18), trim);

	/* Set TRIM0 */
	trim0_mask = (EXYNOS850_TMU_BGRI_TRIM_MASK << EXYNOS850_TMU_BGRI_TRIM_SHIFT) |
		     (EXYNOS850_TMU_VREF_TRIM_MASK << EXYNOS850_TMU_VREF_TRIM_SHIFT) |
		     (EXYNOS850_TMU_VBEI_TRIM_MASK << EXYNOS850_TMU_VBEI_TRIM_SHIFT);

	trim0_val = (t_bgri_trim << EXYNOS850_TMU_BGRI_TRIM_SHIFT) |
		    (t_vref_trim << EXYNOS850_TMU_VREF_TRIM_SHIFT) |
		    (t_vbei_trim << EXYNOS850_TMU_VBEI_TRIM_SHIFT);

	regmap_update_bits(regmap, EXYNOS850_TMU_TRIM0, trim0_mask, trim0_val);

	return 0;
}

static int acpm_tmu_op_tz_control(struct acpm_tmu_sensor *sensor, bool on)
{
	struct acpm_tmu_priv *priv = sensor->priv;
	int ret;

	if (priv->data->tz_control) {
		ret = priv->data->tz_control(sensor, on);
		if (ret)
			return ret;
	}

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

	pm_runtime_mark_last_busy(dev);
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

	pm_runtime_mark_last_busy(dev);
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
	 * two-sample delta is unreliable; report trend relative to the trip.
	 */
	*trend = sensor->temp >= trip->temperature ? THERMAL_TREND_RAISING :
						      THERMAL_TREND_DROPPING;

	return 0;
}

static int temp_to_code(struct acpm_tmu_sensor *sensor, u8 temp)
{
	struct acpm_tmu_priv *priv = sensor->priv;

	if (priv->cal_type == TYPE_TWO_POINT_TRIMMING)
		return (temp - EXYNOS_FIRST_POINT_TRIM) *
		       (sensor->temp_error2 - sensor->temp_error1) /
		       (EXYNOS_SECOND_POINT_TRIM - EXYNOS_FIRST_POINT_TRIM) +
		       sensor->temp_error1;

	return temp + sensor->temp_error1 - EXYNOS_FIRST_POINT_TRIM;
}

static int exynos850_tmu_update_thresholds(struct acpm_tmu_sensor *sensor,
					   u8 thresholds[ACPM_TMU_THRESHOLD_COUNT],
					   u8 hysteresis[ACPM_TMU_THRESHOLD_COUNT],
					   u8 inten, int fall_low)
{
	struct acpm_tmu_priv *priv = sensor->priv;
	unsigned long mask = sensor->group->mask;
	bool was_enabled;
	int ret = 0, restore_ret, i, trip_code, trip_code_low;
	u32 addr;

	lockdep_assert_held(&sensor->lock);

	was_enabled = sensor->enabled;

	if (was_enabled) {
		ret = acpm_tmu_op_tz_control(sensor, false);
		if (ret)
			return ret;
	}

	trip_code = temp_to_code(sensor, thresholds[1]);
	trip_code_low = temp_to_code(sensor, thresholds[0]);

	for_each_set_bit(i, &mask, EXYNOS_TMU_SENSORS_MAX_COUNT) {
		u32 irq_en = 0;

		if (inten & BIT(0)) {
			addr = EXYNOS850_TMU_REG_THD(i) + EXYNOS850_REG_FALL1_0_OFFSET;
			regmap_update_bits(priv->regmap, addr, EXYNOS850_THD_LEVEL1_MASK,
					   FIELD_PREP(EXYNOS850_THD_LEVEL1_MASK, trip_code_low));
			irq_en = EXYNOS850_FALL_LEVEL1;
		}

		if (inten & BIT(1)) {
			addr = EXYNOS850_TMU_REG_THD(i) + EXYNOS850_REG_RISE1_0_OFFSET;
			regmap_update_bits(priv->regmap, addr, EXYNOS850_THD_LEVEL1_MASK,
					   FIELD_PREP(EXYNOS850_THD_LEVEL1_MASK, trip_code));
			irq_en |= EXYNOS850_RISE_LEVEL1;
		}

		regmap_update_bits(priv->regmap, EXYNOS850_TMU_REG_INTEN(i),
				   (EXYNOS850_FALL_LEVEL1 | EXYNOS850_RISE_LEVEL1), irq_en);
	}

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

static int gs101_tmu_update_thresholds(struct acpm_tmu_sensor *sensor,
				       u8 thresholds[ACPM_TMU_THRESHOLD_COUNT],
				       u8 hysteresis[ACPM_TMU_THRESHOLD_COUNT],
				       u8 inten, int fall_low)
{
	struct acpm_tmu_priv *priv = sensor->priv;
	struct acpm_handle *handle = priv->handle;
	const struct acpm_tmu_ops *ops = &handle->ops->tmu;
	unsigned int mbox_chan_id = priv->mbox_chan_id;
	u8 acpm_sensor_id = sensor->group->id;
	bool was_enabled;
	int ret, restore_ret;

	lockdep_assert_held(&sensor->lock);

	was_enabled = sensor->enabled;

	if (was_enabled) {
		ret = acpm_tmu_op_tz_control(sensor, false);
		if (ret)
			return ret;
	}

	ret = ops->set_threshold(handle, mbox_chan_id, acpm_sensor_id,
				 thresholds, ACPM_TMU_THRESHOLD_COUNT);
	if (!ret && priv->data->hysteresis_cmd)
		ret = ops->set_hysteresis(handle, mbox_chan_id, acpm_sensor_id,
					  hysteresis, ACPM_TMU_THRESHOLD_COUNT);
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
	struct acpm_tmu_priv *priv = sensor->priv;
	struct device *dev = priv->dev;
	struct acpm_tmu_trips trips = { trip, INT_MAX, 0, INT_MAX };
	u8 thresholds[ACPM_TMU_THRESHOLD_COUNT] = {};
	u8 hysteresis[ACPM_TMU_THRESHOLD_COUNT] = {};
	int low = sensor->low, high = sensor->high;
	int fall_low = -INT_MAX;
	u8 inten = 0;
	int ret;

	lockdep_assert_held(&sensor->lock);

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
	if (priv->data->hysteresis_cmd) {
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
	} else {
		/* If a valid lower bound exists, set the threshold and enable its interrupt */
		if (low > -INT_MAX) {
			thresholds[0] = clamp_val(low / MILLIDEGREE_PER_DEGREE,
						  0, U8_MAX);
			inten |= BIT(0);
		}

		/* If a valid upper bound exists, set the threshold and enable its interrupt */
		if (high < INT_MAX) {
			thresholds[1] = clamp_val(high / MILLIDEGREE_PER_DEGREE,
						  0, U8_MAX);
			inten |= BIT(1);
		}
	}

	if (!priv->data->tmu_update_thresholds)
		return 0;

	ret = pm_runtime_resume_and_get(dev);
	if (ret)
		return ret;

	ret = priv->data->tmu_update_thresholds(sensor, thresholds, hysteresis,
						inten, fall_low);

	pm_runtime_mark_last_busy(dev);
	pm_runtime_put_autosuspend(dev);

	return ret;
}

static int acpm_tmu_set_trips(struct thermal_zone_device *tz, int low, int high)
{
	struct acpm_tmu_sensor *sensor = thermal_zone_device_priv(tz);
	int ret;

	/* The core remembers this window even if programming fails. */
	sensor->low = low;
	sensor->high = high;

	scoped_guard(mutex, &sensor->lock)
		ret = acpm_tmu_program_thresholds(tz, NULL, INT_MAX);

	return ret;
}

static int acpm_tmu_set_trip_temp(struct thermal_zone_device *tz,
				  const struct thermal_trip *trip, int temp)
{
	struct acpm_tmu_sensor *sensor = thermal_zone_device_priv(tz);
	struct acpm_tmu_priv *priv = sensor->priv;
	int ret;

	if (trip->type != THERMAL_TRIP_HOT &&
	    !(priv->data->hysteresis_cmd &&
	      trip->type == THERMAL_TRIP_PASSIVE))
		return 0;

	if (temp != THERMAL_TEMP_INVALID &&
	    (temp < 0 || temp > U8_MAX * MILLIDEGREE_PER_DEGREE))
		return -EINVAL;

	/*
	 * The core can skip .set_trips() when the window is unchanged and has
	 * not committed trip->temperature yet. Substitute the proposed value.
	 */
	scoped_guard(mutex, &sensor->lock)
		ret = acpm_tmu_program_thresholds(tz, trip, temp);

	return ret;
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

	pm_runtime_mark_last_busy(dev);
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
	struct acpm_handle *handle = priv->handle;
	const struct acpm_tmu_ops *ops = &handle->ops->tmu;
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

	ret = ops->clear_tz_irq(handle, priv->mbox_chan_id, sensor->group->id);
	if (ret) {
		dev_err_ratelimited(priv->dev,
				    "Sensor %u: failed to clear IRQ (%d)\n",
				    sensor->group->id, ret);
		return 0;
	}

	return pending;
}

static u32 exynos990_check_and_clear_irqs(struct acpm_tmu_sensor *sensor)
{
	struct acpm_tmu_priv *priv = sensor->priv;
	struct acpm_handle *handle = priv->handle;
	const struct acpm_tmu_ops *ops = &handle->ops->tmu;
	int ret;

	guard(mutex)(&sensor->lock);

	ret = ops->clear_tz_irq(handle, priv->mbox_chan_id, sensor->group->id);
	if (ret) {
		dev_err_ratelimited(priv->dev,
				    "Sensor %u: failed to clear IRQ (%d)\n",
				    sensor->group->id, ret);
		return 0;
	}

	return ACPM_TMU_INTPEND_RISE0;
}

static u32 exynos850_handle_irqs(struct acpm_tmu_sensor *sensor)
{
	struct acpm_tmu_priv *priv = sensor->priv;
	unsigned long mask = sensor->group->mask;
	u32 pending = 0;
	int i, ret;
	u32 val, clear_val;

	guard(mutex)(&sensor->lock);

	for_each_set_bit(i, &mask, EXYNOS_TMU_SENSORS_MAX_COUNT) {
		ret = regmap_field_read(priv->regmap_fields[i], &val);
		if (ret)
			return 0;

		if (val) {
			clear_val = val &
				(EXYNOS850_INTPEND_RISE_MASK | EXYNOS850_INTPEND_FALL_MASK);
			ret = regmap_field_force_write(priv->regmap_fields[i], clear_val);
			if (ret) {
				dev_err_ratelimited(priv->dev,
						    "sensor %d: failed to clear IRQ (%d)\n",
						    i, ret);
				return 0;
			}
			pending = clear_val;
			break;
		}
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

		pending = priv->data->tmu_check_and_clear_irqs(sensor);
		if (!pending)
			continue;

		handled = true;

		/*
		 * The firmware always leaves BIT(8) enabled (it fires at or
		 * above slot 7). With the hysteresis command available,
		 * FALL[0] is normally parked and only armed while the zone
		 * cannot be polled; read the zone before notifying the core.
		 */
		if (priv->data->hysteresis_cmd) {
			if ((pending & ACPM_TMU_INTPEND_RISE0) ||
			    ((pending & ACPM_TMU_INTPEND_FALL0) &&
			     acpm_tmu_below_low(sensor)))
				thermal_zone_device_update(sensor->tzd,
							   THERMAL_EVENT_UNSPECIFIED);
		} else {
			thermal_zone_device_update(sensor->tzd,
						   THERMAL_EVENT_UNSPECIFIED);
		}
	}

	pm_runtime_mark_last_busy(dev);
	pm_runtime_put_autosuspend(dev);

	return handled ? IRQ_HANDLED : IRQ_NONE;
}

static const struct acpm_tmu_driver_data acpm_tmu_gs101 = {
	.reg_fields = gs101_reg_fields,
	.regmap_config = &gs101_regmap_config,
	.sensor_groups = gs101_sensor_groups,
	.num_sensor_groups = ARRAY_SIZE(gs101_sensor_groups),
	.mbox_chan_id = 9,
	.hysteresis_cmd = 1,
	.tz_control = gs101_tz_control,
	.tmu_check_and_clear_irqs = acpm_tmu_clear_pending_irq,
	.tmu_update_thresholds = gs101_tmu_update_thresholds,
};

static const struct acpm_tmu_driver_data acpm_tmu_exynos850 = {
	.reg_fields = exynos850_reg_fields,
	.regmap_config = &exynos850_regmap_config,
	.sensor_groups = exynos850_sensor_groups,
	.num_sensor_groups = ARRAY_SIZE(exynos850_sensor_groups),
	.mbox_chan_id = 9,
	.efuse_value = 55,
	.tz_control = exynos850_tz_control,
	.tmu_check_and_clear_irqs = exynos850_handle_irqs,
	.tmu_init = exynos850_tmu_init,
	.tmu_update_thresholds = exynos850_tmu_update_thresholds,
};

static const struct acpm_tmu_driver_data acpm_tmu_exynos990_top = {
	.sensor_groups = exynos990_top_sensor_groups,
	.num_sensor_groups = ARRAY_SIZE(exynos990_top_sensor_groups),
	.mbox_chan_id = 9,
	.tz_control = gs101_tz_control,
	.tmu_check_and_clear_irqs = exynos990_check_and_clear_irqs,
	.tmu_update_thresholds = gs101_tmu_update_thresholds,
};

static const struct acpm_tmu_driver_data acpm_tmu_exynos990_sub = {
	.sensor_groups = exynos990_sub_sensor_groups,
	.num_sensor_groups = ARRAY_SIZE(exynos990_sub_sensor_groups),
	.mbox_chan_id = 9,
	.tz_control = gs101_tz_control,
	.tmu_check_and_clear_irqs = exynos990_check_and_clear_irqs,
	.tmu_update_thresholds = gs101_tmu_update_thresholds,
};

static const struct of_device_id acpm_tmu_match[] = {
	{
		.compatible = "google,gs101-tmu-top",
		.data = &acpm_tmu_gs101
	},
	{
		.compatible = "samsung,exynos850-tmu-top",
		.data = &acpm_tmu_exynos850,
	},
	{
		.compatible = "samsung,exynos990-tmu-top",
		.data = &acpm_tmu_exynos990_top,
	},
	{
		.compatible = "samsung,exynos990-tmu-sub",
		.data = &acpm_tmu_exynos990_sub,
	},
	{ /* sentinel */ },
};
MODULE_DEVICE_TABLE(of, acpm_tmu_match);

static int acpm_tmu_probe(struct platform_device *pdev)
{
	const struct acpm_tmu_driver_data *data;
	struct acpm_handle *acpm_handle;
	struct device *dev = &pdev->dev;
	struct acpm_tmu_priv *priv;
	struct regmap *regmap;
	void __iomem *base;
	int i, ret;

	data = of_device_get_match_data(dev);
	if (!data)
		return dev_err_probe(dev, -ENODEV, "No matching driver data found\n");

	acpm_handle = devm_acpm_get_by_phandle(dev);
	if (IS_ERR(acpm_handle))
		return dev_err_probe(dev, PTR_ERR(acpm_handle),
				     "Failed to get ACPM handle\n");

	priv = devm_kzalloc(dev,
			    struct_size(priv, sensors, data->num_sensor_groups),
			    GFP_KERNEL);
	if (!priv)
		return -ENOMEM;

	priv->data = data;
	priv->dev = dev;
	priv->handle = acpm_handle;
	priv->mbox_chan_id = data->mbox_chan_id;
	priv->num_sensors = data->num_sensor_groups;

	platform_set_drvdata(pdev, priv);

	/*
	 * Some SoCs delegate the TMU registers entirely to the firmware:
	 * there is nothing to map for the AP in that case.
	 */
	if (data->reg_fields) {
		base = devm_platform_ioremap_resource(pdev, 0);
		if (IS_ERR(base))
			return dev_err_probe(dev, PTR_ERR(base),
					     "Failed to ioremap resource\n");

		regmap = devm_regmap_init_mmio(dev, base, data->regmap_config);
		if (IS_ERR(regmap))
			return dev_err_probe(dev, PTR_ERR(regmap),
					     "Failed to init regmap\n");

		priv->regmap = regmap;

		ret = devm_regmap_field_bulk_alloc(dev, regmap,
						   priv->regmap_fields,
						   data->reg_fields,
						   REG_INTPEND_COUNT);
		if (ret)
			return dev_err_probe(dev, ret,
					     "Unable to map syscon registers\n");
	}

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

	/* Sensor groups should be assigned before ->tmu_init() for some SoCs */
	for (i = 0; i < priv->num_sensors; i++) {
		struct acpm_tmu_sensor *sensor = &priv->sensors[i];

		sensor->group = &data->sensor_groups[i];
	}

	ret = acpm_tmu_fw_init(priv);
	if (ret) {
		ret = dev_err_probe(dev, ret, "Failed to init the ACPM TMU\n");
		goto out_pm_put;
	}

	if (priv->data->tmu_init) {
		ret = priv->data->tmu_init(priv);
		if (ret) {
			ret = dev_err_probe(dev, ret, "Failed to init TMU\n");
			goto out_pm_put;
		}
	}

	for (i = 0; i < priv->num_sensors; i++) {
		struct acpm_tmu_sensor *sensor = &priv->sensors[i];
		struct thermal_zone_device *tzd;

		mutex_init(&sensor->lock);
		sensor->priv = priv;
		sensor->low = -INT_MAX;
		sensor->high = INT_MAX;
		sensor->temp = THERMAL_TEMP_INVALID;
		sensor->fall_low = -INT_MAX;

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

		scoped_guard(mutex, &sensor->lock)
			ret = acpm_tmu_program_thresholds(sensor->tzd, NULL,
							  INT_MAX);
		if (ret) {
			ret = dev_err_probe(dev, ret,
					    "Failed to program sensor %d thresholds\n",
					    i);
			goto out_pm_put;
		}
	}

	ret = devm_request_threaded_irq(dev, priv->irq, NULL,
					acpm_tmu_thread_fn, IRQF_ONESHOT,
					dev_name(dev), priv);

out_pm_put:
	pm_runtime_mark_last_busy(dev);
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
