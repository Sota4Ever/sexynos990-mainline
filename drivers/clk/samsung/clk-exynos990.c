// SPDX-License-Identifier: GPL-2.0-only
/*
 * Copyright (C) 2024 Igor Belwon <igor.belwon@mentallysanemainliners.org>
 *
 * Common Clock Framework support for Exynos990.
 */

#include <linux/clk-provider.h>
#include <linux/of.h>
#include <linux/platform_device.h>
#include <linux/pm_runtime.h>

#include <dt-bindings/clock/samsung,exynos990.h>

#include "clk.h"
#include "clk-exynos-arm64.h"
#include "clk-pll.h"

/* NOTE: Must be equal to the last clock ID increased by one */
#define CLKS_NR_TOP (CLK_DOUT_CMU_CLK_CMUREF + 1)
#define CLKS_NR_CPUCL0 (CLK_GOUT_CPUCL0_XIU_P_ACLK + 1)
#define CLKS_NR_CPUCL1 (CLK_GOUT_CPUCL1_RSTNSYNC_CPU5 + 1)
#define CLKS_NR_MIF (CLK_GOUT_MIF_SYSREG_PCLK + 1)
#define CLKS_NR_MIF1 (CLK_GOUT_MIF1_SYSREG_PCLK + 1)
#define CLKS_NR_MIF2 (CLK_GOUT_MIF2_SYSREG_PCLK + 1)
#define CLKS_NR_MIF3 (CLK_GOUT_MIF3_SYSREG_PCLK + 1)
#define CLKS_NR_APM (CLK_RCO_I3C_CP + 1)
#define CLKS_NR_CMGP (CLK_GOUT_CMGP_USI3_PCLK + 1)
#define CLKS_NR_CORE (CLK_GOUT_CORE_ACE_SLICE_G3D3_I_CLK + 1)
#define CLKS_NR_CPUCL2 (CLK_GOUT_CPUCL2_SYSREG_PCLK + 1)
#define CLKS_NR_G3D (CLK_GOUT_G3D_BUSD_DD_CLK + 1)
#define CLKS_NR_HSI0 (CLK_GOUT_HSI0_LHS_ACEL_D_HSI0_CLK + 1)
#define CLKS_NR_HSI1 (CLK_GOUT_HSI1_XIU_P_HSI1_ACLK + 1)
#define CLKS_NR_HSI2 (CLK_GOUT_HSI2_XIU_P_HSI2_ACLK + 1)
#define CLKS_NR_PERIC0 (CLK_GOUT_PERIC0_SYSREG_PCLK + 1)
#define CLKS_NR_PERIC1 (CLK_GOUT_PERIC1_XIU_P_ACLK + 1)
#define CLKS_NR_PERIS (CLK_GOUT_PERIS_TMU_SUB_PCLK + 1)

/* Auto clock gating registers of the CMU blocks */
#define EXYNOS990_GATE_DBG_OFFSET			0x4000
#define EXYNOS990_DRCG_EN_OFFSET			0x104
#define EXYNOS990_DRCG_EN_INT_OFFSET			0x10c
#define EXYNOS990_MEMCLK_OFFSET				0x108
#define EXYNOS990_DRCG_EN_MIF0				GENMASK(30, 0)

/* ---- CMU_TOP ------------------------------------------------------------- */

/* Register Offset definitions for CMU_TOP (0x1a330000) */
#define PLL_LOCKTIME_PLL_G3D				0x0000
#define PLL_LOCKTIME_PLL_MMC				0x0004
#define PLL_LOCKTIME_PLL_SHARED0			0x0008
#define PLL_LOCKTIME_PLL_SHARED1			0x000c
#define PLL_LOCKTIME_PLL_SHARED2			0x0010
#define PLL_LOCKTIME_PLL_SHARED3			0x0014
#define PLL_LOCKTIME_PLL_SHARED4			0x0018
#define PLL_CON0_PLL_G3D				0x0100
#define PLL_CON1_PLL_G3D				0x0104
#define PLL_CON3_PLL_G3D				0x010c
#define PLL_CON0_PLL_MMC				0x0140
#define PLL_CON3_PLL_MMC				0x014c
#define PLL_CON0_PLL_SHARED0				0x0180
#define PLL_CON3_PLL_SHARED0				0x018c
#define PLL_CON0_PLL_SHARED1				0x01c0
#define PLL_CON3_PLL_SHARED1				0x01cc
#define PLL_CON0_PLL_SHARED2				0x0200
#define PLL_CON3_PLL_SHARED2				0x020c
#define PLL_CON0_PLL_SHARED3				0x0240
#define PLL_CON3_PLL_SHARED3				0x024c
#define PLL_CON0_PLL_SHARED4				0x0280
#define PLL_CON3_PLL_SHARED4				0x028c
#define CMU_CMU_TOP_CONTROLLER_OPTION			0x0800
#define CLKOUT_CON_BLK_CMU_CMU_TOP_CLKOUT0		0x0810
#define CLKOUT_CON_BLK_CMU_CMU_TOP_CLKOUT1		0x0814
#define CMU_HCHGEN_CLKMUX				0x0850
#define EARLY_WAKEUP_DPU_CTRL				0x0a20
#define EARLY_WAKEUP_DPU_DEST				0x0b20
#define CLK_CON_MUX_CLKCMU_DPU_BUS			0x1000
#define CLK_CON_MUX_MUX_CLKCMU_APM_BUS			0x1004
#define CLK_CON_MUX_MUX_CLKCMU_AUD_CPU			0x1008
#define CLK_CON_MUX_MUX_CLKCMU_BUS0_BUS			0x100c
#define CLK_CON_MUX_MUX_CLKCMU_BUS1_BUS			0x1010
#define CLK_CON_MUX_MUX_CLKCMU_BUS1_SSS			0x1014
#define CLK_CON_MUX_MUX_CLKCMU_CIS_CLK0			0x1018
#define CLK_CON_MUX_MUX_CLKCMU_CIS_CLK1			0x101c
#define CLK_CON_MUX_MUX_CLKCMU_CIS_CLK2			0x1020
#define CLK_CON_MUX_MUX_CLKCMU_CIS_CLK3			0x1024
#define CLK_CON_MUX_MUX_CLKCMU_CIS_CLK4			0x1028
#define CLK_CON_MUX_MUX_CLKCMU_CIS_CLK5			0x102c
#define CLK_CON_MUX_MUX_CLKCMU_CMU_BOOST		0x1030
#define CLK_CON_MUX_MUX_CLKCMU_CORE_BUS			0x1034
#define CLK_CON_MUX_MUX_CLKCMU_CPUCL0_DBG_BUS		0x1038
#define CLK_CON_MUX_MUX_CLKCMU_CPUCL0_SWITCH		0x103c
#define CLK_CON_MUX_MUX_CLKCMU_CPUCL1_SWITCH		0x1040
#define CLK_CON_MUX_MUX_CLKCMU_CPUCL2_BUSP		0x1044
#define CLK_CON_MUX_MUX_CLKCMU_CPUCL2_SWITCH		0x1048
#define CLK_CON_MUX_MUX_CLKCMU_CSIS_BUS			0x104c
#define CLK_CON_MUX_MUX_CLKCMU_CSIS_OIS_MCU		0x1050
#define CLK_CON_MUX_MUX_CLKCMU_DNC_BUS			0x1054
#define CLK_CON_MUX_MUX_CLKCMU_DNC_BUSM			0x1058
#define CLK_CON_MUX_MUX_CLKCMU_DNS_BUS			0x105c
#define CLK_CON_MUX_MUX_CLKCMU_DPU			0x1060
#define CLK_CON_MUX_MUX_CLKCMU_DPU_ALT			0x1064
#define CLK_CON_MUX_MUX_CLKCMU_DSP_BUS			0x1068
#define CLK_CON_MUX_MUX_CLKCMU_G2D_G2D			0x106c
#define CLK_CON_MUX_MUX_CLKCMU_G2D_MSCL			0x1070
#define CLK_CON_MUX_MUX_CLKCMU_HPM			0x1074
#define CLK_CON_MUX_MUX_CLKCMU_HSI0_BUS			0x1078
#define CLK_CON_MUX_MUX_CLKCMU_HSI0_DPGTC		0x107c
#define CLK_CON_MUX_MUX_CLKCMU_HSI0_USB31DRD		0x1080
#define CLK_CON_MUX_MUX_CLKCMU_HSI0_USBDP_DEBUG		0x1084
#define CLK_CON_MUX_MUX_CLKCMU_HSI1_BUS			0x1088
#define CLK_CON_MUX_MUX_CLKCMU_HSI1_MMC_CARD		0x108c
#define CLK_CON_MUX_MUX_CLKCMU_HSI1_PCIE		0x1090
#define CLK_CON_MUX_MUX_CLKCMU_HSI1_UFS_CARD		0x1094
#define CLK_CON_MUX_MUX_CLKCMU_HSI1_UFS_EMBD		0x1098
#define CLK_CON_MUX_MUX_CLKCMU_HSI2_BUS			0x109c
#define CLK_CON_MUX_MUX_CLKCMU_HSI2_PCIE		0x10a0
#define CLK_CON_MUX_MUX_CLKCMU_IPP_BUS			0x10a4
#define CLK_CON_MUX_MUX_CLKCMU_ITP_BUS			0x10a8
#define CLK_CON_MUX_MUX_CLKCMU_MCSC_BUS			0x10ac
#define CLK_CON_MUX_MUX_CLKCMU_MCSC_GDC			0x10b0
#define CLK_CON_MUX_MUX_CLKCMU_CMU_BOOST_CPU		0x10b4
#define CLK_CON_MUX_MUX_CLKCMU_MFC0_MFC0		0x10b8
#define CLK_CON_MUX_MUX_CLKCMU_MFC0_WFD			0x10bc
#define CLK_CON_MUX_MUX_CLKCMU_MIF_BUSP			0x10c0
#define CLK_CON_MUX_MUX_CLKCMU_MIF_SWITCH		0x10c4
#define CLK_CON_MUX_MUX_CLKCMU_NPU_BUS			0x10c8
#define CLK_CON_MUX_MUX_CLKCMU_PERIC0_BUS		0x10cc
#define CLK_CON_MUX_MUX_CLKCMU_PERIC0_IP		0x10d0
#define CLK_CON_MUX_MUX_CLKCMU_PERIC1_BUS		0x10d4
#define CLK_CON_MUX_MUX_CLKCMU_PERIC1_IP		0x10d8
#define CLK_CON_MUX_MUX_CLKCMU_PERIS_BUS		0x10dc
#define CLK_CON_MUX_MUX_CLKCMU_SSP_BUS			0x10e0
#define CLK_CON_MUX_MUX_CLKCMU_TNR_BUS			0x10e4
#define CLK_CON_MUX_MUX_CLKCMU_VRA_BUS			0x10e8
#define CLK_CON_MUX_MUX_CLK_CMU_CMUREF			0x10f0
#define CLK_CON_MUX_MUX_CMU_CMUREF			0x10f4
#define CLK_CON_DIV_CLKCMU_APM_BUS			0x1800
#define CLK_CON_DIV_CLKCMU_AUD_CPU			0x1804
#define CLK_CON_DIV_CLKCMU_BUS0_BUS			0x1808
#define CLK_CON_DIV_CLKCMU_BUS1_BUS			0x180c
#define CLK_CON_DIV_CLKCMU_BUS1_SSS			0x1810
#define CLK_CON_DIV_CLKCMU_CIS_CLK0			0x1814
#define CLK_CON_DIV_CLKCMU_CIS_CLK1			0x1818
#define CLK_CON_DIV_CLKCMU_CIS_CLK2			0x181c
#define CLK_CON_DIV_CLKCMU_CIS_CLK3			0x1820
#define CLK_CON_DIV_CLKCMU_CIS_CLK4			0x1824
#define CLK_CON_DIV_CLKCMU_CIS_CLK5			0x1828
#define CLK_CON_DIV_CLKCMU_CMU_BOOST			0x182c
#define CLK_CON_DIV_CLKCMU_CORE_BUS			0x1830
#define CLK_CON_DIV_CLKCMU_CPUCL0_DBG_BUS		0x1834
#define CLK_CON_DIV_CLKCMU_CPUCL0_SWITCH		0x1838
#define CLK_CON_DIV_CLKCMU_CPUCL1_SWITCH		0x183c
#define CLK_CON_DIV_CLKCMU_CPUCL2_BUSP			0x1840
#define CLK_CON_DIV_CLKCMU_CPUCL2_SWITCH		0x1844
#define CLK_CON_DIV_CLKCMU_CSIS_BUS			0x1848
#define CLK_CON_DIV_CLKCMU_CSIS_OIS_MCU			0x184c
#define CLK_CON_DIV_CLKCMU_DNC_BUS			0x1850
#define CLK_CON_DIV_CLKCMU_DNC_BUSM			0x1854
#define CLK_CON_DIV_CLKCMU_DNS_BUS			0x1858
#define CLK_CON_DIV_CLKCMU_DSP_BUS			0x185c
#define CLK_CON_DIV_CLKCMU_G2D_G2D			0x1860
#define CLK_CON_DIV_CLKCMU_G2D_MSCL			0x1864
#define CLK_CON_DIV_CLKCMU_G3D_SWITCH			0x1868
#define CLK_CON_DIV_CLKCMU_HPM				0x186c
#define CLK_CON_DIV_CLKCMU_HSI0_BUS			0x1870
#define CLK_CON_DIV_CLKCMU_HSI0_DPGTC			0x1874
#define CLK_CON_DIV_CLKCMU_HSI0_USB31DRD		0x1878
#define CLK_CON_DIV_CLKCMU_HSI0_USBDP_DEBUG		0x187c
#define CLK_CON_DIV_CLKCMU_HSI1_BUS			0x1880
#define CLK_CON_DIV_CLKCMU_HSI1_MMC_CARD		0x1884
#define CLK_CON_DIV_CLKCMU_HSI1_PCIE			0x1888
#define CLK_CON_DIV_CLKCMU_HSI1_UFS_CARD		0x188c
#define CLK_CON_DIV_CLKCMU_HSI1_UFS_EMBD		0x1890
#define CLK_CON_DIV_CLKCMU_HSI2_BUS			0x1894
#define CLK_CON_DIV_CLKCMU_HSI2_PCIE			0x1898
#define CLK_CON_DIV_CLKCMU_IPP_BUS			0x189c
#define CLK_CON_DIV_CLKCMU_ITP_BUS			0x18a0
#define CLK_CON_DIV_CLKCMU_MCSC_BUS			0x18a4
#define CLK_CON_DIV_CLKCMU_MCSC_GDC			0x18a8
#define CLK_CON_DIV_CLKCMU_CMU_BOOST_CPU		0x18ac
#define CLK_CON_DIV_CLKCMU_MFC0_MFC0			0x18b0
#define CLK_CON_DIV_CLKCMU_MFC0_WFD			0x18b4
#define CLK_CON_DIV_CLKCMU_MIF_BUSP			0x18b8
#define CLK_CON_DIV_CLKCMU_NPU_BUS			0x18bc
#define CLK_CON_DIV_CLKCMU_OTP				0x18c0
#define CLK_CON_DIV_CLKCMU_PERIC0_BUS			0x18c4
#define CLK_CON_DIV_CLKCMU_PERIC0_IP			0x18c8
#define CLK_CON_DIV_CLKCMU_PERIC1_BUS			0x18cc
#define CLK_CON_DIV_CLKCMU_PERIC1_IP			0x18d0
#define CLK_CON_DIV_CLKCMU_PERIS_BUS			0x18d4
#define CLK_CON_DIV_CLKCMU_SSP_BUS			0x18d8
#define CLK_CON_DIV_CLKCMU_TNR_BUS			0x18dc
#define CLK_CON_DIV_CLKCMU_VRA_BUS			0x18e0
#define CLK_CON_DIV_DIV_CLKCMU_DPU			0x18e8
#define CLK_CON_DIV_DIV_CLKCMU_DPU_ALT			0x18ec
#define CLK_CON_DIV_DIV_CLK_CMU_CMUREF			0x18f0
#define CLK_CON_DIV_PLL_SHARED0_DIV2			0x18f4
#define CLK_CON_DIV_PLL_SHARED0_DIV3			0x18f8
#define CLK_CON_DIV_PLL_SHARED0_DIV4			0x18fc
#define CLK_CON_DIV_PLL_SHARED1_DIV2			0x1900
#define CLK_CON_DIV_PLL_SHARED1_DIV3			0x1904
#define CLK_CON_DIV_PLL_SHARED1_DIV4			0x1908
#define CLK_CON_DIV_PLL_SHARED2_DIV2			0x190c
#define CLK_CON_DIV_PLL_SHARED4_DIV2			0x1910
#define CLK_CON_DIV_PLL_SHARED4_DIV3			0x1914
#define CLK_CON_DIV_PLL_SHARED4_DIV4			0x1918
#define CLK_CON_GAT_CLKCMU_G3D_BUS			0x2000
#define CLK_CON_GAT_CLKCMU_MIF_SWITCH			0x2004
#define CLK_CON_GAT_GATE_CLKCMU_APM_BUS			0x2008
#define CLK_CON_GAT_GATE_CLKCMU_AUD_CPU			0x200c
#define CLK_CON_GAT_GATE_CLKCMU_BUS0_BUS		0x2010
#define CLK_CON_GAT_GATE_CLKCMU_BUS1_BUS		0x2014
#define CLK_CON_GAT_GATE_CLKCMU_BUS1_SSS		0x2018
#define CLK_CON_GAT_GATE_CLKCMU_CIS_CLK0		0x201c
#define CLK_CON_GAT_GATE_CLKCMU_CIS_CLK1		0x2020
#define CLK_CON_GAT_GATE_CLKCMU_CIS_CLK2		0x2024
#define CLK_CON_GAT_GATE_CLKCMU_CIS_CLK3		0x2028
#define CLK_CON_GAT_GATE_CLKCMU_CIS_CLK4		0x202c
#define CLK_CON_GAT_GATE_CLKCMU_CIS_CLK5		0x2030
#define CLK_CON_GAT_GATE_CLKCMU_CORE_BUS		0x2034
#define CLK_CON_GAT_GATE_CLKCMU_CPUCL0_DBG_BUS		0x2038
#define CLK_CON_GAT_GATE_CLKCMU_CPUCL0_SWITCH		0x203c
#define CLK_CON_GAT_GATE_CLKCMU_CPUCL1_SWITCH		0x2040
#define CLK_CON_GAT_GATE_CLKCMU_CPUCL2_BUSP		0x2044
#define CLK_CON_GAT_GATE_CLKCMU_CPUCL2_SWITCH		0x2048
#define CLK_CON_GAT_GATE_CLKCMU_CSIS_BUS		0x204c
#define CLK_CON_GAT_GATE_CLKCMU_CSIS_OIS_MCU		0x2050
#define CLK_CON_GAT_GATE_CLKCMU_DNC_BUS			0x2054
#define CLK_CON_GAT_GATE_CLKCMU_DNC_BUSM		0x2058
#define CLK_CON_GAT_GATE_CLKCMU_DNS_BUS			0x205c
#define CLK_CON_GAT_GATE_CLKCMU_DPU			0x2060
#define CLK_CON_GAT_GATE_CLKCMU_DPU_BUS			0x2064
#define CLK_CON_GAT_GATE_CLKCMU_DSP_BUS			0x2068
#define CLK_CON_GAT_GATE_CLKCMU_G2D_G2D			0x206c
#define CLK_CON_GAT_GATE_CLKCMU_G2D_MSCL		0x2070
#define CLK_CON_GAT_GATE_CLKCMU_G3D_SWITCH		0x2074
#define CLK_CON_GAT_GATE_CLKCMU_HPM			0x2078
#define CLK_CON_GAT_GATE_CLKCMU_HSI0_BUS		0x207c
#define CLK_CON_GAT_GATE_CLKCMU_HSI0_DPGTC		0x2080
#define CLK_CON_GAT_GATE_CLKCMU_HSI0_USB31DRD		0x2084
#define CLK_CON_GAT_GATE_CLKCMU_HSI0_USBDP_DEBUG	0x2088
#define CLK_CON_GAT_GATE_CLKCMU_HSI1_BUS		0x208c
#define CLK_CON_GAT_GATE_CLKCMU_HSI1_MMC_CARD		0x2090
#define CLK_CON_GAT_GATE_CLKCMU_HSI1_PCIE		0x2094
#define CLK_CON_GAT_GATE_CLKCMU_HSI1_UFS_CARD		0x2098
#define CLK_CON_GAT_GATE_CLKCMU_HSI1_UFS_EMBD		0x209c
#define CLK_CON_GAT_GATE_CLKCMU_HSI2_BUS		0x20a0
#define CLK_CON_GAT_GATE_CLKCMU_HSI2_PCIE		0x20a4
#define CLK_CON_GAT_GATE_CLKCMU_IPP_BUS			0x20a8
#define CLK_CON_GAT_GATE_CLKCMU_ITP_BUS			0x20ac
#define CLK_CON_GAT_GATE_CLKCMU_MCSC_BUS		0x20b0
#define CLK_CON_GAT_GATE_CLKCMU_MCSC_GDC		0x20b4
#define CLK_CON_GAT_GATE_CLKCMU_MFC0_MFC0		0x20bc
#define CLK_CON_GAT_GATE_CLKCMU_MFC0_WFD		0x20c0
#define CLK_CON_GAT_GATE_CLKCMU_MIF_BUSP		0x20c4
#define CLK_CON_GAT_GATE_CLKCMU_NPU_BUS			0x20c8
#define CLK_CON_GAT_GATE_CLKCMU_PERIC0_BUS		0x20cc
#define CLK_CON_GAT_GATE_CLKCMU_PERIC0_IP		0x20d0
#define CLK_CON_GAT_GATE_CLKCMU_PERIC1_BUS		0x20d4
#define CLK_CON_GAT_GATE_CLKCMU_PERIC1_IP		0x20d8
#define CLK_CON_GAT_GATE_CLKCMU_PERIS_BUS		0x20dc
#define CLK_CON_GAT_GATE_CLKCMU_SSP_BUS			0x20e0
#define CLK_CON_GAT_GATE_CLKCMU_TNR_BUS			0x20e4
#define CLK_CON_GAT_GATE_CLKCMU_VRA_BUS			0x20e8
#define DMYQCH_CON_CMU_TOP_CMUREF_QCH			0x3000
#define DMYQCH_CON_DFTMUX_TOP_QCH_CIS_CLK0		0x3004
#define DMYQCH_CON_DFTMUX_TOP_QCH_CIS_CLK1		0x3008
#define DMYQCH_CON_DFTMUX_TOP_QCH_CIS_CLK2		0x300c
#define DMYQCH_CON_DFTMUX_TOP_QCH_CIS_CLK3		0x3010
#define DMYQCH_CON_DFTMUX_TOP_QCH_CIS_CLK4		0x3014
#define DMYQCH_CON_DFTMUX_TOP_QCH_CIS_CLK5		0x3018
#define DMYQCH_CON_OTP_QCH				0x301c

static const unsigned long top_clk_regs[] __initconst = {
	PLL_LOCKTIME_PLL_G3D,
	PLL_LOCKTIME_PLL_MMC,
	PLL_LOCKTIME_PLL_SHARED0,
	PLL_LOCKTIME_PLL_SHARED1,
	PLL_LOCKTIME_PLL_SHARED2,
	PLL_LOCKTIME_PLL_SHARED3,
	PLL_LOCKTIME_PLL_SHARED4,
	PLL_CON0_PLL_G3D,
	PLL_CON1_PLL_G3D,
	PLL_CON3_PLL_G3D,
	PLL_CON0_PLL_MMC,
	PLL_CON3_PLL_MMC,
	PLL_CON0_PLL_SHARED0,
	PLL_CON3_PLL_SHARED0,
	PLL_CON0_PLL_SHARED1,
	PLL_CON3_PLL_SHARED1,
	PLL_CON0_PLL_SHARED2,
	PLL_CON3_PLL_SHARED2,
	PLL_CON0_PLL_SHARED3,
	PLL_CON3_PLL_SHARED3,
	PLL_CON0_PLL_SHARED4,
	PLL_CON3_PLL_SHARED4,
	CMU_CMU_TOP_CONTROLLER_OPTION,
	CLKOUT_CON_BLK_CMU_CMU_TOP_CLKOUT0,
	CLKOUT_CON_BLK_CMU_CMU_TOP_CLKOUT1,
	CMU_HCHGEN_CLKMUX,
	EARLY_WAKEUP_DPU_CTRL,
	EARLY_WAKEUP_DPU_DEST,
	CLK_CON_MUX_CLKCMU_DPU_BUS,
	CLK_CON_MUX_MUX_CLKCMU_APM_BUS,
	CLK_CON_MUX_MUX_CLKCMU_AUD_CPU,
	CLK_CON_MUX_MUX_CLKCMU_BUS0_BUS,
	CLK_CON_MUX_MUX_CLKCMU_BUS1_BUS,
	CLK_CON_MUX_MUX_CLKCMU_BUS1_SSS,
	CLK_CON_MUX_MUX_CLKCMU_CIS_CLK0,
	CLK_CON_MUX_MUX_CLKCMU_CIS_CLK1,
	CLK_CON_MUX_MUX_CLKCMU_CIS_CLK2,
	CLK_CON_MUX_MUX_CLKCMU_CIS_CLK3,
	CLK_CON_MUX_MUX_CLKCMU_CIS_CLK4,
	CLK_CON_MUX_MUX_CLKCMU_CIS_CLK5,
	CLK_CON_MUX_MUX_CLKCMU_CMU_BOOST,
	CLK_CON_MUX_MUX_CLKCMU_CORE_BUS,
	CLK_CON_MUX_MUX_CLKCMU_CPUCL0_DBG_BUS,
	CLK_CON_MUX_MUX_CLKCMU_CPUCL0_SWITCH,
	CLK_CON_MUX_MUX_CLKCMU_CPUCL1_SWITCH,
	CLK_CON_MUX_MUX_CLKCMU_CPUCL2_BUSP,
	CLK_CON_MUX_MUX_CLKCMU_CPUCL2_SWITCH,
	CLK_CON_MUX_MUX_CLKCMU_CSIS_BUS,
	CLK_CON_MUX_MUX_CLKCMU_CSIS_OIS_MCU,
	CLK_CON_MUX_MUX_CLKCMU_DNC_BUS,
	CLK_CON_MUX_MUX_CLKCMU_DNC_BUSM,
	CLK_CON_MUX_MUX_CLKCMU_DNS_BUS,
	CLK_CON_MUX_MUX_CLKCMU_DPU,
	CLK_CON_MUX_MUX_CLKCMU_DPU_ALT,
	CLK_CON_MUX_MUX_CLKCMU_DSP_BUS,
	CLK_CON_MUX_MUX_CLKCMU_G2D_G2D,
	CLK_CON_MUX_MUX_CLKCMU_G2D_MSCL,
	CLK_CON_MUX_MUX_CLKCMU_HPM,
	CLK_CON_MUX_MUX_CLKCMU_HSI0_BUS,
	CLK_CON_MUX_MUX_CLKCMU_HSI0_DPGTC,
	CLK_CON_MUX_MUX_CLKCMU_HSI0_USB31DRD,
	CLK_CON_MUX_MUX_CLKCMU_HSI0_USBDP_DEBUG,
	CLK_CON_MUX_MUX_CLKCMU_HSI1_BUS,
	CLK_CON_MUX_MUX_CLKCMU_HSI1_MMC_CARD,
	CLK_CON_MUX_MUX_CLKCMU_HSI1_PCIE,
	CLK_CON_MUX_MUX_CLKCMU_HSI1_UFS_CARD,
	CLK_CON_MUX_MUX_CLKCMU_HSI1_UFS_EMBD,
	CLK_CON_MUX_MUX_CLKCMU_HSI2_BUS,
	CLK_CON_MUX_MUX_CLKCMU_HSI2_PCIE,
	CLK_CON_MUX_MUX_CLKCMU_IPP_BUS,
	CLK_CON_MUX_MUX_CLKCMU_ITP_BUS,
	CLK_CON_MUX_MUX_CLKCMU_MCSC_BUS,
	CLK_CON_MUX_MUX_CLKCMU_MCSC_GDC,
	CLK_CON_MUX_MUX_CLKCMU_CMU_BOOST_CPU,
	CLK_CON_MUX_MUX_CLKCMU_MFC0_MFC0,
	CLK_CON_MUX_MUX_CLKCMU_MFC0_WFD,
	CLK_CON_MUX_MUX_CLKCMU_MIF_BUSP,
	CLK_CON_MUX_MUX_CLKCMU_MIF_SWITCH,
	CLK_CON_MUX_MUX_CLKCMU_NPU_BUS,
	CLK_CON_MUX_MUX_CLKCMU_PERIC0_BUS,
	CLK_CON_MUX_MUX_CLKCMU_PERIC0_IP,
	CLK_CON_MUX_MUX_CLKCMU_PERIC1_BUS,
	CLK_CON_MUX_MUX_CLKCMU_PERIC1_IP,
	CLK_CON_MUX_MUX_CLKCMU_PERIS_BUS,
	CLK_CON_MUX_MUX_CLKCMU_SSP_BUS,
	CLK_CON_MUX_MUX_CLKCMU_TNR_BUS,
	CLK_CON_MUX_MUX_CLKCMU_VRA_BUS,
	CLK_CON_MUX_MUX_CLK_CMU_CMUREF,
	CLK_CON_MUX_MUX_CMU_CMUREF,
	CLK_CON_DIV_CLKCMU_APM_BUS,
	CLK_CON_DIV_CLKCMU_AUD_CPU,
	CLK_CON_DIV_CLKCMU_BUS0_BUS,
	CLK_CON_DIV_CLKCMU_BUS1_BUS,
	CLK_CON_DIV_CLKCMU_BUS1_SSS,
	CLK_CON_DIV_CLKCMU_CIS_CLK0,
	CLK_CON_DIV_CLKCMU_CIS_CLK1,
	CLK_CON_DIV_CLKCMU_CIS_CLK2,
	CLK_CON_DIV_CLKCMU_CIS_CLK3,
	CLK_CON_DIV_CLKCMU_CIS_CLK4,
	CLK_CON_DIV_CLKCMU_CIS_CLK5,
	CLK_CON_DIV_CLKCMU_CMU_BOOST,
	CLK_CON_DIV_CLKCMU_CORE_BUS,
	CLK_CON_DIV_CLKCMU_CPUCL0_DBG_BUS,
	CLK_CON_DIV_CLKCMU_CPUCL0_SWITCH,
	CLK_CON_DIV_CLKCMU_CPUCL1_SWITCH,
	CLK_CON_DIV_CLKCMU_CPUCL2_BUSP,
	CLK_CON_DIV_CLKCMU_CPUCL2_SWITCH,
	CLK_CON_DIV_CLKCMU_CSIS_BUS,
	CLK_CON_DIV_CLKCMU_CSIS_OIS_MCU,
	CLK_CON_DIV_CLKCMU_DNC_BUS,
	CLK_CON_DIV_CLKCMU_DNC_BUSM,
	CLK_CON_DIV_CLKCMU_DNS_BUS,
	CLK_CON_DIV_CLKCMU_DSP_BUS,
	CLK_CON_DIV_CLKCMU_G2D_G2D,
	CLK_CON_DIV_CLKCMU_G2D_MSCL,
	CLK_CON_DIV_CLKCMU_G3D_SWITCH,
	CLK_CON_DIV_CLKCMU_HPM,
	CLK_CON_DIV_CLKCMU_HSI0_BUS,
	CLK_CON_DIV_CLKCMU_HSI0_DPGTC,
	CLK_CON_DIV_CLKCMU_HSI0_USB31DRD,
	CLK_CON_DIV_CLKCMU_HSI0_USBDP_DEBUG,
	CLK_CON_DIV_CLKCMU_HSI1_BUS,
	CLK_CON_DIV_CLKCMU_HSI1_MMC_CARD,
	CLK_CON_DIV_CLKCMU_HSI1_PCIE,
	CLK_CON_DIV_CLKCMU_HSI1_UFS_CARD,
	CLK_CON_DIV_CLKCMU_HSI1_UFS_EMBD,
	CLK_CON_DIV_CLKCMU_HSI2_BUS,
	CLK_CON_DIV_CLKCMU_HSI2_PCIE,
	CLK_CON_DIV_CLKCMU_IPP_BUS,
	CLK_CON_DIV_CLKCMU_ITP_BUS,
	CLK_CON_DIV_CLKCMU_MCSC_BUS,
	CLK_CON_DIV_CLKCMU_MCSC_GDC,
	CLK_CON_DIV_CLKCMU_CMU_BOOST_CPU,
	CLK_CON_DIV_CLKCMU_MFC0_MFC0,
	CLK_CON_DIV_CLKCMU_MFC0_WFD,
	CLK_CON_DIV_CLKCMU_MIF_BUSP,
	CLK_CON_DIV_CLKCMU_NPU_BUS,
	CLK_CON_DIV_CLKCMU_OTP,
	CLK_CON_DIV_CLKCMU_PERIC0_BUS,
	CLK_CON_DIV_CLKCMU_PERIC0_IP,
	CLK_CON_DIV_CLKCMU_PERIC1_BUS,
	CLK_CON_DIV_CLKCMU_PERIC1_IP,
	CLK_CON_DIV_CLKCMU_PERIS_BUS,
	CLK_CON_DIV_CLKCMU_SSP_BUS,
	CLK_CON_DIV_CLKCMU_TNR_BUS,
	CLK_CON_DIV_CLKCMU_VRA_BUS,
	CLK_CON_DIV_DIV_CLKCMU_DPU,
	CLK_CON_DIV_DIV_CLKCMU_DPU_ALT,
	CLK_CON_DIV_DIV_CLK_CMU_CMUREF,
	CLK_CON_DIV_PLL_SHARED0_DIV2,
	CLK_CON_DIV_PLL_SHARED0_DIV3,
	CLK_CON_DIV_PLL_SHARED0_DIV4,
	CLK_CON_DIV_PLL_SHARED1_DIV2,
	CLK_CON_DIV_PLL_SHARED1_DIV3,
	CLK_CON_DIV_PLL_SHARED1_DIV4,
	CLK_CON_DIV_PLL_SHARED2_DIV2,
	CLK_CON_DIV_PLL_SHARED4_DIV2,
	CLK_CON_DIV_PLL_SHARED4_DIV3,
	CLK_CON_DIV_PLL_SHARED4_DIV4,
	CLK_CON_GAT_CLKCMU_G3D_BUS,
	CLK_CON_GAT_CLKCMU_MIF_SWITCH,
	CLK_CON_GAT_GATE_CLKCMU_APM_BUS,
	CLK_CON_GAT_GATE_CLKCMU_AUD_CPU,
	CLK_CON_GAT_GATE_CLKCMU_BUS0_BUS,
	CLK_CON_GAT_GATE_CLKCMU_BUS1_BUS,
	CLK_CON_GAT_GATE_CLKCMU_BUS1_SSS,
	CLK_CON_GAT_GATE_CLKCMU_CIS_CLK0,
	CLK_CON_GAT_GATE_CLKCMU_CIS_CLK1,
	CLK_CON_GAT_GATE_CLKCMU_CIS_CLK2,
	CLK_CON_GAT_GATE_CLKCMU_CIS_CLK3,
	CLK_CON_GAT_GATE_CLKCMU_CIS_CLK4,
	CLK_CON_GAT_GATE_CLKCMU_CIS_CLK5,
	CLK_CON_GAT_GATE_CLKCMU_CORE_BUS,
	CLK_CON_GAT_GATE_CLKCMU_CPUCL0_DBG_BUS,
	CLK_CON_GAT_GATE_CLKCMU_CPUCL0_SWITCH,
	CLK_CON_GAT_GATE_CLKCMU_CPUCL1_SWITCH,
	CLK_CON_GAT_GATE_CLKCMU_CPUCL2_BUSP,
	CLK_CON_GAT_GATE_CLKCMU_CPUCL2_SWITCH,
	CLK_CON_GAT_GATE_CLKCMU_CSIS_BUS,
	CLK_CON_GAT_GATE_CLKCMU_CSIS_OIS_MCU,
	CLK_CON_GAT_GATE_CLKCMU_DNC_BUS,
	CLK_CON_GAT_GATE_CLKCMU_DNC_BUSM,
	CLK_CON_GAT_GATE_CLKCMU_DNS_BUS,
	CLK_CON_GAT_GATE_CLKCMU_DPU,
	CLK_CON_GAT_GATE_CLKCMU_DPU_BUS,
	CLK_CON_GAT_GATE_CLKCMU_DSP_BUS,
	CLK_CON_GAT_GATE_CLKCMU_G2D_G2D,
	CLK_CON_GAT_GATE_CLKCMU_G2D_MSCL,
	CLK_CON_GAT_GATE_CLKCMU_G3D_SWITCH,
	CLK_CON_GAT_GATE_CLKCMU_HPM,
	CLK_CON_GAT_GATE_CLKCMU_HSI0_BUS,
	CLK_CON_GAT_GATE_CLKCMU_HSI0_DPGTC,
	CLK_CON_GAT_GATE_CLKCMU_HSI0_USB31DRD,
	CLK_CON_GAT_GATE_CLKCMU_HSI0_USBDP_DEBUG,
	CLK_CON_GAT_GATE_CLKCMU_HSI1_BUS,
	CLK_CON_GAT_GATE_CLKCMU_HSI1_MMC_CARD,
	CLK_CON_GAT_GATE_CLKCMU_HSI1_PCIE,
	CLK_CON_GAT_GATE_CLKCMU_HSI1_UFS_CARD,
	CLK_CON_GAT_GATE_CLKCMU_HSI1_UFS_EMBD,
	CLK_CON_GAT_GATE_CLKCMU_HSI2_BUS,
	CLK_CON_GAT_GATE_CLKCMU_HSI2_PCIE,
	CLK_CON_GAT_GATE_CLKCMU_IPP_BUS,
	CLK_CON_GAT_GATE_CLKCMU_ITP_BUS,
	CLK_CON_GAT_GATE_CLKCMU_MCSC_BUS,
	CLK_CON_GAT_GATE_CLKCMU_MCSC_GDC,
	CLK_CON_GAT_GATE_CLKCMU_MFC0_MFC0,
	CLK_CON_GAT_GATE_CLKCMU_MFC0_WFD,
	CLK_CON_GAT_GATE_CLKCMU_MIF_BUSP,
	CLK_CON_GAT_GATE_CLKCMU_NPU_BUS,
	CLK_CON_GAT_GATE_CLKCMU_PERIC0_BUS,
	CLK_CON_GAT_GATE_CLKCMU_PERIC0_IP,
	CLK_CON_GAT_GATE_CLKCMU_PERIC1_BUS,
	CLK_CON_GAT_GATE_CLKCMU_PERIC1_IP,
	CLK_CON_GAT_GATE_CLKCMU_PERIS_BUS,
	CLK_CON_GAT_GATE_CLKCMU_SSP_BUS,
	CLK_CON_GAT_GATE_CLKCMU_TNR_BUS,
	CLK_CON_GAT_GATE_CLKCMU_VRA_BUS,
	DMYQCH_CON_CMU_TOP_CMUREF_QCH,
	DMYQCH_CON_DFTMUX_TOP_QCH_CIS_CLK0,
	DMYQCH_CON_DFTMUX_TOP_QCH_CIS_CLK1,
	DMYQCH_CON_DFTMUX_TOP_QCH_CIS_CLK2,
	DMYQCH_CON_DFTMUX_TOP_QCH_CIS_CLK3,
	DMYQCH_CON_DFTMUX_TOP_QCH_CIS_CLK4,
	DMYQCH_CON_DFTMUX_TOP_QCH_CIS_CLK5,
	DMYQCH_CON_OTP_QCH,
};

static const struct samsung_pll_clock top_pll_clks[] __initconst = {
	PLL(pll_0717x, CLK_FOUT_SHARED0_PLL, "fout_shared0_pll", "oscclk",
	    PLL_LOCKTIME_PLL_SHARED0, PLL_CON3_PLL_SHARED0, NULL),
	PLL(pll_0717x, CLK_FOUT_SHARED1_PLL, "fout_shared1_pll", "oscclk",
	    PLL_LOCKTIME_PLL_SHARED1, PLL_CON3_PLL_SHARED1, NULL),
	PLL(pll_0718x, CLK_FOUT_SHARED2_PLL, "fout_shared2_pll", "oscclk",
	    PLL_LOCKTIME_PLL_SHARED2, PLL_CON3_PLL_SHARED2, NULL),
	PLL(pll_0718x, CLK_FOUT_SHARED3_PLL, "fout_shared3_pll", "oscclk",
	    PLL_LOCKTIME_PLL_SHARED3, PLL_CON3_PLL_SHARED3, NULL),
	PLL(pll_0717x, CLK_FOUT_SHARED4_PLL, "fout_shared4_pll", "oscclk",
	    PLL_LOCKTIME_PLL_SHARED4, PLL_CON3_PLL_SHARED4, NULL),
	PLL(pll_0732x, CLK_FOUT_MMC_PLL, "fout_mmc_pll", "oscclk",
	    PLL_LOCKTIME_PLL_MMC, PLL_CON3_PLL_MMC, NULL),
	PLL(pll_0718x, CLK_FOUT_G3D_PLL, "fout_g3d_pll", "oscclk",
	    PLL_LOCKTIME_PLL_G3D, PLL_CON3_PLL_G3D, NULL),
};

/* Parent clock list for CMU_TOP muxes */
PNAME(mout_pll_shared0_p)		= { "oscclk", "fout_shared0_pll" };
PNAME(mout_pll_shared1_p)		= { "oscclk", "fout_shared1_pll" };
PNAME(mout_pll_shared2_p)		= { "oscclk", "fout_shared2_pll" };
PNAME(mout_pll_shared3_p)		= { "oscclk", "fout_shared3_pll" };
PNAME(mout_pll_shared4_p)		= { "oscclk", "fout_shared4_pll" };
PNAME(mout_pll_mmc_p)			= { "oscclk", "fout_mmc_pll" };
PNAME(mout_pll_g3d_p)			= { "oscclk", "fout_g3d_pll" };
PNAME(mout_cmu_dpu_bus_p)		= { "dout_cmu_dpu",
					    "dout_cmu_dpu_alt" };
PNAME(mout_cmu_apm_bus_p)		= { "dout_cmu_shared0_div2",
					    "dout_cmu_shared2_div2" };
PNAME(mout_cmu_aud_cpu_p)		= { "dout_cmu_shared0_div2",
					    "fout_shared2_pll",
					    "dout_cmu_shared4_div2",
					    "dout_cmu_shared0_div4" };
PNAME(mout_cmu_bus0_bus_p)		= { "dout_cmu_shared0_div4",
					    "dout_cmu_shared1_div4",
					    "dout_cmu_shared2_div2",
					    "oscclk" };
PNAME(mout_cmu_bus1_bus_p)		= { "dout_cmu_shared0_div4",
					    "dout_cmu_shared1_div4",
					    "dout_cmu_shared2_div2",
					    "oscclk" };
PNAME(mout_cmu_bus1_sss_p)		= { "dout_cmu_shared0_div4",
					    "dout_cmu_shared1_div4",
					    "dout_cmu_shared2_div2",
					    "oscclk" };
PNAME(mout_cmu_cis_clk0_p)		= { "oscclk",
					    "dout_cmu_shared2_div2" };
PNAME(mout_cmu_cis_clk1_p)		= { "oscclk",
					    "dout_cmu_shared2_div2" };
PNAME(mout_cmu_cis_clk2_p)		= { "oscclk",
					    "dout_cmu_shared2_div2" };
PNAME(mout_cmu_cis_clk3_p)		= { "oscclk",
					    "dout_cmu_shared2_div2" };
PNAME(mout_cmu_cis_clk4_p)		= { "oscclk",
					    "dout_cmu_shared2_div2" };
PNAME(mout_cmu_cis_clk5_p)		= { "oscclk",
					    "dout_cmu_shared2_div2" };
PNAME(mout_cmu_cmu_boost_p)		= { "dout_cmu_shared0_div4",
					    "dout_cmu_shared1_div4",
					    "dout_cmu_shared2_div2",
					    "oscclk" };
PNAME(mout_cmu_core_bus_p)		= { "dout_cmu_shared0_div2",
					    "dout_cmu_shared1_div2",
					    "fout_shared2_pll",
					    "dout_cmu_shared0_div3",
					    "dout_cmu_shared1_div3",
					    "dout_cmu_shared0_div4",
					    "fout_shared3_pll", "oscclk" };
PNAME(mout_cmu_cpucl0_dbg_bus_p)	= { "fout_shared2_pll",
					    "dout_cmu_shared0_div3",
					    "dout_cmu_shared0_div4",
					    "oscclk" };
PNAME(mout_cmu_cpucl0_switch_p)		= { "fout_shared4_pll",
					    "dout_cmu_shared0_div2",
					    "fout_shared2_pll",
					    "dout_cmu_shared0_div4" };
PNAME(mout_cmu_cpucl1_switch_p)	= { "fout_shared4_pll",
					    "dout_cmu_shared0_div2",
					    "fout_shared2_pll",
					    "dout_cmu_shared0_div4" };
PNAME(mout_cmu_cpucl2_busp_p)		= { "dout_cmu_shared0_div4",
					    "dout_cmu_shared2_div2" };
PNAME(mout_cmu_cpucl2_switch_p)		= { "fout_shared4_pll",
					    "dout_cmu_shared0_div2",
					    "fout_shared2_pll",
					    "dout_cmu_shared0_div4" };
PNAME(mout_cmu_csis_bus_p)		= { "dout_cmu_shared0_div3",
					    "dout_cmu_shared4_div2",
					    "dout_cmu_shared0_div4",
					    "dout_cmu_shared4_div3" };
PNAME(mout_cmu_csis_ois_mcu_p)		= { "dout_cmu_shared0_div4",
					    "dout_cmu_shared2_div2" };
PNAME(mout_cmu_dnc_bus_p)		= { "dout_cmu_shared1_div2",
					    "fout_shared2_pll",
					    "dout_cmu_shared4_div2",
					    "dout_cmu_shared0_div4" };
PNAME(mout_cmu_dnc_busm_p)		= { "dout_cmu_shared0_div4",
					    "dout_cmu_shared1_div4",
					    "dout_cmu_shared2_div2",
					    "dout_cmu_shared4_div4" };
PNAME(mout_cmu_dns_bus_p)		= { "dout_cmu_shared0_div3",
					    "dout_cmu_shared4_div2",
					    "dout_cmu_shared0_div4",
					    "dout_cmu_shared1_div4",
					    "dout_cmu_shared4_div3",
					    "dout_cmu_shared2_div2",
					    "oscclk", "oscclk" };
PNAME(mout_cmu_dpu_p)			= { "dout_cmu_shared0_div3",
					    "dout_cmu_shared0_div4" };
PNAME(mout_cmu_dpu_alt_p)		= { "dout_cmu_shared4_div2",
					    "dout_cmu_shared4_div3",
					    "dout_cmu_shared2_div2",
					    "oscclk" };
PNAME(mout_cmu_dsp_bus_p)		= { "dout_cmu_shared0_div2",
					    "dout_cmu_shared1_div2",
					    "fout_shared2_pll",
					    "dout_cmu_shared4_div2",
					    "fout_shared3_pll", "oscclk",
					    "oscclk", "oscclk" };
PNAME(mout_cmu_g2d_g2d_p)		= { "dout_cmu_shared0_div3",
					    "dout_cmu_shared4_div2",
					    "dout_cmu_shared0_div4",
					    "dout_cmu_shared2_div2" };
PNAME(mout_cmu_g2d_mscl_p)		= { "dout_cmu_shared0_div4",
					    "dout_cmu_shared2_div2",
					    "dout_cmu_shared4_div4",
					    "oscclk" };
PNAME(mout_cmu_hpm_p)			= { "oscclk",
					    "dout_cmu_shared0_div4",
					    "dout_cmu_shared2_div2",
					    "oscclk" };
PNAME(mout_cmu_hsi0_bus_p)		= { "dout_cmu_shared0_div4",
					    "dout_cmu_shared2_div2" };
PNAME(mout_cmu_hsi0_dpgtc_p)		= { "oscclk", "dout_cmu_shared0_div4",
					    "dout_cmu_shared2_div2",
					    "oscclk" };
PNAME(mout_cmu_hsi0_usb31drd_p)		= { "oscclk", "dout_cmu_shared0_div4",
					    "dout_cmu_shared2_div2",
					    "oscclk" };
PNAME(mout_cmu_hsi0_usbdp_debug_p)	= { "oscclk", "fout_shared2_pll" };
PNAME(mout_cmu_hsi1_bus_p)		= { "dout_cmu_shared0_div3",
					    "dout_cmu_shared0_div4",
					    "dout_cmu_shared1_div4",
					    "dout_cmu_shared4_div3",
					    "dout_cmu_shared2_div2",
					    "fout_mmc_pll", "oscclk", "oscclk" };
PNAME(mout_cmu_hsi1_mmc_card_p)	= { "oscclk", "fout_shared2_pll",
					    "fout_mmc_pll",
					    "dout_cmu_shared0_div4" };
PNAME(mout_cmu_hsi1_pcie_p)		= { "oscclk", "fout_shared2_pll" };
PNAME(mout_cmu_hsi1_ufs_card_p)		= { "oscclk", "dout_cmu_shared0_div4",
					    "dout_cmu_shared2_div2",
					    "oscclk" };
PNAME(mout_cmu_hsi1_ufs_embd_p)		= { "oscclk", "dout_cmu_shared0_div4",
					    "dout_cmu_shared2_div2",
					    "oscclk" };
PNAME(mout_cmu_hsi2_bus_p)		= { "dout_cmu_shared0_div3",
					    "dout_cmu_shared2_div2" };
PNAME(mout_cmu_hsi2_pcie_p)		= { "oscclk", "fout_shared2_pll" };
PNAME(mout_cmu_ipp_bus_p)		= { "dout_cmu_shared0_div3",
					    "dout_cmu_shared4_div2",
					    "dout_cmu_shared0_div4",
					    "dout_cmu_shared1_div4",
					    "dout_cmu_shared4_div3",
					    "oscclk", "oscclk", "oscclk" };
PNAME(mout_cmu_itp_bus_p)		= { "dout_cmu_shared0_div3",
					    "dout_cmu_shared4_div2",
					    "dout_cmu_shared0_div4",
					    "dout_cmu_shared1_div4",
					    "dout_cmu_shared4_div3",
					    "dout_cmu_shared2_div2",
					    "oscclk", "oscclk" };
PNAME(mout_cmu_mcsc_bus_p)		= { "dout_cmu_shared0_div3",
					    "dout_cmu_shared4_div2",
					    "dout_cmu_shared0_div4",
					    "dout_cmu_shared1_div4",
					    "dout_cmu_shared4_div3",
					    "dout_cmu_shared2_div2",
					    "oscclk", "oscclk" };
PNAME(mout_cmu_mcsc_gdc_p)		= { "dout_cmu_shared0_div3",
					    "dout_cmu_shared4_div2",
					    "dout_cmu_shared0_div4",
					    "dout_cmu_shared1_div4",
					    "dout_cmu_shared4_div3",
					    "dout_cmu_shared2_div2",
					    "oscclk", "oscclk" };
PNAME(mout_cmu_cmu_boost_cpu_p)		= { "dout_cmu_shared0_div4",
					    "dout_cmu_shared1_div4",
					    "dout_cmu_shared2_div2",
					    "oscclk" };
PNAME(mout_cmu_mfc0_mfc0_p)		= { "dout_cmu_shared4_div2",
					    "dout_cmu_shared0_div4",
					    "dout_cmu_shared4_div3",
					    "dout_cmu_shared2_div2" };
PNAME(mout_cmu_mfc0_wfd_p)		= { "dout_cmu_shared4_div2",
					    "dout_cmu_shared0_div4",
					    "dout_cmu_shared4_div3",
					    "dout_cmu_shared2_div2" };
PNAME(mout_cmu_mif_busp_p)		= { "dout_cmu_shared0_div4",
					    "dout_cmu_shared1_div4",
					    "dout_cmu_shared2_div2",
					    "oscclk" };
PNAME(mout_cmu_mif_switch_p)		= { "fout_shared0_pll",
					    "fout_shared1_pll",
					    "dout_cmu_shared0_div2",
					    "dout_cmu_shared1_div2",
					    "fout_shared2_pll",
					    "dout_cmu_shared0_div4",
					    "dout_cmu_shared2_div2",
					    "oscclk" };
PNAME(mout_cmu_npu_bus_p)		= { "dout_cmu_shared0_div2",
					    "dout_cmu_shared1_div2",
					    "fout_shared2_pll",
					    "dout_cmu_shared4_div2",
					    "fout_shared3_pll", "oscclk",
					    "oscclk", "oscclk" };
PNAME(mout_cmu_peric0_bus_p)		= { "dout_cmu_shared0_div4",
					    "dout_cmu_shared2_div2" };
PNAME(mout_cmu_peric0_ip_p)		= { "dout_cmu_shared0_div4",
					    "dout_cmu_shared2_div2" };
PNAME(mout_cmu_peric1_bus_p)		= { "dout_cmu_shared0_div4",
					    "dout_cmu_shared2_div2" };
PNAME(mout_cmu_peric1_ip_p)		= { "dout_cmu_shared0_div4",
					    "dout_cmu_shared2_div2" };
PNAME(mout_cmu_peris_bus_p)		= { "dout_cmu_shared0_div4",
					    "dout_cmu_shared2_div2" };
PNAME(mout_cmu_ssp_bus_p)		= { "dout_cmu_shared4_div2",
					    "dout_cmu_shared0_div4",
					    "dout_cmu_shared4_div3",
					    "dout_cmu_shared2_div2" };
PNAME(mout_cmu_tnr_bus_p)		= { "dout_cmu_shared0_div3",
					    "dout_cmu_shared4_div2",
					    "dout_cmu_shared0_div4",
					    "dout_cmu_shared1_div4",
					    "dout_cmu_shared4_div3",
					    "dout_cmu_shared2_div2",
					    "oscclk", "oscclk" };
PNAME(mout_cmu_vra_bus_p)		= { "dout_cmu_shared0_div3",
					    "dout_cmu_shared4_div2",
					    "dout_cmu_shared0_div4",
					    "dout_cmu_shared4_div3" };
PNAME(mout_cmu_cmuref_p)		= { "oscclk",
					    "dout_cmu_clk_cmuref" };
PNAME(mout_cmu_clk_cmuref_p)		= { "dout_cmu_shared0_div4",
					    "dout_cmu_shared1_div4",
					    "dout_cmu_shared2_div2",
					    "oscclk" };

/*
 * Register name to clock name mangling strategy used in this file
 *
 * Replace PLL_CON{0,3}_PLL	   with CLK_MOUT_PLL and mout_pll
 * Replace CLK_CON_MUX_MUX_CLKCMU  with CLK_MOUT_CMU and mout_cmu
 * Replace CLK_CON_DIV_CLKCMU      with CLK_DOUT_CMU_CMU and dout_cmu_cmu
 * Replace CLK_CON_DIV_DIV_CLKCMU  with CLK_DOUT_CMU_CMU and dout_cmu_cmu
 * Replace CLK_CON_DIV_PLL_CLKCMU  with CLK_DOUT_CMU_CMU and dout_cmu_cmu
 * Replace CLK_CON_GAT_CLKCMU      with CLK_GOUT_CMU and gout_cmu
 * Replace CLK_CON_GAT_GATE_CLKCMU with CLK_GOUT_CMU and gout_cmu
 *
 * For gates remove _UID _BLK _IPCLKPORT, _I and _RSTNSYNC
 */

static const struct samsung_mux_clock top_mux_clks[] __initconst = {
	MUX(CLK_MOUT_PLL_SHARED0, "mout_pll_shared0", mout_pll_shared0_p,
	    PLL_CON0_PLL_SHARED0, 4, 1),
	MUX(CLK_MOUT_PLL_SHARED1, "mout_pll_shared1", mout_pll_shared1_p,
	    PLL_CON0_PLL_SHARED1, 4, 1),
	MUX(CLK_MOUT_PLL_SHARED2, "mout_pll_shared2", mout_pll_shared2_p,
	    PLL_CON0_PLL_SHARED2, 4, 1),
	MUX(CLK_MOUT_PLL_SHARED3, "mout_pll_shared3", mout_pll_shared3_p,
	    PLL_CON0_PLL_SHARED3, 4, 1),
	MUX(CLK_MOUT_PLL_SHARED4, "mout_pll_shared4", mout_pll_shared4_p,
	    PLL_CON0_PLL_SHARED4, 4, 1),
	MUX(CLK_MOUT_PLL_MMC, "mout_pll_mmc", mout_pll_mmc_p,
	    PLL_CON0_PLL_MMC, 4, 1),
	MUX(CLK_MOUT_PLL_G3D, "mout_pll_g3d", mout_pll_g3d_p,
	    PLL_CON0_PLL_G3D, 4, 1),
	MUX(CLK_MOUT_CMU_DPU_BUS, "mout_cmu_dpu_bus",
	    mout_cmu_dpu_bus_p, CLK_CON_MUX_CLKCMU_DPU_BUS, 0, 1),
	MUX(CLK_MOUT_CMU_APM_BUS, "mout_cmu_apm_bus",
	    mout_cmu_apm_bus_p, CLK_CON_MUX_MUX_CLKCMU_APM_BUS, 0, 1),
	MUX(CLK_MOUT_CMU_AUD_CPU, "mout_cmu_aud_cpu",
	    mout_cmu_aud_cpu_p, CLK_CON_MUX_MUX_CLKCMU_AUD_CPU, 0, 2),
	MUX(CLK_MOUT_CMU_BUS0_BUS, "mout_cmu_bus0_bus",
	    mout_cmu_bus0_bus_p, CLK_CON_MUX_MUX_CLKCMU_BUS0_BUS, 0, 2),
	MUX(CLK_MOUT_CMU_BUS1_BUS, "mout_cmu_bus1_bus",
	    mout_cmu_bus1_bus_p, CLK_CON_MUX_MUX_CLKCMU_BUS1_BUS, 0, 2),
	MUX(CLK_MOUT_CMU_BUS1_SSS, "mout_cmu_bus1_sss",
	    mout_cmu_bus1_sss_p, CLK_CON_MUX_MUX_CLKCMU_BUS1_SSS, 0, 2),
	MUX(CLK_MOUT_CMU_CIS_CLK0, "mout_cmu_cis_clk0",
	    mout_cmu_cis_clk0_p, CLK_CON_MUX_MUX_CLKCMU_CIS_CLK0, 0, 1),
	MUX(CLK_MOUT_CMU_CIS_CLK1, "mout_cmu_cis_clk1",
	    mout_cmu_cis_clk1_p, CLK_CON_MUX_MUX_CLKCMU_CIS_CLK1, 0, 1),
	MUX(CLK_MOUT_CMU_CIS_CLK2, "mout_cmu_cis_clk2",
	    mout_cmu_cis_clk2_p, CLK_CON_MUX_MUX_CLKCMU_CIS_CLK2, 0, 1),
	MUX(CLK_MOUT_CMU_CIS_CLK3, "mout_cmu_cis_clk3",
	    mout_cmu_cis_clk3_p, CLK_CON_MUX_MUX_CLKCMU_CIS_CLK3, 0, 1),
	MUX(CLK_MOUT_CMU_CIS_CLK4, "mout_cmu_cis_clk4",
	    mout_cmu_cis_clk4_p, CLK_CON_MUX_MUX_CLKCMU_CIS_CLK4, 0, 1),
	MUX(CLK_MOUT_CMU_CIS_CLK5, "mout_cmu_cis_clk5",
	    mout_cmu_cis_clk5_p, CLK_CON_MUX_MUX_CLKCMU_CIS_CLK5, 0, 1),
	MUX(CLK_MOUT_CMU_CMU_BOOST, "mout_cmu_cmu_boost",
	    mout_cmu_cmu_boost_p, CLK_CON_MUX_MUX_CLKCMU_CMU_BOOST, 0, 2),
	MUX(CLK_MOUT_CMU_CORE_BUS, "mout_cmu_core_bus",
	    mout_cmu_core_bus_p, CLK_CON_MUX_MUX_CLKCMU_CORE_BUS, 0, 3),
	MUX(CLK_MOUT_CMU_CPUCL0_DBG_BUS, "mout_cmu_cpucl0_dbg_bus",
	    mout_cmu_cpucl0_dbg_bus_p, CLK_CON_MUX_MUX_CLKCMU_CPUCL0_DBG_BUS,
	    0, 2),
	MUX(CLK_MOUT_CMU_CPUCL0_SWITCH, "mout_cmu_cpucl0_switch",
	    mout_cmu_cpucl0_switch_p, CLK_CON_MUX_MUX_CLKCMU_CPUCL0_SWITCH,
	    0, 2),
	MUX(CLK_MOUT_CMU_CPUCL1_SWITCH, "mout_cmu_cpucl1_switch",
	    mout_cmu_cpucl1_switch_p, CLK_CON_MUX_MUX_CLKCMU_CPUCL1_SWITCH,
	    0, 2),
	MUX(CLK_MOUT_CMU_CPUCL2_BUSP, "mout_cmu_cpucl2_busp",
	    mout_cmu_cpucl2_busp_p, CLK_CON_MUX_MUX_CLKCMU_CPUCL2_BUSP,
	    0, 1),
	MUX(CLK_MOUT_CMU_CPUCL2_SWITCH, "mout_cmu_cpucl2_switch",
	    mout_cmu_cpucl2_switch_p, CLK_CON_MUX_MUX_CLKCMU_CPUCL2_SWITCH,
	    0, 2),
	MUX(CLK_MOUT_CMU_CSIS_BUS, "mout_cmu_csis_bus",
	    mout_cmu_csis_bus_p, CLK_CON_MUX_MUX_CLKCMU_CSIS_BUS, 0, 2),
	MUX(CLK_MOUT_CMU_CSIS_OIS_MCU, "mout_cmu_csis_ois_mcu",
	    mout_cmu_csis_ois_mcu_p, CLK_CON_MUX_MUX_CLKCMU_CSIS_OIS_MCU,
	    0, 1),
	MUX(CLK_MOUT_CMU_DNC_BUS, "mout_cmu_dnc_bus",
	    mout_cmu_dnc_bus_p, CLK_CON_MUX_MUX_CLKCMU_DNC_BUS, 0, 2),
	MUX(CLK_MOUT_CMU_DNC_BUSM, "mout_cmu_dnc_busm",
	    mout_cmu_dnc_busm_p, CLK_CON_MUX_MUX_CLKCMU_DNC_BUSM, 0, 2),
	MUX(CLK_MOUT_CMU_DNS_BUS, "mout_cmu_dns_bus",
	    mout_cmu_dns_bus_p, CLK_CON_MUX_MUX_CLKCMU_DNS_BUS, 0, 3),
	MUX(CLK_MOUT_CMU_DPU, "mout_cmu_dpu",
	    mout_cmu_dpu_p, CLK_CON_MUX_MUX_CLKCMU_DPU, 0, 1),
	MUX(CLK_MOUT_CMU_DPU_ALT, "mout_cmu_dpu_alt",
	    mout_cmu_dpu_alt_p, CLK_CON_MUX_MUX_CLKCMU_DPU_ALT, 0, 2),
	MUX(CLK_MOUT_CMU_DSP_BUS, "mout_cmu_dsp_bus",
	    mout_cmu_dsp_bus_p, CLK_CON_MUX_MUX_CLKCMU_DSP_BUS, 0, 3),
	MUX(CLK_MOUT_CMU_G2D_G2D, "mout_cmu_g2d_g2d",
	    mout_cmu_g2d_g2d_p, CLK_CON_MUX_MUX_CLKCMU_G2D_G2D, 0, 2),
	MUX(CLK_MOUT_CMU_G2D_MSCL, "mout_cmu_g2d_mscl",
	    mout_cmu_g2d_mscl_p, CLK_CON_MUX_MUX_CLKCMU_G2D_MSCL, 0, 2),
	MUX(CLK_MOUT_CMU_HPM, "mout_cmu_hpm",
	    mout_cmu_hpm_p, CLK_CON_MUX_MUX_CLKCMU_HPM, 0, 2),
	MUX(CLK_MOUT_CMU_HSI0_BUS, "mout_cmu_hsi0_bus",
	    mout_cmu_hsi0_bus_p, CLK_CON_MUX_MUX_CLKCMU_HSI0_BUS, 0, 1),
	MUX(CLK_MOUT_CMU_HSI0_DPGTC, "mout_cmu_hsi0_dpgtc",
	    mout_cmu_hsi0_dpgtc_p, CLK_CON_MUX_MUX_CLKCMU_HSI0_DPGTC, 0, 2),
	MUX(CLK_MOUT_CMU_HSI0_USB31DRD, "mout_cmu_hsi0_usb31drd",
	    mout_cmu_hsi0_usb31drd_p, CLK_CON_MUX_MUX_CLKCMU_HSI0_USB31DRD,
	    0, 2),
	MUX(CLK_MOUT_CMU_HSI0_USBDP_DEBUG, "mout_cmu_hsi0_usbdp_debug",
	    mout_cmu_hsi0_usbdp_debug_p,
	    CLK_CON_MUX_MUX_CLKCMU_HSI0_USBDP_DEBUG, 0, 1),
	MUX(CLK_MOUT_CMU_HSI1_BUS, "mout_cmu_hsi1_bus",
	    mout_cmu_hsi1_bus_p, CLK_CON_MUX_MUX_CLKCMU_HSI1_BUS, 0, 3),
	MUX(CLK_MOUT_CMU_HSI1_MMC_CARD, "mout_cmu_hsi1_mmc_card",
	    mout_cmu_hsi1_mmc_card_p, CLK_CON_MUX_MUX_CLKCMU_HSI1_MMC_CARD,
	    0, 2),
	MUX(CLK_MOUT_CMU_HSI1_PCIE, "mout_cmu_hsi1_pcie",
	    mout_cmu_hsi1_pcie_p, CLK_CON_MUX_MUX_CLKCMU_HSI1_PCIE, 0, 1),
	MUX(CLK_MOUT_CMU_HSI1_UFS_CARD, "mout_cmu_hsi1_ufs_card",
	    mout_cmu_hsi1_ufs_card_p, CLK_CON_MUX_MUX_CLKCMU_HSI1_UFS_CARD,
	    0, 2),
	MUX(CLK_MOUT_CMU_HSI1_UFS_EMBD, "mout_cmu_hsi1_ufs_embd",
	    mout_cmu_hsi1_ufs_embd_p, CLK_CON_MUX_MUX_CLKCMU_HSI1_UFS_EMBD,
	    0, 2),
	MUX(CLK_MOUT_CMU_HSI2_BUS, "mout_cmu_hsi2_bus",
	    mout_cmu_hsi2_bus_p, CLK_CON_MUX_MUX_CLKCMU_HSI2_BUS, 0, 1),
	MUX(CLK_MOUT_CMU_HSI2_PCIE, "mout_cmu_hsi2_pcie",
	    mout_cmu_hsi2_pcie_p, CLK_CON_MUX_MUX_CLKCMU_HSI2_PCIE, 0, 1),
	MUX(CLK_MOUT_CMU_IPP_BUS, "mout_cmu_ipp_bus",
	    mout_cmu_ipp_bus_p, CLK_CON_MUX_MUX_CLKCMU_IPP_BUS, 0, 3),
	MUX(CLK_MOUT_CMU_ITP_BUS, "mout_cmu_itp_bus",
	    mout_cmu_itp_bus_p, CLK_CON_MUX_MUX_CLKCMU_ITP_BUS, 0, 3),
	MUX(CLK_MOUT_CMU_MCSC_BUS, "mout_cmu_mcsc_bus",
	    mout_cmu_mcsc_bus_p, CLK_CON_MUX_MUX_CLKCMU_MCSC_BUS, 0, 3),
	MUX(CLK_MOUT_CMU_MCSC_GDC, "mout_cmu_mcsc_gdc",
	    mout_cmu_mcsc_gdc_p, CLK_CON_MUX_MUX_CLKCMU_MCSC_GDC, 0, 3),
	MUX(CLK_MOUT_CMU_CMU_BOOST_CPU, "mout_cmu_cmu_boost_cpu",
	    mout_cmu_cmu_boost_cpu_p, CLK_CON_MUX_MUX_CLKCMU_CMU_BOOST_CPU,
	    0, 2),
	MUX(CLK_MOUT_CMU_MFC0_MFC0, "mout_cmu_mfc0_mfc0",
	    mout_cmu_mfc0_mfc0_p, CLK_CON_MUX_MUX_CLKCMU_MFC0_MFC0, 0, 2),
	MUX(CLK_MOUT_CMU_MFC0_WFD, "mout_cmu_mfc0_wfd",
	    mout_cmu_mfc0_wfd_p, CLK_CON_MUX_MUX_CLKCMU_MFC0_WFD, 0, 2),
	MUX(CLK_MOUT_CMU_MIF_BUSP, "mout_cmu_mif_busp",
	    mout_cmu_mif_busp_p, CLK_CON_MUX_MUX_CLKCMU_MIF_BUSP, 0, 2),
	MUX(CLK_MOUT_CMU_MIF_SWITCH, "mout_cmu_mif_switch",
	    mout_cmu_mif_switch_p, CLK_CON_MUX_MUX_CLKCMU_MIF_SWITCH, 0, 3),
	MUX(CLK_MOUT_CMU_NPU_BUS, "mout_cmu_npu_bus",
	    mout_cmu_npu_bus_p, CLK_CON_MUX_MUX_CLKCMU_NPU_BUS, 0, 3),
	MUX(CLK_MOUT_CMU_PERIC0_BUS, "mout_cmu_peric0_bus",
	    mout_cmu_peric0_bus_p, CLK_CON_MUX_MUX_CLKCMU_PERIC0_BUS, 0, 1),
	MUX(CLK_MOUT_CMU_PERIC0_IP, "mout_cmu_peric0_ip",
	    mout_cmu_peric0_ip_p, CLK_CON_MUX_MUX_CLKCMU_PERIC0_IP, 0, 1),
	MUX(CLK_MOUT_CMU_PERIC1_BUS, "mout_cmu_peric1_bus",
	    mout_cmu_peric1_bus_p, CLK_CON_MUX_MUX_CLKCMU_PERIC1_BUS, 0, 1),
	MUX(CLK_MOUT_CMU_PERIC1_IP, "mout_cmu_peric1_ip",
	    mout_cmu_peric1_ip_p, CLK_CON_MUX_MUX_CLKCMU_PERIC1_IP, 0, 1),
	MUX(CLK_MOUT_CMU_PERIS_BUS, "mout_cmu_peris_bus",
	    mout_cmu_peris_bus_p, CLK_CON_MUX_MUX_CLKCMU_PERIS_BUS, 0, 1),
	MUX(CLK_MOUT_CMU_SSP_BUS, "mout_cmu_ssp_bus",
	    mout_cmu_ssp_bus_p, CLK_CON_MUX_MUX_CLKCMU_SSP_BUS, 0, 2),
	MUX(CLK_MOUT_CMU_TNR_BUS, "mout_cmu_tnr_bus",
	    mout_cmu_tnr_bus_p, CLK_CON_MUX_MUX_CLKCMU_TNR_BUS, 0, 3),
	MUX(CLK_MOUT_CMU_VRA_BUS, "mout_cmu_vra_bus",
	    mout_cmu_vra_bus_p, CLK_CON_MUX_MUX_CLKCMU_VRA_BUS, 0, 2),
	MUX(CLK_MOUT_CMU_CMUREF, "mout_cmu_cmuref",
	    mout_cmu_cmuref_p, CLK_CON_MUX_MUX_CMU_CMUREF, 0, 1),
	MUX(CLK_MOUT_CMU_CLK_CMUREF, "mout_cmu_clk_cmuref",
	    mout_cmu_clk_cmuref_p, CLK_CON_MUX_MUX_CLK_CMU_CMUREF, 0, 2),
};

static const struct samsung_div_clock top_div_clks[] __initconst = {
	/* SHARED0 region*/
	DIV(CLK_DOUT_CMU_SHARED0_DIV2, "dout_cmu_shared0_div2", "mout_pll_shared0",
	    CLK_CON_DIV_PLL_SHARED0_DIV2, 0, 1),
	DIV(CLK_DOUT_CMU_SHARED0_DIV3, "dout_cmu_shared0_div3", "mout_pll_shared0",
	    CLK_CON_DIV_PLL_SHARED0_DIV3, 0, 2),
	DIV(CLK_DOUT_CMU_SHARED0_DIV4, "dout_cmu_shared0_div4", "dout_cmu_shared0_div2",
	    CLK_CON_DIV_PLL_SHARED0_DIV4, 0, 1),

	/* SHARED1 region*/
	DIV(CLK_DOUT_CMU_SHARED1_DIV2, "dout_cmu_shared1_div2", "mout_pll_shared1",
	    CLK_CON_DIV_PLL_SHARED1_DIV2, 0, 1),
	DIV(CLK_DOUT_CMU_SHARED1_DIV3, "dout_cmu_shared1_div3", "mout_pll_shared1",
	    CLK_CON_DIV_PLL_SHARED1_DIV3, 0, 2),
	DIV(CLK_DOUT_CMU_SHARED1_DIV4, "dout_cmu_shared1_div4", "dout_cmu_shared1_div2",
	    CLK_CON_DIV_PLL_SHARED1_DIV4, 0, 1),

	/* SHARED2 region */
	DIV(CLK_DOUT_CMU_SHARED2_DIV2, "dout_cmu_shared2_div2", "mout_pll_shared2",
	    CLK_CON_DIV_PLL_SHARED2_DIV2, 0, 1),

	/* SHARED4 region*/
	DIV(CLK_DOUT_CMU_SHARED4_DIV2, "dout_cmu_shared4_div2", "mout_pll_shared4",
	    CLK_CON_DIV_PLL_SHARED4_DIV2, 0, 1),
	DIV(CLK_DOUT_CMU_SHARED4_DIV3, "dout_cmu_shared4_div3", "mout_pll_shared4",
	    CLK_CON_DIV_PLL_SHARED4_DIV3, 0, 2),
	DIV(CLK_DOUT_CMU_SHARED4_DIV4, "dout_cmu_shared4_div4", "mout_pll_shared4",
	    CLK_CON_DIV_PLL_SHARED4_DIV4, 0, 1),

	DIV(CLK_DOUT_CMU_APM_BUS, "dout_cmu_apm_bus", "gout_cmu_apm_bus",
	    CLK_CON_DIV_CLKCMU_APM_BUS, 0, 2),
	DIV(CLK_DOUT_CMU_AUD_CPU, "dout_cmu_aud_cpu", "gout_cmu_aud_cpu",
	    CLK_CON_DIV_CLKCMU_AUD_CPU, 0, 3),
	DIV(CLK_DOUT_CMU_BUS0_BUS, "dout_cmu_bus0_bus", "gout_cmu_bus0_bus",
	    CLK_CON_DIV_CLKCMU_BUS0_BUS, 0, 4),
	DIV(CLK_DOUT_CMU_BUS1_BUS, "dout_cmu_bus1_bus", "gout_cmu_bus1_bus",
	    CLK_CON_DIV_CLKCMU_BUS1_BUS, 0, 4),
	DIV(CLK_DOUT_CMU_BUS1_SSS, "dout_cmu_bus1_sss", "gout_cmu_bus1_sss",
	    CLK_CON_DIV_CLKCMU_BUS1_SSS, 0, 4),
	DIV(CLK_DOUT_CMU_CIS_CLK0, "dout_cmu_cis_clk0", "gout_cmu_cis_clk0",
	    CLK_CON_DIV_CLKCMU_CIS_CLK0, 0, 5),
	DIV(CLK_DOUT_CMU_CIS_CLK1, "dout_cmu_cis_clk1", "gout_cmu_cis_clk1",
	    CLK_CON_DIV_CLKCMU_CIS_CLK1, 0, 5),
	DIV(CLK_DOUT_CMU_CIS_CLK2, "dout_cmu_cis_clk2", "gout_cmu_cis_clk2",
	    CLK_CON_DIV_CLKCMU_CIS_CLK2, 0, 5),
	DIV(CLK_DOUT_CMU_CIS_CLK3, "dout_cmu_cis_clk3", "gout_cmu_cis_clk3",
	    CLK_CON_DIV_CLKCMU_CIS_CLK3, 0, 5),
	DIV(CLK_DOUT_CMU_CIS_CLK4, "dout_cmu_cis_clk4", "gout_cmu_cis_clk4",
	    CLK_CON_DIV_CLKCMU_CIS_CLK4, 0, 5),
	DIV(CLK_DOUT_CMU_CIS_CLK5, "dout_cmu_cis_clk5", "gout_cmu_cis_clk5",
	    CLK_CON_DIV_CLKCMU_CIS_CLK5, 0, 5),
	DIV(CLK_DOUT_CMU_CMU_BOOST, "dout_cmu_cmu_boost", "mout_cmu_cmu_boost",
	    CLK_CON_DIV_CLKCMU_CMU_BOOST, 0, 2),
	DIV(CLK_DOUT_CMU_CORE_BUS, "dout_cmu_core_bus", "gout_cmu_core_bus",
	    CLK_CON_DIV_CLKCMU_CORE_BUS, 0, 4),
	DIV(CLK_DOUT_CMU_CPUCL0_DBG_BUS, "dout_cmu_cpucl0_dbg_bus",
	    "gout_cmu_cpucl0_dbg_bus", CLK_CON_DIV_CLKCMU_CPUCL0_DBG_BUS,
	    0, 4),
	DIV(CLK_DOUT_CMU_CPUCL0_SWITCH, "dout_cmu_cpucl0_switch",
	    "gout_cmu_cpucl0_switch", CLK_CON_DIV_CLKCMU_CPUCL0_SWITCH, 0, 3),
	DIV(CLK_DOUT_CMU_CPUCL1_SWITCH, "dout_cmu_cpucl1_switch",
	    "gout_cmu_cpucl1_switch", CLK_CON_DIV_CLKCMU_CPUCL1_SWITCH, 0, 3),
	DIV(CLK_DOUT_CMU_CPUCL2_BUSP, "dout_cmu_cpucl2_busp",
	    "gout_cmu_cpucl2_busp", CLK_CON_DIV_CLKCMU_CPUCL2_BUSP, 0, 4),
	DIV(CLK_DOUT_CMU_CPUCL2_SWITCH, "dout_cmu_cpucl2_switch",
	    "gout_cmu_cpucl2_switch", CLK_CON_DIV_CLKCMU_CPUCL2_SWITCH, 0, 3),
	DIV(CLK_DOUT_CMU_CSIS_BUS, "dout_cmu_csis_bus", "gout_cmu_csis_bus",
	    CLK_CON_DIV_CLKCMU_CSIS_BUS, 0, 4),
	DIV(CLK_DOUT_CMU_CSIS_OIS_MCU, "dout_cmu_csis_ois_mcu",
	    "gout_cmu_csis_ois_mcu", CLK_CON_DIV_CLKCMU_CSIS_OIS_MCU, 0, 4),
	DIV(CLK_DOUT_CMU_DNC_BUS, "dout_cmu_dnc_bus", "gout_cmu_dnc_bus",
	    CLK_CON_DIV_CLKCMU_DNC_BUS, 0, 4),
	DIV(CLK_DOUT_CMU_DNC_BUSM, "dout_cmu_dnc_busm", "gout_cmu_dnc_busm",
	    CLK_CON_DIV_CLKCMU_DNC_BUSM, 0, 4),
	DIV(CLK_DOUT_CMU_DNS_BUS, "dout_cmu_dns_bus", "gout_cmu_dns_bus",
	    CLK_CON_DIV_CLKCMU_DNS_BUS, 0, 4),
	DIV(CLK_DOUT_CMU_DSP_BUS, "dout_cmu_dsp_bus", "gout_cmu_dsp_bus",
	    CLK_CON_DIV_CLKCMU_DSP_BUS, 0, 4),
	DIV(CLK_DOUT_CMU_G2D_G2D, "dout_cmu_g2d_g2d", "gout_cmu_g2d_g2d",
	    CLK_CON_DIV_CLKCMU_G2D_G2D, 0, 4),
	DIV(CLK_DOUT_CMU_G2D_MSCL, "dout_cmu_g2d_mscl", "gout_cmu_g2d_mscl",
	    CLK_CON_DIV_CLKCMU_G2D_MSCL, 0, 4),
	DIV(CLK_DOUT_CMU_G3D_SWITCH, "dout_cmu_g3d_switch",
	    "gout_cmu_g3d_switch", CLK_CON_DIV_CLKCMU_G3D_SWITCH, 0, 3),
	DIV(CLK_DOUT_CMU_HPM, "dout_cmu_hpm", "gout_cmu_hpm",
	    CLK_CON_DIV_CLKCMU_HPM, 0, 2),
	DIV(CLK_DOUT_CMU_HSI0_BUS, "dout_cmu_hsi0_bus", "gout_cmu_hsi0_bus",
	    CLK_CON_DIV_CLKCMU_HSI0_BUS, 0, 4),
	DIV(CLK_DOUT_CMU_HSI0_DPGTC, "dout_cmu_hsi0_dpgtc", "gout_cmu_hsi0_dpgtc",
	    CLK_CON_DIV_CLKCMU_HSI0_DPGTC, 0, 3),
	DIV(CLK_DOUT_CMU_HSI0_USB31DRD, "dout_cmu_hsi0_usb31drd",
	    "gout_cmu_hsi0_usb31drd", CLK_CON_DIV_CLKCMU_HSI0_USB31DRD, 0, 4),
	DIV(CLK_DOUT_CMU_HSI1_BUS, "dout_cmu_hsi1_bus", "gout_cmu_hsi1_bus",
	    CLK_CON_DIV_CLKCMU_HSI1_BUS, 0, 3),
	DIV(CLK_DOUT_CMU_HSI1_MMC_CARD, "dout_cmu_hsi1_mmc_card",
	    "gout_cmu_hsi1_mmc_card", CLK_CON_DIV_CLKCMU_HSI1_MMC_CARD,
	    0, 9),
	DIV(CLK_DOUT_CMU_HSI1_UFS_CARD, "dout_cmu_hsi1_ufs_card",
	    "gout_cmu_hsi1_ufs_card", CLK_CON_DIV_CLKCMU_HSI1_UFS_CARD,
	    0, 3),
	DIV(CLK_DOUT_CMU_HSI1_UFS_EMBD, "dout_cmu_hsi1_ufs_embd",
	    "gout_cmu_hsi1_ufs_embd", CLK_CON_DIV_CLKCMU_HSI1_UFS_EMBD,
	    0, 3),
	DIV(CLK_DOUT_CMU_HSI2_BUS, "dout_cmu_hsi2_bus", "gout_cmu_hsi2_bus",
	    CLK_CON_DIV_CLKCMU_HSI2_BUS, 0, 4),
	DIV(CLK_DOUT_CMU_IPP_BUS, "dout_cmu_ipp_bus", "gout_cmu_ipp_bus",
	    CLK_CON_DIV_CLKCMU_IPP_BUS, 0, 4),
	DIV(CLK_DOUT_CMU_ITP_BUS, "dout_cmu_itp_bus", "gout_cmu_itp_bus",
	    CLK_CON_DIV_CLKCMU_ITP_BUS, 0, 4),
	DIV(CLK_DOUT_CMU_MCSC_BUS, "dout_cmu_mcsc_bus", "gout_cmu_mcsc_bus",
	    CLK_CON_DIV_CLKCMU_MCSC_BUS, 0, 4),
	DIV(CLK_DOUT_CMU_MCSC_GDC, "dout_cmu_mcsc_gdc", "gout_cmu_mcsc_gdc",
	    CLK_CON_DIV_CLKCMU_MCSC_GDC, 0, 4),
	DIV(CLK_DOUT_CMU_CMU_BOOST_CPU, "dout_cmu_cmu_boost_cpu",
	    "mout_cmu_cmu_boost_cpu", CLK_CON_DIV_CLKCMU_CMU_BOOST_CPU,
	    0, 2),
	DIV(CLK_DOUT_CMU_MFC0_MFC0, "dout_cmu_mfc0_mfc0", "gout_cmu_mfc0_mfc0",
	    CLK_CON_DIV_CLKCMU_MFC0_MFC0, 0, 4),
	DIV(CLK_DOUT_CMU_MFC0_WFD, "dout_cmu_mfc0_wfd", "gout_cmu_mfc0_wfd",
	    CLK_CON_DIV_CLKCMU_MFC0_WFD, 0, 4),
	DIV(CLK_DOUT_CMU_MIF_BUSP, "dout_cmu_mif_busp", "gout_cmu_mif_busp",
	    CLK_CON_DIV_CLKCMU_MIF_BUSP, 0, 4),
	DIV(CLK_DOUT_CMU_NPU_BUS, "dout_cmu_npu_bus", "gout_cmu_npu_bus",
	    CLK_CON_DIV_CLKCMU_NPU_BUS, 0, 4),
	DIV(CLK_DOUT_CMU_PERIC0_BUS, "dout_cmu_peric0_bus", "gout_cmu_peric0_bus",
	    CLK_CON_DIV_CLKCMU_PERIC0_BUS, 0, 4),
	DIV(CLK_DOUT_CMU_PERIC0_IP, "dout_cmu_peric0_ip", "gout_cmu_peric0_ip",
	    CLK_CON_DIV_CLKCMU_PERIC0_IP, 0, 4),
	DIV(CLK_DOUT_CMU_PERIC1_BUS, "dout_cmu_peric1_bus", "gout_cmu_peric1_bus",
	    CLK_CON_DIV_CLKCMU_PERIC1_BUS, 0, 4),
	DIV(CLK_DOUT_CMU_PERIC1_IP, "dout_cmu_peric1_ip", "gout_cmu_peric1_ip",
	    CLK_CON_DIV_CLKCMU_PERIC1_IP, 0, 4),
	DIV(CLK_DOUT_CMU_PERIS_BUS, "dout_cmu_peris_bus", "gout_cmu_peris_bus",
	    CLK_CON_DIV_CLKCMU_PERIS_BUS, 0, 4),
	DIV(CLK_DOUT_CMU_SSP_BUS, "dout_cmu_ssp_bus", "gout_cmu_ssp_bus",
	    CLK_CON_DIV_CLKCMU_SSP_BUS, 0, 4),
	DIV(CLK_DOUT_CMU_TNR_BUS, "dout_cmu_tnr_bus", "gout_cmu_tnr_bus",
	    CLK_CON_DIV_CLKCMU_TNR_BUS, 0, 4),
	DIV(CLK_DOUT_CMU_VRA_BUS, "dout_cmu_vra_bus", "gout_cmu_vra_bus",
	    CLK_CON_DIV_CLKCMU_VRA_BUS, 0, 4),
	DIV(CLK_DOUT_CMU_DPU, "dout_cmu_dpu", "gout_cmu_dpu",
	    CLK_CON_DIV_DIV_CLKCMU_DPU, 0, 3),
	DIV(CLK_DOUT_CMU_DPU_ALT, "dout_cmu_dpu_alt", "gout_cmu_dpu_bus",
	    CLK_CON_DIV_DIV_CLKCMU_DPU_ALT, 0, 4),
	DIV(CLK_DOUT_CMU_CLK_CMUREF, "dout_cmu_clk_cmuref", "mout_cmu_clk_cmuref",
	    CLK_CON_DIV_DIV_CLK_CMU_CMUREF, 0, 2),
};

static const struct samsung_fixed_factor_clock cmu_top_ffactor[] __initconst = {
	FFACTOR(CLK_DOUT_CMU_HSI1_PCIE, "dout_cmu_hsi1_pcie",
		"gout_cmu_hsi1_pcie", 1, 8, 0),
	FFACTOR(CLK_DOUT_CMU_OTP, "dout_cmu_otp", "oscclk", 1, 8, 0),
	FFACTOR(CLK_DOUT_CMU_HSI0_USBDP_DEBUG, "dout_cmu_hsi0_usbdp_debug",
		"gout_cmu_hsi0_usbdp_debug", 1, 8, 0),
	FFACTOR(CLK_DOUT_CMU_HSI2_PCIE, "dout_cmu_hsi2_pcie",
		"gout_cmu_hsi2_pcie", 1, 8, 0),
};

static const struct samsung_gate_clock top_gate_clks[] __initconst = {
	GATE(CLK_GOUT_CMU_G3D_BUS, "gout_cmu_g3d_bus", "mout_pll_g3d",
	     CLK_CON_GAT_CLKCMU_G3D_BUS, 21, 0, 0),
	GATE(CLK_GOUT_CMU_MIF_SWITCH, "gout_cmu_mif_switch",
	     "mout_cmu_mif_switch", CLK_CON_GAT_CLKCMU_MIF_SWITCH, 21, 0, 0),
	GATE(CLK_GOUT_CMU_APM_BUS, "gout_cmu_apm_bus", "mout_cmu_apm_bus",
	     CLK_CON_GAT_GATE_CLKCMU_APM_BUS, 21, 0, 0),
	GATE(CLK_GOUT_CMU_AUD_CPU, "gout_cmu_aud_cpu", "mout_cmu_aud_cpu",
	     CLK_CON_GAT_GATE_CLKCMU_AUD_CPU, 21, 0, 0),
	GATE(CLK_GOUT_CMU_BUS0_BUS, "gout_cmu_bus0_bus", "mout_cmu_bus0_bus",
	     CLK_CON_GAT_GATE_CLKCMU_BUS0_BUS, 21, 0, 0),
	GATE(CLK_GOUT_CMU_BUS1_BUS, "gout_cmu_bus1_bus", "mout_cmu_bus1_bus",
	     CLK_CON_GAT_GATE_CLKCMU_BUS1_BUS, 21, 0, 0),
	GATE(CLK_GOUT_CMU_BUS1_SSS, "gout_cmu_bus1_sss", "mout_cmu_bus1_sss",
	     CLK_CON_GAT_GATE_CLKCMU_BUS1_SSS, 21, 0, 0),
	GATE(CLK_GOUT_CMU_CIS_CLK0, "gout_cmu_cis_clk0", "mout_cmu_cis_clk0",
	     CLK_CON_GAT_GATE_CLKCMU_CIS_CLK0, 21, 0, 0),
	GATE(CLK_GOUT_CMU_CIS_CLK1, "gout_cmu_cis_clk1", "mout_cmu_cis_clk1",
	     CLK_CON_GAT_GATE_CLKCMU_CIS_CLK1, 21, 0, 0),
	GATE(CLK_GOUT_CMU_CIS_CLK2, "gout_cmu_cis_clk2", "mout_cmu_cis_clk2",
	     CLK_CON_GAT_GATE_CLKCMU_CIS_CLK2, 21, 0, 0),
	GATE(CLK_GOUT_CMU_CIS_CLK3, "gout_cmu_cis_clk3", "mout_cmu_cis_clk3",
	     CLK_CON_GAT_GATE_CLKCMU_CIS_CLK3, 21, 0, 0),
	GATE(CLK_GOUT_CMU_CIS_CLK4, "gout_cmu_cis_clk4", "mout_cmu_cis_clk4",
	     CLK_CON_GAT_GATE_CLKCMU_CIS_CLK4, 21, 0, 0),
	GATE(CLK_GOUT_CMU_CIS_CLK5, "gout_cmu_cis_clk5", "mout_cmu_cis_clk5",
	     CLK_CON_GAT_GATE_CLKCMU_CIS_CLK5, 21, 0, 0),
	GATE(CLK_GOUT_CMU_CORE_BUS, "gout_cmu_core_bus", "mout_cmu_core_bus",
	     CLK_CON_GAT_GATE_CLKCMU_CORE_BUS, 21, 0, 0),
	GATE(CLK_GOUT_CMU_CPUCL0_DBG_BUS, "gout_cmu_cpucl0_dbg_bus",
	     "mout_cmu_cpucl0_dbg_bus", CLK_CON_GAT_GATE_CLKCMU_CPUCL0_DBG_BUS,
	     21, 0, 0),
	GATE(CLK_GOUT_CMU_CPUCL0_SWITCH, "gout_cmu_cpucl0_switch",
	     "mout_cmu_cpucl0_switch", CLK_CON_GAT_GATE_CLKCMU_CPUCL0_SWITCH,
	     21, 0, 0),
	GATE(CLK_GOUT_CMU_CPUCL1_SWITCH, "gout_cmu_cpucl1_switch",
	     "mout_cmu_cpucl1_switch", CLK_CON_GAT_GATE_CLKCMU_CPUCL1_SWITCH,
	     21, 0, 0),
	GATE(CLK_GOUT_CMU_CPUCL2_BUSP, "gout_cmu_cpucl2_busp",
	     "mout_cmu_cpucl2_busp", CLK_CON_GAT_GATE_CLKCMU_CPUCL2_BUSP,
	     21, 0, 0),
	GATE(CLK_GOUT_CMU_CPUCL2_SWITCH, "gout_cmu_cpucl2_switch",
	     "mout_cmu_cpucl2_switch", CLK_CON_GAT_GATE_CLKCMU_CPUCL2_SWITCH,
	     21, 0, 0),
	GATE(CLK_GOUT_CMU_CSIS_BUS, "gout_cmu_csis_bus", "mout_cmu_csis_bus",
	     CLK_CON_GAT_GATE_CLKCMU_CSIS_BUS, 21, 0, 0),
	GATE(CLK_GOUT_CMU_CSIS_OIS_MCU, "gout_cmu_csis_ois_mcu",
	     "mout_cmu_csis_ois_mcu", CLK_CON_GAT_GATE_CLKCMU_CSIS_OIS_MCU,
	     21, 0, 0),
	GATE(CLK_GOUT_CMU_DNC_BUS, "gout_cmu_dnc_bus", "mout_cmu_dnc_bus",
	     CLK_CON_GAT_GATE_CLKCMU_DNC_BUS, 21, 0, 0),
	GATE(CLK_GOUT_CMU_DNC_BUSM, "gout_cmu_dnc_busm", "mout_cmu_dnc_busm",
	     CLK_CON_GAT_GATE_CLKCMU_DNC_BUSM, 21, 0, 0),
	GATE(CLK_GOUT_CMU_DNS_BUS, "gout_cmu_dns_bus", "mout_cmu_dns_bus",
	     CLK_CON_GAT_GATE_CLKCMU_DNS_BUS, 21, 0, 0),
	GATE(CLK_GOUT_CMU_DPU, "gout_cmu_dpu", "mout_cmu_dpu",
	     CLK_CON_GAT_GATE_CLKCMU_DPU, 21, 0, 0),
	GATE(CLK_GOUT_CMU_DPU_BUS, "gout_cmu_dpu_bus", "mout_cmu_dpu_alt",
	     CLK_CON_GAT_GATE_CLKCMU_DPU_BUS, 21, 0, 0),
	GATE(CLK_GOUT_CMU_DSP_BUS, "gout_cmu_dsp_bus", "mout_cmu_dsp_bus",
	     CLK_CON_GAT_GATE_CLKCMU_DSP_BUS, 21, 0, 0),
	GATE(CLK_GOUT_CMU_G2D_G2D, "gout_cmu_g2d_g2d", "mout_cmu_g2d_g2d",
	     CLK_CON_GAT_GATE_CLKCMU_G2D_G2D, 21, 0, 0),
	GATE(CLK_GOUT_CMU_G2D_MSCL, "gout_cmu_g2d_mscl", "mout_cmu_g2d_mscl",
	     CLK_CON_GAT_GATE_CLKCMU_G2D_MSCL, 21, 0, 0),
	GATE(CLK_GOUT_CMU_G3D_SWITCH, "gout_cmu_g3d_switch",
	     "fout_shared2_pll", CLK_CON_GAT_GATE_CLKCMU_G3D_SWITCH,
	     21, 0, 0),
	GATE(CLK_GOUT_CMU_HPM, "gout_cmu_hpm", "mout_cmu_hpm",
	     CLK_CON_GAT_GATE_CLKCMU_HPM, 21, 0, 0),
	GATE(CLK_GOUT_CMU_HSI0_BUS, "gout_cmu_hsi0_bus",
	     "mout_cmu_hsi0_bus", CLK_CON_GAT_GATE_CLKCMU_HSI0_BUS, 21, 0, 0),
	GATE(CLK_GOUT_CMU_HSI0_DPGTC, "gout_cmu_hsi0_dpgtc",
	     "mout_cmu_hsi0_dpgtc", CLK_CON_GAT_GATE_CLKCMU_HSI0_DPGTC,
	     21, 0, 0),
	GATE(CLK_GOUT_CMU_HSI0_USB31DRD, "gout_cmu_hsi0_usb31drd",
	     "mout_cmu_hsi0_usb31drd", CLK_CON_GAT_GATE_CLKCMU_HSI0_USB31DRD,
	     21, 0, 0),
	GATE(CLK_GOUT_CMU_HSI0_USBDP_DEBUG, "gout_cmu_hsi0_usbdp_debug",
	     "mout_cmu_hsi0_usbdp_debug", CLK_CON_GAT_GATE_CLKCMU_HSI0_USBDP_DEBUG,
	     21, 0, 0),
	GATE(CLK_GOUT_CMU_HSI1_BUS, "gout_cmu_hsi1_bus", "mout_cmu_hsi1_bus",
	     CLK_CON_GAT_GATE_CLKCMU_HSI1_BUS, 21, 0, 0),
	GATE(CLK_GOUT_CMU_HSI1_MMC_CARD, "gout_cmu_hsi1_mmc_card",
	     "mout_cmu_hsi1_mmc_card", CLK_CON_GAT_GATE_CLKCMU_HSI1_MMC_CARD,
	     21, 0, 0),
	GATE(CLK_GOUT_CMU_HSI1_PCIE, "gout_cmu_hsi1_pcie",
	     "mout_cmu_hsi1_pcie", CLK_CON_GAT_GATE_CLKCMU_HSI1_PCIE,
	     21, 0, 0),
	GATE(CLK_GOUT_CMU_HSI1_UFS_CARD, "gout_cmu_hsi1_ufs_card",
	     "mout_cmu_hsi1_ufs_card", CLK_CON_GAT_GATE_CLKCMU_HSI1_UFS_CARD,
	     21, 0, 0),
	GATE(CLK_GOUT_CMU_HSI1_UFS_EMBD, "gout_cmu_hsi1_ufs_embd",
	     "mout_cmu_hsi1_ufs_embd", CLK_CON_GAT_GATE_CLKCMU_HSI1_UFS_EMBD,
	     21, 0, 0),
	GATE(CLK_GOUT_CMU_HSI2_BUS, "gout_cmu_hsi2_bus", "mout_cmu_hsi2_bus",
	     CLK_CON_GAT_GATE_CLKCMU_HSI2_BUS, 21, 0, 0),
	GATE(CLK_GOUT_CMU_HSI2_PCIE, "gout_cmu_hsi2_pcie",
	     "mout_cmu_hsi2_pcie", CLK_CON_GAT_GATE_CLKCMU_HSI2_PCIE,
	     21, 0, 0),
	GATE(CLK_GOUT_CMU_IPP_BUS, "gout_cmu_ipp_bus", "mout_cmu_ipp_bus",
	     CLK_CON_GAT_GATE_CLKCMU_IPP_BUS, 21, 0, 0),
	GATE(CLK_GOUT_CMU_ITP_BUS, "gout_cmu_itp_bus", "mout_cmu_itp_bus",
	     CLK_CON_GAT_GATE_CLKCMU_ITP_BUS, 21, 0, 0),
	GATE(CLK_GOUT_CMU_MCSC_BUS, "gout_cmu_mcsc_bus", "mout_cmu_mcsc_bus",
	     CLK_CON_GAT_GATE_CLKCMU_MCSC_BUS, 21, 0, 0),
	GATE(CLK_GOUT_CMU_MCSC_GDC, "gout_cmu_mcsc_gdc", "mout_cmu_mcsc_gdc",
	     CLK_CON_GAT_GATE_CLKCMU_MCSC_GDC, 21, 0, 0),
	GATE(CLK_GOUT_CMU_MFC0_MFC0, "gout_cmu_mfc0_mfc0",
	     "mout_cmu_mfc0_mfc0", CLK_CON_GAT_GATE_CLKCMU_MFC0_MFC0,
	     21, 0, 0),
	GATE(CLK_GOUT_CMU_MFC0_WFD, "gout_cmu_mfc0_wfd", "mout_cmu_mfc0_wfd",
	     CLK_CON_GAT_GATE_CLKCMU_MFC0_WFD, 21, 0, 0),
	GATE(CLK_GOUT_CMU_MIF_BUSP, "gout_cmu_mif_busp", "mout_cmu_mif_busp",
	     CLK_CON_GAT_GATE_CLKCMU_MIF_BUSP, 21, 0, 0),
	GATE(CLK_GOUT_CMU_NPU_BUS, "gout_cmu_npu_bus", "mout_cmu_npu_bus",
	     CLK_CON_GAT_GATE_CLKCMU_NPU_BUS, 21, 0, 0),
	GATE(CLK_GOUT_CMU_PERIC0_BUS, "gout_cmu_peric0_bus",
	     "mout_cmu_peric0_bus", CLK_CON_GAT_GATE_CLKCMU_PERIC0_BUS,
	     21, 0, 0),
	GATE(CLK_GOUT_CMU_PERIC0_IP, "gout_cmu_peric0_ip",
	     "mout_cmu_peric0_ip", CLK_CON_GAT_GATE_CLKCMU_PERIC0_IP,
	     21, 0, 0),
	GATE(CLK_GOUT_CMU_PERIC1_BUS, "gout_cmu_peric1_bus",
	     "mout_cmu_peric1_bus", CLK_CON_GAT_GATE_CLKCMU_PERIC1_BUS,
	     21, 0, 0),
	GATE(CLK_GOUT_CMU_PERIC1_IP, "gout_cmu_peric1_ip",
	     "mout_cmu_peric1_ip", CLK_CON_GAT_GATE_CLKCMU_PERIC1_IP,
	     21, 0, 0),
	GATE(CLK_GOUT_CMU_PERIS_BUS, "gout_cmu_peris_bus",
	     "mout_cmu_peris_bus", CLK_CON_GAT_GATE_CLKCMU_PERIS_BUS,
	     21, 0, 0),
	GATE(CLK_GOUT_CMU_SSP_BUS, "gout_cmu_ssp_bus", "mout_cmu_ssp_bus",
	     CLK_CON_GAT_GATE_CLKCMU_SSP_BUS, 21, 0, 0),
	GATE(CLK_GOUT_CMU_TNR_BUS, "gout_cmu_tnr_bus", "mout_cmu_tnr_bus",
	     CLK_CON_GAT_GATE_CLKCMU_TNR_BUS, 21, 0, 0),
	GATE(CLK_GOUT_CMU_VRA_BUS, "gout_cmu_vra_bus", "mout_cmu_vra_bus",
	     CLK_CON_GAT_GATE_CLKCMU_VRA_BUS, 21, 0, 0),
};

static const struct samsung_cmu_info top_cmu_info __initconst = {
	.pll_clks = top_pll_clks,
	.nr_pll_clks = ARRAY_SIZE(top_pll_clks),
	.mux_clks = top_mux_clks,
	.nr_mux_clks = ARRAY_SIZE(top_mux_clks),
	.div_clks = top_div_clks,
	.nr_div_clks = ARRAY_SIZE(top_div_clks),
	.fixed_factor_clks = cmu_top_ffactor,
	.nr_fixed_factor_clks = ARRAY_SIZE(cmu_top_ffactor),
	.gate_clks = top_gate_clks,
	.nr_gate_clks = ARRAY_SIZE(top_gate_clks),
	.nr_clk_ids = CLKS_NR_TOP,
	.clk_regs = top_clk_regs,
	.nr_clk_regs = ARRAY_SIZE(top_clk_regs),
	.auto_clock_gate = true,
	.gate_dbg_offset = EXYNOS990_GATE_DBG_OFFSET,
	.option_offset = CMU_CMU_TOP_CONTROLLER_OPTION,
};

static void __init exynos990_cmu_top_init(struct device_node *np)
{
	exynos_arm64_register_cmu(NULL, np, &top_cmu_info);
}

/* Register CMU_TOP early, as it's a dependency for other early domains */
CLK_OF_DECLARE(exynos990_cmu_top, "samsung,exynos990-cmu-top",
	       exynos990_cmu_top_init);

/* Registers in the CMU sysreg to save/restore across suspend */
static const unsigned long dcrg_memclk_sysreg[] __initconst = {
	EXYNOS990_DRCG_EN_OFFSET,
	EXYNOS990_MEMCLK_OFFSET,
};

/* Blocks whose sysreg exposes only the DRCG enable register */
static const unsigned long dcrg_sysreg[] __initconst = {
	EXYNOS990_DRCG_EN_OFFSET,
};

/* ---- CMU_CPUCL0 ------------------------------------------------------------- */

/* Register Offset definitions for CMU_CPUCL0 (0x1d020000) */
#define PLL_LOCKTIME_PLL_CPUCL0								0x0000
#define PLL_CON3_PLL_CPUCL0								0x010c
#define PLL_CON0_MUX_CLKCMU_CPUCL0_DBG_BUS_USER						0x0600
#define PLL_CON1_MUX_CLKCMU_CPUCL0_DBG_BUS_USER						0x0604
#define PLL_CON0_MUX_CLKCMU_CPUCL0_SWITCH_USER						0x0610
#define PLL_CON1_MUX_CLKCMU_CPUCL0_SWITCH_USER						0x0614
#define CPUCL0_CMU_CPUCL0_CONTROLLER_OPTION						0x0800
#define CPUCL0_EMBEDDED_CMU_CPUCL0_CONTROLLER_OPTION					0x0804
#define CLKOUT_CON_BLK_CPUCL0_CMU_CPUCL0_CLKOUT0					0x0810
#define CLKOUT_CON_BLK_CPUCL0_CMU_CPUCL0_CLKOUT1					0x0814
#define CLKOUT_CON_BLK_CPUCL0_EMBEDDED_CMU_CPUCL0_CLKOUT0				0x0818
#define CLKOUT_CON_BLK_CPUCL0_EMBEDDED_CMU_CPUCL0_CLKOUT1				0x081c
#define CPUCL0_SHORTSTOP								0x0820
#define CPUCL0_SHORTSTOP_DBG								0x0824
#define CPUCL0_CLKDIVSTEP								0x0830
#define CPUCL0_CLKDIVSTEP_SMPL_FLT							0x0834
#define CPUCL0_CLKDIVSTEP_CON								0x0838
#define CPUCL0_HCHGEN_CLKMUX_CMUREF							0x0840
#define CPUCL0_HCHGEN_CLKMUX_CPU							0x0844
#define CPUCL0_HCHGEN_CLKMUX_CPU_SW							0x0848
#define CLK_CON_MUX_MUX_CLK_CPUCL0_PLL							0x1000
#define CLK_CON_MUX_MUX_CPUCL0_CMUREF							0x1004
#define CLK_CON_DIV_DIV_CLK_CLUSTER0_ACLK						0x1800
#define CLK_CON_DIV_DIV_CLK_CLUSTER0_ATCLK						0x1804
#define CLK_CON_DIV_DIV_CLK_CLUSTER0_PCLKDBG						0x1808
#define CLK_CON_DIV_DIV_CLK_CLUSTER0_PERIPHCLK						0x180c
#define CLK_CON_DIV_DIV_CLK_CPUCL0_CMUREF						0x1810
#define CLK_CON_DIV_DIV_CLK_CPUCL0_CPU							0x1814
#define CLK_CON_DIV_DIV_CLK_CPUCL0_DBG_BUS						0x1818
#define CLK_CON_DIV_DIV_CLK_CPUCL0_DBG_PCLKDBG						0x181c
#define CLK_CON_DIV_DIV_CLK_CPUCL0_PCLK							0x1820
#define CLK_CON_GAT_CLK_BLK_CPUCL0_UID_CPUCL0_CMU_CPUCL0_IPCLKPORT_PCLK			0x2000
#define CLK_CON_GAT_CLK_BLK_CPUCL0_UID_CPUCL0_IPCLKPORT_ATCLK				0x2004
#define CLK_CON_GAT_CLK_BLK_CPUCL0_UID_CPUCL0_IPCLKPORT_PCLK				0x2008
#define CLK_CON_GAT_CLK_BLK_CPUCL0_UID_CPUCL0_IPCLKPORT_PERIPHCLK			0x200c
#define CLK_CON_GAT_CLK_BLK_CPUCL0_UID_CPUCL0_IPCLKPORT_SCLK				0x2010
#define CLK_CON_GAT_CLK_BLK_CPUCL0_UID_HPM_CPUCL0_IPCLKPORT_HPM_TARGETCLK_C		0x2014
#define CLK_CON_GAT_CLK_BLK_CPUCL0_UID_RSTNSYNC_CLK_CPUCL0_DBG_ATCLK_IPCLKPORT_CLK	0x2018
#define CLK_CON_GAT_CLK_BLK_CPUCL0_UID_RSTNSYNC_CLK_CPUCL0_DBG_PCLKDBG_IPCLKPORT_CLK	0x201c
#define CLK_CON_GAT_CLK_BLK_CPUCL0_UID_RSTNSYNC_CLK_CPUCL0_OSCCLK_IPCLKPORT_CLK		0x2020
#define CLK_CON_GAT_GATE_CLK_CPUCL0_CPU							0x202c
#define CLK_CON_GAT_GOUT_BLK_CPUCL0_UID_ADM_APB_G_CLUSTER0_IPCLKPORT_PCLKM		0x2030
#define CLK_CON_GAT_GOUT_BLK_CPUCL0_UID_APB_ASYNC_P_CSSYS_0_IPCLKPORT_PCLKM		0x2034
#define CLK_CON_GAT_GOUT_BLK_CPUCL0_UID_BPS_CPUCL0_IPCLKPORT_I_CLK			0x2038
#define CLK_CON_GAT_GOUT_BLK_CPUCL0_UID_CSSYS_IPCLKPORT_ATCLK				0x203c
#define CLK_CON_GAT_GOUT_BLK_CPUCL0_UID_CSSYS_IPCLKPORT_PCLKDBG				0x2040
#define CLK_CON_GAT_GOUT_BLK_CPUCL0_UID_D_TZPC_CPUCL0_IPCLKPORT_PCLK			0x2044
#define CLK_CON_GAT_GOUT_BLK_CPUCL0_UID_HPM_APBIF_CPUCL0_IPCLKPORT_PCLK			0x2048
#define CLK_CON_GAT_GOUT_BLK_CPUCL0_UID_LHM_ATB_T0_CLUSTER0_IPCLKPORT_I_CLK		0x204c
#define CLK_CON_GAT_GOUT_BLK_CPUCL0_UID_LHM_ATB_T0_CLUSTER2_IPCLKPORT_I_CLK		0x2050
#define CLK_CON_GAT_GOUT_BLK_CPUCL0_UID_LHM_ATB_T1_CLUSTER0_IPCLKPORT_I_CLK		0x2054
#define CLK_CON_GAT_GOUT_BLK_CPUCL0_UID_LHM_ATB_T1_CLUSTER2_IPCLKPORT_I_CLK		0x2058
#define CLK_CON_GAT_GOUT_BLK_CPUCL0_UID_LHM_ATB_T2_CLUSTER0_IPCLKPORT_I_CLK		0x205c
#define CLK_CON_GAT_GOUT_BLK_CPUCL0_UID_LHM_ATB_T3_CLUSTER0_IPCLKPORT_I_CLK		0x2060
#define CLK_CON_GAT_GOUT_BLK_CPUCL0_UID_LHM_ATB_T4_CLUSTER0_IPCLKPORT_I_CLK		0x2064
#define CLK_CON_GAT_GOUT_BLK_CPUCL0_UID_LHM_ATB_T5_CLUSTER0_IPCLKPORT_I_CLK		0x2068
#define CLK_CON_GAT_GOUT_BLK_CPUCL0_UID_LHM_ATB_T_BDU_IPCLKPORT_I_CLK			0x206c
#define CLK_CON_GAT_GOUT_BLK_CPUCL0_UID_LHM_AXI_G_DBGCORE_IPCLKPORT_I_CLK		0x2070
#define CLK_CON_GAT_GOUT_BLK_CPUCL0_UID_LHM_AXI_G_INT_CSSYS_IPCLKPORT_I_CLK		0x2074
#define CLK_CON_GAT_GOUT_BLK_CPUCL0_UID_LHM_AXI_G_INT_DBGCORE_IPCLKPORT_I_CLK		0x2078
#define CLK_CON_GAT_GOUT_BLK_CPUCL0_UID_LHM_AXI_G_INT_ETR_IPCLKPORT_I_CLK		0x207c
#define CLK_CON_GAT_GOUT_BLK_CPUCL0_UID_LHM_AXI_G_INT_STM_IPCLKPORT_I_CLK		0x2080
#define CLK_CON_GAT_GOUT_BLK_CPUCL0_UID_LHM_AXI_P_CPUCL0_IPCLKPORT_I_CLK		0x2084
#define CLK_CON_GAT_GOUT_BLK_CPUCL0_UID_LHS_ACE_D0_CLUSTER0_IPCLKPORT_I_CLK		0x2088
#define CLK_CON_GAT_GOUT_BLK_CPUCL0_UID_LHS_ACE_D1_CLUSTER0_IPCLKPORT_I_CLK		0x208c
#define CLK_CON_GAT_GOUT_BLK_CPUCL0_UID_LHS_ATB_T0_CLUSTER0_IPCLKPORT_I_CLK		0x2090
#define CLK_CON_GAT_GOUT_BLK_CPUCL0_UID_LHS_ATB_T1_CLUSTER0_IPCLKPORT_I_CLK		0x2094
#define CLK_CON_GAT_GOUT_BLK_CPUCL0_UID_LHS_ATB_T2_CLUSTER0_IPCLKPORT_I_CLK		0x2098
#define CLK_CON_GAT_GOUT_BLK_CPUCL0_UID_LHS_ATB_T3_CLUSTER0_IPCLKPORT_I_CLK		0x209c
#define CLK_CON_GAT_GOUT_BLK_CPUCL0_UID_LHS_ATB_T4_CLUSTER0_IPCLKPORT_I_CLK		0x20a0
#define CLK_CON_GAT_GOUT_BLK_CPUCL0_UID_LHS_ATB_T5_CLUSTER0_IPCLKPORT_I_CLK		0x20a4
#define CLK_CON_GAT_GOUT_BLK_CPUCL0_UID_LHS_AXI_G_CSSYS_IPCLKPORT_I_CLK			0x20a8
#define CLK_CON_GAT_GOUT_BLK_CPUCL0_UID_LHS_AXI_G_INT_CSSYS_IPCLKPORT_I_CLK		0x20ac
#define CLK_CON_GAT_GOUT_BLK_CPUCL0_UID_LHS_AXI_G_INT_DBGCORE_IPCLKPORT_I_CLK		0x20b0
#define CLK_CON_GAT_GOUT_BLK_CPUCL0_UID_LHS_AXI_G_INT_ETR_IPCLKPORT_I_CLK		0x20b4
#define CLK_CON_GAT_GOUT_BLK_CPUCL0_UID_LHS_AXI_G_INT_STM_IPCLKPORT_I_CLK		0x20b8
#define CLK_CON_GAT_GOUT_BLK_CPUCL0_UID_RSTNSYNC_CLK_CLUSTER0_ACLK_IPCLKPORT_CLK	0x20bc
#define CLK_CON_GAT_GOUT_BLK_CPUCL0_UID_RSTNSYNC_CLK_CLUSTER0_ATCLK_IPCLKPORT_CLK	0x20c0
#define CLK_CON_GAT_GOUT_BLK_CPUCL0_UID_RSTNSYNC_CLK_CLUSTER0_PCLKDBG_IPCLKPORT_CLK	0x20c4
#define CLK_CON_GAT_GOUT_BLK_CPUCL0_UID_RSTNSYNC_CLK_CPUCL0_DBG_BUS_IPCLKPORT_CLK	0x20c8
#define CLK_CON_GAT_GOUT_BLK_CPUCL0_UID_RSTNSYNC_CLK_CPUCL0_PCLK_IPCLKPORT_CLK		0x20cc
#define CLK_CON_GAT_GOUT_BLK_CPUCL0_UID_SECJTAG_IPCLKPORT_I_CLK				0x20d0
#define CLK_CON_GAT_GOUT_BLK_CPUCL0_UID_SYSREG_CPUCL0_IPCLKPORT_PCLK			0x20d4
#define CLK_CON_GAT_GOUT_BLK_CPUCL0_UID_TREX_CPUCL0_IPCLKPORT_CLK			0x20d8
#define CLK_CON_GAT_GOUT_BLK_CPUCL0_UID_TREX_CPUCL0_IPCLKPORT_PCLK			0x20dc
#define CLK_CON_GAT_GOUT_BLK_CPUCL0_UID_XIU_DP_CSSYS_IPCLKPORT_ACLK			0x20e0
#define CLK_CON_GAT_GOUT_BLK_CPUCL0_UID_XIU_P_CPUCL0_IPCLKPORT_ACLK			0x20e4
#define DMYQCH_CON_ADM_APB_G_CLUSTER0_QCH						0x3000
#define DMYQCH_CON_CMU_CPUCL0_CMUREF_QCH						0x3004
#define DMYQCH_CON_CPUCL0_QCH_PERIPHCLK							0x3008
#define QCH_CON_BPS_CPUCL0_QCH								0x3098
#define QCH_CON_CMU_CPUCL0_SHORTSTOP_QCH						0x309c
#define QCH_CON_CPUCL0_CMU_CPUCL0_QCH							0x30a0
#define QCH_CON_CPUCL0_QCH_ATCLK							0x30a4
#define QCH_CON_CPUCL0_QCH_DBG_PD							0x30a8
#define QCH_CON_CPUCL0_QCH_GIC								0x30ac
#define QCH_CON_CPUCL0_QCH_PCLK								0x30b0
#define QCH_CON_CPUCL0_QCH_PDBGCLK							0x30b4
#define QCH_CON_CPUCL0_QCH_SCLK								0x30b8
#define QCH_CON_CSSYS_QCH								0x30bc
#define QCH_CON_D_TZPC_CPUCL0_QCH							0x30c0
#define QCH_CON_HPM_APBIF_CPUCL0_QCH							0x30c4
#define QCH_CON_LHM_ATB_T0_CLUSTER0_QCH							0x30c8
#define QCH_CON_LHM_ATB_T0_CLUSTER2_QCH							0x30cc
#define QCH_CON_LHM_ATB_T1_CLUSTER0_QCH							0x30d0
#define QCH_CON_LHM_ATB_T1_CLUSTER2_QCH							0x30d4
#define QCH_CON_LHM_ATB_T2_CLUSTER0_QCH							0x30d8
#define QCH_CON_LHM_ATB_T3_CLUSTER0_QCH							0x30dc
#define QCH_CON_LHM_ATB_T4_CLUSTER0_QCH							0x30e0
#define QCH_CON_LHM_ATB_T5_CLUSTER0_QCH							0x30e4
#define QCH_CON_LHM_ATB_T_BDU_QCH							0x30e8
#define QCH_CON_LHM_AXI_G_DBGCORE_QCH							0x30ec
#define QCH_CON_LHM_AXI_G_INT_CSSYS_QCH							0x30f0
#define QCH_CON_LHM_AXI_G_INT_DBGCORE_QCH						0x30f4
#define QCH_CON_LHM_AXI_G_INT_ETR_QCH							0x30f8
#define QCH_CON_LHM_AXI_G_INT_STM_QCH							0x30fc
#define QCH_CON_LHM_AXI_P_CPUCL0_QCH							0x3100
#define QCH_CON_LHS_ACE_D0_CLUSTER0_QCH							0x3104
#define QCH_CON_LHS_ACE_D1_CLUSTER0_QCH							0x3108
#define QCH_CON_LHS_ATB_T0_CLUSTER0_QCH							0x310c
#define QCH_CON_LHS_ATB_T1_CLUSTER0_QCH							0x3110
#define QCH_CON_LHS_ATB_T2_CLUSTER0_QCH							0x3114
#define QCH_CON_LHS_ATB_T3_CLUSTER0_QCH							0x3118
#define QCH_CON_LHS_ATB_T4_CLUSTER0_QCH							0x311c
#define QCH_CON_LHS_ATB_T5_CLUSTER0_QCH							0x3120
#define QCH_CON_LHS_AXI_G_CSSYS_QCH							0x3124
#define QCH_CON_LHS_AXI_G_INT_CSSYS_QCH							0x3128
#define QCH_CON_LHS_AXI_G_INT_DBGCORE_QCH						0x312c
#define QCH_CON_LHS_AXI_G_INT_ETR_QCH							0x3130
#define QCH_CON_LHS_AXI_G_INT_STM_QCH							0x3134
#define QCH_CON_SECJTAG_QCH								0x3138
#define QCH_CON_SYSREG_CPUCL0_QCH							0x313c
#define QCH_CON_TREX_CPUCL0_QCH								0x3140

static const unsigned long cpucl0_clk_regs[] __initconst = {
	PLL_LOCKTIME_PLL_CPUCL0,
	PLL_CON3_PLL_CPUCL0,
	PLL_CON0_MUX_CLKCMU_CPUCL0_DBG_BUS_USER,
	PLL_CON1_MUX_CLKCMU_CPUCL0_DBG_BUS_USER,
	PLL_CON0_MUX_CLKCMU_CPUCL0_SWITCH_USER,
	PLL_CON1_MUX_CLKCMU_CPUCL0_SWITCH_USER,
	CPUCL0_CMU_CPUCL0_CONTROLLER_OPTION,
	CPUCL0_EMBEDDED_CMU_CPUCL0_CONTROLLER_OPTION,
	CLKOUT_CON_BLK_CPUCL0_CMU_CPUCL0_CLKOUT0,
	CLKOUT_CON_BLK_CPUCL0_CMU_CPUCL0_CLKOUT1,
	CLKOUT_CON_BLK_CPUCL0_EMBEDDED_CMU_CPUCL0_CLKOUT0,
	CLKOUT_CON_BLK_CPUCL0_EMBEDDED_CMU_CPUCL0_CLKOUT1,
	CPUCL0_SHORTSTOP,
	CPUCL0_SHORTSTOP_DBG,
	CPUCL0_CLKDIVSTEP,
	CPUCL0_CLKDIVSTEP_SMPL_FLT,
	CPUCL0_CLKDIVSTEP_CON,
	CPUCL0_HCHGEN_CLKMUX_CMUREF,
	CPUCL0_HCHGEN_CLKMUX_CPU,
	CPUCL0_HCHGEN_CLKMUX_CPU_SW,
	CLK_CON_MUX_MUX_CLK_CPUCL0_PLL,
	CLK_CON_MUX_MUX_CPUCL0_CMUREF,
	CLK_CON_DIV_DIV_CLK_CLUSTER0_ACLK,
	CLK_CON_DIV_DIV_CLK_CLUSTER0_ATCLK,
	CLK_CON_DIV_DIV_CLK_CLUSTER0_PCLKDBG,
	CLK_CON_DIV_DIV_CLK_CLUSTER0_PERIPHCLK,
	CLK_CON_DIV_DIV_CLK_CPUCL0_CMUREF,
	CLK_CON_DIV_DIV_CLK_CPUCL0_CPU,
	CLK_CON_DIV_DIV_CLK_CPUCL0_DBG_BUS,
	CLK_CON_DIV_DIV_CLK_CPUCL0_DBG_PCLKDBG,
	CLK_CON_DIV_DIV_CLK_CPUCL0_PCLK,
	CLK_CON_GAT_CLK_BLK_CPUCL0_UID_CPUCL0_CMU_CPUCL0_IPCLKPORT_PCLK,
	CLK_CON_GAT_CLK_BLK_CPUCL0_UID_CPUCL0_IPCLKPORT_ATCLK,
	CLK_CON_GAT_CLK_BLK_CPUCL0_UID_CPUCL0_IPCLKPORT_PCLK,
	CLK_CON_GAT_CLK_BLK_CPUCL0_UID_CPUCL0_IPCLKPORT_PERIPHCLK,
	CLK_CON_GAT_CLK_BLK_CPUCL0_UID_CPUCL0_IPCLKPORT_SCLK,
	CLK_CON_GAT_CLK_BLK_CPUCL0_UID_HPM_CPUCL0_IPCLKPORT_HPM_TARGETCLK_C,
	CLK_CON_GAT_CLK_BLK_CPUCL0_UID_RSTNSYNC_CLK_CPUCL0_DBG_ATCLK_IPCLKPORT_CLK,
	CLK_CON_GAT_CLK_BLK_CPUCL0_UID_RSTNSYNC_CLK_CPUCL0_DBG_PCLKDBG_IPCLKPORT_CLK,
	CLK_CON_GAT_CLK_BLK_CPUCL0_UID_RSTNSYNC_CLK_CPUCL0_OSCCLK_IPCLKPORT_CLK,
	CLK_CON_GAT_GATE_CLK_CPUCL0_CPU,
	CLK_CON_GAT_GOUT_BLK_CPUCL0_UID_ADM_APB_G_CLUSTER0_IPCLKPORT_PCLKM,
	CLK_CON_GAT_GOUT_BLK_CPUCL0_UID_APB_ASYNC_P_CSSYS_0_IPCLKPORT_PCLKM,
	CLK_CON_GAT_GOUT_BLK_CPUCL0_UID_BPS_CPUCL0_IPCLKPORT_I_CLK,
	CLK_CON_GAT_GOUT_BLK_CPUCL0_UID_CSSYS_IPCLKPORT_ATCLK,
	CLK_CON_GAT_GOUT_BLK_CPUCL0_UID_CSSYS_IPCLKPORT_PCLKDBG,
	CLK_CON_GAT_GOUT_BLK_CPUCL0_UID_D_TZPC_CPUCL0_IPCLKPORT_PCLK,
	CLK_CON_GAT_GOUT_BLK_CPUCL0_UID_HPM_APBIF_CPUCL0_IPCLKPORT_PCLK,
	CLK_CON_GAT_GOUT_BLK_CPUCL0_UID_LHM_ATB_T0_CLUSTER0_IPCLKPORT_I_CLK,
	CLK_CON_GAT_GOUT_BLK_CPUCL0_UID_LHM_ATB_T0_CLUSTER2_IPCLKPORT_I_CLK,
	CLK_CON_GAT_GOUT_BLK_CPUCL0_UID_LHM_ATB_T1_CLUSTER0_IPCLKPORT_I_CLK,
	CLK_CON_GAT_GOUT_BLK_CPUCL0_UID_LHM_ATB_T1_CLUSTER2_IPCLKPORT_I_CLK,
	CLK_CON_GAT_GOUT_BLK_CPUCL0_UID_LHM_ATB_T2_CLUSTER0_IPCLKPORT_I_CLK,
	CLK_CON_GAT_GOUT_BLK_CPUCL0_UID_LHM_ATB_T3_CLUSTER0_IPCLKPORT_I_CLK,
	CLK_CON_GAT_GOUT_BLK_CPUCL0_UID_LHM_ATB_T4_CLUSTER0_IPCLKPORT_I_CLK,
	CLK_CON_GAT_GOUT_BLK_CPUCL0_UID_LHM_ATB_T5_CLUSTER0_IPCLKPORT_I_CLK,
	CLK_CON_GAT_GOUT_BLK_CPUCL0_UID_LHM_ATB_T_BDU_IPCLKPORT_I_CLK,
	CLK_CON_GAT_GOUT_BLK_CPUCL0_UID_LHM_AXI_G_DBGCORE_IPCLKPORT_I_CLK,
	CLK_CON_GAT_GOUT_BLK_CPUCL0_UID_LHM_AXI_G_INT_CSSYS_IPCLKPORT_I_CLK,
	CLK_CON_GAT_GOUT_BLK_CPUCL0_UID_LHM_AXI_G_INT_DBGCORE_IPCLKPORT_I_CLK,
	CLK_CON_GAT_GOUT_BLK_CPUCL0_UID_LHM_AXI_G_INT_ETR_IPCLKPORT_I_CLK,
	CLK_CON_GAT_GOUT_BLK_CPUCL0_UID_LHM_AXI_G_INT_STM_IPCLKPORT_I_CLK,
	CLK_CON_GAT_GOUT_BLK_CPUCL0_UID_LHM_AXI_P_CPUCL0_IPCLKPORT_I_CLK,
	CLK_CON_GAT_GOUT_BLK_CPUCL0_UID_LHS_ACE_D0_CLUSTER0_IPCLKPORT_I_CLK,
	CLK_CON_GAT_GOUT_BLK_CPUCL0_UID_LHS_ACE_D1_CLUSTER0_IPCLKPORT_I_CLK,
	CLK_CON_GAT_GOUT_BLK_CPUCL0_UID_LHS_ATB_T0_CLUSTER0_IPCLKPORT_I_CLK,
	CLK_CON_GAT_GOUT_BLK_CPUCL0_UID_LHS_ATB_T1_CLUSTER0_IPCLKPORT_I_CLK,
	CLK_CON_GAT_GOUT_BLK_CPUCL0_UID_LHS_ATB_T2_CLUSTER0_IPCLKPORT_I_CLK,
	CLK_CON_GAT_GOUT_BLK_CPUCL0_UID_LHS_ATB_T3_CLUSTER0_IPCLKPORT_I_CLK,
	CLK_CON_GAT_GOUT_BLK_CPUCL0_UID_LHS_ATB_T4_CLUSTER0_IPCLKPORT_I_CLK,
	CLK_CON_GAT_GOUT_BLK_CPUCL0_UID_LHS_ATB_T5_CLUSTER0_IPCLKPORT_I_CLK,
	CLK_CON_GAT_GOUT_BLK_CPUCL0_UID_LHS_AXI_G_CSSYS_IPCLKPORT_I_CLK,
	CLK_CON_GAT_GOUT_BLK_CPUCL0_UID_LHS_AXI_G_INT_CSSYS_IPCLKPORT_I_CLK,
	CLK_CON_GAT_GOUT_BLK_CPUCL0_UID_LHS_AXI_G_INT_DBGCORE_IPCLKPORT_I_CLK,
	CLK_CON_GAT_GOUT_BLK_CPUCL0_UID_LHS_AXI_G_INT_ETR_IPCLKPORT_I_CLK,
	CLK_CON_GAT_GOUT_BLK_CPUCL0_UID_LHS_AXI_G_INT_STM_IPCLKPORT_I_CLK,
	CLK_CON_GAT_GOUT_BLK_CPUCL0_UID_RSTNSYNC_CLK_CLUSTER0_ACLK_IPCLKPORT_CLK,
	CLK_CON_GAT_GOUT_BLK_CPUCL0_UID_RSTNSYNC_CLK_CLUSTER0_ATCLK_IPCLKPORT_CLK,
	CLK_CON_GAT_GOUT_BLK_CPUCL0_UID_RSTNSYNC_CLK_CLUSTER0_PCLKDBG_IPCLKPORT_CLK,
	CLK_CON_GAT_GOUT_BLK_CPUCL0_UID_RSTNSYNC_CLK_CPUCL0_DBG_BUS_IPCLKPORT_CLK,
	CLK_CON_GAT_GOUT_BLK_CPUCL0_UID_RSTNSYNC_CLK_CPUCL0_PCLK_IPCLKPORT_CLK,
	CLK_CON_GAT_GOUT_BLK_CPUCL0_UID_SECJTAG_IPCLKPORT_I_CLK,
	CLK_CON_GAT_GOUT_BLK_CPUCL0_UID_SYSREG_CPUCL0_IPCLKPORT_PCLK,
	CLK_CON_GAT_GOUT_BLK_CPUCL0_UID_TREX_CPUCL0_IPCLKPORT_CLK,
	CLK_CON_GAT_GOUT_BLK_CPUCL0_UID_TREX_CPUCL0_IPCLKPORT_PCLK,
	CLK_CON_GAT_GOUT_BLK_CPUCL0_UID_XIU_DP_CSSYS_IPCLKPORT_ACLK,
	CLK_CON_GAT_GOUT_BLK_CPUCL0_UID_XIU_P_CPUCL0_IPCLKPORT_ACLK,
	DMYQCH_CON_ADM_APB_G_CLUSTER0_QCH,
	DMYQCH_CON_CMU_CPUCL0_CMUREF_QCH,
	DMYQCH_CON_CPUCL0_QCH_PERIPHCLK,
	QCH_CON_BPS_CPUCL0_QCH,
	QCH_CON_CMU_CPUCL0_SHORTSTOP_QCH,
	QCH_CON_CPUCL0_CMU_CPUCL0_QCH,
	QCH_CON_CPUCL0_QCH_ATCLK,
	QCH_CON_CPUCL0_QCH_DBG_PD,
	QCH_CON_CPUCL0_QCH_GIC,
	QCH_CON_CPUCL0_QCH_PCLK,
	QCH_CON_CPUCL0_QCH_PDBGCLK,
	QCH_CON_CPUCL0_QCH_SCLK,
	QCH_CON_CSSYS_QCH,
	QCH_CON_D_TZPC_CPUCL0_QCH,
	QCH_CON_HPM_APBIF_CPUCL0_QCH,
	QCH_CON_LHM_ATB_T0_CLUSTER0_QCH,
	QCH_CON_LHM_ATB_T0_CLUSTER2_QCH,
	QCH_CON_LHM_ATB_T1_CLUSTER0_QCH,
	QCH_CON_LHM_ATB_T1_CLUSTER2_QCH,
	QCH_CON_LHM_ATB_T2_CLUSTER0_QCH,
	QCH_CON_LHM_ATB_T3_CLUSTER0_QCH,
	QCH_CON_LHM_ATB_T4_CLUSTER0_QCH,
	QCH_CON_LHM_ATB_T5_CLUSTER0_QCH,
	QCH_CON_LHM_ATB_T_BDU_QCH,
	QCH_CON_LHM_AXI_G_DBGCORE_QCH,
	QCH_CON_LHM_AXI_G_INT_CSSYS_QCH,
	QCH_CON_LHM_AXI_G_INT_DBGCORE_QCH,
	QCH_CON_LHM_AXI_G_INT_ETR_QCH,
	QCH_CON_LHM_AXI_G_INT_STM_QCH,
	QCH_CON_LHM_AXI_P_CPUCL0_QCH,
	QCH_CON_LHS_ACE_D0_CLUSTER0_QCH,
	QCH_CON_LHS_ACE_D1_CLUSTER0_QCH,
	QCH_CON_LHS_ATB_T0_CLUSTER0_QCH,
	QCH_CON_LHS_ATB_T1_CLUSTER0_QCH,
	QCH_CON_LHS_ATB_T2_CLUSTER0_QCH,
	QCH_CON_LHS_ATB_T3_CLUSTER0_QCH,
	QCH_CON_LHS_ATB_T4_CLUSTER0_QCH,
	QCH_CON_LHS_ATB_T5_CLUSTER0_QCH,
	QCH_CON_LHS_AXI_G_CSSYS_QCH,
	QCH_CON_LHS_AXI_G_INT_CSSYS_QCH,
	QCH_CON_LHS_AXI_G_INT_DBGCORE_QCH,
	QCH_CON_LHS_AXI_G_INT_ETR_QCH,
	QCH_CON_LHS_AXI_G_INT_STM_QCH,
	QCH_CON_SECJTAG_QCH,
	QCH_CON_SYSREG_CPUCL0_QCH,
	QCH_CON_TREX_CPUCL0_QCH,
};

/* Parent clock list for CMU_CPUCL0 muxes */
PNAME(mout_clk_cpucl0_pll_p)		= { "fout_cpucl0_pll",
					    "mout_cpucl0_switch_user",
					    "oscclk", "oscclk" };
PNAME(mout_cpucl0_cmuref_p)		= { "oscclk",
					    "dout_cmu_cmu_boost_cpu" };
PNAME(mout_cpucl0_switch_user_p)	= { "oscclk",
					    "dout_cmu_cpucl0_switch" };
PNAME(mout_cpucl0_dbg_bus_user_p)	= { "oscclk",
					    "dout_cmu_cpucl0_dbg_bus" };

static const struct samsung_pll_clock cpucl0_pll_clks[] __initconst = {
	PLL(pll_0717x, CLK_FOUT_CPUCL0_PLL, "fout_cpucl0_pll", "oscclk",
	    PLL_LOCKTIME_PLL_CPUCL0, PLL_CON3_PLL_CPUCL0, NULL),
};

static const struct samsung_mux_clock cpucl0_mux_clks[] __initconst = {
	MUX(CLK_MOUT_CPUCL0_DBG_BUS_USER, "mout_cpucl0_dbg_bus_user",
	    mout_cpucl0_dbg_bus_user_p,
	    PLL_CON0_MUX_CLKCMU_CPUCL0_DBG_BUS_USER, 4, 1),
	MUX(CLK_MOUT_CPUCL0_SWITCH_USER, "mout_cpucl0_switch_user",
	    mout_cpucl0_switch_user_p,
	    PLL_CON0_MUX_CLKCMU_CPUCL0_SWITCH_USER, 4, 1),
	MUX(CLK_MOUT_CLK_CPUCL0_PLL, "mout_clk_cpucl0_pll",
	    mout_clk_cpucl0_pll_p, CLK_CON_MUX_MUX_CLK_CPUCL0_PLL, 0, 2),
	MUX(CLK_MOUT_CPUCL0_CMUREF, "mout_cpucl0_cmuref",
	    mout_cpucl0_cmuref_p, CLK_CON_MUX_MUX_CPUCL0_CMUREF, 0, 1),
};

static const struct samsung_div_clock cpucl0_div_clks[] __initconst = {
	DIV(CLK_DOUT_CLUSTER0_ACLK, "dout_cluster0_aclk", "gout_cpucl0_cpu",
	    CLK_CON_DIV_DIV_CLK_CLUSTER0_ACLK, 0, 4),
	DIV(CLK_DOUT_CLUSTER0_ATCLK, "dout_cluster0_atclk", "gout_cpucl0_cpu",
	    CLK_CON_DIV_DIV_CLK_CLUSTER0_ATCLK, 0, 4),
	DIV(CLK_DOUT_CLUSTER0_PCLKDBG, "dout_cluster0_pclkdbg",
	    "gout_cpucl0_cpu", CLK_CON_DIV_DIV_CLK_CLUSTER0_PCLKDBG, 0, 4),
	DIV(CLK_DOUT_CLUSTER0_PERIPHCLK, "dout_cluster0_periphclk",
	    "gout_cpucl0_cpu", CLK_CON_DIV_DIV_CLK_CLUSTER0_PERIPHCLK, 0, 4),
	DIV(CLK_DOUT_CPUCL0_CMUREF, "dout_cpucl0_cmuref", "dout_cpucl0_cpu",
	    CLK_CON_DIV_DIV_CLK_CPUCL0_CMUREF, 0, 3),
	DIV(CLK_DOUT_CPUCL0_DBG_BUS, "dout_cpucl0_dbg_bus",
	    "mout_cpucl0_dbg_bus_user",
	    CLK_CON_DIV_DIV_CLK_CPUCL0_DBG_BUS, 0, 3),
	DIV(CLK_DOUT_CPUCL0_DBG_PCLKDBG, "dout_cpucl0_dbg_pclkdbg",
	    "mout_cpucl0_dbg_bus_user",
	    CLK_CON_DIV_DIV_CLK_CPUCL0_DBG_PCLKDBG, 0, 3),
	DIV(CLK_DOUT_CPUCL0_PCLK, "dout_cpucl0_pclk", "dout_cpucl0_cpu",
	    CLK_CON_DIV_DIV_CLK_CPUCL0_PCLK, 0, 4),
};

static const struct samsung_fixed_factor_clock cpucl0_ffactor_clks[] __initconst = {
	FFACTOR(CLK_DOUT_CPUCL0_CPU, "dout_cpucl0_cpu", "mout_clk_cpucl0_pll",
		1, 1, 0),
};

static const struct samsung_gate_clock cpucl0_gate_clks[] __initconst = {
	GATE(CLK_GOUT_CPUCL0_CMU_CPUCL0_PCLK,
	     "gout_cpucl0_cmu_cpucl0_pclk", "dout_cpucl0_pclk",
	     CLK_CON_GAT_CLK_BLK_CPUCL0_UID_CPUCL0_CMU_CPUCL0_IPCLKPORT_PCLK,
	     21, 0, 0),
	GATE(CLK_GOUT_CPUCL0_ATCLK, "gout_cpucl0_atclk",
	     "dout_cluster0_atclk",
	     CLK_CON_GAT_CLK_BLK_CPUCL0_UID_CPUCL0_IPCLKPORT_ATCLK,
	     21, 0, 0),
	GATE(CLK_GOUT_CPUCL0_PCLK, "gout_cpucl0_pclk", "dout_cluster0_pclkdbg",
	     CLK_CON_GAT_CLK_BLK_CPUCL0_UID_CPUCL0_IPCLKPORT_PCLK,
	     21, 0, 0),
	GATE(CLK_GOUT_CPUCL0_PERIPHCLK, "gout_cpucl0_periphclk",
	     "dout_cluster0_periphclk",
	     CLK_CON_GAT_CLK_BLK_CPUCL0_UID_CPUCL0_IPCLKPORT_PERIPHCLK,
	     21, 0, 0),
	GATE(CLK_GOUT_CPUCL0_SCLK, "gout_cpucl0_sclk", "gout_cpucl0_cpu",
	     CLK_CON_GAT_CLK_BLK_CPUCL0_UID_CPUCL0_IPCLKPORT_SCLK,
	     21, 0, 0),
	GATE(CLK_GOUT_CPUCL0_HPM_TARGETCLK_C, "gout_cpucl0_hpm_targetclk_c",
	     "gout_cmu_hpm",
	     CLK_CON_GAT_CLK_BLK_CPUCL0_UID_HPM_CPUCL0_IPCLKPORT_HPM_TARGETCLK_C,
	     21, 0, 0),
	GATE(CLK_GOUT_CPUCL0_RSTNSYNC_DBG_ATCLK,
	     "gout_cpucl0_rstnsync_dbg_atclk", "mout_cpucl0_dbg_bus_user",
	     CLK_CON_GAT_CLK_BLK_CPUCL0_UID_RSTNSYNC_CLK_CPUCL0_DBG_ATCLK_IPCLKPORT_CLK,
	     21, 0, 0),
	GATE(CLK_GOUT_CPUCL0_RSTNSYNC_DBG_PCLKDBG,
	     "gout_cpucl0_rstnsync_dbg_pclkdbg", "dout_cpucl0_dbg_pclkdbg",
	     CLK_CON_GAT_CLK_BLK_CPUCL0_UID_RSTNSYNC_CLK_CPUCL0_DBG_PCLKDBG_IPCLKPORT_CLK,
	     21, 0, 0),
	GATE(CLK_GOUT_CPUCL0_RSTNSYNC_OSCCLK,
	     "gout_cpucl0_rstnsync_oscclk", "oscclk",
	     CLK_CON_GAT_CLK_BLK_CPUCL0_UID_RSTNSYNC_CLK_CPUCL0_OSCCLK_IPCLKPORT_CLK,
	     21, 0, 0),
	GATE(CLK_GOUT_CPUCL0_CPU, "gout_cpucl0_cpu", "dout_cpucl0_cpu",
	     CLK_CON_GAT_GATE_CLK_CPUCL0_CPU, 21, 0, 0),
	GATE(CLK_GOUT_CPUCL0_ADM_APB_G_CLUSTER0_PCLKM,
	     "gout_cpucl0_adm_apb_g_cluster0_pclkm", "dout_cluster0_pclkdbg",
	     CLK_CON_GAT_GOUT_BLK_CPUCL0_UID_ADM_APB_G_CLUSTER0_IPCLKPORT_PCLKM,
	     21, 0, 0),
	GATE(CLK_GOUT_CPUCL0_APB_ASYNC_P_CSSYS_0_PCLKM,
	     "gout_cpucl0_apb_async_p_cssys_0_pclkm", "dout_cpucl0_dbg_pclkdbg",
	     CLK_CON_GAT_GOUT_BLK_CPUCL0_UID_APB_ASYNC_P_CSSYS_0_IPCLKPORT_PCLKM,
	     21, 0, 0),
	GATE(CLK_GOUT_CPUCL0_BPS_CLK, "gout_cpucl0_bps_clk",
	     "dout_cpucl0_pclk",
	     CLK_CON_GAT_GOUT_BLK_CPUCL0_UID_BPS_CPUCL0_IPCLKPORT_I_CLK,
	     21, 0, 0),
	GATE(CLK_GOUT_CPUCL0_CSSYS_ATCLK, "gout_cpucl0_cssys_atclk",
	     "mout_cpucl0_dbg_bus_user",
	     CLK_CON_GAT_GOUT_BLK_CPUCL0_UID_CSSYS_IPCLKPORT_ATCLK,
	     21, 0, 0),
	GATE(CLK_GOUT_CPUCL0_CSSYS_PCLKDBG, "gout_cpucl0_cssys_pclkdbg",
	     "dout_cpucl0_dbg_pclkdbg",
	     CLK_CON_GAT_GOUT_BLK_CPUCL0_UID_CSSYS_IPCLKPORT_PCLKDBG,
	     21, 0, 0),
	GATE(CLK_GOUT_CPUCL0_D_TZPC_PCLK, "gout_cpucl0_d_tzpc_pclk",
	     "dout_cpucl0_pclk",
	     CLK_CON_GAT_GOUT_BLK_CPUCL0_UID_D_TZPC_CPUCL0_IPCLKPORT_PCLK,
	     21, 0, 0),
	GATE(CLK_GOUT_CPUCL0_HPM_APBIF_PCLK, "gout_cpucl0_hpm_apbif_pclk",
	     "dout_cpucl0_pclk",
	     CLK_CON_GAT_GOUT_BLK_CPUCL0_UID_HPM_APBIF_CPUCL0_IPCLKPORT_PCLK,
	     21, 0, 0),
	GATE(CLK_GOUT_CPUCL0_LHM_ATB_T0_CLUSTER0_CLK,
	     "gout_cpucl0_lhm_atb_t0_cluster0_clk", "mout_cpucl0_dbg_bus_user",
	     CLK_CON_GAT_GOUT_BLK_CPUCL0_UID_LHM_ATB_T0_CLUSTER0_IPCLKPORT_I_CLK,
	     21, 0, 0),
	GATE(CLK_GOUT_CPUCL0_LHM_ATB_T0_CLUSTER2_CLK,
	     "gout_cpucl0_lhm_atb_t0_cluster2_clk", "mout_cpucl0_dbg_bus_user",
	     CLK_CON_GAT_GOUT_BLK_CPUCL0_UID_LHM_ATB_T0_CLUSTER2_IPCLKPORT_I_CLK,
	     21, 0, 0),
	GATE(CLK_GOUT_CPUCL0_LHM_ATB_T1_CLUSTER0_CLK,
	     "gout_cpucl0_lhm_atb_t1_cluster0_clk", "mout_cpucl0_dbg_bus_user",
	     CLK_CON_GAT_GOUT_BLK_CPUCL0_UID_LHM_ATB_T1_CLUSTER0_IPCLKPORT_I_CLK,
	     21, 0, 0),
	GATE(CLK_GOUT_CPUCL0_LHM_ATB_T1_CLUSTER2_CLK,
	     "gout_cpucl0_lhm_atb_t1_cluster2_clk", "mout_cpucl0_dbg_bus_user",
	     CLK_CON_GAT_GOUT_BLK_CPUCL0_UID_LHM_ATB_T1_CLUSTER2_IPCLKPORT_I_CLK,
	     21, 0, 0),
	GATE(CLK_GOUT_CPUCL0_LHM_ATB_T2_CLUSTER0_CLK,
	     "gout_cpucl0_lhm_atb_t2_cluster0_clk", "mout_cpucl0_dbg_bus_user",
	     CLK_CON_GAT_GOUT_BLK_CPUCL0_UID_LHM_ATB_T2_CLUSTER0_IPCLKPORT_I_CLK,
	     21, 0, 0),
	GATE(CLK_GOUT_CPUCL0_LHM_ATB_T3_CLUSTER0_CLK,
	     "gout_cpucl0_lhm_atb_t3_cluster0_clk", "mout_cpucl0_dbg_bus_user",
	     CLK_CON_GAT_GOUT_BLK_CPUCL0_UID_LHM_ATB_T3_CLUSTER0_IPCLKPORT_I_CLK,
	     21, 0, 0),
	GATE(CLK_GOUT_CPUCL0_LHM_ATB_T4_CLUSTER0_CLK,
	     "gout_cpucl0_lhm_atb_t4_cluster0_clk", "mout_cpucl0_dbg_bus_user",
	     CLK_CON_GAT_GOUT_BLK_CPUCL0_UID_LHM_ATB_T4_CLUSTER0_IPCLKPORT_I_CLK,
	     21, 0, 0),
	GATE(CLK_GOUT_CPUCL0_LHM_ATB_T5_CLUSTER0_CLK,
	     "gout_cpucl0_lhm_atb_t5_cluster0_clk", "mout_cpucl0_dbg_bus_user",
	     CLK_CON_GAT_GOUT_BLK_CPUCL0_UID_LHM_ATB_T5_CLUSTER0_IPCLKPORT_I_CLK,
	     21, 0, 0),
	GATE(CLK_GOUT_CPUCL0_LHM_ATB_T_BDU_CLK,
	     "gout_cpucl0_lhm_atb_t_bdu_clk", "mout_cpucl0_dbg_bus_user",
	     CLK_CON_GAT_GOUT_BLK_CPUCL0_UID_LHM_ATB_T_BDU_IPCLKPORT_I_CLK,
	     21, 0, 0),
	GATE(CLK_GOUT_CPUCL0_LHM_AXI_G_DBGCORE_CLK,
	     "gout_cpucl0_lhm_axi_g_dbgcore_clk", "dout_cpucl0_dbg_bus",
	     CLK_CON_GAT_GOUT_BLK_CPUCL0_UID_LHM_AXI_G_DBGCORE_IPCLKPORT_I_CLK,
	     21, 0, 0),
	GATE(CLK_GOUT_CPUCL0_LHM_AXI_G_INT_CSSYS_CLK,
	     "gout_cpucl0_lhm_axi_g_int_cssys_clk", "dout_cpucl0_dbg_bus",
	     CLK_CON_GAT_GOUT_BLK_CPUCL0_UID_LHM_AXI_G_INT_CSSYS_IPCLKPORT_I_CLK,
	     21, 0, 0),
	GATE(CLK_GOUT_CPUCL0_LHM_AXI_G_INT_DBGCORE_CLK,
	     "gout_cpucl0_lhm_axi_g_int_dbgcore_clk", "dout_cpucl0_pclk",
	     CLK_CON_GAT_GOUT_BLK_CPUCL0_UID_LHM_AXI_G_INT_DBGCORE_IPCLKPORT_I_CLK,
	     21, 0, 0),
	GATE(CLK_GOUT_CPUCL0_LHM_AXI_G_INT_ETR_CLK,
	     "gout_cpucl0_lhm_axi_g_int_etr_clk", "dout_cpucl0_dbg_bus",
	     CLK_CON_GAT_GOUT_BLK_CPUCL0_UID_LHM_AXI_G_INT_ETR_IPCLKPORT_I_CLK,
	     21, 0, 0),
	GATE(CLK_GOUT_CPUCL0_LHM_AXI_G_INT_STM_CLK,
	     "gout_cpucl0_lhm_axi_g_int_stm_clk", "mout_cpucl0_dbg_bus_user",
	     CLK_CON_GAT_GOUT_BLK_CPUCL0_UID_LHM_AXI_G_INT_STM_IPCLKPORT_I_CLK,
	     21, 0, 0),
	GATE(CLK_GOUT_CPUCL0_LHM_AXI_P_CLK, "gout_cpucl0_lhm_axi_p_clk",
	     "dout_cpucl0_pclk",
	     CLK_CON_GAT_GOUT_BLK_CPUCL0_UID_LHM_AXI_P_CPUCL0_IPCLKPORT_I_CLK,
	     21, 0, 0),
	GATE(CLK_GOUT_CPUCL0_LHS_ACE_D0_CLUSTER0_CLK,
	     "gout_cpucl0_lhs_ace_d0_cluster0_clk", "dout_cluster0_aclk",
	     CLK_CON_GAT_GOUT_BLK_CPUCL0_UID_LHS_ACE_D0_CLUSTER0_IPCLKPORT_I_CLK,
	     21, 0, 0),
	GATE(CLK_GOUT_CPUCL0_LHS_ACE_D1_CLUSTER0_CLK,
	     "gout_cpucl0_lhs_ace_d1_cluster0_clk", "dout_cluster0_aclk",
	     CLK_CON_GAT_GOUT_BLK_CPUCL0_UID_LHS_ACE_D1_CLUSTER0_IPCLKPORT_I_CLK,
	     21, 0, 0),
	GATE(CLK_GOUT_CPUCL0_LHS_ATB_T0_CLUSTER0_CLK,
	     "gout_cpucl0_lhs_atb_t0_cluster0_clk", "dout_cluster0_atclk",
	     CLK_CON_GAT_GOUT_BLK_CPUCL0_UID_LHS_ATB_T0_CLUSTER0_IPCLKPORT_I_CLK,
	     21, 0, 0),
	GATE(CLK_GOUT_CPUCL0_LHS_ATB_T1_CLUSTER0_CLK,
	     "gout_cpucl0_lhs_atb_t1_cluster0_clk", "dout_cluster0_atclk",
	     CLK_CON_GAT_GOUT_BLK_CPUCL0_UID_LHS_ATB_T1_CLUSTER0_IPCLKPORT_I_CLK,
	     21, 0, 0),
	GATE(CLK_GOUT_CPUCL0_LHS_ATB_T2_CLUSTER0_CLK,
	     "gout_cpucl0_lhs_atb_t2_cluster0_clk", "dout_cluster0_atclk",
	     CLK_CON_GAT_GOUT_BLK_CPUCL0_UID_LHS_ATB_T2_CLUSTER0_IPCLKPORT_I_CLK,
	     21, 0, 0),
	GATE(CLK_GOUT_CPUCL0_LHS_ATB_T3_CLUSTER0_CLK,
	     "gout_cpucl0_lhs_atb_t3_cluster0_clk", "dout_cluster0_atclk",
	     CLK_CON_GAT_GOUT_BLK_CPUCL0_UID_LHS_ATB_T3_CLUSTER0_IPCLKPORT_I_CLK,
	     21, 0, 0),
	GATE(CLK_GOUT_CPUCL0_LHS_ATB_T4_CLUSTER0_CLK,
	     "gout_cpucl0_lhs_atb_t4_cluster0_clk", "dout_cluster0_atclk",
	     CLK_CON_GAT_GOUT_BLK_CPUCL0_UID_LHS_ATB_T4_CLUSTER0_IPCLKPORT_I_CLK,
	     21, 0, 0),
	GATE(CLK_GOUT_CPUCL0_LHS_ATB_T5_CLUSTER0_CLK,
	     "gout_cpucl0_lhs_atb_t5_cluster0_clk", "dout_cluster0_atclk",
	     CLK_CON_GAT_GOUT_BLK_CPUCL0_UID_LHS_ATB_T5_CLUSTER0_IPCLKPORT_I_CLK,
	     21, 0, 0),
	GATE(CLK_GOUT_CPUCL0_LHS_AXI_G_CSSYS_CLK,
	     "gout_cpucl0_lhs_axi_g_cssys_clk", "dout_cpucl0_dbg_bus",
	     CLK_CON_GAT_GOUT_BLK_CPUCL0_UID_LHS_AXI_G_CSSYS_IPCLKPORT_I_CLK,
	     21, 0, 0),
	GATE(CLK_GOUT_CPUCL0_LHS_AXI_G_INT_CSSYS_CLK,
	     "gout_cpucl0_lhs_axi_g_int_cssys_clk", "dout_cpucl0_dbg_pclkdbg",
	     CLK_CON_GAT_GOUT_BLK_CPUCL0_UID_LHS_AXI_G_INT_CSSYS_IPCLKPORT_I_CLK,
	     21, 0, 0),
	GATE(CLK_GOUT_CPUCL0_LHS_AXI_G_INT_DBGCORE_CLK,
	     "gout_cpucl0_lhs_axi_g_int_dbgcore_clk", "dout_cpucl0_dbg_bus",
	     CLK_CON_GAT_GOUT_BLK_CPUCL0_UID_LHS_AXI_G_INT_DBGCORE_IPCLKPORT_I_CLK,
	     21, 0, 0),
	GATE(CLK_GOUT_CPUCL0_LHS_AXI_G_INT_ETR_CLK,
	     "gout_cpucl0_lhs_axi_g_int_etr_clk", "mout_cpucl0_dbg_bus_user",
	     CLK_CON_GAT_GOUT_BLK_CPUCL0_UID_LHS_AXI_G_INT_ETR_IPCLKPORT_I_CLK,
	     21, 0, 0),
	GATE(CLK_GOUT_CPUCL0_LHS_AXI_G_INT_STM_CLK,
	     "gout_cpucl0_lhs_axi_g_int_stm_clk", "dout_cpucl0_dbg_bus",
	     CLK_CON_GAT_GOUT_BLK_CPUCL0_UID_LHS_AXI_G_INT_STM_IPCLKPORT_I_CLK,
	     21, 0, 0),
	GATE(CLK_GOUT_CPUCL0_RSTNSYNC_CLUSTER0_ACLK,
	     "gout_cpucl0_rstnsync_cluster0_aclk", "dout_cluster0_aclk",
	     CLK_CON_GAT_GOUT_BLK_CPUCL0_UID_RSTNSYNC_CLK_CLUSTER0_ACLK_IPCLKPORT_CLK,
	     21, 0, 0),
	GATE(CLK_GOUT_CPUCL0_RSTNSYNC_CLUSTER0_ATCLK,
	     "gout_cpucl0_rstnsync_cluster0_atclk", "dout_cluster0_atclk",
	     CLK_CON_GAT_GOUT_BLK_CPUCL0_UID_RSTNSYNC_CLK_CLUSTER0_ATCLK_IPCLKPORT_CLK,
	     21, 0, 0),
	GATE(CLK_GOUT_CPUCL0_RSTNSYNC_CLUSTER0_PCLKDBG,
	     "gout_cpucl0_rstnsync_cluster0_pclkdbg", "dout_cluster0_pclkdbg",
	     CLK_CON_GAT_GOUT_BLK_CPUCL0_UID_RSTNSYNC_CLK_CLUSTER0_PCLKDBG_IPCLKPORT_CLK,
	     21, 0, 0),
	GATE(CLK_GOUT_CPUCL0_RSTNSYNC_DBG_BUS,
	     "gout_cpucl0_rstnsync_dbg_bus", "dout_cpucl0_dbg_bus",
	     CLK_CON_GAT_GOUT_BLK_CPUCL0_UID_RSTNSYNC_CLK_CPUCL0_DBG_BUS_IPCLKPORT_CLK,
	     21, 0, 0),
	GATE(CLK_GOUT_CPUCL0_RSTNSYNC_PCLK, "gout_cpucl0_rstnsync_pclk",
	     "dout_cpucl0_pclk",
	     CLK_CON_GAT_GOUT_BLK_CPUCL0_UID_RSTNSYNC_CLK_CPUCL0_PCLK_IPCLKPORT_CLK,
	     21, 0, 0),
	GATE(CLK_GOUT_CPUCL0_SECJTAG_CLK, "gout_cpucl0_secjtag_clk",
	     "dout_cpucl0_dbg_pclkdbg",
	     CLK_CON_GAT_GOUT_BLK_CPUCL0_UID_SECJTAG_IPCLKPORT_I_CLK,
	     21, 0, 0),
	GATE(CLK_GOUT_CPUCL0_SYSREG_PCLK, "gout_cpucl0_sysreg_pclk",
	     "dout_cpucl0_pclk",
	     CLK_CON_GAT_GOUT_BLK_CPUCL0_UID_SYSREG_CPUCL0_IPCLKPORT_PCLK,
	     21, 0, 0),
	GATE(CLK_GOUT_CPUCL0_TREX_CLK, "gout_cpucl0_trex_clk",
	     "dout_cpucl0_dbg_bus",
	     CLK_CON_GAT_GOUT_BLK_CPUCL0_UID_TREX_CPUCL0_IPCLKPORT_CLK,
	     21, 0, 0),
	GATE(CLK_GOUT_CPUCL0_TREX_PCLK, "gout_cpucl0_trex_pclk",
	     "dout_cpucl0_pclk",
	     CLK_CON_GAT_GOUT_BLK_CPUCL0_UID_TREX_CPUCL0_IPCLKPORT_PCLK,
	     21, 0, 0),
	GATE(CLK_GOUT_CPUCL0_XIU_DP_CSSYS_ACLK,
	     "gout_cpucl0_xiu_dp_cssys_aclk", "dout_cpucl0_dbg_bus",
	     CLK_CON_GAT_GOUT_BLK_CPUCL0_UID_XIU_DP_CSSYS_IPCLKPORT_ACLK,
	     21, 0, 0),
	GATE(CLK_GOUT_CPUCL0_XIU_P_ACLK, "gout_cpucl0_xiu_p_aclk",
	     "dout_cpucl0_pclk",
	     CLK_CON_GAT_GOUT_BLK_CPUCL0_UID_XIU_P_CPUCL0_IPCLKPORT_ACLK,
	     21, 0, 0),
};

static const unsigned long dcrg_int_memclk_sysreg[] __initconst = {
	EXYNOS990_DRCG_EN_OFFSET,
	EXYNOS990_DRCG_EN_INT_OFFSET,
	EXYNOS990_MEMCLK_OFFSET,
};

static const struct samsung_cmu_info cpucl0_cmu_info __initconst = {
	.pll_clks		= cpucl0_pll_clks,
	.nr_pll_clks		= ARRAY_SIZE(cpucl0_pll_clks),
	.mux_clks		= cpucl0_mux_clks,
	.nr_mux_clks		= ARRAY_SIZE(cpucl0_mux_clks),
	.div_clks		= cpucl0_div_clks,
	.nr_div_clks		= ARRAY_SIZE(cpucl0_div_clks),
	.fixed_factor_clks	= cpucl0_ffactor_clks,
	.nr_fixed_factor_clks	= ARRAY_SIZE(cpucl0_ffactor_clks),
	.gate_clks		= cpucl0_gate_clks,
	.nr_gate_clks		= ARRAY_SIZE(cpucl0_gate_clks),
	.nr_clk_ids		= CLKS_NR_CPUCL0,
	.clk_regs		= cpucl0_clk_regs,
	.nr_clk_regs		= ARRAY_SIZE(cpucl0_clk_regs),
	.sysreg_clk_regs        = dcrg_int_memclk_sysreg,
	.nr_sysreg_clk_regs     = ARRAY_SIZE(dcrg_int_memclk_sysreg),
	.clk_name		= "switch",
	.auto_clock_gate	= true,
	.gate_dbg_offset	= EXYNOS990_GATE_DBG_OFFSET,
	.drcg_offset		= EXYNOS990_DRCG_EN_OFFSET,
	.drcg_int_offset	= EXYNOS990_DRCG_EN_INT_OFFSET,
	.memclk_offset		= EXYNOS990_MEMCLK_OFFSET,
};

/* ---- CMU_CPUCL1 ------------------------------------------------------------ */

/* Register Offset definitions for CMU_CPUCL1 (0x1d030000) */
#define PLL_LOCKTIME_PLL_CPUCL1								0x0000
#define PLL_CON3_PLL_CPUCL1								0x010c
#define PLL_CON0_MUX_CLKCMU_CPUCL1_SWITCH_USER						0x0600
#define PLL_CON1_MUX_CLKCMU_CPUCL1_SWITCH_USER						0x0604
#define CPUCL1_CMU_CPUCL1_CONTROLLER_OPTION						0x0800
#define CLKOUT_CON_BLK_CPUCL1_CMU_CPUCL1_CLKOUT0					0x0810
#define CLKOUT_CON_BLK_CPUCL1_CMU_CPUCL1_CLKOUT1					0x0814
#define CPUCL1_SHORTSTOP								0x0820
#define CPUCL1_CLKDIVSTEP								0x0830
#define CPUCL1_CLKDIVSTEP_SMPL_FLT							0x0834
#define CPUCL1_CLKDIVSTEP_CON								0x0838
#define CPUCL1_HCHGEN_CLKMUX_CMUREF							0x0840
#define CPUCL1_HCHGEN_CLKMUX_CPU							0x0844
#define CPUCL1_HCHGEN_CLKMUX_CPU_SW							0x0848
#define CLK_CON_MUX_MUX_CLK_CPUCL1_PLL							0x1000
#define CLK_CON_MUX_MUX_CPUCL1_CMUREF							0x1004
#define CLK_CON_DIV_DIV_CLK_CPUCL1_CMUREF						0x1800
#define CLK_CON_DIV_DIV_CLK_CPUCL1_CPU							0x1804
#define CLK_CON_GAT_CLK_BLK_CPUCL1_UID_CPUCL1_CMU_CPUCL1_IPCLKPORT_PCLK			0x2000
#define CLK_CON_GAT_CLK_BLK_CPUCL1_UID_CPUCL1_IPCLKPORT_DDD_CPUCL0_1_CPU4_CK_IN		0x2004
#define CLK_CON_GAT_CLK_BLK_CPUCL1_UID_CPUCL1_IPCLKPORT_DDD_CPUCL0_1_CPU5_CK_IN		0x2008
#define CLK_CON_GAT_CLK_BLK_CPUCL1_UID_CPUCL1_IPCLKPORT_SCLK				0x200c
#define CLK_CON_GAT_GATE_CLK_CPUCL1_CPU							0x2014
#define CLK_CON_GAT_GOUT_BLK_CPUCL1_UID_CPUCL1_IPCLKPORT_DDD_CK_IN_OCC			0x2018
#define CLK_CON_GAT_GOUT_BLK_CPUCL1_UID_RSTNSYNC_CLK_CPUCL1_DD_CPU4_IPCLKPORT_CLK	0x201c
#define CLK_CON_GAT_GOUT_BLK_CPUCL1_UID_RSTNSYNC_CLK_CPUCL1_DD_CPU5_IPCLKPORT_CLK	0x2020
#define DMYQCH_CON_CMU_CPUCL1_CMUREF_QCH						0x3000
#define DMYQCH_CON_CPUCL1_QCH_MID							0x3004
#define QCH_CON_CMU_CPUCL1_SHORTSTOP_QCH						0x3010
#define QCH_CON_CPUCL1_CMU_CPUCL1_QCH							0x3014
#define QCH_CON_RSTNSYNC_CLK_CPUCL1_DD_CPU4_QCH						0x3018
#define QCH_CON_RSTNSYNC_CLK_CPUCL1_DD_CPU5_QCH						0x301c

static const unsigned long cpucl1_clk_regs[] __initconst = {
	PLL_LOCKTIME_PLL_CPUCL1,
	PLL_CON3_PLL_CPUCL1,
	PLL_CON0_MUX_CLKCMU_CPUCL1_SWITCH_USER,
	PLL_CON1_MUX_CLKCMU_CPUCL1_SWITCH_USER,
	CPUCL1_CMU_CPUCL1_CONTROLLER_OPTION,
	CLKOUT_CON_BLK_CPUCL1_CMU_CPUCL1_CLKOUT0,
	CLKOUT_CON_BLK_CPUCL1_CMU_CPUCL1_CLKOUT1,
	CPUCL1_SHORTSTOP,
	CPUCL1_CLKDIVSTEP,
	CPUCL1_CLKDIVSTEP_SMPL_FLT,
	CPUCL1_CLKDIVSTEP_CON,
	CPUCL1_HCHGEN_CLKMUX_CMUREF,
	CPUCL1_HCHGEN_CLKMUX_CPU,
	CPUCL1_HCHGEN_CLKMUX_CPU_SW,
	CLK_CON_MUX_MUX_CLK_CPUCL1_PLL,
	CLK_CON_MUX_MUX_CPUCL1_CMUREF,
	CLK_CON_DIV_DIV_CLK_CPUCL1_CMUREF,
	CLK_CON_DIV_DIV_CLK_CPUCL1_CPU,
	CLK_CON_GAT_CLK_BLK_CPUCL1_UID_CPUCL1_CMU_CPUCL1_IPCLKPORT_PCLK,
	CLK_CON_GAT_CLK_BLK_CPUCL1_UID_CPUCL1_IPCLKPORT_DDD_CPUCL0_1_CPU4_CK_IN,
	CLK_CON_GAT_CLK_BLK_CPUCL1_UID_CPUCL1_IPCLKPORT_DDD_CPUCL0_1_CPU5_CK_IN,
	CLK_CON_GAT_CLK_BLK_CPUCL1_UID_CPUCL1_IPCLKPORT_SCLK,
	CLK_CON_GAT_GATE_CLK_CPUCL1_CPU,
	CLK_CON_GAT_GOUT_BLK_CPUCL1_UID_CPUCL1_IPCLKPORT_DDD_CK_IN_OCC,
	CLK_CON_GAT_GOUT_BLK_CPUCL1_UID_RSTNSYNC_CLK_CPUCL1_DD_CPU4_IPCLKPORT_CLK,
	CLK_CON_GAT_GOUT_BLK_CPUCL1_UID_RSTNSYNC_CLK_CPUCL1_DD_CPU5_IPCLKPORT_CLK,
	DMYQCH_CON_CMU_CPUCL1_CMUREF_QCH,
	DMYQCH_CON_CPUCL1_QCH_MID,
	QCH_CON_CMU_CPUCL1_SHORTSTOP_QCH,
	QCH_CON_CPUCL1_CMU_CPUCL1_QCH,
	QCH_CON_RSTNSYNC_CLK_CPUCL1_DD_CPU4_QCH,
	QCH_CON_RSTNSYNC_CLK_CPUCL1_DD_CPU5_QCH,
};

/* Parent clock list for CMU_CPUCL1 muxes */
PNAME(mout_clk_cpucl1_pll_p)		= { "fout_cpucl1_pll",
					    "mout_cpucl1_switch_user",
					    "oscclk", "oscclk" };
PNAME(mout_cpucl1_cmuref_p)		= { "oscclk",
					    "dout_cmu_cmu_boost_cpu" };
PNAME(mout_cpucl1_switch_user_p)	= { "oscclk",
					    "dout_cmu_cpucl1_switch" };

static const struct samsung_pll_clock cpucl1_pll_clks[] __initconst = {
	PLL(pll_0717x, CLK_FOUT_CPUCL1_PLL, "fout_cpucl1_pll", "oscclk",
	    PLL_LOCKTIME_PLL_CPUCL1, PLL_CON3_PLL_CPUCL1, NULL),
};

static const struct samsung_mux_clock cpucl1_mux_clks[] __initconst = {
	MUX(CLK_MOUT_CPUCL1_SWITCH_USER, "mout_cpucl1_switch_user",
	    mout_cpucl1_switch_user_p,
	    PLL_CON0_MUX_CLKCMU_CPUCL1_SWITCH_USER, 4, 1),
	MUX(CLK_MOUT_CLK_CPUCL1_PLL, "mout_clk_cpucl1_pll",
	    mout_clk_cpucl1_pll_p, CLK_CON_MUX_MUX_CLK_CPUCL1_PLL, 0, 2),
	MUX(CLK_MOUT_CPUCL1_CMUREF, "mout_cpucl1_cmuref",
	    mout_cpucl1_cmuref_p, CLK_CON_MUX_MUX_CPUCL1_CMUREF, 0, 1),
};

static const struct samsung_div_clock cpucl1_div_clks[] __initconst = {
	DIV(CLK_DOUT_CPUCL1_CMUREF, "dout_cpucl1_cmuref", "dout_cpucl1_cpu",
	    CLK_CON_DIV_DIV_CLK_CPUCL1_CMUREF, 0, 3),
};

static const struct samsung_fixed_factor_clock cpucl1_ffactor_clks[] __initconst = {
	FFACTOR(CLK_DOUT_CPUCL1_CPU, "dout_cpucl1_cpu", "mout_clk_cpucl1_pll",
		1, 1, 0),
};

static const struct samsung_gate_clock cpucl1_gate_clks[] __initconst = {
	GATE(CLK_GOUT_CPUCL1_CMU_CPUCL1_PCLK,
	     "gout_cpucl1_cmu_cpucl1_pclk", "dout_cpucl0_pclk",
	     CLK_CON_GAT_CLK_BLK_CPUCL1_UID_CPUCL1_CMU_CPUCL1_IPCLKPORT_PCLK,
	     21, 0, 0),
	GATE(CLK_GOUT_CPUCL1_CPU4_CK_IN, "gout_cpucl1_cpu4_ck_in",
	     "mout_clk_cpucl1_pll",
	     CLK_CON_GAT_CLK_BLK_CPUCL1_UID_CPUCL1_IPCLKPORT_DDD_CPUCL0_1_CPU4_CK_IN,
	     21, 0, 0),
	GATE(CLK_GOUT_CPUCL1_CPU5_CK_IN, "gout_cpucl1_cpu5_ck_in",
	     "mout_clk_cpucl1_pll",
	     CLK_CON_GAT_CLK_BLK_CPUCL1_UID_CPUCL1_IPCLKPORT_DDD_CPUCL0_1_CPU5_CK_IN,
	     21, 0, 0),
	GATE(CLK_GOUT_CPUCL1_SCLK, "gout_cpucl1_sclk", "gout_cpucl1_cpu",
	     CLK_CON_GAT_CLK_BLK_CPUCL1_UID_CPUCL1_IPCLKPORT_SCLK,
	     21, 0, 0),
	GATE(CLK_GOUT_CPUCL1_CPU, "gout_cpucl1_cpu", "dout_cpucl1_cpu",
	     CLK_CON_GAT_GATE_CLK_CPUCL1_CPU, 21, 0, 0),
	GATE(CLK_GOUT_CPUCL1_OCC_CK_IN, "gout_cpucl1_occ_ck_in",
	     "mout_clk_cpucl1_pll",
	     CLK_CON_GAT_GOUT_BLK_CPUCL1_UID_CPUCL1_IPCLKPORT_DDD_CK_IN_OCC,
	     21, 0, 0),
	GATE(CLK_GOUT_CPUCL1_RSTNSYNC_CPU4, "gout_cpucl1_rstnsync_cpu4",
	     "mout_clk_cpucl1_pll",
	     CLK_CON_GAT_GOUT_BLK_CPUCL1_UID_RSTNSYNC_CLK_CPUCL1_DD_CPU4_IPCLKPORT_CLK,
	     21, 0, 0),
	GATE(CLK_GOUT_CPUCL1_RSTNSYNC_CPU5, "gout_cpucl1_rstnsync_cpu5",
	     "mout_clk_cpucl1_pll",
	     CLK_CON_GAT_GOUT_BLK_CPUCL1_UID_RSTNSYNC_CLK_CPUCL1_DD_CPU5_IPCLKPORT_CLK,
	     21, 0, 0),
};

static const struct samsung_cmu_info cpucl1_cmu_info __initconst = {
	.pll_clks		= cpucl1_pll_clks,
	.nr_pll_clks		= ARRAY_SIZE(cpucl1_pll_clks),
	.mux_clks		= cpucl1_mux_clks,
	.nr_mux_clks		= ARRAY_SIZE(cpucl1_mux_clks),
	.div_clks		= cpucl1_div_clks,
	.nr_div_clks		= ARRAY_SIZE(cpucl1_div_clks),
	.fixed_factor_clks	= cpucl1_ffactor_clks,
	.nr_fixed_factor_clks	= ARRAY_SIZE(cpucl1_ffactor_clks),
	.gate_clks		= cpucl1_gate_clks,
	.nr_gate_clks		= ARRAY_SIZE(cpucl1_gate_clks),
	.nr_clk_ids		= CLKS_NR_CPUCL1,
	.clk_regs		= cpucl1_clk_regs,
	.nr_clk_regs		= ARRAY_SIZE(cpucl1_clk_regs),
	.clk_name		= "switch",
	.auto_clock_gate	= true,
	.gate_dbg_offset	= EXYNOS990_GATE_DBG_OFFSET,
};

/* ---- CMU_MIF ------------------------------------------------------------ */

/* Register Offset definitions for CMU_MIF (0x1bc00000) */
#define PLL_LOCKTIME_PLL_MIF							0x0000
#define PLL_LOCKTIME_PLL_MIF_EXT						0x0004
#define PLL_CON3_PLL_MIF							0x010c
#define PLL_CON3_PLL_MIF_EXT							0x014c
#define PLL_CON0_CLKMUX_MIF_DDRPHY2X						0x0600
#define PLL_CON1_CLKMUX_MIF_DDRPHY2X						0x0604
#define PLL_CON0_MUX_CLKCMU_MIF_BUSP_USER					0x0610
#define PLL_CON1_MUX_CLKCMU_MIF_BUSP_USER					0x0614
#define MIF_CMU_MIF_CONTROLLER_OPTION						0x0800
#define MIF0_SHORTSTOP								0x0820
#define MIF0_HCHGEN_CLKMUX_CMUREF						0x0850
#define CLK_CON_MUX_MUX_MIF_CMUREF						0x1000
#define CLK_CON_DIV_CLK_MIF_BUSD						0x1800
#define CLK_CON_GAT_CLK_BLK_MIF_UID_MIF_CMU_MIF_IPCLKPORT_PCLK			0x2004
#define CLK_CON_GAT_CLK_BLK_MIF_UID_PPC_DEBUG_IPCLKPORT_ACLK			0x2008
#define CLK_CON_GAT_CLK_BLK_MIF_UID_PPC_DVFS_IPCLKPORT_CLK			0x200c
#define CLK_CON_GAT_CLK_BLK_MIF_UID_RSTNSYNC_CLK_MIF_BUSD_IPCLKPORT_CLK		0x2010
#define CLK_CON_GAT_CLK_BLK_MIF_UID_RSTNSYNC_CLK_MIF_OSCCLK_IPCLKPORT_CLK	0x2014
#define CLK_CON_GAT_GOUT_BLK_MIF_UID_APBBR_DDRPHY_IPCLKPORT_PCLK		0x201c
#define CLK_CON_GAT_GOUT_BLK_MIF_UID_APBBR_DMC_IPCLKPORT_PCLK			0x2020
#define CLK_CON_GAT_GOUT_BLK_MIF_UID_DDRPHY_IPCLKPORT_PCLK			0x2024
#define CLK_CON_GAT_GOUT_BLK_MIF_UID_DMC_IPCLKPORT_PCLK				0x2028
#define CLK_CON_GAT_GOUT_BLK_MIF_UID_D_TZPC_MIF_IPCLKPORT_PCLK			0x2030
#define CLK_CON_GAT_GOUT_BLK_MIF_UID_LHM_AXI_P_MIF_IPCLKPORT_I_CLK		0x2034
#define CLK_CON_GAT_GOUT_BLK_MIF_UID_QCH_ADAPTER_PPC_DEBUG_IPCLKPORT_PCLK	0x2038
#define CLK_CON_GAT_GOUT_BLK_MIF_UID_QCH_ADAPTER_PPC_DVFS_IPCLKPORT_PCLK	0x203c
#define CLK_CON_GAT_GOUT_BLK_MIF_UID_RSTNSYNC_CLK_MIF_BUSP_IPCLKPORT_CLK	0x2040
#define CLK_CON_GAT_GOUT_BLK_MIF_UID_SYSREG_MIF_IPCLKPORT_PCLK			0x2044
#define DMYQCH_CON_CMU_MIF_CMUREF_QCH						0x3000
#define QCH_CON_APBBR_DDRPHY_QCH						0x3008
#define QCH_CON_APBBR_DMC_QCH							0x300c
#define QCH_CON_DMC_QCH								0x3010
#define QCH_CON_D_TZPC_MIF_QCH							0x3014
#define QCH_CON_LHM_AXI_P_MIF_QCH						0x3018
#define QCH_CON_MIF_CMU_MIF_QCH							0x301c
#define QCH_CON_QCH_ADAPTER_PPC_DEBUG_QCH					0x3020
#define QCH_CON_QCH_ADAPTER_PPC_DVFS_QCH					0x3024
#define QCH_CON_SYSREG_MIF_QCH							0x3028

static const unsigned long mif_clk_regs[] __initconst = {
	PLL_LOCKTIME_PLL_MIF,
	PLL_LOCKTIME_PLL_MIF_EXT,
	PLL_CON3_PLL_MIF,
	PLL_CON3_PLL_MIF_EXT,
	PLL_CON0_CLKMUX_MIF_DDRPHY2X,
	PLL_CON1_CLKMUX_MIF_DDRPHY2X,
	PLL_CON0_MUX_CLKCMU_MIF_BUSP_USER,
	PLL_CON1_MUX_CLKCMU_MIF_BUSP_USER,
	MIF_CMU_MIF_CONTROLLER_OPTION,
	MIF0_SHORTSTOP,
	MIF0_HCHGEN_CLKMUX_CMUREF,
	CLK_CON_MUX_MUX_MIF_CMUREF,
	CLK_CON_DIV_CLK_MIF_BUSD,
	CLK_CON_GAT_CLK_BLK_MIF_UID_MIF_CMU_MIF_IPCLKPORT_PCLK,
	CLK_CON_GAT_CLK_BLK_MIF_UID_PPC_DEBUG_IPCLKPORT_ACLK,
	CLK_CON_GAT_CLK_BLK_MIF_UID_PPC_DVFS_IPCLKPORT_CLK,
	CLK_CON_GAT_CLK_BLK_MIF_UID_RSTNSYNC_CLK_MIF_BUSD_IPCLKPORT_CLK,
	CLK_CON_GAT_CLK_BLK_MIF_UID_RSTNSYNC_CLK_MIF_OSCCLK_IPCLKPORT_CLK,
	CLK_CON_GAT_GOUT_BLK_MIF_UID_APBBR_DDRPHY_IPCLKPORT_PCLK,
	CLK_CON_GAT_GOUT_BLK_MIF_UID_APBBR_DMC_IPCLKPORT_PCLK,
	CLK_CON_GAT_GOUT_BLK_MIF_UID_DDRPHY_IPCLKPORT_PCLK,
	CLK_CON_GAT_GOUT_BLK_MIF_UID_DMC_IPCLKPORT_PCLK,
	CLK_CON_GAT_GOUT_BLK_MIF_UID_D_TZPC_MIF_IPCLKPORT_PCLK,
	CLK_CON_GAT_GOUT_BLK_MIF_UID_LHM_AXI_P_MIF_IPCLKPORT_I_CLK,
	CLK_CON_GAT_GOUT_BLK_MIF_UID_QCH_ADAPTER_PPC_DEBUG_IPCLKPORT_PCLK,
	CLK_CON_GAT_GOUT_BLK_MIF_UID_QCH_ADAPTER_PPC_DVFS_IPCLKPORT_PCLK,
	CLK_CON_GAT_GOUT_BLK_MIF_UID_RSTNSYNC_CLK_MIF_BUSP_IPCLKPORT_CLK,
	CLK_CON_GAT_GOUT_BLK_MIF_UID_SYSREG_MIF_IPCLKPORT_PCLK,
	DMYQCH_CON_CMU_MIF_CMUREF_QCH,
	QCH_CON_APBBR_DDRPHY_QCH,
	QCH_CON_APBBR_DMC_QCH,
	QCH_CON_DMC_QCH,
	QCH_CON_D_TZPC_MIF_QCH,
	QCH_CON_LHM_AXI_P_MIF_QCH,
	QCH_CON_MIF_CMU_MIF_QCH,
	QCH_CON_QCH_ADAPTER_PPC_DEBUG_QCH,
	QCH_CON_QCH_ADAPTER_PPC_DVFS_QCH,
	QCH_CON_SYSREG_MIF_QCH,
};

static const struct samsung_pll_clock mif_pll_clks[] __initconst = {
	PLL(pll_0716x, CLK_FOUT_PLL_MIF, "fout_pll_mif", "oscclk",
	    PLL_LOCKTIME_PLL_MIF, PLL_CON3_PLL_MIF, NULL),
	PLL(pll_0716x, CLK_FOUT_PLL_MIF_EXT, "fout_pll_mif_ext", "oscclk",
	    PLL_LOCKTIME_PLL_MIF_EXT, PLL_CON3_PLL_MIF_EXT, NULL),
};

/* Parent clock list for CMU_MIF muxes */
PNAME(mout_mif_busp_user_p)		= { "oscclk", "dout_cmu_mif_busp" };
PNAME(mout_mif_cmuref_p)		= { "oscclk", "mout_mif_busp_user" };
PNAME(mout_clkmux_mif_ddrphy2x_p)	= { "oscclk", "gout_cmu_mif_switch",
					    "fout_pll_mif", "fout_pll_mif_ext" };

static const struct samsung_mux_clock mif_mux_clks[] __initconst = {
	MUX(CLK_MOUT_MIF_DDRPHY2X, "mout_clkmux_mif_ddrphy2x",
	    mout_clkmux_mif_ddrphy2x_p, PLL_CON0_CLKMUX_MIF_DDRPHY2X, 4, 2),
	MUX(CLK_MOUT_MIF_BUSP_USER, "mout_mif_busp_user", mout_mif_busp_user_p,
	    PLL_CON0_MUX_CLKCMU_MIF_BUSP_USER, 4, 1),
	MUX(CLK_MOUT_MIF_CMUREF, "mout_mif_cmuref", mout_mif_cmuref_p,
	    CLK_CON_MUX_MUX_MIF_CMUREF, 0, 1),
};

static const struct samsung_fixed_factor_clock mif_ffactor_clks[] __initconst = {
	FFACTOR(CLK_MIF_BUSD, "clk_mif_busd", "mout_clkmux_mif_ddrphy2x",
		1, 4, 0),
};

static const struct samsung_gate_clock mif_gate_clks[] __initconst = {
	GATE(CLK_GOUT_MIF_CMU_MIF_PCLK, "gout_mif_cmu_mif_pclk",
	     "mout_mif_busp_user",
	     CLK_CON_GAT_CLK_BLK_MIF_UID_MIF_CMU_MIF_IPCLKPORT_PCLK, 21, 0, 0),
	GATE(CLK_GOUT_MIF_PPC_DEBUG_ACLK, "gout_mif_ppc_debug_aclk",
	     "clk_mif_busd",
	     CLK_CON_GAT_CLK_BLK_MIF_UID_PPC_DEBUG_IPCLKPORT_ACLK, 21, 0, 0),
	GATE(CLK_GOUT_MIF_PPC_DVFS_CLK, "gout_mif_ppc_dvfs_clk",
	     "clk_mif_busd",
	     CLK_CON_GAT_CLK_BLK_MIF_UID_PPC_DVFS_IPCLKPORT_CLK, 21, 0, 0),
	GATE(CLK_GOUT_MIF_RSTNSYNC_BUSD, "gout_mif_rstnsync_busd",
	     "clk_mif_busd",
	     CLK_CON_GAT_CLK_BLK_MIF_UID_RSTNSYNC_CLK_MIF_BUSD_IPCLKPORT_CLK,
	     21, 0, 0),
	GATE(CLK_GOUT_MIF_RSTNSYNC_OSCCLK, "gout_mif_rstnsync_oscclk",
	     "oscclk",
	     CLK_CON_GAT_CLK_BLK_MIF_UID_RSTNSYNC_CLK_MIF_OSCCLK_IPCLKPORT_CLK,
	     21, 0, 0),
	GATE(CLK_GOUT_MIF_APBBR_DDRPHY_PCLK, "gout_mif_apbbr_ddrphy_pclk",
	     "mout_mif_busp_user",
	     CLK_CON_GAT_GOUT_BLK_MIF_UID_APBBR_DDRPHY_IPCLKPORT_PCLK,
	     21, 0, 0),
	GATE(CLK_GOUT_MIF_APBBR_DMC_PCLK, "gout_mif_apbbr_dmc_pclk",
	     "mout_mif_busp_user",
	     CLK_CON_GAT_GOUT_BLK_MIF_UID_APBBR_DMC_IPCLKPORT_PCLK, 21, 0, 0),
	GATE(CLK_GOUT_MIF_DDRPHY_PCLK, "gout_mif_ddrphy_pclk",
	     "mout_mif_busp_user",
	     CLK_CON_GAT_GOUT_BLK_MIF_UID_DDRPHY_IPCLKPORT_PCLK, 21, 0, 0),
	GATE(CLK_GOUT_MIF_DMC_PCLK, "gout_mif_dmc_pclk", "mout_mif_busp_user",
	     CLK_CON_GAT_GOUT_BLK_MIF_UID_DMC_IPCLKPORT_PCLK, 21, 0, 0),
	GATE(CLK_GOUT_MIF_D_TZPC_PCLK, "gout_mif_d_tzpc_pclk",
	     "mout_mif_busp_user",
	     CLK_CON_GAT_GOUT_BLK_MIF_UID_D_TZPC_MIF_IPCLKPORT_PCLK, 21, 0, 0),
	GATE(CLK_GOUT_MIF_LHM_AXI_P_CLK, "gout_mif_lhm_axi_p_clk",
	     "mout_mif_busp_user",
	     CLK_CON_GAT_GOUT_BLK_MIF_UID_LHM_AXI_P_MIF_IPCLKPORT_I_CLK,
	     21, 0, 0),
	GATE(CLK_GOUT_MIF_QCH_ADAPTER_PPC_DEBUG_PCLK,
	     "gout_mif_qch_adapter_ppc_debug_pclk", "mout_mif_busp_user",
	     CLK_CON_GAT_GOUT_BLK_MIF_UID_QCH_ADAPTER_PPC_DEBUG_IPCLKPORT_PCLK,
	     21, 0, 0),
	GATE(CLK_GOUT_MIF_QCH_ADAPTER_PPC_DVFS_PCLK,
	     "gout_mif_qch_adapter_ppc_dvfs_pclk", "mout_mif_busp_user",
	     CLK_CON_GAT_GOUT_BLK_MIF_UID_QCH_ADAPTER_PPC_DVFS_IPCLKPORT_PCLK,
	     21, 0, 0),
	GATE(CLK_GOUT_MIF_RSTNSYNC_BUSP, "gout_mif_rstnsync_busp",
	     "mout_mif_busp_user",
	     CLK_CON_GAT_GOUT_BLK_MIF_UID_RSTNSYNC_CLK_MIF_BUSP_IPCLKPORT_CLK,
	     21, 0, 0),
	GATE(CLK_GOUT_MIF_SYSREG_PCLK, "gout_mif_sysreg_pclk",
	     "mout_mif_busp_user",
	     CLK_CON_GAT_GOUT_BLK_MIF_UID_SYSREG_MIF_IPCLKPORT_PCLK, 21, 0, 0),
};

static const struct samsung_cmu_info mif_cmu_info __initconst = {
	.pll_clks		= mif_pll_clks,
	.nr_pll_clks		= ARRAY_SIZE(mif_pll_clks),
	.mux_clks		= mif_mux_clks,
	.nr_mux_clks		= ARRAY_SIZE(mif_mux_clks),
	.fixed_factor_clks	= mif_ffactor_clks,
	.nr_fixed_factor_clks	= ARRAY_SIZE(mif_ffactor_clks),
	.gate_clks		= mif_gate_clks,
	.nr_gate_clks		= ARRAY_SIZE(mif_gate_clks),
	.nr_clk_ids		= CLKS_NR_MIF,
	.clk_regs		= mif_clk_regs,
	.nr_clk_regs		= ARRAY_SIZE(mif_clk_regs),
	.sysreg_clk_regs        = dcrg_sysreg,
	.nr_sysreg_clk_regs     = ARRAY_SIZE(dcrg_sysreg),
	.clk_name		= "busp",
	.auto_clock_gate	= true,
	.gate_dbg_offset	= EXYNOS990_GATE_DBG_OFFSET,
	.drcg_offset		= EXYNOS990_DRCG_EN_OFFSET,
	.drcg_value		= EXYNOS990_DRCG_EN_MIF0,
};

/* ---- CMU_MIF1 ------------------------------------------------------------ */

/* Register Offset definitions for CMU_MIF1 (0x1bd00000) */
#define PLL_LOCKTIME_PLL_MIF1							0x0000
#define PLL_CON3_PLL_MIF1							0x010c
#define PLL_CON0_CLKMUX_MIF1_DDRPHY2X						0x0600
#define PLL_CON1_CLKMUX_MIF1_DDRPHY2X						0x0604
#define PLL_CON0_MUX_CLKCMU_MIF1_BUSP_USER					0x0610
#define PLL_CON1_MUX_CLKCMU_MIF1_BUSP_USER					0x0614
#define MIF1_CMU_MIF1_CONTROLLER_OPTION						0x0800
#define MIF1_SHORTSTOP								0x0820
#define MIF1_HCHGEN_CLKMUX_CMUREF						0x0850
#define CLK_CON_MUX_MUX_MIF1_CMUREF						0x1000
#define CLK_CON_DIV_CLK_MIF1_BUSD						0x1800
#define CLK_CON_GAT_CLK_BLK_MIF1_UID_DMC1_IPCLKPORT_SOC_CLK			0x2000
#define CLK_CON_GAT_CLK_BLK_MIF1_UID_MIF1_CMU_MIF1_IPCLKPORT_PCLK		0x2004
#define CLK_CON_GAT_CLK_BLK_MIF1_UID_PPMUPPC_DEBUG1_IPCLKPORT_ACLK		0x2008
#define CLK_CON_GAT_CLK_BLK_MIF1_UID_PPMUPPC_DVFS1_IPCLKPORT_CLK		0x200c
#define CLK_CON_GAT_CLK_BLK_MIF1_UID_RSTNSYNC_CLK_MIF_BUSD1_IPCLKPORT_CLK	0x2010
#define CLK_CON_GAT_CLK_BLK_MIF1_UID_RSTNSYNC_CLK_MIF_OSCCLK1_IPCLKPORT_CLK	0x2014
#define CLK_CON_GAT_GOUT_BLK_MIF1_UID_APBBR_DDRPHY1_IPCLKPORT_PCLK		0x201c
#define CLK_CON_GAT_GOUT_BLK_MIF1_UID_APBBR_DMC1_IPCLKPORT_PCLK			0x2020
#define CLK_CON_GAT_GOUT_BLK_MIF1_UID_APBBR_DMCTZ1_IPCLKPORT_PCLK		0x2024
#define CLK_CON_GAT_GOUT_BLK_MIF1_UID_AXI2APB_MIF1_IPCLKPORT_ACLK		0x2028
#define CLK_CON_GAT_GOUT_BLK_MIF1_UID_DDRPHY1_IPCLKPORT_PCLK			0x202c
#define CLK_CON_GAT_GOUT_BLK_MIF1_UID_DMC1_IPCLKPORT_PCLK1			0x2030
#define CLK_CON_GAT_GOUT_BLK_MIF1_UID_DMC1_IPCLKPORT_PCLK2			0x2034
#define CLK_CON_GAT_GOUT_BLK_MIF1_UID_LHM_AXI_P_MIF1_IPCLKPORT_I_CLK		0x2038
#define CLK_CON_GAT_GOUT_BLK_MIF1_UID_PPMUPPC_DEBUG1_IPCLKPORT_PCLK		0x203c
#define CLK_CON_GAT_GOUT_BLK_MIF1_UID_PPMUPPC_DVFS1_IPCLKPORT_PCLK		0x2040
#define CLK_CON_GAT_GOUT_BLK_MIF1_UID_QCH_ADAPTER_PPMUPPC_DEBUG1_IPCLKPORT_PCLK	0x2044
#define CLK_CON_GAT_GOUT_BLK_MIF1_UID_QCH_ADAPTER_PPMUPPC_DVFS1_IPCLKPORT_PCLK	0x2048
#define CLK_CON_GAT_GOUT_BLK_MIF1_UID_RSTNSYNC_CLK_MIF_BUSP1_IPCLKPORT_CLK	0x204c
#define CLK_CON_GAT_GOUT_BLK_MIF1_UID_SYSREG_MIF1_IPCLKPORT_PCLK		0x2050
#define DMYQCH_CON_CMU_MIF1_CMUREF_QCH						0x3000
#define QCH_CON_APBBR_DDRPHY1_QCH						0x3008
#define QCH_CON_APBBR_DMC1_QCH							0x300c
#define QCH_CON_APBBR_DMCTZ1_QCH						0x3010
#define QCH_CON_DMC1_QCH							0x3014
#define QCH_CON_LHM_AXI_P_MIF1_QCH						0x3018
#define QCH_CON_MIF1_CMU_MIF1_QCH						0x301c
#define QCH_CON_QCH_ADAPTER_PPMUPPC_DEBUG1_QCH					0x3020
#define QCH_CON_QCH_ADAPTER_PPMUPPC_DVFS1_QCH					0x3024
#define QCH_CON_SYSREG_MIF1_QCH							0x3028

static const unsigned long mif1_clk_regs[] __initconst = {
	PLL_LOCKTIME_PLL_MIF1,
	PLL_CON3_PLL_MIF1,
	PLL_CON0_CLKMUX_MIF1_DDRPHY2X,
	PLL_CON1_CLKMUX_MIF1_DDRPHY2X,
	PLL_CON0_MUX_CLKCMU_MIF1_BUSP_USER,
	PLL_CON1_MUX_CLKCMU_MIF1_BUSP_USER,
	MIF1_CMU_MIF1_CONTROLLER_OPTION,
	MIF1_SHORTSTOP,
	MIF1_HCHGEN_CLKMUX_CMUREF,
	CLK_CON_MUX_MUX_MIF1_CMUREF,
	CLK_CON_DIV_CLK_MIF1_BUSD,
	CLK_CON_GAT_CLK_BLK_MIF1_UID_DMC1_IPCLKPORT_SOC_CLK,
	CLK_CON_GAT_CLK_BLK_MIF1_UID_MIF1_CMU_MIF1_IPCLKPORT_PCLK,
	CLK_CON_GAT_CLK_BLK_MIF1_UID_PPMUPPC_DEBUG1_IPCLKPORT_ACLK,
	CLK_CON_GAT_CLK_BLK_MIF1_UID_PPMUPPC_DVFS1_IPCLKPORT_CLK,
	CLK_CON_GAT_CLK_BLK_MIF1_UID_RSTNSYNC_CLK_MIF_BUSD1_IPCLKPORT_CLK,
	CLK_CON_GAT_CLK_BLK_MIF1_UID_RSTNSYNC_CLK_MIF_OSCCLK1_IPCLKPORT_CLK,
	CLK_CON_GAT_GOUT_BLK_MIF1_UID_APBBR_DDRPHY1_IPCLKPORT_PCLK,
	CLK_CON_GAT_GOUT_BLK_MIF1_UID_APBBR_DMC1_IPCLKPORT_PCLK,
	CLK_CON_GAT_GOUT_BLK_MIF1_UID_APBBR_DMCTZ1_IPCLKPORT_PCLK,
	CLK_CON_GAT_GOUT_BLK_MIF1_UID_AXI2APB_MIF1_IPCLKPORT_ACLK,
	CLK_CON_GAT_GOUT_BLK_MIF1_UID_DDRPHY1_IPCLKPORT_PCLK,
	CLK_CON_GAT_GOUT_BLK_MIF1_UID_DMC1_IPCLKPORT_PCLK1,
	CLK_CON_GAT_GOUT_BLK_MIF1_UID_DMC1_IPCLKPORT_PCLK2,
	CLK_CON_GAT_GOUT_BLK_MIF1_UID_LHM_AXI_P_MIF1_IPCLKPORT_I_CLK,
	CLK_CON_GAT_GOUT_BLK_MIF1_UID_PPMUPPC_DEBUG1_IPCLKPORT_PCLK,
	CLK_CON_GAT_GOUT_BLK_MIF1_UID_PPMUPPC_DVFS1_IPCLKPORT_PCLK,
	CLK_CON_GAT_GOUT_BLK_MIF1_UID_QCH_ADAPTER_PPMUPPC_DEBUG1_IPCLKPORT_PCLK,
	CLK_CON_GAT_GOUT_BLK_MIF1_UID_QCH_ADAPTER_PPMUPPC_DVFS1_IPCLKPORT_PCLK,
	CLK_CON_GAT_GOUT_BLK_MIF1_UID_RSTNSYNC_CLK_MIF_BUSP1_IPCLKPORT_CLK,
	CLK_CON_GAT_GOUT_BLK_MIF1_UID_SYSREG_MIF1_IPCLKPORT_PCLK,
	DMYQCH_CON_CMU_MIF1_CMUREF_QCH,
	QCH_CON_APBBR_DDRPHY1_QCH,
	QCH_CON_APBBR_DMC1_QCH,
	QCH_CON_APBBR_DMCTZ1_QCH,
	QCH_CON_DMC1_QCH,
	QCH_CON_LHM_AXI_P_MIF1_QCH,
	QCH_CON_MIF1_CMU_MIF1_QCH,
	QCH_CON_QCH_ADAPTER_PPMUPPC_DEBUG1_QCH,
	QCH_CON_QCH_ADAPTER_PPMUPPC_DVFS1_QCH,
	QCH_CON_SYSREG_MIF1_QCH,
};

static const struct samsung_pll_clock mif1_pll_clks[] __initconst = {
	PLL(pll_0716x, CLK_FOUT_PLL_MIF1, "fout_pll_mif1", "oscclk",
	    PLL_LOCKTIME_PLL_MIF1, PLL_CON3_PLL_MIF1, NULL),
};

/* Parent clock list for CMU_MIF1 muxes */
PNAME(mout_mif1_busp_user_p)		= { "oscclk", "dout_cmu_mif_busp" };
PNAME(mout_mif1_cmuref_p)		= { "oscclk", "mout_mif1_busp_user" };
PNAME(mout_clkmux_mif1_ddrphy2x_p)	= { "oscclk", "gout_cmu_mif_switch",
					    "fout_pll_mif1", "fout_pll_mif1" };

static const struct samsung_mux_clock mif1_mux_clks[] __initconst = {
	MUX(CLK_MOUT_MIF1_DDRPHY2X, "mout_clkmux_mif1_ddrphy2x",
	    mout_clkmux_mif1_ddrphy2x_p, PLL_CON0_CLKMUX_MIF1_DDRPHY2X, 4, 2),
	MUX(CLK_MOUT_MIF1_BUSP_USER, "mout_mif1_busp_user",
	    mout_mif1_busp_user_p, PLL_CON0_MUX_CLKCMU_MIF1_BUSP_USER, 4, 1),
	MUX(CLK_MOUT_MIF1_CMUREF, "mout_mif1_cmuref", mout_mif1_cmuref_p,
	    CLK_CON_MUX_MUX_MIF1_CMUREF, 0, 1),
};

static const struct samsung_fixed_factor_clock mif1_ffactor_clks[] __initconst = {
	FFACTOR(CLK_MIF1_BUSD, "clk_mif1_busd", "mout_clkmux_mif1_ddrphy2x",
		1, 4, 0),
};

static const struct samsung_gate_clock mif1_gate_clks[] __initconst = {
	GATE(CLK_GOUT_MIF1_DMC1_SOC_CLK, "gout_mif1_dmc1_soc_clk",
	     "clk_mif1_busd",
	     CLK_CON_GAT_CLK_BLK_MIF1_UID_DMC1_IPCLKPORT_SOC_CLK, 21, 0, 0),
	GATE(CLK_GOUT_MIF1_CMU_MIF1_PCLK, "gout_mif1_cmu_mif1_pclk",
	     "mout_mif1_busp_user",
	     CLK_CON_GAT_CLK_BLK_MIF1_UID_MIF1_CMU_MIF1_IPCLKPORT_PCLK,
	     21, 0, 0),
	GATE(CLK_GOUT_MIF1_PPMUPPC_DEBUG1_ACLK, "gout_mif1_ppmuppc_debug1_aclk",
	     "clk_mif1_busd",
	     CLK_CON_GAT_CLK_BLK_MIF1_UID_PPMUPPC_DEBUG1_IPCLKPORT_ACLK,
	     21, 0, 0),
	GATE(CLK_GOUT_MIF1_PPMUPPC_DVFS1_CLK, "gout_mif1_ppmuppc_dvfs1_clk",
	     "clk_mif1_busd",
	     CLK_CON_GAT_CLK_BLK_MIF1_UID_PPMUPPC_DVFS1_IPCLKPORT_CLK,
	     21, 0, 0),
	GATE(CLK_GOUT_MIF1_RSTNSYNC_BUSD1, "gout_mif1_rstnsync_busd1",
	     "clk_mif1_busd",
	     CLK_CON_GAT_CLK_BLK_MIF1_UID_RSTNSYNC_CLK_MIF_BUSD1_IPCLKPORT_CLK,
	     21, 0, 0),
	GATE(CLK_GOUT_MIF1_RSTNSYNC_OSCCLK1, "gout_mif1_rstnsync_oscclk1",
	     "oscclk",
	     CLK_CON_GAT_CLK_BLK_MIF1_UID_RSTNSYNC_CLK_MIF_OSCCLK1_IPCLKPORT_CLK,
	     21, 0, 0),
	GATE(CLK_GOUT_MIF1_APBBR_DDRPHY1_PCLK, "gout_mif1_apbbr_ddrphy1_pclk",
	     "mout_mif1_busp_user",
	     CLK_CON_GAT_GOUT_BLK_MIF1_UID_APBBR_DDRPHY1_IPCLKPORT_PCLK,
	     21, 0, 0),
	GATE(CLK_GOUT_MIF1_APBBR_DMC1_PCLK, "gout_mif1_apbbr_dmc1_pclk",
	     "mout_mif1_busp_user",
	     CLK_CON_GAT_GOUT_BLK_MIF1_UID_APBBR_DMC1_IPCLKPORT_PCLK,
	     21, 0, 0),
	GATE(CLK_GOUT_MIF1_APBBR_DMCTZ1_PCLK, "gout_mif1_apbbr_dmctz1_pclk",
	     "mout_mif1_busp_user",
	     CLK_CON_GAT_GOUT_BLK_MIF1_UID_APBBR_DMCTZ1_IPCLKPORT_PCLK,
	     21, 0, 0),
	GATE(CLK_GOUT_MIF1_AXI2APB_ACLK, "gout_mif1_axi2apb_aclk",
	     "mout_mif1_busp_user",
	     CLK_CON_GAT_GOUT_BLK_MIF1_UID_AXI2APB_MIF1_IPCLKPORT_ACLK,
	     21, 0, 0),
	GATE(CLK_GOUT_MIF1_DDRPHY1_PCLK, "gout_mif1_ddrphy1_pclk",
	     "mout_mif1_busp_user",
	     CLK_CON_GAT_GOUT_BLK_MIF1_UID_DDRPHY1_IPCLKPORT_PCLK, 21, 0, 0),
	GATE(CLK_GOUT_MIF1_DMC1_PCLK1, "gout_mif1_dmc1_pclk1",
	     "mout_mif1_busp_user",
	     CLK_CON_GAT_GOUT_BLK_MIF1_UID_DMC1_IPCLKPORT_PCLK1, 21, 0, 0),
	GATE(CLK_GOUT_MIF1_DMC1_PCLK2, "gout_mif1_dmc1_pclk2",
	     "mout_mif1_busp_user",
	     CLK_CON_GAT_GOUT_BLK_MIF1_UID_DMC1_IPCLKPORT_PCLK2, 21, 0, 0),
	GATE(CLK_GOUT_MIF1_LHM_AXI_P_CLK, "gout_mif1_lhm_axi_p_clk",
	     "mout_mif1_busp_user",
	     CLK_CON_GAT_GOUT_BLK_MIF1_UID_LHM_AXI_P_MIF1_IPCLKPORT_I_CLK,
	     21, 0, 0),
	GATE(CLK_GOUT_MIF1_PPMUPPC_DEBUG1_PCLK, "gout_mif1_ppmuppc_debug1_pclk",
	     "mout_mif1_busp_user",
	     CLK_CON_GAT_GOUT_BLK_MIF1_UID_PPMUPPC_DEBUG1_IPCLKPORT_PCLK,
	     21, 0, 0),
	GATE(CLK_GOUT_MIF1_PPMUPPC_DVFS1_PCLK, "gout_mif1_ppmuppc_dvfs1_pclk",
	     "mout_mif1_busp_user",
	     CLK_CON_GAT_GOUT_BLK_MIF1_UID_PPMUPPC_DVFS1_IPCLKPORT_PCLK,
	     21, 0, 0),
	GATE(CLK_GOUT_MIF1_QCH_ADAPTER_PPMUPPC_DEBUG1_PCLK,
	     "gout_mif1_qch_adapter_ppmuppc_debug1_pclk", "mout_mif1_busp_user",
	     CLK_CON_GAT_GOUT_BLK_MIF1_UID_QCH_ADAPTER_PPMUPPC_DEBUG1_IPCLKPORT_PCLK,
	     21, 0, 0),
	GATE(CLK_GOUT_MIF1_QCH_ADAPTER_PPMUPPC_DVFS1_PCLK,
	     "gout_mif1_qch_adapter_ppmuppc_dvfs1_pclk", "mout_mif1_busp_user",
	     CLK_CON_GAT_GOUT_BLK_MIF1_UID_QCH_ADAPTER_PPMUPPC_DVFS1_IPCLKPORT_PCLK,
	     21, 0, 0),
	GATE(CLK_GOUT_MIF1_RSTNSYNC_BUSP1, "gout_mif1_rstnsync_busp1",
	     "mout_mif1_busp_user",
	     CLK_CON_GAT_GOUT_BLK_MIF1_UID_RSTNSYNC_CLK_MIF_BUSP1_IPCLKPORT_CLK,
	     21, 0, 0),
	GATE(CLK_GOUT_MIF1_SYSREG_PCLK, "gout_mif1_sysreg_pclk",
	     "mout_mif1_busp_user",
	     CLK_CON_GAT_GOUT_BLK_MIF1_UID_SYSREG_MIF1_IPCLKPORT_PCLK,
	     21, 0, 0),
};

static const struct samsung_cmu_info mif1_cmu_info __initconst = {
	.pll_clks		= mif1_pll_clks,
	.nr_pll_clks		= ARRAY_SIZE(mif1_pll_clks),
	.mux_clks		= mif1_mux_clks,
	.nr_mux_clks		= ARRAY_SIZE(mif1_mux_clks),
	.fixed_factor_clks	= mif1_ffactor_clks,
	.nr_fixed_factor_clks	= ARRAY_SIZE(mif1_ffactor_clks),
	.gate_clks		= mif1_gate_clks,
	.nr_gate_clks		= ARRAY_SIZE(mif1_gate_clks),
	.nr_clk_ids		= CLKS_NR_MIF1,
	.clk_regs		= mif1_clk_regs,
	.nr_clk_regs		= ARRAY_SIZE(mif1_clk_regs),
	.sysreg_clk_regs        = dcrg_sysreg,
	.nr_sysreg_clk_regs     = ARRAY_SIZE(dcrg_sysreg),
	.clk_name		= "busp",
	.auto_clock_gate	= true,
	.gate_dbg_offset	= EXYNOS990_GATE_DBG_OFFSET,
	.drcg_offset		= EXYNOS990_DRCG_EN_OFFSET,
};

/* ---- CMU_MIF2 ------------------------------------------------------------ */

/* Register Offset definitions for CMU_MIF2 (0x1be00000) */
#define PLL_LOCKTIME_PLL_MIF2							0x0000
#define PLL_CON3_PLL_MIF2							0x010c
#define PLL_CON0_CLKMUX_MIF2_DDRPHY2X						0x0600
#define PLL_CON1_CLKMUX_MIF2_DDRPHY2X						0x0604
#define PLL_CON0_MUX_CLKCMU_MIF2_BUSP_USER					0x0610
#define PLL_CON1_MUX_CLKCMU_MIF2_BUSP_USER					0x0614
#define MIF2_CMU_MIF2_CONTROLLER_OPTION						0x0800
#define MIF2_SHORTSTOP								0x0820
#define MIF2_HCHGEN_CLKMUX_CMUREF						0x0850
#define CLK_CON_MUX_MUX_MIF2_CMUREF						0x1000
#define CLK_CON_DIV_CLK_MIF2_BUSD						0x1800
#define CLK_CON_GAT_CLK_BLK_MIF2_UID_DMC2_IPCLKPORT_SOC_CLK			0x2000
#define CLK_CON_GAT_CLK_BLK_MIF2_UID_MIF2_CMU_MIF2_IPCLKPORT_PCLK		0x2004
#define CLK_CON_GAT_CLK_BLK_MIF2_UID_PPMUPPC_DEBUG2_IPCLKPORT_ACLK		0x2008
#define CLK_CON_GAT_CLK_BLK_MIF2_UID_PPMUPPC_DVFS2_IPCLKPORT_CLK		0x200c
#define CLK_CON_GAT_CLK_BLK_MIF2_UID_RSTNSYNC_CLK_MIF_BUSD2_IPCLKPORT_CLK	0x2010
#define CLK_CON_GAT_CLK_BLK_MIF2_UID_RSTNSYNC_CLK_MIF_OSCCLK2_IPCLKPORT_CLK	0x2014
#define CLK_CON_GAT_GOUT_BLK_MIF2_UID_APBBR_DDRPHY2_IPCLKPORT_PCLK		0x201c
#define CLK_CON_GAT_GOUT_BLK_MIF2_UID_APBBR_DMC2_IPCLKPORT_PCLK			0x2020
#define CLK_CON_GAT_GOUT_BLK_MIF2_UID_APBBR_DMCTZ2_IPCLKPORT_PCLK		0x2024
#define CLK_CON_GAT_GOUT_BLK_MIF2_UID_AXI2APB_MIF2_IPCLKPORT_ACLK		0x2028
#define CLK_CON_GAT_GOUT_BLK_MIF2_UID_DDRPHY2_IPCLKPORT_PCLK			0x202c
#define CLK_CON_GAT_GOUT_BLK_MIF2_UID_DMC2_IPCLKPORT_PCLK1			0x2030
#define CLK_CON_GAT_GOUT_BLK_MIF2_UID_DMC2_IPCLKPORT_PCLK2			0x2034
#define CLK_CON_GAT_GOUT_BLK_MIF2_UID_LHM_AXI_P_MIF2_IPCLKPORT_I_CLK		0x2038
#define CLK_CON_GAT_GOUT_BLK_MIF2_UID_PPMUPPC_DEBUG2_IPCLKPORT_PCLK		0x203c
#define CLK_CON_GAT_GOUT_BLK_MIF2_UID_PPMUPPC_DVFS2_IPCLKPORT_PCLK		0x2040
#define CLK_CON_GAT_GOUT_BLK_MIF2_UID_QCH_ADAPTER_PPMUPPC_DEBUG2_IPCLKPORT_PCLK	0x2044
#define CLK_CON_GAT_GOUT_BLK_MIF2_UID_QCH_ADAPTER_PPMUPPC_DVFS2_IPCLKPORT_PCLK	0x2048
#define CLK_CON_GAT_GOUT_BLK_MIF2_UID_RSTNSYNC_CLK_MIF_BUSP2_IPCLKPORT_CLK	0x204c
#define CLK_CON_GAT_GOUT_BLK_MIF2_UID_SYSREG_MIF2_IPCLKPORT_PCLK		0x2050
#define DMYQCH_CON_CMU_MIF2_CMUREF_QCH						0x3000
#define QCH_CON_APBBR_DDRPHY2_QCH						0x3008
#define QCH_CON_APBBR_DMC2_QCH							0x300c
#define QCH_CON_APBBR_DMCTZ2_QCH						0x3010
#define QCH_CON_DMC2_QCH							0x3014
#define QCH_CON_LHM_AXI_P_MIF2_QCH						0x3018
#define QCH_CON_MIF2_CMU_MIF2_QCH						0x301c
#define QCH_CON_QCH_ADAPTER_PPMUPPC_DEBUG2_QCH					0x3020
#define QCH_CON_QCH_ADAPTER_PPMUPPC_DVFS2_QCH					0x3024
#define QCH_CON_SYSREG_MIF2_QCH							0x3028

static const unsigned long mif2_clk_regs[] __initconst = {
	PLL_LOCKTIME_PLL_MIF2,
	PLL_CON3_PLL_MIF2,
	PLL_CON0_CLKMUX_MIF2_DDRPHY2X,
	PLL_CON1_CLKMUX_MIF2_DDRPHY2X,
	PLL_CON0_MUX_CLKCMU_MIF2_BUSP_USER,
	PLL_CON1_MUX_CLKCMU_MIF2_BUSP_USER,
	MIF2_CMU_MIF2_CONTROLLER_OPTION,
	MIF2_SHORTSTOP,
	MIF2_HCHGEN_CLKMUX_CMUREF,
	CLK_CON_MUX_MUX_MIF2_CMUREF,
	CLK_CON_DIV_CLK_MIF2_BUSD,
	CLK_CON_GAT_CLK_BLK_MIF2_UID_DMC2_IPCLKPORT_SOC_CLK,
	CLK_CON_GAT_CLK_BLK_MIF2_UID_MIF2_CMU_MIF2_IPCLKPORT_PCLK,
	CLK_CON_GAT_CLK_BLK_MIF2_UID_PPMUPPC_DEBUG2_IPCLKPORT_ACLK,
	CLK_CON_GAT_CLK_BLK_MIF2_UID_PPMUPPC_DVFS2_IPCLKPORT_CLK,
	CLK_CON_GAT_CLK_BLK_MIF2_UID_RSTNSYNC_CLK_MIF_BUSD2_IPCLKPORT_CLK,
	CLK_CON_GAT_CLK_BLK_MIF2_UID_RSTNSYNC_CLK_MIF_OSCCLK2_IPCLKPORT_CLK,
	CLK_CON_GAT_GOUT_BLK_MIF2_UID_APBBR_DDRPHY2_IPCLKPORT_PCLK,
	CLK_CON_GAT_GOUT_BLK_MIF2_UID_APBBR_DMC2_IPCLKPORT_PCLK,
	CLK_CON_GAT_GOUT_BLK_MIF2_UID_APBBR_DMCTZ2_IPCLKPORT_PCLK,
	CLK_CON_GAT_GOUT_BLK_MIF2_UID_AXI2APB_MIF2_IPCLKPORT_ACLK,
	CLK_CON_GAT_GOUT_BLK_MIF2_UID_DDRPHY2_IPCLKPORT_PCLK,
	CLK_CON_GAT_GOUT_BLK_MIF2_UID_DMC2_IPCLKPORT_PCLK1,
	CLK_CON_GAT_GOUT_BLK_MIF2_UID_DMC2_IPCLKPORT_PCLK2,
	CLK_CON_GAT_GOUT_BLK_MIF2_UID_LHM_AXI_P_MIF2_IPCLKPORT_I_CLK,
	CLK_CON_GAT_GOUT_BLK_MIF2_UID_PPMUPPC_DEBUG2_IPCLKPORT_PCLK,
	CLK_CON_GAT_GOUT_BLK_MIF2_UID_PPMUPPC_DVFS2_IPCLKPORT_PCLK,
	CLK_CON_GAT_GOUT_BLK_MIF2_UID_QCH_ADAPTER_PPMUPPC_DEBUG2_IPCLKPORT_PCLK,
	CLK_CON_GAT_GOUT_BLK_MIF2_UID_QCH_ADAPTER_PPMUPPC_DVFS2_IPCLKPORT_PCLK,
	CLK_CON_GAT_GOUT_BLK_MIF2_UID_RSTNSYNC_CLK_MIF_BUSP2_IPCLKPORT_CLK,
	CLK_CON_GAT_GOUT_BLK_MIF2_UID_SYSREG_MIF2_IPCLKPORT_PCLK,
	DMYQCH_CON_CMU_MIF2_CMUREF_QCH,
	QCH_CON_APBBR_DDRPHY2_QCH,
	QCH_CON_APBBR_DMC2_QCH,
	QCH_CON_APBBR_DMCTZ2_QCH,
	QCH_CON_DMC2_QCH,
	QCH_CON_LHM_AXI_P_MIF2_QCH,
	QCH_CON_MIF2_CMU_MIF2_QCH,
	QCH_CON_QCH_ADAPTER_PPMUPPC_DEBUG2_QCH,
	QCH_CON_QCH_ADAPTER_PPMUPPC_DVFS2_QCH,
	QCH_CON_SYSREG_MIF2_QCH,
};

static const struct samsung_pll_clock mif2_pll_clks[] __initconst = {
	PLL(pll_0716x, CLK_FOUT_PLL_MIF2, "fout_pll_mif2", "oscclk",
	    PLL_LOCKTIME_PLL_MIF2, PLL_CON3_PLL_MIF2, NULL),
};

/* Parent clock list for CMU_MIF2 muxes */
PNAME(mout_mif2_busp_user_p)		= { "oscclk", "dout_cmu_mif_busp" };
PNAME(mout_mif2_cmuref_p)		= { "oscclk", "mout_mif2_busp_user" };
PNAME(mout_clkmux_mif2_ddrphy2x_p)	= { "oscclk", "gout_cmu_mif_switch",
					    "fout_pll_mif2", "fout_pll_mif2" };

static const struct samsung_mux_clock mif2_mux_clks[] __initconst = {
	MUX(CLK_MOUT_MIF2_DDRPHY2X, "mout_clkmux_mif2_ddrphy2x",
	    mout_clkmux_mif2_ddrphy2x_p, PLL_CON0_CLKMUX_MIF2_DDRPHY2X, 4, 2),
	MUX(CLK_MOUT_MIF2_BUSP_USER, "mout_mif2_busp_user",
	    mout_mif2_busp_user_p, PLL_CON0_MUX_CLKCMU_MIF2_BUSP_USER, 4, 1),
	MUX(CLK_MOUT_MIF2_CMUREF, "mout_mif2_cmuref", mout_mif2_cmuref_p,
	    CLK_CON_MUX_MUX_MIF2_CMUREF, 0, 1),
};

static const struct samsung_fixed_factor_clock mif2_ffactor_clks[] __initconst = {
	FFACTOR(CLK_MIF2_BUSD, "clk_mif2_busd", "mout_clkmux_mif2_ddrphy2x",
		1, 4, 0),
};

static const struct samsung_gate_clock mif2_gate_clks[] __initconst = {
	GATE(CLK_GOUT_MIF2_DMC2_SOC_CLK, "gout_mif2_dmc2_soc_clk",
	     "clk_mif2_busd",
	     CLK_CON_GAT_CLK_BLK_MIF2_UID_DMC2_IPCLKPORT_SOC_CLK, 21, 0, 0),
	GATE(CLK_GOUT_MIF2_CMU_MIF2_PCLK, "gout_mif2_cmu_mif2_pclk",
	     "mout_mif2_busp_user",
	     CLK_CON_GAT_CLK_BLK_MIF2_UID_MIF2_CMU_MIF2_IPCLKPORT_PCLK,
	     21, 0, 0),
	GATE(CLK_GOUT_MIF2_PPMUPPC_DEBUG2_ACLK, "gout_mif2_ppmuppc_debug2_aclk",
	     "clk_mif2_busd",
	     CLK_CON_GAT_CLK_BLK_MIF2_UID_PPMUPPC_DEBUG2_IPCLKPORT_ACLK,
	     21, 0, 0),
	GATE(CLK_GOUT_MIF2_PPMUPPC_DVFS2_CLK, "gout_mif2_ppmuppc_dvfs2_clk",
	     "clk_mif2_busd",
	     CLK_CON_GAT_CLK_BLK_MIF2_UID_PPMUPPC_DVFS2_IPCLKPORT_CLK,
	     21, 0, 0),
	GATE(CLK_GOUT_MIF2_RSTNSYNC_BUSD2, "gout_mif2_rstnsync_busd2",
	     "clk_mif2_busd",
	     CLK_CON_GAT_CLK_BLK_MIF2_UID_RSTNSYNC_CLK_MIF_BUSD2_IPCLKPORT_CLK,
	     21, 0, 0),
	GATE(CLK_GOUT_MIF2_RSTNSYNC_OSCCLK2, "gout_mif2_rstnsync_oscclk2",
	     "oscclk",
	     CLK_CON_GAT_CLK_BLK_MIF2_UID_RSTNSYNC_CLK_MIF_OSCCLK2_IPCLKPORT_CLK,
	     21, 0, 0),
	GATE(CLK_GOUT_MIF2_APBBR_DDRPHY2_PCLK, "gout_mif2_apbbr_ddrphy2_pclk",
	     "mout_mif2_busp_user",
	     CLK_CON_GAT_GOUT_BLK_MIF2_UID_APBBR_DDRPHY2_IPCLKPORT_PCLK,
	     21, 0, 0),
	GATE(CLK_GOUT_MIF2_APBBR_DMC2_PCLK, "gout_mif2_apbbr_dmc2_pclk",
	     "mout_mif2_busp_user",
	     CLK_CON_GAT_GOUT_BLK_MIF2_UID_APBBR_DMC2_IPCLKPORT_PCLK,
	     21, 0, 0),
	GATE(CLK_GOUT_MIF2_APBBR_DMCTZ2_PCLK, "gout_mif2_apbbr_dmctz2_pclk",
	     "mout_mif2_busp_user",
	     CLK_CON_GAT_GOUT_BLK_MIF2_UID_APBBR_DMCTZ2_IPCLKPORT_PCLK,
	     21, 0, 0),
	GATE(CLK_GOUT_MIF2_AXI2APB_ACLK, "gout_mif2_axi2apb_aclk",
	     "mout_mif2_busp_user",
	     CLK_CON_GAT_GOUT_BLK_MIF2_UID_AXI2APB_MIF2_IPCLKPORT_ACLK,
	     21, 0, 0),
	GATE(CLK_GOUT_MIF2_DDRPHY2_PCLK, "gout_mif2_ddrphy2_pclk",
	     "mout_mif2_busp_user",
	     CLK_CON_GAT_GOUT_BLK_MIF2_UID_DDRPHY2_IPCLKPORT_PCLK, 21, 0, 0),
	GATE(CLK_GOUT_MIF2_DMC2_PCLK1, "gout_mif2_dmc2_pclk1",
	     "mout_mif2_busp_user",
	     CLK_CON_GAT_GOUT_BLK_MIF2_UID_DMC2_IPCLKPORT_PCLK1, 21, 0, 0),
	GATE(CLK_GOUT_MIF2_DMC2_PCLK2, "gout_mif2_dmc2_pclk2",
	     "mout_mif2_busp_user",
	     CLK_CON_GAT_GOUT_BLK_MIF2_UID_DMC2_IPCLKPORT_PCLK2, 21, 0, 0),
	GATE(CLK_GOUT_MIF2_LHM_AXI_P_CLK, "gout_mif2_lhm_axi_p_clk",
	     "mout_mif2_busp_user",
	     CLK_CON_GAT_GOUT_BLK_MIF2_UID_LHM_AXI_P_MIF2_IPCLKPORT_I_CLK,
	     21, 0, 0),
	GATE(CLK_GOUT_MIF2_PPMUPPC_DEBUG2_PCLK,
	     "gout_mif2_ppmuppc_debug2_pclk", "mout_mif2_busp_user",
	     CLK_CON_GAT_GOUT_BLK_MIF2_UID_PPMUPPC_DEBUG2_IPCLKPORT_PCLK,
	     21, 0, 0),
	GATE(CLK_GOUT_MIF2_PPMUPPC_DVFS2_PCLK, "gout_mif2_ppmuppc_dvfs2_pclk",
	     "mout_mif2_busp_user",
	     CLK_CON_GAT_GOUT_BLK_MIF2_UID_PPMUPPC_DVFS2_IPCLKPORT_PCLK,
	     21, 0, 0),
	GATE(CLK_GOUT_MIF2_QCH_ADAPTER_PPMUPPC_DEBUG2_PCLK,
	     "gout_mif2_qch_adapter_ppmuppc_debug2_pclk", "mout_mif2_busp_user",
	     CLK_CON_GAT_GOUT_BLK_MIF2_UID_QCH_ADAPTER_PPMUPPC_DEBUG2_IPCLKPORT_PCLK,
	     21, 0, 0),
	GATE(CLK_GOUT_MIF2_QCH_ADAPTER_PPMUPPC_DVFS2_PCLK,
	     "gout_mif2_qch_adapter_ppmuppc_dvfs2_pclk", "mout_mif2_busp_user",
	     CLK_CON_GAT_GOUT_BLK_MIF2_UID_QCH_ADAPTER_PPMUPPC_DVFS2_IPCLKPORT_PCLK,
	     21, 0, 0),
	GATE(CLK_GOUT_MIF2_RSTNSYNC_BUSP2, "gout_mif2_rstnsync_busp2",
	     "mout_mif2_busp_user",
	     CLK_CON_GAT_GOUT_BLK_MIF2_UID_RSTNSYNC_CLK_MIF_BUSP2_IPCLKPORT_CLK,
	     21, 0, 0),
	GATE(CLK_GOUT_MIF2_SYSREG_PCLK, "gout_mif2_sysreg_pclk",
	     "mout_mif2_busp_user",
	     CLK_CON_GAT_GOUT_BLK_MIF2_UID_SYSREG_MIF2_IPCLKPORT_PCLK,
	     21, 0, 0),
};

static const struct samsung_cmu_info mif2_cmu_info __initconst = {
	.pll_clks		= mif2_pll_clks,
	.nr_pll_clks		= ARRAY_SIZE(mif2_pll_clks),
	.mux_clks		= mif2_mux_clks,
	.nr_mux_clks		= ARRAY_SIZE(mif2_mux_clks),
	.fixed_factor_clks	= mif2_ffactor_clks,
	.nr_fixed_factor_clks	= ARRAY_SIZE(mif2_ffactor_clks),
	.gate_clks		= mif2_gate_clks,
	.nr_gate_clks		= ARRAY_SIZE(mif2_gate_clks),
	.nr_clk_ids		= CLKS_NR_MIF2,
	.clk_regs		= mif2_clk_regs,
	.nr_clk_regs		= ARRAY_SIZE(mif2_clk_regs),
	.sysreg_clk_regs        = dcrg_sysreg,
	.nr_sysreg_clk_regs     = ARRAY_SIZE(dcrg_sysreg),
	.clk_name		= "busp",
	.auto_clock_gate	= true,
	.gate_dbg_offset	= EXYNOS990_GATE_DBG_OFFSET,
	.drcg_offset		= EXYNOS990_DRCG_EN_OFFSET,
};

/* ---- CMU_MIF3 ------------------------------------------------------------ */

/* Register Offset definitions for CMU_MIF3 (0x1bf00000) */
#define PLL_LOCKTIME_PLL_MIF3							0x0000
#define PLL_CON3_PLL_MIF3							0x010c
#define PLL_CON0_CLKMUX_MIF3_DDRPHY2X						0x0600
#define PLL_CON1_CLKMUX_MIF3_DDRPHY2X						0x0604
#define PLL_CON0_MUX_CLKCMU_MIF3_BUSP_USER					0x0610
#define PLL_CON1_MUX_CLKCMU_MIF3_BUSP_USER					0x0614
#define MIF3_CMU_MIF3_CONTROLLER_OPTION						0x0800
#define MIF3_SHORTSTOP								0x0820
#define MIF3_HCHGEN_CLKMUX_CMUREF						0x0850
#define CLK_CON_MUX_MUX_MIF3_CMUREF						0x1000
#define CLK_CON_DIV_CLK_MIF3_BUSD						0x1800
#define CLK_CON_GAT_CLK_BLK_MIF3_UID_DMC3_IPCLKPORT_SOC_CLK			0x2000
#define CLK_CON_GAT_CLK_BLK_MIF3_UID_MIF3_CMU_MIF3_IPCLKPORT_PCLK		0x2004
#define CLK_CON_GAT_CLK_BLK_MIF3_UID_PPMUPPC_DEBUG3_IPCLKPORT_ACLK		0x2008
#define CLK_CON_GAT_CLK_BLK_MIF3_UID_PPMUPPC_DVFS3_IPCLKPORT_CLK		0x200c
#define CLK_CON_GAT_CLK_BLK_MIF3_UID_RSTNSYNC_CLK_MIF_BUSD3_IPCLKPORT_CLK	0x2010
#define CLK_CON_GAT_CLK_BLK_MIF3_UID_RSTNSYNC_CLK_MIF_OSCCLK3_IPCLKPORT_CLK	0x2014
#define CLK_CON_GAT_GOUT_BLK_MIF3_UID_APBBR_DDRPHY3_IPCLKPORT_PCLK		0x201c
#define CLK_CON_GAT_GOUT_BLK_MIF3_UID_APBBR_DMC3_IPCLKPORT_PCLK			0x2020
#define CLK_CON_GAT_GOUT_BLK_MIF3_UID_APBBR_DMCTZ3_IPCLKPORT_PCLK		0x2024
#define CLK_CON_GAT_GOUT_BLK_MIF3_UID_AXI2APB_MIF3_IPCLKPORT_ACLK		0x2028
#define CLK_CON_GAT_GOUT_BLK_MIF3_UID_DDRPHY3_IPCLKPORT_PCLK			0x202c
#define CLK_CON_GAT_GOUT_BLK_MIF3_UID_DMC3_IPCLKPORT_PCLK1			0x2030
#define CLK_CON_GAT_GOUT_BLK_MIF3_UID_DMC3_IPCLKPORT_PCLK2			0x2034
#define CLK_CON_GAT_GOUT_BLK_MIF3_UID_LHM_AXI_P_MIF3_IPCLKPORT_I_CLK		0x2038
#define CLK_CON_GAT_GOUT_BLK_MIF3_UID_PPMUPPC_DEBUG3_IPCLKPORT_PCLK		0x203c
#define CLK_CON_GAT_GOUT_BLK_MIF3_UID_PPMUPPC_DVFS3_IPCLKPORT_PCLK		0x2040
#define CLK_CON_GAT_GOUT_BLK_MIF3_UID_QCH_ADAPTER_PPMUPPC_DEBUG3_IPCLKPORT_PCLK	0x2044
#define CLK_CON_GAT_GOUT_BLK_MIF3_UID_QCH_ADAPTER_PPMUPPC_DVFS3_IPCLKPORT_PCLK	0x2048
#define CLK_CON_GAT_GOUT_BLK_MIF3_UID_RSTNSYNC_CLK_MIF_BUSP3_IPCLKPORT_CLK	0x204c
#define CLK_CON_GAT_GOUT_BLK_MIF3_UID_SYSREG_MIF3_IPCLKPORT_PCLK		0x2050
#define DMYQCH_CON_CMU_MIF3_CMUREF_QCH						0x3000
#define QCH_CON_APBBR_DDRPHY3_QCH						0x3008
#define QCH_CON_APBBR_DMC3_QCH							0x300c
#define QCH_CON_APBBR_DMCTZ3_QCH						0x3010
#define QCH_CON_DMC3_QCH							0x3014
#define QCH_CON_LHM_AXI_P_MIF3_QCH						0x3018
#define QCH_CON_MIF3_CMU_MIF3_QCH						0x301c
#define QCH_CON_QCH_ADAPTER_PPMUPPC_DEBUG3_QCH					0x3020
#define QCH_CON_QCH_ADAPTER_PPMUPPC_DVFS3_QCH					0x3024
#define QCH_CON_SYSREG_MIF3_QCH							0x3028

static const unsigned long mif3_clk_regs[] __initconst = {
	PLL_LOCKTIME_PLL_MIF3,
	PLL_CON3_PLL_MIF3,
	PLL_CON0_CLKMUX_MIF3_DDRPHY2X,
	PLL_CON1_CLKMUX_MIF3_DDRPHY2X,
	PLL_CON0_MUX_CLKCMU_MIF3_BUSP_USER,
	PLL_CON1_MUX_CLKCMU_MIF3_BUSP_USER,
	MIF3_CMU_MIF3_CONTROLLER_OPTION,
	MIF3_SHORTSTOP,
	CLK_CON_MUX_MUX_MIF3_CMUREF,
	CLK_CON_DIV_CLK_MIF3_BUSD,
	CLK_CON_GAT_CLK_BLK_MIF3_UID_DMC3_IPCLKPORT_SOC_CLK,
	CLK_CON_GAT_CLK_BLK_MIF3_UID_MIF3_CMU_MIF3_IPCLKPORT_PCLK,
	CLK_CON_GAT_CLK_BLK_MIF3_UID_PPMUPPC_DEBUG3_IPCLKPORT_ACLK,
	CLK_CON_GAT_CLK_BLK_MIF3_UID_PPMUPPC_DVFS3_IPCLKPORT_CLK,
	CLK_CON_GAT_CLK_BLK_MIF3_UID_RSTNSYNC_CLK_MIF_BUSD3_IPCLKPORT_CLK,
	CLK_CON_GAT_CLK_BLK_MIF3_UID_RSTNSYNC_CLK_MIF_OSCCLK3_IPCLKPORT_CLK,
	CLK_CON_GAT_GOUT_BLK_MIF3_UID_APBBR_DDRPHY3_IPCLKPORT_PCLK,
	CLK_CON_GAT_GOUT_BLK_MIF3_UID_APBBR_DMC3_IPCLKPORT_PCLK,
	CLK_CON_GAT_GOUT_BLK_MIF3_UID_APBBR_DMCTZ3_IPCLKPORT_PCLK,
	CLK_CON_GAT_GOUT_BLK_MIF3_UID_AXI2APB_MIF3_IPCLKPORT_ACLK,
	CLK_CON_GAT_GOUT_BLK_MIF3_UID_DDRPHY3_IPCLKPORT_PCLK,
	CLK_CON_GAT_GOUT_BLK_MIF3_UID_DMC3_IPCLKPORT_PCLK1,
	CLK_CON_GAT_GOUT_BLK_MIF3_UID_DMC3_IPCLKPORT_PCLK2,
	CLK_CON_GAT_GOUT_BLK_MIF3_UID_LHM_AXI_P_MIF3_IPCLKPORT_I_CLK,
	CLK_CON_GAT_GOUT_BLK_MIF3_UID_PPMUPPC_DEBUG3_IPCLKPORT_PCLK,
	CLK_CON_GAT_GOUT_BLK_MIF3_UID_PPMUPPC_DVFS3_IPCLKPORT_PCLK,
	CLK_CON_GAT_GOUT_BLK_MIF3_UID_QCH_ADAPTER_PPMUPPC_DEBUG3_IPCLKPORT_PCLK,
	CLK_CON_GAT_GOUT_BLK_MIF3_UID_QCH_ADAPTER_PPMUPPC_DVFS3_IPCLKPORT_PCLK,
	CLK_CON_GAT_GOUT_BLK_MIF3_UID_RSTNSYNC_CLK_MIF_BUSP3_IPCLKPORT_CLK,
	CLK_CON_GAT_GOUT_BLK_MIF3_UID_SYSREG_MIF3_IPCLKPORT_PCLK,
	DMYQCH_CON_CMU_MIF3_CMUREF_QCH,
	QCH_CON_APBBR_DDRPHY3_QCH,
	QCH_CON_APBBR_DMC3_QCH,
	QCH_CON_APBBR_DMCTZ3_QCH,
	QCH_CON_DMC3_QCH,
	QCH_CON_LHM_AXI_P_MIF3_QCH,
	QCH_CON_MIF3_CMU_MIF3_QCH,
	QCH_CON_QCH_ADAPTER_PPMUPPC_DEBUG3_QCH,
	QCH_CON_QCH_ADAPTER_PPMUPPC_DVFS3_QCH,
	QCH_CON_SYSREG_MIF3_QCH,
};

static const struct samsung_pll_clock mif3_pll_clks[] __initconst = {
	PLL(pll_0716x, CLK_FOUT_PLL_MIF3, "fout_pll_mif3", "oscclk",
	    PLL_LOCKTIME_PLL_MIF3, PLL_CON3_PLL_MIF3, NULL),
};

/* Parent clock list for CMU_MIF3 muxes */
PNAME(mout_mif3_busp_user_p)		= { "oscclk", "dout_cmu_mif_busp" };
PNAME(mout_mif3_cmuref_p)		= { "oscclk", "mout_mif3_busp_user" };
PNAME(mout_clkmux_mif3_ddrphy2x_p)	= { "oscclk", "gout_cmu_mif_switch",
					    "fout_pll_mif3", "fout_pll_mif3" };

static const struct samsung_mux_clock mif3_mux_clks[] __initconst = {
	MUX(CLK_MOUT_MIF3_DDRPHY2X, "mout_clkmux_mif3_ddrphy2x",
	    mout_clkmux_mif3_ddrphy2x_p, PLL_CON0_CLKMUX_MIF3_DDRPHY2X, 4, 2),
	MUX(CLK_MOUT_MIF3_BUSP_USER, "mout_mif3_busp_user",
	    mout_mif3_busp_user_p, PLL_CON0_MUX_CLKCMU_MIF3_BUSP_USER, 4, 1),
	MUX(CLK_MOUT_MIF3_CMUREF, "mout_mif3_cmuref", mout_mif3_cmuref_p,
	    CLK_CON_MUX_MUX_MIF3_CMUREF, 0, 1),
};

static const struct samsung_fixed_factor_clock mif3_ffactor_clks[] __initconst = {
	FFACTOR(CLK_MIF3_BUSD, "clk_mif3_busd", "mout_clkmux_mif3_ddrphy2x",
		1, 4, 0),
};

static const struct samsung_gate_clock mif3_gate_clks[] __initconst = {
	GATE(CLK_GOUT_MIF3_DMC3_SOC_CLK, "gout_mif3_dmc3_soc_clk",
	     "clk_mif3_busd",
	     CLK_CON_GAT_CLK_BLK_MIF3_UID_DMC3_IPCLKPORT_SOC_CLK, 21, 0, 0),
	GATE(CLK_GOUT_MIF3_CMU_MIF3_PCLK, "gout_mif3_cmu_mif3_pclk",
	     "mout_mif3_busp_user",
	     CLK_CON_GAT_CLK_BLK_MIF3_UID_MIF3_CMU_MIF3_IPCLKPORT_PCLK,
	     21, 0, 0),
	GATE(CLK_GOUT_MIF3_PPMUPPC_DEBUG3_ACLK, "gout_mif3_ppmuppc_debug3_aclk",
	     "clk_mif3_busd",
	     CLK_CON_GAT_CLK_BLK_MIF3_UID_PPMUPPC_DEBUG3_IPCLKPORT_ACLK,
	     21, 0, 0),
	GATE(CLK_GOUT_MIF3_PPMUPPC_DVFS3_CLK, "gout_mif3_ppmuppc_dvfs3_clk",
	     "clk_mif3_busd",
	     CLK_CON_GAT_CLK_BLK_MIF3_UID_PPMUPPC_DVFS3_IPCLKPORT_CLK,
	     21, 0, 0),
	GATE(CLK_GOUT_MIF3_RSTNSYNC_BUSD3, "gout_mif3_rstnsync_busd3",
	     "clk_mif3_busd",
	     CLK_CON_GAT_CLK_BLK_MIF3_UID_RSTNSYNC_CLK_MIF_BUSD3_IPCLKPORT_CLK,
	     21, 0, 0),
	GATE(CLK_GOUT_MIF3_RSTNSYNC_OSCCLK3, "gout_mif3_rstnsync_oscclk3",
	     "oscclk",
	     CLK_CON_GAT_CLK_BLK_MIF3_UID_RSTNSYNC_CLK_MIF_OSCCLK3_IPCLKPORT_CLK,
	     21, 0, 0),
	GATE(CLK_GOUT_MIF3_APBBR_DDRPHY3_PCLK, "gout_mif3_apbbr_ddrphy3_pclk",
	     "mout_mif3_busp_user",
	     CLK_CON_GAT_GOUT_BLK_MIF3_UID_APBBR_DDRPHY3_IPCLKPORT_PCLK,
	     21, 0, 0),
	GATE(CLK_GOUT_MIF3_APBBR_DMC3_PCLK, "gout_mif3_apbbr_dmc3_pclk",
	     "mout_mif3_busp_user",
	     CLK_CON_GAT_GOUT_BLK_MIF3_UID_APBBR_DMC3_IPCLKPORT_PCLK,
	     21, 0, 0),
	GATE(CLK_GOUT_MIF3_APBBR_DMCTZ3_PCLK, "gout_mif3_apbbr_dmctz3_pclk",
	     "mout_mif3_busp_user",
	     CLK_CON_GAT_GOUT_BLK_MIF3_UID_APBBR_DMCTZ3_IPCLKPORT_PCLK,
	     21, 0, 0),
	GATE(CLK_GOUT_MIF3_AXI2APB_ACLK, "gout_mif3_axi2apb_aclk",
	     "mout_mif3_busp_user",
	     CLK_CON_GAT_GOUT_BLK_MIF3_UID_AXI2APB_MIF3_IPCLKPORT_ACLK,
	     21, 0, 0),
	GATE(CLK_GOUT_MIF3_DDRPHY3_PCLK, "gout_mif3_ddrphy3_pclk",
	     "mout_mif3_busp_user",
	     CLK_CON_GAT_GOUT_BLK_MIF3_UID_DDRPHY3_IPCLKPORT_PCLK, 21, 0, 0),
	GATE(CLK_GOUT_MIF3_DMC3_PCLK1, "gout_mif3_dmc3_pclk1",
	     "mout_mif3_busp_user",
	     CLK_CON_GAT_GOUT_BLK_MIF3_UID_DMC3_IPCLKPORT_PCLK1, 21, 0, 0),
	GATE(CLK_GOUT_MIF3_DMC3_PCLK2, "gout_mif3_dmc3_pclk2",
	     "mout_mif3_busp_user",
	     CLK_CON_GAT_GOUT_BLK_MIF3_UID_DMC3_IPCLKPORT_PCLK2, 21, 0, 0),
	GATE(CLK_GOUT_MIF3_LHM_AXI_P_CLK, "gout_mif3_lhm_axi_p_clk",
	     "mout_mif3_busp_user",
	     CLK_CON_GAT_GOUT_BLK_MIF3_UID_LHM_AXI_P_MIF3_IPCLKPORT_I_CLK,
	     21, 0, 0),
	GATE(CLK_GOUT_MIF3_PPMUPPC_DEBUG3_PCLK,
	     "gout_mif3_ppmuppc_debug3_pclk", "mout_mif3_busp_user",
	     CLK_CON_GAT_GOUT_BLK_MIF3_UID_PPMUPPC_DEBUG3_IPCLKPORT_PCLK,
	     21, 0, 0),
	GATE(CLK_GOUT_MIF3_PPMUPPC_DVFS3_PCLK, "gout_mif3_ppmuppc_dvfs3_pclk",
	     "mout_mif3_busp_user",
	     CLK_CON_GAT_GOUT_BLK_MIF3_UID_PPMUPPC_DVFS3_IPCLKPORT_PCLK,
	     21, 0, 0),
	GATE(CLK_GOUT_MIF3_QCH_ADAPTER_PPMUPPC_DEBUG3_PCLK,
	     "gout_mif3_qch_adapter_ppmuppc_debug3_pclk", "mout_mif3_busp_user",
	     CLK_CON_GAT_GOUT_BLK_MIF3_UID_QCH_ADAPTER_PPMUPPC_DEBUG3_IPCLKPORT_PCLK,
	     21, 0, 0),
	GATE(CLK_GOUT_MIF3_QCH_ADAPTER_PPMUPPC_DVFS3_PCLK,
	     "gout_mif3_qch_adapter_ppmuppc_dvfs3_pclk", "mout_mif3_busp_user",
	     CLK_CON_GAT_GOUT_BLK_MIF3_UID_QCH_ADAPTER_PPMUPPC_DVFS3_IPCLKPORT_PCLK,
	     21, 0, 0),
	GATE(CLK_GOUT_MIF3_RSTNSYNC_BUSP3, "gout_mif3_rstnsync_busp3",
	     "mout_mif3_busp_user",
	     CLK_CON_GAT_GOUT_BLK_MIF3_UID_RSTNSYNC_CLK_MIF_BUSP3_IPCLKPORT_CLK,
	     21, 0, 0),
	GATE(CLK_GOUT_MIF3_SYSREG_PCLK, "gout_mif3_sysreg_pclk",
	     "mout_mif3_busp_user",
	     CLK_CON_GAT_GOUT_BLK_MIF3_UID_SYSREG_MIF3_IPCLKPORT_PCLK,
	     21, 0, 0),
};

static const struct samsung_cmu_info mif3_cmu_info __initconst = {
	.pll_clks		= mif3_pll_clks,
	.nr_pll_clks		= ARRAY_SIZE(mif3_pll_clks),
	.mux_clks		= mif3_mux_clks,
	.nr_mux_clks		= ARRAY_SIZE(mif3_mux_clks),
	.fixed_factor_clks	= mif3_ffactor_clks,
	.nr_fixed_factor_clks	= ARRAY_SIZE(mif3_ffactor_clks),
	.gate_clks		= mif3_gate_clks,
	.nr_gate_clks		= ARRAY_SIZE(mif3_gate_clks),
	.nr_clk_ids		= CLKS_NR_MIF3,
	.clk_regs		= mif3_clk_regs,
	.nr_clk_regs		= ARRAY_SIZE(mif3_clk_regs),
	.sysreg_clk_regs        = dcrg_sysreg,
	.nr_sysreg_clk_regs     = ARRAY_SIZE(dcrg_sysreg),
	.clk_name		= "busp",
	.auto_clock_gate	= true,
	.gate_dbg_offset	= EXYNOS990_GATE_DBG_OFFSET,
	.drcg_offset		= EXYNOS990_DRCG_EN_OFFSET,
};

/* ---- CMU_APM ------------------------------------------------------------ */

/* Register Offset definitions for CMU_APM (0x15800000) */
#define PLL_CON0_MUX_CLKCMU_APM_BUS_USER						0x0600
#define PLL_CON1_MUX_CLKCMU_APM_BUS_USER						0x0604
#define PLL_CON0_MUX_CLKMUX_APM_RCO_I3C_CP_USER						0x0610
#define PLL_CON1_MUX_CLKMUX_APM_RCO_I3C_CP_USER						0x0614
#define PLL_CON0_MUX_CLKMUX_APM_RCO_I3C_PMIC_USER					0x0620
#define PLL_CON1_MUX_CLKMUX_APM_RCO_I3C_PMIC_USER					0x0624
#define PLL_CON0_MUX_CLKMUX_APM_RCO_USER						0x0630
#define PLL_CON1_MUX_CLKMUX_APM_RCO_USER						0x0634
#define PLL_CON0_MUX_DLL_USER								0x0640
#define PLL_CON1_MUX_DLL_USER								0x0644
#define APM_CMU_APM_CONTROLLER_OPTION							0x0800
#define CLKOUT_CON_BLK_APM_CMU_APM_CLKOUT0						0x0810
#define CLKOUT_CON_BLK_APM_CMU_APM_CLKOUT1						0x0814
#define CLK_CON_MUX_MUX_CLKCMU_CMGP_BUS							0x1000
#define CLK_CON_MUX_MUX_CLKCMU_VTS_BUS							0x1004
#define CLK_CON_MUX_MUX_CLK_APM_BUS							0x1008
#define CLK_CON_MUX_MUX_CLK_APM_I3C_CP							0x100c
#define CLK_CON_MUX_MUX_CLK_APM_I3C_PMIC						0x1010
#define CLK_CON_DIV_CLKCMU_CMGP_BUS							0x1800
#define CLK_CON_DIV_CLKCMU_VTS_BUS							0x1804
#define CLK_CON_DIV_DIV_CLK_APM_BUS							0x1808
#define CLK_CON_DIV_DIV_CLK_APM_I3C_CP							0x180c
#define CLK_CON_DIV_DIV_CLK_APM_I3C_PMIC						0x1810
#define CLK_CON_GAT_CLK_BLK_APM_UID_APM_CMU_APM_IPCLKPORT_PCLK				0x2000
#define CLK_CON_GAT_CLK_BLK_APM_UID_RSTNSYNC_CLK_APM_OSCCLK_IPCLKPORT_CLK		0x2004
#define CLK_CON_GAT_CLK_BLK_APM_UID_RSTNSYNC_CLK_APM_OSCCLK_RCO_IPCLKPORT_CLK		0x2008
#define CLK_CON_GAT_GATE_CLKCMU_CMGP_BUS						0x200c
#define CLK_CON_GAT_GATE_CLKCMU_VTS_BUS							0x2010
#define CLK_CON_GAT_GOUT_BLK_APM_UID_APBIF_GPIO_ALIVE_IPCLKPORT_PCLK			0x2014
#define CLK_CON_GAT_GOUT_BLK_APM_UID_APBIF_PMU_ALIVE_IPCLKPORT_PCLK			0x2018
#define CLK_CON_GAT_GOUT_BLK_APM_UID_APBIF_RTC_IPCLKPORT_PCLK				0x201c
#define CLK_CON_GAT_GOUT_BLK_APM_UID_APBIF_TOP_RTC_IPCLKPORT_PCLK			0x2020
#define CLK_CON_GAT_GOUT_BLK_APM_UID_DTZPC_APM_IPCLKPORT_PCLK				0x2024
#define CLK_CON_GAT_GOUT_BLK_APM_UID_GREBEINTEGRATION_IPCLKPORT_HCLK			0x2028
#define CLK_CON_GAT_GOUT_BLK_APM_UID_I3C_APM_CP_IPCLKPORT_I_PCLK			0x202c
#define CLK_CON_GAT_GOUT_BLK_APM_UID_I3C_APM_CP_IPCLKPORT_I_SCLK			0x2030
#define CLK_CON_GAT_GOUT_BLK_APM_UID_I3C_APM_PMIC_IPCLKPORT_I_PCLK			0x2034
#define CLK_CON_GAT_GOUT_BLK_APM_UID_I3C_APM_PMIC_IPCLKPORT_I_SCLK			0x2038
#define CLK_CON_GAT_GOUT_BLK_APM_UID_INTMEM_IPCLKPORT_ACLK				0x203c
#define CLK_CON_GAT_GOUT_BLK_APM_UID_INTMEM_IPCLKPORT_PCLK				0x2040
#define CLK_CON_GAT_GOUT_BLK_APM_UID_LHM_AXI_C_VTS_IPCLKPORT_I_CLK			0x2044
#define CLK_CON_GAT_GOUT_BLK_APM_UID_LHM_AXI_P_APM_IPCLKPORT_I_CLK			0x2048
#define CLK_CON_GAT_GOUT_BLK_APM_UID_LHS_AXI_C_CMGP_IPCLKPORT_I_CLK			0x204c
#define CLK_CON_GAT_GOUT_BLK_APM_UID_LHS_AXI_D_APM_IPCLKPORT_I_CLK			0x2050
#define CLK_CON_GAT_GOUT_BLK_APM_UID_LHS_AXI_G_DBGCORE_IPCLKPORT_I_CLK			0x2054
#define CLK_CON_GAT_GOUT_BLK_APM_UID_LHS_AXI_G_SCAN2DRAM_IPCLKPORT_I_CLK		0x2058
#define CLK_CON_GAT_GOUT_BLK_APM_UID_LHS_AXI_LP_VTS_IPCLKPORT_I_CLK			0x205c
#define CLK_CON_GAT_GOUT_BLK_APM_UID_MAILBOX_APM_AP_IPCLKPORT_PCLK			0x2060
#define CLK_CON_GAT_GOUT_BLK_APM_UID_MAILBOX_APM_VTS_IPCLKPORT_PCLK			0x2064
#define CLK_CON_GAT_GOUT_BLK_APM_UID_MAILBOX_AP_DBGCORE_IPCLKPORT_PCLK			0x2068
#define CLK_CON_GAT_GOUT_BLK_APM_UID_PEM_IPCLKPORT_I_CLK				0x206c
#define CLK_CON_GAT_GOUT_BLK_APM_UID_PMU_INTR_GEN_IPCLKPORT_PCLK			0x2070
#define CLK_CON_GAT_GOUT_BLK_APM_UID_ROM_CRC32_HOST_IPCLKPORT_ACLK			0x2074
#define CLK_CON_GAT_GOUT_BLK_APM_UID_ROM_CRC32_HOST_IPCLKPORT_PCLK			0x2078
#define CLK_CON_GAT_GOUT_BLK_APM_UID_RSTNSYNC_CLK_APM_BUS_IPCLKPORT_CLK			0x207c
#define CLK_CON_GAT_GOUT_BLK_APM_UID_RSTNSYNC_CLK_APM_I3C_CP_IPCLKPORT_CLK		0x2080
#define CLK_CON_GAT_GOUT_BLK_APM_UID_RSTNSYNC_CLK_APM_I3C_PMIC_IPCLKPORT_CLK		0x2084
#define CLK_CON_GAT_GOUT_BLK_APM_UID_SPEEDY_APM_IPCLKPORT_PCLK				0x2088
#define CLK_CON_GAT_GOUT_BLK_APM_UID_SPEEDY_SUB_APM_IPCLKPORT_PCLK			0x208c
#define CLK_CON_GAT_GOUT_BLK_APM_UID_SS_DBGCORE_IPCLKPORT_SS_DBGCORE_IPCLKPORT_HCLK	0x2090
#define CLK_CON_GAT_GOUT_BLK_APM_UID_SYSREG_APM_IPCLKPORT_PCLK				0x2094
#define CLK_CON_GAT_GOUT_BLK_APM_UID_VGEN_LITE_APM_IPCLKPORT_CLK			0x2098
#define CLK_CON_GAT_GOUT_BLK_APM_UID_WDT_APM_IPCLKPORT_PCLK				0x209c
#define CLK_CON_GAT_GOUT_BLK_APM_UID_XIU_DP_APM_IPCLKPORT_ACLK				0x20a0
#define DMYQCH_CON_I3C_APM_CP_QCH_S							0x3000
#define DMYQCH_CON_I3C_APM_PMIC_QCH_S							0x3004
#define MEMPG_CON_INTMEM_2								0x300c
#define MEMPG_CON_SS_DBGCORE_3								0x3010
#define MEMPG_CON_XIU_DP_APM_1								0x3014
#define QCH_CON_APBIF_GPIO_ALIVE_QCH							0x3034
#define QCH_CON_APBIF_PMU_ALIVE_QCH							0x3038
#define QCH_CON_APBIF_RTC_QCH								0x303c
#define QCH_CON_APBIF_TOP_RTC_QCH							0x3040
#define QCH_CON_APM_CMU_APM_QCH								0x3044
#define QCH_CON_DTZPC_APM_QCH								0x3048
#define QCH_CON_GREBEINTEGRATION_QCH_DBG						0x304c
#define QCH_CON_GREBEINTEGRATION_QCH_GREBE						0x3050
#define QCH_CON_I3C_APM_CP_QCH_P							0x3054
#define QCH_CON_I3C_APM_PMIC_QCH_P							0x3058
#define QCH_CON_INTMEM_QCH								0x305c
#define QCH_CON_LHM_AXI_C_VTS_QCH							0x3060
#define QCH_CON_LHM_AXI_P_APM_QCH							0x3064
#define QCH_CON_LHS_AXI_C_CMGP_QCH							0x3068
#define QCH_CON_LHS_AXI_D_APM_QCH							0x306c
#define QCH_CON_LHS_AXI_G_DBGCORE_QCH							0x3070
#define QCH_CON_LHS_AXI_G_SCAN2DRAM_QCH							0x3074
#define QCH_CON_LHS_AXI_LP_VTS_QCH							0x3078
#define QCH_CON_MAILBOX_APM_AP_QCH							0x307c
#define QCH_CON_MAILBOX_APM_VTS_QCH							0x3080
#define QCH_CON_MAILBOX_AP_DBGCORE_QCH							0x3084
#define QCH_CON_PEM_QCH									0x3088
#define QCH_CON_PMU_INTR_GEN_QCH							0x308c
#define QCH_CON_ROM_CRC32_HOST_QCH							0x3090
#define QCH_CON_RSTNSYNC_CLK_APM_BUS_QCH_GREBE						0x3094
#define QCH_CON_RSTNSYNC_CLK_APM_BUS_QCH_GREBE_DBG					0x3098
#define QCH_CON_SPEEDY_APM_QCH								0x309c
#define QCH_CON_SPEEDY_SUB_APM_QCH							0x30a0
#define QCH_CON_SS_DBGCORE_QCH_DBG							0x30a4
#define QCH_CON_SS_DBGCORE_QCH_GREBE							0x30a8
#define QCH_CON_SYSREG_APM_QCH								0x30ac
#define QCH_CON_VGEN_LITE_APM_QCH							0x30b0
#define QCH_CON_WDT_APM_QCH								0x30b4

static const unsigned long apm_clk_regs[] __initconst = {
	PLL_CON0_MUX_CLKCMU_APM_BUS_USER,
	PLL_CON1_MUX_CLKCMU_APM_BUS_USER,
	PLL_CON0_MUX_CLKMUX_APM_RCO_I3C_CP_USER,
	PLL_CON1_MUX_CLKMUX_APM_RCO_I3C_CP_USER,
	PLL_CON0_MUX_CLKMUX_APM_RCO_I3C_PMIC_USER,
	PLL_CON1_MUX_CLKMUX_APM_RCO_I3C_PMIC_USER,
	PLL_CON0_MUX_CLKMUX_APM_RCO_USER,
	PLL_CON1_MUX_CLKMUX_APM_RCO_USER,
	PLL_CON0_MUX_DLL_USER,
	PLL_CON1_MUX_DLL_USER,
	APM_CMU_APM_CONTROLLER_OPTION,
	CLKOUT_CON_BLK_APM_CMU_APM_CLKOUT0,
	CLKOUT_CON_BLK_APM_CMU_APM_CLKOUT1,
	CLK_CON_MUX_MUX_CLKCMU_CMGP_BUS,
	CLK_CON_MUX_MUX_CLKCMU_VTS_BUS,
	CLK_CON_MUX_MUX_CLK_APM_BUS,
	CLK_CON_MUX_MUX_CLK_APM_I3C_CP,
	CLK_CON_MUX_MUX_CLK_APM_I3C_PMIC,
	CLK_CON_DIV_CLKCMU_CMGP_BUS,
	CLK_CON_DIV_CLKCMU_VTS_BUS,
	CLK_CON_DIV_DIV_CLK_APM_BUS,
	CLK_CON_DIV_DIV_CLK_APM_I3C_CP,
	CLK_CON_DIV_DIV_CLK_APM_I3C_PMIC,
	CLK_CON_GAT_CLK_BLK_APM_UID_APM_CMU_APM_IPCLKPORT_PCLK,
	CLK_CON_GAT_CLK_BLK_APM_UID_RSTNSYNC_CLK_APM_OSCCLK_IPCLKPORT_CLK,
	CLK_CON_GAT_CLK_BLK_APM_UID_RSTNSYNC_CLK_APM_OSCCLK_RCO_IPCLKPORT_CLK,
	CLK_CON_GAT_GATE_CLKCMU_CMGP_BUS,
	CLK_CON_GAT_GATE_CLKCMU_VTS_BUS,
	CLK_CON_GAT_GOUT_BLK_APM_UID_APBIF_GPIO_ALIVE_IPCLKPORT_PCLK,
	CLK_CON_GAT_GOUT_BLK_APM_UID_APBIF_PMU_ALIVE_IPCLKPORT_PCLK,
	CLK_CON_GAT_GOUT_BLK_APM_UID_APBIF_RTC_IPCLKPORT_PCLK,
	CLK_CON_GAT_GOUT_BLK_APM_UID_APBIF_TOP_RTC_IPCLKPORT_PCLK,
	CLK_CON_GAT_GOUT_BLK_APM_UID_DTZPC_APM_IPCLKPORT_PCLK,
	CLK_CON_GAT_GOUT_BLK_APM_UID_GREBEINTEGRATION_IPCLKPORT_HCLK,
	CLK_CON_GAT_GOUT_BLK_APM_UID_I3C_APM_CP_IPCLKPORT_I_PCLK,
	CLK_CON_GAT_GOUT_BLK_APM_UID_I3C_APM_CP_IPCLKPORT_I_SCLK,
	CLK_CON_GAT_GOUT_BLK_APM_UID_I3C_APM_PMIC_IPCLKPORT_I_PCLK,
	CLK_CON_GAT_GOUT_BLK_APM_UID_I3C_APM_PMIC_IPCLKPORT_I_SCLK,
	CLK_CON_GAT_GOUT_BLK_APM_UID_INTMEM_IPCLKPORT_ACLK,
	CLK_CON_GAT_GOUT_BLK_APM_UID_INTMEM_IPCLKPORT_PCLK,
	CLK_CON_GAT_GOUT_BLK_APM_UID_LHM_AXI_C_VTS_IPCLKPORT_I_CLK,
	CLK_CON_GAT_GOUT_BLK_APM_UID_LHM_AXI_P_APM_IPCLKPORT_I_CLK,
	CLK_CON_GAT_GOUT_BLK_APM_UID_LHS_AXI_C_CMGP_IPCLKPORT_I_CLK,
	CLK_CON_GAT_GOUT_BLK_APM_UID_LHS_AXI_D_APM_IPCLKPORT_I_CLK,
	CLK_CON_GAT_GOUT_BLK_APM_UID_LHS_AXI_G_DBGCORE_IPCLKPORT_I_CLK,
	CLK_CON_GAT_GOUT_BLK_APM_UID_LHS_AXI_G_SCAN2DRAM_IPCLKPORT_I_CLK,
	CLK_CON_GAT_GOUT_BLK_APM_UID_LHS_AXI_LP_VTS_IPCLKPORT_I_CLK,
	CLK_CON_GAT_GOUT_BLK_APM_UID_MAILBOX_APM_AP_IPCLKPORT_PCLK,
	CLK_CON_GAT_GOUT_BLK_APM_UID_MAILBOX_APM_VTS_IPCLKPORT_PCLK,
	CLK_CON_GAT_GOUT_BLK_APM_UID_MAILBOX_AP_DBGCORE_IPCLKPORT_PCLK,
	CLK_CON_GAT_GOUT_BLK_APM_UID_PEM_IPCLKPORT_I_CLK,
	CLK_CON_GAT_GOUT_BLK_APM_UID_PMU_INTR_GEN_IPCLKPORT_PCLK,
	CLK_CON_GAT_GOUT_BLK_APM_UID_ROM_CRC32_HOST_IPCLKPORT_ACLK,
	CLK_CON_GAT_GOUT_BLK_APM_UID_ROM_CRC32_HOST_IPCLKPORT_PCLK,
	CLK_CON_GAT_GOUT_BLK_APM_UID_RSTNSYNC_CLK_APM_BUS_IPCLKPORT_CLK,
	CLK_CON_GAT_GOUT_BLK_APM_UID_RSTNSYNC_CLK_APM_I3C_CP_IPCLKPORT_CLK,
	CLK_CON_GAT_GOUT_BLK_APM_UID_RSTNSYNC_CLK_APM_I3C_PMIC_IPCLKPORT_CLK,
	CLK_CON_GAT_GOUT_BLK_APM_UID_SPEEDY_APM_IPCLKPORT_PCLK,
	CLK_CON_GAT_GOUT_BLK_APM_UID_SPEEDY_SUB_APM_IPCLKPORT_PCLK,
	CLK_CON_GAT_GOUT_BLK_APM_UID_SS_DBGCORE_IPCLKPORT_SS_DBGCORE_IPCLKPORT_HCLK,
	CLK_CON_GAT_GOUT_BLK_APM_UID_SYSREG_APM_IPCLKPORT_PCLK,
	CLK_CON_GAT_GOUT_BLK_APM_UID_VGEN_LITE_APM_IPCLKPORT_CLK,
	CLK_CON_GAT_GOUT_BLK_APM_UID_WDT_APM_IPCLKPORT_PCLK,
	CLK_CON_GAT_GOUT_BLK_APM_UID_XIU_DP_APM_IPCLKPORT_ACLK,
	DMYQCH_CON_I3C_APM_CP_QCH_S,
	DMYQCH_CON_I3C_APM_PMIC_QCH_S,
	MEMPG_CON_INTMEM_2,
	MEMPG_CON_SS_DBGCORE_3,
	MEMPG_CON_XIU_DP_APM_1,
	QCH_CON_APBIF_GPIO_ALIVE_QCH,
	QCH_CON_APBIF_PMU_ALIVE_QCH,
	QCH_CON_APBIF_RTC_QCH,
	QCH_CON_APBIF_TOP_RTC_QCH,
	QCH_CON_APM_CMU_APM_QCH,
	QCH_CON_DTZPC_APM_QCH,
	QCH_CON_GREBEINTEGRATION_QCH_DBG,
	QCH_CON_GREBEINTEGRATION_QCH_GREBE,
	QCH_CON_I3C_APM_CP_QCH_P,
	QCH_CON_I3C_APM_PMIC_QCH_P,
	QCH_CON_INTMEM_QCH,
	QCH_CON_LHM_AXI_C_VTS_QCH,
	QCH_CON_LHM_AXI_P_APM_QCH,
	QCH_CON_LHS_AXI_C_CMGP_QCH,
	QCH_CON_LHS_AXI_D_APM_QCH,
	QCH_CON_LHS_AXI_G_DBGCORE_QCH,
	QCH_CON_LHS_AXI_G_SCAN2DRAM_QCH,
	QCH_CON_LHS_AXI_LP_VTS_QCH,
	QCH_CON_MAILBOX_APM_AP_QCH,
	QCH_CON_MAILBOX_APM_VTS_QCH,
	QCH_CON_MAILBOX_AP_DBGCORE_QCH,
	QCH_CON_PEM_QCH,
	QCH_CON_PMU_INTR_GEN_QCH,
	QCH_CON_ROM_CRC32_HOST_QCH,
	QCH_CON_RSTNSYNC_CLK_APM_BUS_QCH_GREBE,
	QCH_CON_RSTNSYNC_CLK_APM_BUS_QCH_GREBE_DBG,
	QCH_CON_SPEEDY_APM_QCH,
	QCH_CON_SPEEDY_SUB_APM_QCH,
	QCH_CON_SS_DBGCORE_QCH_DBG,
	QCH_CON_SS_DBGCORE_QCH_GREBE,
	QCH_CON_SYSREG_APM_QCH,
	QCH_CON_VGEN_LITE_APM_QCH,
	QCH_CON_WDT_APM_QCH,
};

/* Parent clock list for CMU_APM muxes */
PNAME(mout_apm_bus_user_p)		= { "oscclk_rco_apm", "dout_cmu_apm_bus" };
PNAME(mout_apm_rco_i3c_cp_user_p)       = { "oscclk_rco_apm", "clk_rco_i3c_cp" };
PNAME(mout_apm_rco_i3c_pmic_user_p)	= { "oscclk_rco_apm", "clk_rco_i3c_pmic" };
PNAME(mout_apm_rco_user_p)		= { "oscclk_rco_apm", "clk_rco_apm" };
PNAME(mout_dll_user_p)			= { "oscclk_rco_apm", "clk_dll_dco" };
PNAME(mout_clkcmu_cmgp_bus_p)		= { "mout_apm_bus_user", "mout_apm_dll_user"};
PNAME(mout_clkcmu_vts_bus_p)            = { "mout_apm_bus_user", "mout_apm_dll_user" };
PNAME(mout_apm_bus_p)			= { "mout_apm_rco_user", "mout_apm_bus_user",
					    "mout_apm_dll_user", "oscclk_rco_apm" };
PNAME(mout_apm_i3c_cp_p)		= { "dout_apm_i3c_cp", "mout_apm_rco_i3c_cp_user" };
PNAME(mout_apm_i3c_pmic_p)              = { "dout_apm_i3c_pmic", "mout_apm_rco_i3c_pmic_user" };

static const struct samsung_fixed_rate_clock apm_fixed_clks[] __initconst = {
	FRATE(OSCCLK_RCO_APM, "oscclk_rco_apm", NULL, 0, 49152000),
	FRATE(CLK_DLL_DCO, "clk_dll_dco", NULL, 0, 120000000),
	FRATE(CLK_RCO_APM, "clk_rco_apm", NULL, 0, 49152000),
	FRATE(CLK_RCO_I3C_PMIC, "clk_rco_i3c_pmic", NULL, 0, 49152000),
	FRATE(CLK_RCO_I3C_CP, "clk_rco_i3c_cp", NULL, 0, 100000000),
};

static const struct samsung_mux_clock apm_mux_clks[] __initconst = {
	MUX(CLK_MOUT_APM_BUS_USER, "mout_apm_bus_user", mout_apm_bus_user_p,
	    PLL_CON0_MUX_CLKCMU_APM_BUS_USER, 4, 1),
	MUX(CLK_MOUT_APM_RCO_I3C_CP_USER, "mout_apm_rco_i3c_user",
	    mout_apm_rco_i3c_cp_user_p,
	    PLL_CON0_MUX_CLKMUX_APM_RCO_I3C_CP_USER, 4, 1),
	MUX(CLK_MOUT_APM_RCO_I3C_PMIC_USER, "mout_apm_rco_i3c_pmic_user",
	    mout_apm_rco_i3c_pmic_user_p,
	    PLL_CON0_MUX_CLKMUX_APM_RCO_I3C_PMIC_USER, 4, 1),
	MUX(CLK_MOUT_APM_RCO_USER, "mout_apm_rco_user", mout_apm_rco_user_p,
	    PLL_CON0_MUX_CLKMUX_APM_RCO_USER, 4, 1),
	MUX(CLK_MOUT_APM_DLL_USER, "mout_apm_dll_user", mout_dll_user_p,
	    PLL_CON0_MUX_DLL_USER, 4, 1),
	MUX(CLK_MOUT_APM_CMGP_BUS, "mout_apm_cmgp_bus", mout_clkcmu_cmgp_bus_p,
	    CLK_CON_MUX_MUX_CLKCMU_CMGP_BUS, 0, 1),
	MUX(CLK_MOUT_APM_VTS_BUS, "mout_apm_vts_bus", mout_clkcmu_vts_bus_p,
	    CLK_CON_MUX_MUX_CLKCMU_VTS_BUS, 0, 1),
	MUX(CLK_MOUT_APM_BUS, "mout_apm_bus", mout_apm_bus_p,
	    CLK_CON_MUX_MUX_CLK_APM_BUS, 0, 2),
	MUX(CLK_MOUT_APM_I3C_CP, "mout_apm_i3c_cp", mout_apm_i3c_cp_p,
	    CLK_CON_MUX_MUX_CLK_APM_I3C_CP, 0, 1),
	MUX(CLK_MOUT_APM_I3C_PMIC, "mout_apm_i3c_pmic", mout_apm_i3c_pmic_p,
	    CLK_CON_MUX_MUX_CLK_APM_I3C_PMIC, 0, 1),
};

static const struct samsung_div_clock apm_div_clks[] __initconst = {
	DIV(CLK_DOUT_APM_CMGP_BUS, "dout_apm_cmgp_bus", "gout_apm_cmgp_bus",
	    CLK_CON_DIV_CLKCMU_CMGP_BUS, 0, 3),
	DIV(CLK_DOUT_APM_VTS_BUS, "dout_apm_vts_bus", "gout_apm_vts_bus",
	    CLK_CON_DIV_CLKCMU_VTS_BUS, 0, 3),
	DIV(CLK_DOUT_APM_BUS, "dout_apm_bus", "mout_apm_bus",
	    CLK_CON_DIV_DIV_CLK_APM_BUS, 0, 3),
	DIV(CLK_DOUT_APM_I3C_CP, "dout_apm_i3c_cp", "mout_apm_bus",
	    CLK_CON_DIV_DIV_CLK_APM_I3C_CP, 0, 4),
	DIV(CLK_DOUT_APM_I3C_PMIC, "dout_apm_i3c_pmic", "mout_apm_bus",
	    CLK_CON_DIV_DIV_CLK_APM_I3C_PMIC, 0, 4),
};

static const struct samsung_gate_clock apm_gate_clks[] __initconst = {
	GATE(CLK_GOUT_APM_CMU_PCLK, "gout_apm_cmu_pclk", "dout_apm_bus",
	     CLK_CON_GAT_CLK_BLK_APM_UID_APM_CMU_APM_IPCLKPORT_PCLK,
	     21, 0, 0),
	GATE(CLK_GOUT_APM_OSCCLK_CLK, "gout_apm_oscclk_clk", "oscclk",
	     CLK_CON_GAT_CLK_BLK_APM_UID_RSTNSYNC_CLK_APM_OSCCLK_IPCLKPORT_CLK,
	     21, 0, 0),
	GATE(CLK_GOUT_APM_OSCCLK_RCO_CLK, "gout_apm_oscclk_rco_clk", "oscclk_rco_apm",
	     CLK_CON_GAT_CLK_BLK_APM_UID_RSTNSYNC_CLK_APM_OSCCLK_RCO_IPCLKPORT_CLK,
	     21, 0, 0),
	GATE(CLK_GOUT_APM_CMGP_BUS, "gout_apm_cmgp_bus", "mout_apm_cmgp_bus",
	     CLK_CON_GAT_GATE_CLKCMU_CMGP_BUS, 21, 0, 0),
	GATE(CLK_GOUT_APM_VTS_BUS, "gout_apm_vts_bus", "mout_apm_vts_bus",
	     CLK_CON_GAT_GATE_CLKCMU_VTS_BUS,
	     21, 0, 0),
	GATE(CLK_GOUT_APM_APBIF_GPIO_ALIVE_PCLK, "gout_apm_apbif_gpio_alive_pclk",
	     "dout_apm_bus",
	     CLK_CON_GAT_GOUT_BLK_APM_UID_APBIF_GPIO_ALIVE_IPCLKPORT_PCLK,
	     21, 0, 0),
	GATE(CLK_GOUT_APM_APBIF_PMU_ALIVE_PCLK, "gout_apm_apbif_pmu_alive_pclk",
	     "dout_apm_bus",
	     CLK_CON_GAT_GOUT_BLK_APM_UID_APBIF_PMU_ALIVE_IPCLKPORT_PCLK,
	     21, 0, 0),
	GATE(CLK_GOUT_APM_APBIF_RTC_PCLK, "gout_apm_apbif_rtc_pclk", "dout_apm_bus",
	     CLK_CON_GAT_GOUT_BLK_APM_UID_APBIF_RTC_IPCLKPORT_PCLK,
	     21, 0, 0),
	GATE(CLK_GOUT_APM_APBIF_TOP_RTC_PCLK, "gout_apm_apbif_top_rtc_pclk",
	     "dout_apm_bus",
	     CLK_CON_GAT_GOUT_BLK_APM_UID_APBIF_TOP_RTC_IPCLKPORT_PCLK,
	     21, 0, 0),
	GATE(CLK_GOUT_APM_DTZPC_PCLK, "gout_apm_dtzpc_pclk", "dout_apm_bus",
	     CLK_CON_GAT_GOUT_BLK_APM_UID_DTZPC_APM_IPCLKPORT_PCLK,
	     21, 0, 0),
	GATE(CLK_GOUT_APM_GREBEINTEGRATION_HCLK, "gout_apm_grebeintegration_hclk",
	     "dout_apm_bus",
	     CLK_CON_GAT_GOUT_BLK_APM_UID_GREBEINTEGRATION_IPCLKPORT_HCLK,
	     21, 0, 0),
	GATE(CLK_GOUT_APM_I3C_CP_PCLK, "gout_apm_i3c_cp_pclk", "dout_apm_bus",
	     CLK_CON_GAT_GOUT_BLK_APM_UID_I3C_APM_CP_IPCLKPORT_I_PCLK,
	     21, 0, 0),
	GATE(CLK_GOUT_APM_I3C_CP_SCLK, "gout_apm_i3c_cp_sclk", "mout_apm_i3c_cp",
	     CLK_CON_GAT_GOUT_BLK_APM_UID_I3C_APM_CP_IPCLKPORT_I_SCLK,
	     21, 0, 0),
	GATE(CLK_GOUT_APM_I3C_PMIC_PCLK, "gout_apm_i3c_pmic_pclk", "dout_apm_bus",
	     CLK_CON_GAT_GOUT_BLK_APM_UID_I3C_APM_PMIC_IPCLKPORT_I_PCLK,
	     21, 0, 0),
	GATE(CLK_GOUT_APM_I3C_PMIC_SCLK, "gout_apm_i3c_pmic_sclk", "mout_apm_i3c_pmic",
	     CLK_CON_GAT_GOUT_BLK_APM_UID_I3C_APM_PMIC_IPCLKPORT_I_SCLK,
	     21, 0, 0),
	GATE(CLK_GOUT_APM_INTMEM_ACLK, "gout_apm_intmem_aclk", "dout_apm_bus",
	     CLK_CON_GAT_GOUT_BLK_APM_UID_INTMEM_IPCLKPORT_ACLK,
	     21, 0, 0),
	GATE(CLK_GOUT_APM_INTMEM_PCLK, "gout_apm_intmem_pclk", "dout_apm_bus",
	     CLK_CON_GAT_GOUT_BLK_APM_UID_INTMEM_IPCLKPORT_PCLK,
	     21, 0, 0),
	GATE(CLK_GOUT_APM_LHM_AXI_C_VTS_CLK, "gout_apm_lhm_axi_c_vts_clk", "dout_apm_bus",
	     CLK_CON_GAT_GOUT_BLK_APM_UID_LHM_AXI_C_VTS_IPCLKPORT_I_CLK,
	     21, 0, 0),
	GATE(CLK_GOUT_APM_LHM_AXI_P_CLK, "gout_apm_lhs_axi_p_clk", "dout_apm_bus",
	     CLK_CON_GAT_GOUT_BLK_APM_UID_LHM_AXI_P_APM_IPCLKPORT_I_CLK,
	     21, 0, 0),
	GATE(CLK_GOUT_APM_LHS_AXI_C_CMGP_CLK, "gout_apm_lhs_axi_c_cmgp_clk", "dout_apm_bus",
	     CLK_CON_GAT_GOUT_BLK_APM_UID_LHS_AXI_C_CMGP_IPCLKPORT_I_CLK,
	     21, 0, 0),
	GATE(CLK_GOUT_APM_LHS_AXI_D_CLK, "gout_apm_lhs_axi_d_clk", "dout_apm_bus",
	     CLK_CON_GAT_GOUT_BLK_APM_UID_LHS_AXI_D_APM_IPCLKPORT_I_CLK,
	     21, 0, 0),
	GATE(CLK_GOUT_APM_LHS_AXI_G_DBGCORE_CLK, "gout_apm_lhs_axi_g_dbgcore_clk",
	     "dout_apm_bus",
	     CLK_CON_GAT_GOUT_BLK_APM_UID_LHS_AXI_G_DBGCORE_IPCLKPORT_I_CLK,
	     21, 0, 0),
	GATE(CLK_GOUT_APM_LHS_AXI_G_SCAN2DRAM_CLK, "gout_apm_lhs_axi_g_scan2dram_clk",
	     "dout_apm_bus",
	     CLK_CON_GAT_GOUT_BLK_APM_UID_LHS_AXI_G_SCAN2DRAM_IPCLKPORT_I_CLK,
	     21, 0, 0),
	GATE(CLK_GOUT_APM_LHS_AXI_LP_VTS_CLK, "gout_apm_lhs_axi_lp_vts_clk", "dout_apm_bus",
	     CLK_CON_GAT_GOUT_BLK_APM_UID_LHS_AXI_LP_VTS_IPCLKPORT_I_CLK,
	     21, 0, 0),
	GATE(CLK_GOUT_APM_MAILBOX_AP_PCLK, "gout_apm_mailbox_ap_pclk", "dout_apm_bus",
	     CLK_CON_GAT_GOUT_BLK_APM_UID_MAILBOX_APM_AP_IPCLKPORT_PCLK,
	     21, 0, 0),
	GATE(CLK_GOUT_APM_MAILBOX_VTS_PCLK, "gout_apm_mailbox_vts_pclk", "dout_apm_bus",
	     CLK_CON_GAT_GOUT_BLK_APM_UID_MAILBOX_APM_VTS_IPCLKPORT_PCLK,
	     21, 0, 0),
	GATE(CLK_GOUT_APM_MAILBOX_DBGCORE_PCLK, "gout_apm_mailbox_dbgcore_pclk", "dout_apm_bus",
	     CLK_CON_GAT_GOUT_BLK_APM_UID_MAILBOX_AP_DBGCORE_IPCLKPORT_PCLK,
	     21, 0, 0),
	GATE(CLK_GOUT_APM_PEM_CLK, "gout_apm_pem_clk", "dout_apm_bus",
	     CLK_CON_GAT_GOUT_BLK_APM_UID_PEM_IPCLKPORT_I_CLK,
	     21, 0, 0),
	GATE(CLK_GOUT_APM_PMU_INTR_GEN_PCLK, "gout_apm_pmu_intr_gen_pclk", "dout_apm_bus",
	     CLK_CON_GAT_GOUT_BLK_APM_UID_PMU_INTR_GEN_IPCLKPORT_PCLK,
	     21, 0, 0),
	GATE(CLK_GOUT_APM_ROM_CRC32_HOST_ACLK,
	     "gout_apm_rom_crc32_host_aclk", "dout_apm_bus",
	     CLK_CON_GAT_GOUT_BLK_APM_UID_ROM_CRC32_HOST_IPCLKPORT_ACLK,
	     21, 0, 0),
	GATE(CLK_GOUT_APM_ROM_CRC32_HOST_PCLK,
	     "gout_apm_rom_crc32_host_pclk", "dout_apm_bus",
	     CLK_CON_GAT_GOUT_BLK_APM_UID_ROM_CRC32_HOST_IPCLKPORT_PCLK,
	     21, 0, 0),
	GATE(CLK_GOUT_APM_BUS_CLK, "gout_apm_bus_clk", "dout_apm_bus",
	     CLK_CON_GAT_GOUT_BLK_APM_UID_RSTNSYNC_CLK_APM_BUS_IPCLKPORT_CLK,
	     21, 0, 0),
	GATE(CLK_GOUT_APM_I3C_CP_CLK, "gout_apm_i3c_cp_clk", "mout_apm_i3c_cp",
	     CLK_CON_GAT_GOUT_BLK_APM_UID_RSTNSYNC_CLK_APM_I3C_CP_IPCLKPORT_CLK,
	     21, 0, 0),
	GATE(CLK_GOUT_APM_I3C_PMIC_CLK, "gout_apm_i3c_pmic_clk", "mout_apm_i3c_pmic",
	     CLK_CON_GAT_GOUT_BLK_APM_UID_RSTNSYNC_CLK_APM_I3C_PMIC_IPCLKPORT_CLK,
	     21, 0, 0),
	GATE(CLK_GOUT_APM_SPEEDY_PCLK, "gout_apm_speedy_pclk", "dout_apm_bus",
	     CLK_CON_GAT_GOUT_BLK_APM_UID_SPEEDY_APM_IPCLKPORT_PCLK,
	     21, 0, 0),
	GATE(CLK_GOUT_APM_SPEEDY_SUB_PCLK, "gout_apm_speedy_sub_pclk", "dout_apm_bus",
	     CLK_CON_GAT_GOUT_BLK_APM_UID_SPEEDY_SUB_APM_IPCLKPORT_PCLK,
	     21, 0, 0),
	GATE(CLK_GOUT_APM_SS_DBGCORE_HCLK, "gout_apm_ss_dbgcore_hclk",
	     "dout_apm_bus",
	     CLK_CON_GAT_GOUT_BLK_APM_UID_SS_DBGCORE_IPCLKPORT_SS_DBGCORE_IPCLKPORT_HCLK,
	     21, 0, 0),
	GATE(CLK_GOUT_APM_SYSREG_PCLK, "gout_apm_sysreg_pclk", "dout_apm_bus",
	     CLK_CON_GAT_GOUT_BLK_APM_UID_SYSREG_APM_IPCLKPORT_PCLK,
	     21, 0, 0),
	GATE(CLK_GOUT_APM_VGEN_LITE_CLK, "gout_apm_vgen_lite_clk", "dout_apm_bus",
	     CLK_CON_GAT_GOUT_BLK_APM_UID_VGEN_LITE_APM_IPCLKPORT_CLK,
	     21, 0, 0),
	GATE(CLK_GOUT_APM_WDT_CLK, "gout_apm_wdt_clk", "dout_apm_bus",
	     CLK_CON_GAT_GOUT_BLK_APM_UID_WDT_APM_IPCLKPORT_PCLK,
	     21, 0, 0),
	GATE(CLK_GOUT_APM_XIU_DP_ACLK, "gout_apm_xiu_dp_aclk", "dout_apm_bus",
	     CLK_CON_GAT_GOUT_BLK_APM_UID_XIU_DP_APM_IPCLKPORT_ACLK,
	     21, 0, 0)
};

static const struct samsung_cmu_info apm_cmu_info __initconst = {
	.mux_clks	= apm_mux_clks,
	.nr_mux_clks	= ARRAY_SIZE(apm_mux_clks),
	.div_clks	= apm_div_clks,
	.nr_div_clks	= ARRAY_SIZE(apm_div_clks),
	.gate_clks	= apm_gate_clks,
	.nr_gate_clks	= ARRAY_SIZE(apm_gate_clks),
	.fixed_clks	= apm_fixed_clks,
	.nr_fixed_clks	= ARRAY_SIZE(apm_fixed_clks),
	.nr_clk_ids	= CLKS_NR_APM,
	.clk_regs	= apm_clk_regs,
	.nr_clk_regs	= ARRAY_SIZE(apm_clk_regs),
	.sysreg_clk_regs = dcrg_memclk_sysreg,
	.nr_sysreg_clk_regs = ARRAY_SIZE(dcrg_memclk_sysreg),
	.clk_name	= "bus",
	.auto_clock_gate = true,
	.gate_dbg_offset = EXYNOS990_GATE_DBG_OFFSET,
	.option_offset	= APM_CMU_APM_CONTROLLER_OPTION,
	.drcg_offset	= EXYNOS990_DRCG_EN_OFFSET,
	.memclk_offset	= EXYNOS990_MEMCLK_OFFSET,
};

/* ---- CMU_CMGP ------------------------------------------------------------ */

/* Register Offset definitions for CMU_CMGP (0x15c00000) */
#define PLL_CON0_MUX_CLKCMU_CMGP_BUS_USER			0x0600
#define PLL_CON1_MUX_CLKCMU_CMGP_BUS_USER			0x0604
#define PLL_CON0_MUX_CLKCMU_CMGP_RCO_USER			0x0610
#define PLL_CON1_MUX_CLKCMU_CMGP_RCO_USER			0x0614
#define CMGP_CMU_CMGP_CONTROLLER_OPTION				0x0800
#define CLKOUT_CON_BLK_CMGP_CMU_CMGP_CLKOUT0			0x0810
#define CLKOUT_CON_BLK_CMGP_CMU_CMGP_CLKOUT1			0x0814
#define CLK_CON_MUX_MUX_CLK_CMGP_ADC				0x1000
#define CLK_CON_MUX_MUX_CLK_CMGP_BUS				0x1004
#define CLK_CON_MUX_MUX_CLK_DBGCORE_UART_CMGP			0x1008
#define CLK_CON_MUX_MUX_CLK_I2C_CMGP0				0x100c
#define CLK_CON_MUX_MUX_CLK_I2C_CMGP1				0x1010
#define CLK_CON_MUX_MUX_CLK_I2C_CMGP2				0x1014
#define CLK_CON_MUX_MUX_CLK_I2C_CMGP3				0x1018
#define CLK_CON_MUX_MUX_CLK_USI_CMGP0				0x101c
#define CLK_CON_MUX_MUX_CLK_USI_CMGP1				0x1020
#define CLK_CON_MUX_MUX_CLK_USI_CMGP2				0x1024
#define CLK_CON_MUX_MUX_CLK_USI_CMGP3				0x1028
#define CLK_CON_DIV_DIV_CLK_CMGP_ADC				0x1800
#define CLK_CON_DIV_DIV_CLK_CMGP_BUS				0x1804
#define CLK_CON_DIV_DIV_CLK_DBGCORE_UART_CMGP			0x1808
#define CLK_CON_DIV_DIV_CLK_I2C_CMGP0				0x180c
#define CLK_CON_DIV_DIV_CLK_I2C_CMGP1				0x1810
#define CLK_CON_DIV_DIV_CLK_I2C_CMGP2				0x1814
#define CLK_CON_DIV_DIV_CLK_I2C_CMGP3				0x1818
#define CLK_CON_DIV_DIV_CLK_USI_CMGP0				0x181c
#define CLK_CON_DIV_DIV_CLK_USI_CMGP1				0x1820
#define CLK_CON_DIV_DIV_CLK_USI_CMGP2				0x1824
#define CLK_CON_DIV_DIV_CLK_USI_CMGP3				0x1828
#define CLK_CON_GAT_GOUT_CMGP_ADC_OSCCLK			0x2000
#define CLK_CON_GAT_GOUT_CMGP_CMU_PCLK				0x2004
#define CLK_CON_GAT_GOUT_CMGP_OSCCLK_RCO_CLK			0x2008
#define CLK_CON_GAT_GOUT_CMGP_ADC_PCLK_S0			0x200c
#define CLK_CON_GAT_GOUT_CMGP_ADC_PCLK_S1			0x2010
#define CLK_CON_GAT_GOUT_CMGP_DBGCORE_UART_IPCLK		0x2014
#define CLK_CON_GAT_GOUT_CMGP_DBGCORE_UART_PCLK			0x2018
#define CLK_CON_GAT_GOUT_CMGP_TZPC_PCLK				0x201c
#define CLK_CON_GAT_GOUT_CMGP_GPIO_PCLK				0x2020
#define CLK_CON_GAT_GOUT_CMGP_I2C0_IPCLK			0x2024
#define CLK_CON_GAT_GOUT_CMGP_I2C0_PCLK				0x2028
#define CLK_CON_GAT_GOUT_CMGP_I2C1_IPCLK			0x202c
#define CLK_CON_GAT_GOUT_CMGP_I2C1_PCLK				0x2030
#define CLK_CON_GAT_GOUT_CMGP_I2C2_IPCLK			0x2034
#define CLK_CON_GAT_GOUT_CMGP_I2C2_PCLK				0x2038
#define CLK_CON_GAT_GOUT_CMGP_I2C3_IPCLK			0x203c
#define CLK_CON_GAT_GOUT_CMGP_I2C3_PCLK				0x2040
#define CLK_CON_GAT_GOUT_CMGP_LHM_AXI_C_CLK			0x2044
#define CLK_CON_GAT_GOUT_CMGP_RSTNSYNC_BUS			0x2048
#define CLK_CON_GAT_GOUT_CMGP_RSTNSYNC_DBGCORE_UART		0x204c
#define CLK_CON_GAT_GOUT_CMGP_RSTNSYNC_I2C0			0x2050
#define CLK_CON_GAT_GOUT_CMGP_RSTNSYNC_I2C1			0x2054
#define CLK_CON_GAT_GOUT_CMGP_RSTNSYNC_I2C2			0x2058
#define CLK_CON_GAT_GOUT_CMGP_RSTNSYNC_I2C3			0x205c
#define CLK_CON_GAT_GOUT_CMGP_RSTNSYNC_USI0			0x2060
#define CLK_CON_GAT_GOUT_CMGP_RSTNSYNC_USI1			0x2064
#define CLK_CON_GAT_GOUT_CMGP_RSTNSYNC_USI2			0x2068
#define CLK_CON_GAT_GOUT_CMGP_RSTNSYNC_USI3			0x206c
#define CLK_CON_GAT_GOUT_CMGP_SYSREG2APM_PCLK			0x2070
#define CLK_CON_GAT_GOUT_CMGP_SYSREG2PMU_PCLK			0x2074
#define CLK_CON_GAT_GOUT_CMGP_SYSREG_PCLK			0x2078
#define CLK_CON_GAT_GOUT_CMGP_USI0_IPCLK			0x207c
#define CLK_CON_GAT_GOUT_CMGP_USI0_PCLK				0x2080
#define CLK_CON_GAT_GOUT_CMGP_USI1_IPCLK			0x2084
#define CLK_CON_GAT_GOUT_CMGP_USI1_PCLK				0x2088
#define CLK_CON_GAT_GOUT_CMGP_USI2_IPCLK			0x208c
#define CLK_CON_GAT_GOUT_CMGP_USI2_PCLK				0x2090
#define CLK_CON_GAT_GOUT_CMGP_USI3_IPCLK			0x2094
#define CLK_CON_GAT_GOUT_CMGP_USI3_PCLK				0x2098
#define DMYQCH_CON_ADC_CMGP_QCH_OSC				0x3000
#define QCH_CON_ADC_CMGP_QCH_S0					0x3008
#define QCH_CON_ADC_CMGP_QCH_S1					0x300c
#define QCH_CON_CMGP_CMU_CMGP_QCH				0x3010
#define QCH_CON_DBGCORE_UART_CMGP_QCH				0x3014
#define QCH_CON_D_TZPC_CMGP_QCH					0x3018
#define QCH_CON_GPIO_CMGP_QCH					0x301c
#define QCH_CON_I2C_CMGP0_QCH					0x3020
#define QCH_CON_I2C_CMGP1_QCH					0x3024
#define QCH_CON_I2C_CMGP2_QCH					0x3028
#define QCH_CON_I2C_CMGP3_QCH					0x302c
#define QCH_CON_LHM_AXI_C_CMGP_QCH				0x3030
#define QCH_CON_SYSREG_CMGP2APM_QCH				0x3034
#define QCH_CON_SYSREG_CMGP2PMU_AP_QCH				0x3038
#define QCH_CON_SYSREG_CMGP_QCH					0x303c
#define QCH_CON_USI_CMGP0_QCH					0x3040
#define QCH_CON_USI_CMGP1_QCH					0x3044
#define QCH_CON_USI_CMGP2_QCH					0x3048
#define QCH_CON_USI_CMGP3_QCH					0x304c

static const unsigned long cmgp_clk_regs[] __initconst = {
	PLL_CON0_MUX_CLKCMU_CMGP_BUS_USER,
	PLL_CON1_MUX_CLKCMU_CMGP_BUS_USER,
	PLL_CON0_MUX_CLKCMU_CMGP_RCO_USER,
	PLL_CON1_MUX_CLKCMU_CMGP_RCO_USER,
	CMGP_CMU_CMGP_CONTROLLER_OPTION,
	CLKOUT_CON_BLK_CMGP_CMU_CMGP_CLKOUT0,
	CLKOUT_CON_BLK_CMGP_CMU_CMGP_CLKOUT1,
	CLK_CON_MUX_MUX_CLK_CMGP_ADC,
	CLK_CON_MUX_MUX_CLK_CMGP_BUS,
	CLK_CON_MUX_MUX_CLK_DBGCORE_UART_CMGP,
	CLK_CON_MUX_MUX_CLK_I2C_CMGP0,
	CLK_CON_MUX_MUX_CLK_I2C_CMGP1,
	CLK_CON_MUX_MUX_CLK_I2C_CMGP2,
	CLK_CON_MUX_MUX_CLK_I2C_CMGP3,
	CLK_CON_MUX_MUX_CLK_USI_CMGP0,
	CLK_CON_MUX_MUX_CLK_USI_CMGP1,
	CLK_CON_MUX_MUX_CLK_USI_CMGP2,
	CLK_CON_MUX_MUX_CLK_USI_CMGP3,
	CLK_CON_DIV_DIV_CLK_CMGP_ADC,
	CLK_CON_DIV_DIV_CLK_CMGP_BUS,
	CLK_CON_DIV_DIV_CLK_DBGCORE_UART_CMGP,
	CLK_CON_DIV_DIV_CLK_I2C_CMGP0,
	CLK_CON_DIV_DIV_CLK_I2C_CMGP1,
	CLK_CON_DIV_DIV_CLK_I2C_CMGP2,
	CLK_CON_DIV_DIV_CLK_I2C_CMGP3,
	CLK_CON_DIV_DIV_CLK_USI_CMGP0,
	CLK_CON_DIV_DIV_CLK_USI_CMGP1,
	CLK_CON_DIV_DIV_CLK_USI_CMGP2,
	CLK_CON_DIV_DIV_CLK_USI_CMGP3,
	CLK_CON_GAT_GOUT_CMGP_ADC_OSCCLK,
	CLK_CON_GAT_GOUT_CMGP_CMU_PCLK,
	CLK_CON_GAT_GOUT_CMGP_OSCCLK_RCO_CLK,
	CLK_CON_GAT_GOUT_CMGP_ADC_PCLK_S0,
	CLK_CON_GAT_GOUT_CMGP_ADC_PCLK_S1,
	CLK_CON_GAT_GOUT_CMGP_DBGCORE_UART_IPCLK,
	CLK_CON_GAT_GOUT_CMGP_DBGCORE_UART_PCLK,
	CLK_CON_GAT_GOUT_CMGP_TZPC_PCLK,
	CLK_CON_GAT_GOUT_CMGP_GPIO_PCLK,
	CLK_CON_GAT_GOUT_CMGP_I2C0_IPCLK,
	CLK_CON_GAT_GOUT_CMGP_I2C0_PCLK,
	CLK_CON_GAT_GOUT_CMGP_I2C1_IPCLK,
	CLK_CON_GAT_GOUT_CMGP_I2C1_PCLK,
	CLK_CON_GAT_GOUT_CMGP_I2C2_IPCLK,
	CLK_CON_GAT_GOUT_CMGP_I2C2_PCLK,
	CLK_CON_GAT_GOUT_CMGP_I2C3_IPCLK,
	CLK_CON_GAT_GOUT_CMGP_I2C3_PCLK,
	CLK_CON_GAT_GOUT_CMGP_LHM_AXI_C_CLK,
	CLK_CON_GAT_GOUT_CMGP_RSTNSYNC_BUS,
	CLK_CON_GAT_GOUT_CMGP_RSTNSYNC_DBGCORE_UART,
	CLK_CON_GAT_GOUT_CMGP_RSTNSYNC_I2C0,
	CLK_CON_GAT_GOUT_CMGP_RSTNSYNC_I2C1,
	CLK_CON_GAT_GOUT_CMGP_RSTNSYNC_I2C2,
	CLK_CON_GAT_GOUT_CMGP_RSTNSYNC_I2C3,
	CLK_CON_GAT_GOUT_CMGP_RSTNSYNC_USI0,
	CLK_CON_GAT_GOUT_CMGP_RSTNSYNC_USI1,
	CLK_CON_GAT_GOUT_CMGP_RSTNSYNC_USI2,
	CLK_CON_GAT_GOUT_CMGP_RSTNSYNC_USI3,
	CLK_CON_GAT_GOUT_CMGP_SYSREG2APM_PCLK,
	CLK_CON_GAT_GOUT_CMGP_SYSREG2PMU_PCLK,
	CLK_CON_GAT_GOUT_CMGP_SYSREG_PCLK,
	CLK_CON_GAT_GOUT_CMGP_USI0_IPCLK,
	CLK_CON_GAT_GOUT_CMGP_USI0_PCLK,
	CLK_CON_GAT_GOUT_CMGP_USI1_IPCLK,
	CLK_CON_GAT_GOUT_CMGP_USI1_PCLK,
	CLK_CON_GAT_GOUT_CMGP_USI2_IPCLK,
	CLK_CON_GAT_GOUT_CMGP_USI2_PCLK,
	CLK_CON_GAT_GOUT_CMGP_USI3_IPCLK,
	CLK_CON_GAT_GOUT_CMGP_USI3_PCLK,
	DMYQCH_CON_ADC_CMGP_QCH_OSC,
	QCH_CON_ADC_CMGP_QCH_S0,
	QCH_CON_ADC_CMGP_QCH_S1,
	QCH_CON_CMGP_CMU_CMGP_QCH,
	QCH_CON_DBGCORE_UART_CMGP_QCH,
	QCH_CON_D_TZPC_CMGP_QCH,
	QCH_CON_GPIO_CMGP_QCH,
	QCH_CON_I2C_CMGP0_QCH,
	QCH_CON_I2C_CMGP1_QCH,
	QCH_CON_I2C_CMGP2_QCH,
	QCH_CON_I2C_CMGP3_QCH,
	QCH_CON_LHM_AXI_C_CMGP_QCH,
	QCH_CON_SYSREG_CMGP2APM_QCH,
	QCH_CON_SYSREG_CMGP2PMU_AP_QCH,
	QCH_CON_SYSREG_CMGP_QCH,
	QCH_CON_USI_CMGP0_QCH,
	QCH_CON_USI_CMGP1_QCH,
	QCH_CON_USI_CMGP2_QCH,
	QCH_CON_USI_CMGP3_QCH,
};

/* Parent clock list for CMU_CMGP muxes */
PNAME(mout_cmgp_bus_user_p)	= { "oscclk_rco_cmgp", "dout_apm_cmgp_bus" };
PNAME(mout_cmgp_rco_user_p)	= { "oscclk_rco_cmgp", "clk_rco_cmgp" };
PNAME(mout_cmgp_adc_p)		= { "oscclk", "dout_cmgp_adc" };
PNAME(mout_cmgp_bus_p)		= { "mout_cmgp_rco_user", "mout_cmgp_bus_user" };
PNAME(mout_cmgp_i2c_p)		= { "mout_cmgp_rco_user", "mout_cmgp_bus_user" };
PNAME(mout_cmgp_usi_p)		= { "mout_cmgp_rco_user", "mout_cmgp_bus_user" };

static const struct samsung_fixed_rate_clock cmgp_fixed_clks[] __initconst = {
	FRATE(OSCCLK_RCO_CMGP, "oscclk_rco_cmgp", NULL, 0, 24576000),
	FRATE(CLK_RCO_CMGP, "clk_rco_cmgp", NULL, 0, 49152000),
};

static const struct samsung_mux_clock cmgp_mux_clks[] __initconst = {
	MUX(CLK_MOUT_CMGP_BUS_USER, "mout_cmgp_bus_user", mout_cmgp_bus_user_p,
	    PLL_CON0_MUX_CLKCMU_CMGP_BUS_USER, 4, 1),
	MUX(CLK_MOUT_CMGP_RCO_USER, "mout_cmgp_rco_user", mout_cmgp_rco_user_p,
	    PLL_CON0_MUX_CLKCMU_CMGP_RCO_USER, 4, 1),
	MUX(CLK_MOUT_CMGP_ADC, "mout_cmgp_adc", mout_cmgp_adc_p,
	    CLK_CON_MUX_MUX_CLK_CMGP_ADC, 0, 1),
	MUX(CLK_MOUT_CMGP_BUS, "mout_cmgp_bus", mout_cmgp_bus_p,
	    CLK_CON_MUX_MUX_CLK_CMGP_BUS, 0, 1),
	nMUX(CLK_MOUT_CMGP_DBGCORE_UART, "mout_cmgp_dbgcore_uart",
	     mout_cmgp_bus_p, CLK_CON_MUX_MUX_CLK_DBGCORE_UART_CMGP, 0, 1),
	nMUX(CLK_MOUT_CMGP_I2C0, "mout_cmgp_i2c0", mout_cmgp_i2c_p,
	     CLK_CON_MUX_MUX_CLK_I2C_CMGP0, 0, 1),
	nMUX(CLK_MOUT_CMGP_I2C1, "mout_cmgp_i2c1", mout_cmgp_i2c_p,
	     CLK_CON_MUX_MUX_CLK_I2C_CMGP1, 0, 1),
	nMUX(CLK_MOUT_CMGP_I2C2, "mout_cmgp_i2c2", mout_cmgp_i2c_p,
	     CLK_CON_MUX_MUX_CLK_I2C_CMGP2, 0, 1),
	nMUX(CLK_MOUT_CMGP_I2C3, "mout_cmgp_i2c3", mout_cmgp_i2c_p,
	     CLK_CON_MUX_MUX_CLK_I2C_CMGP3, 0, 1),
	nMUX(CLK_MOUT_CMGP_USI0, "mout_cmgp_usi0", mout_cmgp_usi_p,
	     CLK_CON_MUX_MUX_CLK_USI_CMGP0, 0, 1),
	nMUX(CLK_MOUT_CMGP_USI1, "mout_cmgp_usi1", mout_cmgp_usi_p,
	     CLK_CON_MUX_MUX_CLK_USI_CMGP1, 0, 1),
	nMUX(CLK_MOUT_CMGP_USI2, "mout_cmgp_usi2", mout_cmgp_usi_p,
	     CLK_CON_MUX_MUX_CLK_USI_CMGP2, 0, 1),
	nMUX(CLK_MOUT_CMGP_USI3, "mout_cmgp_usi3", mout_cmgp_usi_p,
	     CLK_CON_MUX_MUX_CLK_USI_CMGP3, 0, 1),
};

static const struct samsung_div_clock cmgp_div_clks[] __initconst = {
	DIV(CLK_DOUT_CMGP_ADC, "dout_cmgp_adc", "mout_cmgp_bus_user",
	    CLK_CON_DIV_DIV_CLK_CMGP_ADC, 0, 4),
	DIV(CLK_DOUT_CMGP_BUS, "dout_cmgp_bus", "mout_cmgp_bus",
	    CLK_CON_DIV_DIV_CLK_CMGP_BUS, 0, 3),
	DIV_F(CLK_DOUT_CMGP_DBGCORE_UART, "dout_cmgp_dbgcore_uart",
	      "mout_cmgp_dbgcore_uart",
	      CLK_CON_DIV_DIV_CLK_DBGCORE_UART_CMGP, 0, 4,
	      CLK_SET_RATE_PARENT, 0),
	DIV_F(CLK_DOUT_CMGP_I2C0, "dout_cmgp_i2c0", "mout_cmgp_i2c0",
	      CLK_CON_DIV_DIV_CLK_I2C_CMGP0, 0, 4, CLK_SET_RATE_PARENT, 0),
	DIV_F(CLK_DOUT_CMGP_I2C1, "dout_cmgp_i2c1", "mout_cmgp_i2c1",
	      CLK_CON_DIV_DIV_CLK_I2C_CMGP1, 0, 4, CLK_SET_RATE_PARENT, 0),
	DIV_F(CLK_DOUT_CMGP_I2C2, "dout_cmgp_i2c2", "mout_cmgp_i2c2",
	      CLK_CON_DIV_DIV_CLK_I2C_CMGP2, 0, 4, CLK_SET_RATE_PARENT, 0),
	DIV_F(CLK_DOUT_CMGP_I2C3, "dout_cmgp_i2c3", "mout_cmgp_i2c3",
	      CLK_CON_DIV_DIV_CLK_I2C_CMGP3, 0, 4, CLK_SET_RATE_PARENT, 0),
	DIV_F(CLK_DOUT_CMGP_USI0, "dout_cmgp_usi0", "mout_cmgp_usi0",
	      CLK_CON_DIV_DIV_CLK_USI_CMGP0, 0, 4, CLK_SET_RATE_PARENT, 0),
	DIV_F(CLK_DOUT_CMGP_USI1, "dout_cmgp_usi1", "mout_cmgp_usi1",
	      CLK_CON_DIV_DIV_CLK_USI_CMGP1, 0, 4, CLK_SET_RATE_PARENT, 0),
	DIV_F(CLK_DOUT_CMGP_USI2, "dout_cmgp_usi2", "mout_cmgp_usi2",
	      CLK_CON_DIV_DIV_CLK_USI_CMGP2, 0, 4, CLK_SET_RATE_PARENT, 0),
	DIV_F(CLK_DOUT_CMGP_USI3, "dout_cmgp_usi3", "mout_cmgp_usi3",
	      CLK_CON_DIV_DIV_CLK_USI_CMGP3, 0, 4, CLK_SET_RATE_PARENT, 0),
};

static const struct samsung_gate_clock cmgp_gate_clks[] __initconst = {
	GATE(CLK_GOUT_CMGP_ADC_OSCCLK, "gout_cmgp_adc_oscclk",
	     "mout_cmgp_adc", CLK_CON_GAT_GOUT_CMGP_ADC_OSCCLK, 21, 0, 0),
	GATE(CLK_GOUT_CMGP_CMU_PCLK, "gout_cmgp_cmu_pclk", "dout_cmgp_bus",
	     CLK_CON_GAT_GOUT_CMGP_CMU_PCLK, 21, 0, 0),
	GATE(CLK_GOUT_CMGP_OSCCLK_RCO_CLK, "gout_cmgp_oscclk_rco_clk",
	     "oscclk_rco_cmgp", CLK_CON_GAT_GOUT_CMGP_OSCCLK_RCO_CLK, 21, 0, 0),
	GATE(CLK_GOUT_CMGP_ADC_PCLK_S0, "gout_cmgp_adc_pclk_s0",
	     "dout_cmgp_bus", CLK_CON_GAT_GOUT_CMGP_ADC_PCLK_S0, 21, 0, 0),
	GATE(CLK_GOUT_CMGP_ADC_PCLK_S1, "gout_cmgp_adc_pclk_s1",
	     "dout_cmgp_bus", CLK_CON_GAT_GOUT_CMGP_ADC_PCLK_S1, 21, 0, 0),
	GATE(CLK_GOUT_CMGP_DBGCORE_UART_IPCLK,
	     "gout_cmgp_dbgcore_uart_ipclk", "dout_cmgp_dbgcore_uart",
	     CLK_CON_GAT_GOUT_CMGP_DBGCORE_UART_IPCLK, 21, 0, 0),
	GATE(CLK_GOUT_CMGP_DBGCORE_UART_PCLK,
	     "gout_cmgp_dbgcore_uart_pclk", "dout_cmgp_bus",
	     CLK_CON_GAT_GOUT_CMGP_DBGCORE_UART_PCLK, 21, 0, 0),
	GATE(CLK_GOUT_CMGP_TZPC_PCLK, "gout_cmgp_tzpc_pclk", "dout_cmgp_bus",
	     CLK_CON_GAT_GOUT_CMGP_TZPC_PCLK, 21, 0, 0),
	GATE(CLK_GOUT_CMGP_GPIO_PCLK, "gout_cmgp_gpio_pclk", "dout_cmgp_bus",
	     CLK_CON_GAT_GOUT_CMGP_GPIO_PCLK, 21, 0, 0),
	GATE(CLK_GOUT_CMGP_I2C0_IPCLK, "gout_cmgp_i2c0_ipclk",
	     "dout_cmgp_i2c0", CLK_CON_GAT_GOUT_CMGP_I2C0_IPCLK, 21, 0, 0),
	GATE(CLK_GOUT_CMGP_I2C0_PCLK, "gout_cmgp_i2c0_pclk", "dout_cmgp_bus",
	     CLK_CON_GAT_GOUT_CMGP_I2C0_PCLK, 21, 0, 0),
	GATE(CLK_GOUT_CMGP_I2C1_IPCLK, "gout_cmgp_i2c1_ipclk",
	     "dout_cmgp_i2c1", CLK_CON_GAT_GOUT_CMGP_I2C1_IPCLK, 21, 0, 0),
	GATE(CLK_GOUT_CMGP_I2C1_PCLK, "gout_cmgp_i2c1_pclk", "dout_cmgp_bus",
	     CLK_CON_GAT_GOUT_CMGP_I2C1_PCLK, 21, 0, 0),
	GATE(CLK_GOUT_CMGP_I2C2_IPCLK, "gout_cmgp_i2c2_ipclk",
	     "dout_cmgp_i2c2", CLK_CON_GAT_GOUT_CMGP_I2C2_IPCLK, 21, 0, 0),
	GATE(CLK_GOUT_CMGP_I2C2_PCLK, "gout_cmgp_i2c2_pclk", "dout_cmgp_bus",
	     CLK_CON_GAT_GOUT_CMGP_I2C2_PCLK, 21, 0, 0),
	GATE(CLK_GOUT_CMGP_I2C3_IPCLK, "gout_cmgp_i2c3_ipclk",
	     "dout_cmgp_i2c3", CLK_CON_GAT_GOUT_CMGP_I2C3_IPCLK, 21, 0, 0),
	GATE(CLK_GOUT_CMGP_I2C3_PCLK, "gout_cmgp_i2c3_pclk", "dout_cmgp_bus",
	     CLK_CON_GAT_GOUT_CMGP_I2C3_PCLK, 21, 0, 0),
	GATE(CLK_GOUT_CMGP_LHM_AXI_C_CLK, "gout_cmgp_lhm_axi_c_clk",
	     "dout_cmgp_bus", CLK_CON_GAT_GOUT_CMGP_LHM_AXI_C_CLK, 21, 0, 0),
	GATE(CLK_GOUT_CMGP_RSTNSYNC_BUS, "gout_cmgp_rstnsync_bus",
	     "dout_cmgp_bus", CLK_CON_GAT_GOUT_CMGP_RSTNSYNC_BUS, 21, 0, 0),
	GATE(CLK_GOUT_CMGP_RSTNSYNC_DBGCORE_UART,
	     "gout_cmgp_rstnsync_dbgcore_uart", "dout_cmgp_dbgcore_uart",
	     CLK_CON_GAT_GOUT_CMGP_RSTNSYNC_DBGCORE_UART, 21, 0, 0),
	GATE(CLK_GOUT_CMGP_RSTNSYNC_I2C0, "gout_cmgp_rstnsync_i2c0",
	     "dout_cmgp_i2c0", CLK_CON_GAT_GOUT_CMGP_RSTNSYNC_I2C0, 21, 0, 0),
	GATE(CLK_GOUT_CMGP_RSTNSYNC_I2C1, "gout_cmgp_rstnsync_i2c1",
	     "dout_cmgp_i2c1", CLK_CON_GAT_GOUT_CMGP_RSTNSYNC_I2C1, 21, 0, 0),
	GATE(CLK_GOUT_CMGP_RSTNSYNC_I2C2, "gout_cmgp_rstnsync_i2c2",
	     "dout_cmgp_i2c2", CLK_CON_GAT_GOUT_CMGP_RSTNSYNC_I2C2, 21, 0, 0),
	GATE(CLK_GOUT_CMGP_RSTNSYNC_I2C3, "gout_cmgp_rstnsync_i2c3",
	     "dout_cmgp_i2c3", CLK_CON_GAT_GOUT_CMGP_RSTNSYNC_I2C3, 21, 0, 0),
	GATE(CLK_GOUT_CMGP_RSTNSYNC_USI0, "gout_cmgp_rstnsync_usi0",
	     "dout_cmgp_usi0", CLK_CON_GAT_GOUT_CMGP_RSTNSYNC_USI0, 21, 0, 0),
	GATE(CLK_GOUT_CMGP_RSTNSYNC_USI1, "gout_cmgp_rstnsync_usi1",
	     "dout_cmgp_usi1", CLK_CON_GAT_GOUT_CMGP_RSTNSYNC_USI1, 21, 0, 0),
	GATE(CLK_GOUT_CMGP_RSTNSYNC_USI2, "gout_cmgp_rstnsync_usi2",
	     "dout_cmgp_usi2", CLK_CON_GAT_GOUT_CMGP_RSTNSYNC_USI2, 21, 0, 0),
	GATE(CLK_GOUT_CMGP_RSTNSYNC_USI3, "gout_cmgp_rstnsync_usi3",
	     "dout_cmgp_usi3", CLK_CON_GAT_GOUT_CMGP_RSTNSYNC_USI3, 21, 0, 0),
	GATE(CLK_GOUT_CMGP_SYSREG2APM_PCLK, "gout_cmgp_sysreg2apm_pclk",
	     "dout_cmgp_bus", CLK_CON_GAT_GOUT_CMGP_SYSREG2APM_PCLK, 21, 0, 0),
	GATE(CLK_GOUT_CMGP_SYSREG2PMU_PCLK, "gout_cmgp_sysreg2pmu_pclk",
	     "dout_cmgp_bus", CLK_CON_GAT_GOUT_CMGP_SYSREG2PMU_PCLK, 21, 0, 0),
	GATE(CLK_GOUT_CMGP_SYSREG_PCLK, "gout_cmgp_sysreg_pclk", "dout_cmgp_bus",
	     CLK_CON_GAT_GOUT_CMGP_SYSREG_PCLK, 21, 0, 0),
	GATE(CLK_GOUT_CMGP_USI0_IPCLK, "gout_cmgp_usi0_ipclk",
	     "dout_cmgp_usi0", CLK_CON_GAT_GOUT_CMGP_USI0_IPCLK, 21, 0, 0),
	GATE(CLK_GOUT_CMGP_USI0_PCLK, "gout_cmgp_usi0_pclk", "dout_cmgp_bus",
	     CLK_CON_GAT_GOUT_CMGP_USI0_PCLK, 21, 0, 0),
	GATE(CLK_GOUT_CMGP_USI1_IPCLK, "gout_cmgp_usi1_ipclk",
	     "dout_cmgp_usi1", CLK_CON_GAT_GOUT_CMGP_USI1_IPCLK, 21, 0, 0),
	GATE(CLK_GOUT_CMGP_USI1_PCLK, "gout_cmgp_usi1_pclk", "dout_cmgp_bus",
	     CLK_CON_GAT_GOUT_CMGP_USI1_PCLK, 21, 0, 0),
	GATE(CLK_GOUT_CMGP_USI2_IPCLK, "gout_cmgp_usi2_ipclk",
	     "dout_cmgp_usi2", CLK_CON_GAT_GOUT_CMGP_USI2_IPCLK, 21, 0, 0),
	GATE(CLK_GOUT_CMGP_USI2_PCLK, "gout_cmgp_usi2_pclk", "dout_cmgp_bus",
	     CLK_CON_GAT_GOUT_CMGP_USI2_PCLK, 21, 0, 0),
	GATE(CLK_GOUT_CMGP_USI3_IPCLK, "gout_cmgp_usi3_ipclk",
	     "dout_cmgp_usi3", CLK_CON_GAT_GOUT_CMGP_USI3_IPCLK, 21, 0, 0),
	GATE(CLK_GOUT_CMGP_USI3_PCLK, "gout_cmgp_usi3_pclk", "dout_cmgp_bus",
	     CLK_CON_GAT_GOUT_CMGP_USI3_PCLK, 21, 0, 0),
};

static const struct samsung_cmu_info cmgp_cmu_info __initconst = {
	.mux_clks		= cmgp_mux_clks,
	.nr_mux_clks		= ARRAY_SIZE(cmgp_mux_clks),
	.div_clks		= cmgp_div_clks,
	.nr_div_clks		= ARRAY_SIZE(cmgp_div_clks),
	.gate_clks		= cmgp_gate_clks,
	.nr_gate_clks		= ARRAY_SIZE(cmgp_gate_clks),
	.fixed_clks		= cmgp_fixed_clks,
	.nr_fixed_clks		= ARRAY_SIZE(cmgp_fixed_clks),
	.nr_clk_ids		= CLKS_NR_CMGP,
	.clk_regs		= cmgp_clk_regs,
	.nr_clk_regs		= ARRAY_SIZE(cmgp_clk_regs),
	.sysreg_clk_regs	= dcrg_sysreg,
	.nr_sysreg_clk_regs	= ARRAY_SIZE(dcrg_sysreg),
	.clk_name		= "bus",
	.auto_clock_gate	= true,
	.gate_dbg_offset	= EXYNOS990_GATE_DBG_OFFSET,
	.option_offset		= CMGP_CMU_CMGP_CONTROLLER_OPTION,
	.drcg_offset		= EXYNOS990_DRCG_EN_OFFSET,
};

/* ---- CMU_CORE ------------------------------------------------------------ */

/* Register Offset definitions for CMU_CORE (0x1a030000) */
#define PLL_CON0_MUX_CLKCMU_CORE_BUS_USER					0x0600
#define PLL_CON1_MUX_CLKCMU_CORE_BUS_USER					0x0604
#define CORE_CMU_CORE_CONTROLLER_OPTION						0x0800
#define CLKOUT_CON_BLK_CORE_CMU_CORE_CLKOUT0					0x0810
#define CLKOUT_CON_BLK_CORE_CMU_CORE_CLKOUT1					0x0814
#define CORE_SHORTSTOP								0x0820
#define CORE_HCHGEN_CLKMUX_CMUREF						0x0840
#define CORE_HCHGEN_CLKMUX_SCI							0x0844
#define CLK_CON_MUX_MUX_CORE_CMUREF						0x1000
#define CLK_CON_DIV_DIV_CLK_CORE_BUSP						0x1800
#define CLK_CON_GAT_CLK_BLK_CORE_UID_CCI_IPCLKPORT_CLK				0x2000
#define CLK_CON_GAT_CLK_BLK_CORE_UID_CCI_IPCLKPORT_PCLK				0x2004
#define CLK_CON_GAT_CLK_BLK_CORE_UID_CORE_CMU_CORE_IPCLKPORT_PCLK		0x2008
#define CLK_CON_GAT_CLK_BLK_CORE_UID_RSTNSYNC_CLK_CORE_OSCCLK_IPCLKPORT_CLK	0x200c
#define CLK_CON_GAT_GOUT_BLK_CORE_UID_APB_ASYNC_SYSMMU_G3D0_IPCLKPORT_PCLKM	0x2014
#define CLK_CON_GAT_GOUT_BLK_CORE_UID_AXI_ASB_CSSYS_IPCLKPORT_ACLKM		0x2018
#define CLK_CON_GAT_GOUT_BLK_CORE_UID_AXI_ASB_CSSYS_IPCLKPORT_ACLKS		0x201c
#define CLK_CON_GAT_GOUT_BLK_CORE_UID_AXI_ASB_CSSYS_IPCLKPORT_PCLK		0x2020
#define CLK_CON_GAT_GOUT_BLK_CORE_UID_BDU_IPCLKPORT_I_CLK			0x2024
#define CLK_CON_GAT_GOUT_BLK_CORE_UID_BDU_IPCLKPORT_I_PCLK			0x2028
#define CLK_CON_GAT_GOUT_BLK_CORE_UID_D_TZPC_CORE_IPCLKPORT_PCLK		0x202c
#define CLK_CON_GAT_GOUT_BLK_CORE_UID_LHM_ACE_D0_CLUSTER0_IPCLKPORT_I_CLK	0x2030
#define CLK_CON_GAT_GOUT_BLK_CORE_UID_LHM_ACE_D0_G3D_IPCLKPORT_I_CLK		0x2034
#define CLK_CON_GAT_GOUT_BLK_CORE_UID_LHM_ACE_D1_CLUSTER0_IPCLKPORT_I_CLK	0x2038
#define CLK_CON_GAT_GOUT_BLK_CORE_UID_LHM_ACE_D1_G3D_IPCLKPORT_I_CLK		0x203c
#define CLK_CON_GAT_GOUT_BLK_CORE_UID_LHM_ACE_D2_G3D_IPCLKPORT_I_CLK		0x2040
#define CLK_CON_GAT_GOUT_BLK_CORE_UID_LHM_ACE_D3_G3D_IPCLKPORT_I_CLK		0x2044
#define CLK_CON_GAT_GOUT_BLK_CORE_UID_LHM_AXI_G_CSSYS_IPCLKPORT_I_CLK		0x2048
#define CLK_CON_GAT_GOUT_BLK_CORE_UID_LHM_AXI_L_CORE_IPCLKPORT_I_CLK		0x204c
#define CLK_CON_GAT_GOUT_BLK_CORE_UID_LHM_AXI_P_D0BUS1_P0CORE_IPCLKPORT_I_CLK	0x2050
#define CLK_CON_GAT_GOUT_BLK_CORE_UID_LHS_ATB_T_BDU_IPCLKPORT_I_CLK		0x2054
#define CLK_CON_GAT_GOUT_BLK_CORE_UID_LHS_AXI_L_CORE_IPCLKPORT_I_CLK		0x2058
#define CLK_CON_GAT_GOUT_BLK_CORE_UID_LHS_AXI_P_APM_IPCLKPORT_I_CLK		0x205c
#define CLK_CON_GAT_GOUT_BLK_CORE_UID_LHS_AXI_P_CPUCL0_IPCLKPORT_I_CLK		0x2060
#define CLK_CON_GAT_GOUT_BLK_CORE_UID_LHS_AXI_P_CPUCL2_IPCLKPORT_I_CLK		0x2064
#define CLK_CON_GAT_GOUT_BLK_CORE_UID_LHS_AXI_P_G3D_IPCLKPORT_I_CLK		0x2068
#define CLK_CON_GAT_GOUT_BLK_CORE_UID_MPACE2AXI_0_IPCLKPORT_CLK			0x206c
#define CLK_CON_GAT_GOUT_BLK_CORE_UID_MPACE2AXI_1_IPCLKPORT_CLK			0x2070
#define CLK_CON_GAT_GOUT_BLK_CORE_UID_MPACE_ASB_D0_MIF_IPCLKPORT_I_CLK		0x2074
#define CLK_CON_GAT_GOUT_BLK_CORE_UID_MPACE_ASB_D1_MIF_IPCLKPORT_I_CLK		0x2078
#define CLK_CON_GAT_GOUT_BLK_CORE_UID_MPACE_ASB_D2_MIF_IPCLKPORT_I_CLK		0x207c
#define CLK_CON_GAT_GOUT_BLK_CORE_UID_MPACE_ASB_D3_MIF_IPCLKPORT_I_CLK		0x2080
#define CLK_CON_GAT_GOUT_BLK_CORE_UID_PPCFW_G3D_IPCLKPORT_ACLK			0x2084
#define CLK_CON_GAT_GOUT_BLK_CORE_UID_PPCFW_G3D_IPCLKPORT_PCLK			0x2088
#define CLK_CON_GAT_GOUT_BLK_CORE_UID_PPC_CPUCL0_0_IPCLKPORT_ACLK		0x208c
#define CLK_CON_GAT_GOUT_BLK_CORE_UID_PPC_CPUCL0_0_IPCLKPORT_PCLK		0x2090
#define CLK_CON_GAT_GOUT_BLK_CORE_UID_PPC_CPUCL0_1_IPCLKPORT_ACLK		0x2094
#define CLK_CON_GAT_GOUT_BLK_CORE_UID_PPC_CPUCL0_1_IPCLKPORT_PCLK		0x2098
#define CLK_CON_GAT_GOUT_BLK_CORE_UID_PPC_CPUCL2_0_IPCLKPORT_ACLK		0x209c
#define CLK_CON_GAT_GOUT_BLK_CORE_UID_PPC_CPUCL2_0_IPCLKPORT_PCLK		0x20a0
#define CLK_CON_GAT_GOUT_BLK_CORE_UID_PPC_CPUCL2_1_IPCLKPORT_ACLK		0x20a4
#define CLK_CON_GAT_GOUT_BLK_CORE_UID_PPC_CPUCL2_1_IPCLKPORT_PCLK		0x20a8
#define CLK_CON_GAT_GOUT_BLK_CORE_UID_PPC_DEBUG_CCI_IPCLKPORT_ACLK		0x20ac
#define CLK_CON_GAT_GOUT_BLK_CORE_UID_PPC_DEBUG_CCI_IPCLKPORT_PCLK		0x20b0
#define CLK_CON_GAT_GOUT_BLK_CORE_UID_PPC_G3D0_IPCLKPORT_ACLK			0x20b4
#define CLK_CON_GAT_GOUT_BLK_CORE_UID_PPC_G3D0_IPCLKPORT_PCLK			0x20b8
#define CLK_CON_GAT_GOUT_BLK_CORE_UID_PPC_G3D1_IPCLKPORT_ACLK			0x20bc
#define CLK_CON_GAT_GOUT_BLK_CORE_UID_PPC_G3D1_IPCLKPORT_PCLK			0x20c0
#define CLK_CON_GAT_GOUT_BLK_CORE_UID_PPC_G3D2_IPCLKPORT_ACLK			0x20c4
#define CLK_CON_GAT_GOUT_BLK_CORE_UID_PPC_G3D2_IPCLKPORT_PCLK			0x20c8
#define CLK_CON_GAT_GOUT_BLK_CORE_UID_PPC_G3D3_IPCLKPORT_ACLK			0x20cc
#define CLK_CON_GAT_GOUT_BLK_CORE_UID_PPC_G3D3_IPCLKPORT_PCLK			0x20d0
#define CLK_CON_GAT_GOUT_BLK_CORE_UID_PPC_IRPS0_IPCLKPORT_ACLK			0x20d4
#define CLK_CON_GAT_GOUT_BLK_CORE_UID_PPC_IRPS0_IPCLKPORT_PCLK			0x20d8
#define CLK_CON_GAT_GOUT_BLK_CORE_UID_PPC_IRPS1_IPCLKPORT_ACLK			0x20dc
#define CLK_CON_GAT_GOUT_BLK_CORE_UID_PPC_IRPS1_IPCLKPORT_PCLK			0x20e0
#define CLK_CON_GAT_GOUT_BLK_CORE_UID_PPMU_CPUCL0_0_IPCLKPORT_ACLK		0x20e4
#define CLK_CON_GAT_GOUT_BLK_CORE_UID_PPMU_CPUCL0_0_IPCLKPORT_PCLK		0x20e8
#define CLK_CON_GAT_GOUT_BLK_CORE_UID_PPMU_CPUCL0_1_IPCLKPORT_ACLK		0x20ec
#define CLK_CON_GAT_GOUT_BLK_CORE_UID_PPMU_CPUCL0_1_IPCLKPORT_PCLK		0x20f0
#define CLK_CON_GAT_GOUT_BLK_CORE_UID_PPMU_CPUCL2_0_IPCLKPORT_ACLK		0x20f4
#define CLK_CON_GAT_GOUT_BLK_CORE_UID_PPMU_CPUCL2_0_IPCLKPORT_PCLK		0x20f8
#define CLK_CON_GAT_GOUT_BLK_CORE_UID_PPMU_CPUCL2_1_IPCLKPORT_ACLK		0x20fc
#define CLK_CON_GAT_GOUT_BLK_CORE_UID_PPMU_CPUCL2_1_IPCLKPORT_PCLK		0x2100
#define CLK_CON_GAT_GOUT_BLK_CORE_UID_PPMU_G3D0_IPCLKPORT_ACLK			0x2104
#define CLK_CON_GAT_GOUT_BLK_CORE_UID_PPMU_G3D0_IPCLKPORT_PCLK			0x2108
#define CLK_CON_GAT_GOUT_BLK_CORE_UID_PPMU_G3D1_IPCLKPORT_ACLK			0x210c
#define CLK_CON_GAT_GOUT_BLK_CORE_UID_PPMU_G3D1_IPCLKPORT_PCLK			0x2110
#define CLK_CON_GAT_GOUT_BLK_CORE_UID_PPMU_G3D2_IPCLKPORT_ACLK			0x2114
#define CLK_CON_GAT_GOUT_BLK_CORE_UID_PPMU_G3D2_IPCLKPORT_PCLK			0x2118
#define CLK_CON_GAT_GOUT_BLK_CORE_UID_PPMU_G3D3_IPCLKPORT_ACLK			0x211c
#define CLK_CON_GAT_GOUT_BLK_CORE_UID_PPMU_G3D3_IPCLKPORT_PCLK			0x2120
#define CLK_CON_GAT_GOUT_BLK_CORE_UID_RSTNSYNC_CLK_CORE_BUSD_1_IPCLKPORT_CLK	0x2144
#define CLK_CON_GAT_GOUT_BLK_CORE_UID_RSTNSYNC_CLK_CORE_BUSD_IPCLKPORT_CLK	0x2148
#define CLK_CON_GAT_GOUT_BLK_CORE_UID_RSTNSYNC_CLK_CORE_BUSP_1_IPCLKPORT_CLK	0x214c
#define CLK_CON_GAT_GOUT_BLK_CORE_UID_RSTNSYNC_CLK_CORE_BUSP_IPCLKPORT_CLK	0x2150
#define CLK_CON_GAT_GOUT_BLK_CORE_UID_SYSMMU_G3D0_IPCLKPORT_CLK_S2		0x2154
#define CLK_CON_GAT_GOUT_BLK_CORE_UID_SYSMMU_G3D1_IPCLKPORT_CLK_S2		0x2158
#define CLK_CON_GAT_GOUT_BLK_CORE_UID_SYSMMU_G3D2_IPCLKPORT_CLK_S2		0x215c
#define CLK_CON_GAT_GOUT_BLK_CORE_UID_SYSMMU_G3D3_IPCLKPORT_CLK_S2		0x2160
#define CLK_CON_GAT_GOUT_BLK_CORE_UID_SYSREG_CORE_IPCLKPORT_PCLK		0x2164
#define CLK_CON_GAT_GOUT_BLK_CORE_UID_TREX_D_CORE_IPCLKPORT_ACLK		0x2168
#define CLK_CON_GAT_GOUT_BLK_CORE_UID_TREX_D_CORE_IPCLKPORT_PCLK		0x216c
#define CLK_CON_GAT_GOUT_BLK_CORE_UID_TREX_P0_CORE_IPCLKPORT_ACLK_CORE		0x2170
#define CLK_CON_GAT_GOUT_BLK_CORE_UID_TREX_P0_CORE_IPCLKPORT_PCLK		0x2174
#define CLK_CON_GAT_GOUT_BLK_CORE_UID_TREX_P0_CORE_IPCLKPORT_PCLK_CORE		0x2178
#define CLK_CON_GAT_GOUT_BLK_CORE_UID_TREX_P1_CORE_IPCLKPORT_PCLK		0x217c
#define CLK_CON_GAT_GOUT_BLK_CORE_UID_TREX_P1_CORE_IPCLKPORT_PCLK_CORE		0x2180
#define CLK_CON_GAT_GOUT_BLK_CORE_UID_XIU_D_CORE_IPCLKPORT_ACLK			0x2184
#define CLK_CON_GAT_GOUT_BLK_CORE_UID_ACE_SLICE_G3D0_IPCLKPORT_I_CLK		0x2188
#define CLK_CON_GAT_GOUT_BLK_CORE_UID_ACE_SLICE_G3D1_IPCLKPORT_I_CLK		0x218c
#define CLK_CON_GAT_GOUT_BLK_CORE_UID_ACE_SLICE_G3D2_IPCLKPORT_I_CLK		0x2190
#define CLK_CON_GAT_GOUT_BLK_CORE_UID_ACE_SLICE_G3D3_IPCLKPORT_I_CLK		0x2194
#define DMYQCH_CON_CCI_QCH							0x3000
#define DMYQCH_CON_CMU_CORE_CMUREF_QCH						0x3004
#define QCH_CON_BDU_QCH								0x3050
#define QCH_CON_CORE_CMU_CORE_QCH						0x3054
#define QCH_CON_D_TZPC_CORE_QCH							0x3058
#define QCH_CON_LHM_ACE_D0_CLUSTER0_QCH						0x305c
#define QCH_CON_LHM_ACE_D0_G3D_QCH						0x3060
#define QCH_CON_LHM_ACE_D1_CLUSTER0_QCH						0x3064
#define QCH_CON_LHM_ACE_D1_G3D_QCH						0x3068
#define QCH_CON_LHM_ACE_D2_G3D_QCH						0x306c
#define QCH_CON_LHM_ACE_D3_G3D_QCH						0x3070
#define QCH_CON_LHM_AXI_G_CSSYS_QCH						0x3074
#define QCH_CON_LHM_AXI_L_CORE_QCH						0x3078
#define QCH_CON_LHM_AXI_P_D0BUS1_P0CORE_QCH					0x307c
#define QCH_CON_LHS_ATB_T_BDU_QCH						0x3080
#define QCH_CON_LHS_AXI_L_CORE_QCH						0x3084
#define QCH_CON_LHS_AXI_P_APM_QCH						0x3088
#define QCH_CON_LHS_AXI_P_CPUCL0_QCH						0x308c
#define QCH_CON_LHS_AXI_P_CPUCL2_QCH						0x3090
#define QCH_CON_LHS_AXI_P_G3D_QCH						0x3094
#define QCH_CON_PPCFW_G3D_QCH							0x3098
#define QCH_CON_PPC_CPUCL0_0_QCH						0x309c
#define QCH_CON_PPC_CPUCL0_1_QCH						0x30a0
#define QCH_CON_PPC_CPUCL2_0_QCH						0x30a4
#define QCH_CON_PPC_CPUCL2_1_QCH						0x30a8
#define QCH_CON_PPC_G3D0_QCH							0x30ac
#define QCH_CON_PPC_G3D1_QCH							0x30b0
#define QCH_CON_PPC_G3D2_QCH							0x30b4
#define QCH_CON_PPC_G3D3_QCH							0x30b8
#define QCH_CON_PPC_IRPS0_QCH							0x30bc
#define QCH_CON_PPC_IRPS1_QCH							0x30c0
#define QCH_CON_PPMU_CPUCL0_0_QCH						0x30c4
#define QCH_CON_PPMU_CPUCL0_1_QCH						0x30c8
#define QCH_CON_PPMU_CPUCL2_0_QCH						0x30cc
#define QCH_CON_PPMU_CPUCL2_1_QCH						0x30d0
#define QCH_CON_PPMU_G3D0_QCH							0x30d4
#define QCH_CON_PPMU_G3D1_QCH							0x30d8
#define QCH_CON_PPMU_G3D2_QCH							0x30dc
#define QCH_CON_PPMU_G3D3_QCH							0x30e0
#define QCH_CON_SYSMMU_G3D0_QCH							0x30f4
#define QCH_CON_SYSMMU_G3D1_QCH							0x30f8
#define QCH_CON_SYSMMU_G3D2_QCH							0x30fc
#define QCH_CON_SYSMMU_G3D3_QCH							0x3100
#define QCH_CON_SYSREG_CORE_QCH							0x3104
#define QCH_CON_TREX_D_CORE_QCH							0x3108
#define QCH_CON_TREX_P0_CORE_QCH						0x310c
#define QCH_CON_TREX_P1_CORE_QCH						0x3110
#define QCH_CON_ACE_SLICE_G3D0_QCH						0x3114
#define QCH_CON_ACE_SLICE_G3D1_QCH						0x3118
#define QCH_CON_ACE_SLICE_G3D2_QCH						0x311c
#define QCH_CON_ACE_SLICE_G3D3_QCH						0x3120

static const unsigned long core_clk_regs[] __initconst = {
	PLL_CON0_MUX_CLKCMU_CORE_BUS_USER,
	PLL_CON1_MUX_CLKCMU_CORE_BUS_USER,
	CORE_CMU_CORE_CONTROLLER_OPTION,
	CLKOUT_CON_BLK_CORE_CMU_CORE_CLKOUT0,
	CLKOUT_CON_BLK_CORE_CMU_CORE_CLKOUT1,
	CORE_SHORTSTOP,
	CORE_HCHGEN_CLKMUX_CMUREF,
	CORE_HCHGEN_CLKMUX_SCI,
	CLK_CON_MUX_MUX_CORE_CMUREF,
	CLK_CON_DIV_DIV_CLK_CORE_BUSP,
	CLK_CON_GAT_CLK_BLK_CORE_UID_CCI_IPCLKPORT_CLK,
	CLK_CON_GAT_CLK_BLK_CORE_UID_CCI_IPCLKPORT_PCLK,
	CLK_CON_GAT_CLK_BLK_CORE_UID_CORE_CMU_CORE_IPCLKPORT_PCLK,
	CLK_CON_GAT_CLK_BLK_CORE_UID_RSTNSYNC_CLK_CORE_OSCCLK_IPCLKPORT_CLK,
	CLK_CON_GAT_GOUT_BLK_CORE_UID_APB_ASYNC_SYSMMU_G3D0_IPCLKPORT_PCLKM,
	CLK_CON_GAT_GOUT_BLK_CORE_UID_AXI_ASB_CSSYS_IPCLKPORT_ACLKM,
	CLK_CON_GAT_GOUT_BLK_CORE_UID_AXI_ASB_CSSYS_IPCLKPORT_ACLKS,
	CLK_CON_GAT_GOUT_BLK_CORE_UID_AXI_ASB_CSSYS_IPCLKPORT_PCLK,
	CLK_CON_GAT_GOUT_BLK_CORE_UID_BDU_IPCLKPORT_I_CLK,
	CLK_CON_GAT_GOUT_BLK_CORE_UID_BDU_IPCLKPORT_I_PCLK,
	CLK_CON_GAT_GOUT_BLK_CORE_UID_D_TZPC_CORE_IPCLKPORT_PCLK,
	CLK_CON_GAT_GOUT_BLK_CORE_UID_LHM_ACE_D0_CLUSTER0_IPCLKPORT_I_CLK,
	CLK_CON_GAT_GOUT_BLK_CORE_UID_LHM_ACE_D0_G3D_IPCLKPORT_I_CLK,
	CLK_CON_GAT_GOUT_BLK_CORE_UID_LHM_ACE_D1_CLUSTER0_IPCLKPORT_I_CLK,
	CLK_CON_GAT_GOUT_BLK_CORE_UID_LHM_ACE_D1_G3D_IPCLKPORT_I_CLK,
	CLK_CON_GAT_GOUT_BLK_CORE_UID_LHM_ACE_D2_G3D_IPCLKPORT_I_CLK,
	CLK_CON_GAT_GOUT_BLK_CORE_UID_LHM_ACE_D3_G3D_IPCLKPORT_I_CLK,
	CLK_CON_GAT_GOUT_BLK_CORE_UID_LHM_AXI_G_CSSYS_IPCLKPORT_I_CLK,
	CLK_CON_GAT_GOUT_BLK_CORE_UID_LHM_AXI_L_CORE_IPCLKPORT_I_CLK,
	CLK_CON_GAT_GOUT_BLK_CORE_UID_LHM_AXI_P_D0BUS1_P0CORE_IPCLKPORT_I_CLK,
	CLK_CON_GAT_GOUT_BLK_CORE_UID_LHS_ATB_T_BDU_IPCLKPORT_I_CLK,
	CLK_CON_GAT_GOUT_BLK_CORE_UID_LHS_AXI_L_CORE_IPCLKPORT_I_CLK,
	CLK_CON_GAT_GOUT_BLK_CORE_UID_LHS_AXI_P_APM_IPCLKPORT_I_CLK,
	CLK_CON_GAT_GOUT_BLK_CORE_UID_LHS_AXI_P_CPUCL0_IPCLKPORT_I_CLK,
	CLK_CON_GAT_GOUT_BLK_CORE_UID_LHS_AXI_P_CPUCL2_IPCLKPORT_I_CLK,
	CLK_CON_GAT_GOUT_BLK_CORE_UID_LHS_AXI_P_G3D_IPCLKPORT_I_CLK,
	CLK_CON_GAT_GOUT_BLK_CORE_UID_MPACE2AXI_0_IPCLKPORT_CLK,
	CLK_CON_GAT_GOUT_BLK_CORE_UID_MPACE2AXI_1_IPCLKPORT_CLK,
	CLK_CON_GAT_GOUT_BLK_CORE_UID_MPACE_ASB_D0_MIF_IPCLKPORT_I_CLK,
	CLK_CON_GAT_GOUT_BLK_CORE_UID_MPACE_ASB_D1_MIF_IPCLKPORT_I_CLK,
	CLK_CON_GAT_GOUT_BLK_CORE_UID_MPACE_ASB_D2_MIF_IPCLKPORT_I_CLK,
	CLK_CON_GAT_GOUT_BLK_CORE_UID_MPACE_ASB_D3_MIF_IPCLKPORT_I_CLK,
	CLK_CON_GAT_GOUT_BLK_CORE_UID_PPCFW_G3D_IPCLKPORT_ACLK,
	CLK_CON_GAT_GOUT_BLK_CORE_UID_PPCFW_G3D_IPCLKPORT_PCLK,
	CLK_CON_GAT_GOUT_BLK_CORE_UID_PPC_CPUCL0_0_IPCLKPORT_ACLK,
	CLK_CON_GAT_GOUT_BLK_CORE_UID_PPC_CPUCL0_0_IPCLKPORT_PCLK,
	CLK_CON_GAT_GOUT_BLK_CORE_UID_PPC_CPUCL0_1_IPCLKPORT_ACLK,
	CLK_CON_GAT_GOUT_BLK_CORE_UID_PPC_CPUCL0_1_IPCLKPORT_PCLK,
	CLK_CON_GAT_GOUT_BLK_CORE_UID_PPC_CPUCL2_0_IPCLKPORT_ACLK,
	CLK_CON_GAT_GOUT_BLK_CORE_UID_PPC_CPUCL2_0_IPCLKPORT_PCLK,
	CLK_CON_GAT_GOUT_BLK_CORE_UID_PPC_CPUCL2_1_IPCLKPORT_ACLK,
	CLK_CON_GAT_GOUT_BLK_CORE_UID_PPC_CPUCL2_1_IPCLKPORT_PCLK,
	CLK_CON_GAT_GOUT_BLK_CORE_UID_PPC_DEBUG_CCI_IPCLKPORT_ACLK,
	CLK_CON_GAT_GOUT_BLK_CORE_UID_PPC_DEBUG_CCI_IPCLKPORT_PCLK,
	CLK_CON_GAT_GOUT_BLK_CORE_UID_PPC_G3D0_IPCLKPORT_ACLK,
	CLK_CON_GAT_GOUT_BLK_CORE_UID_PPC_G3D0_IPCLKPORT_PCLK,
	CLK_CON_GAT_GOUT_BLK_CORE_UID_PPC_G3D1_IPCLKPORT_ACLK,
	CLK_CON_GAT_GOUT_BLK_CORE_UID_PPC_G3D1_IPCLKPORT_PCLK,
	CLK_CON_GAT_GOUT_BLK_CORE_UID_PPC_G3D2_IPCLKPORT_ACLK,
	CLK_CON_GAT_GOUT_BLK_CORE_UID_PPC_G3D2_IPCLKPORT_PCLK,
	CLK_CON_GAT_GOUT_BLK_CORE_UID_PPC_G3D3_IPCLKPORT_ACLK,
	CLK_CON_GAT_GOUT_BLK_CORE_UID_PPC_G3D3_IPCLKPORT_PCLK,
	CLK_CON_GAT_GOUT_BLK_CORE_UID_PPC_IRPS0_IPCLKPORT_ACLK,
	CLK_CON_GAT_GOUT_BLK_CORE_UID_PPC_IRPS0_IPCLKPORT_PCLK,
	CLK_CON_GAT_GOUT_BLK_CORE_UID_PPC_IRPS1_IPCLKPORT_ACLK,
	CLK_CON_GAT_GOUT_BLK_CORE_UID_PPC_IRPS1_IPCLKPORT_PCLK,
	CLK_CON_GAT_GOUT_BLK_CORE_UID_PPMU_CPUCL0_0_IPCLKPORT_ACLK,
	CLK_CON_GAT_GOUT_BLK_CORE_UID_PPMU_CPUCL0_0_IPCLKPORT_PCLK,
	CLK_CON_GAT_GOUT_BLK_CORE_UID_PPMU_CPUCL0_1_IPCLKPORT_ACLK,
	CLK_CON_GAT_GOUT_BLK_CORE_UID_PPMU_CPUCL0_1_IPCLKPORT_PCLK,
	CLK_CON_GAT_GOUT_BLK_CORE_UID_PPMU_CPUCL2_0_IPCLKPORT_ACLK,
	CLK_CON_GAT_GOUT_BLK_CORE_UID_PPMU_CPUCL2_0_IPCLKPORT_PCLK,
	CLK_CON_GAT_GOUT_BLK_CORE_UID_PPMU_CPUCL2_1_IPCLKPORT_ACLK,
	CLK_CON_GAT_GOUT_BLK_CORE_UID_PPMU_CPUCL2_1_IPCLKPORT_PCLK,
	CLK_CON_GAT_GOUT_BLK_CORE_UID_PPMU_G3D0_IPCLKPORT_ACLK,
	CLK_CON_GAT_GOUT_BLK_CORE_UID_PPMU_G3D0_IPCLKPORT_PCLK,
	CLK_CON_GAT_GOUT_BLK_CORE_UID_PPMU_G3D1_IPCLKPORT_ACLK,
	CLK_CON_GAT_GOUT_BLK_CORE_UID_PPMU_G3D1_IPCLKPORT_PCLK,
	CLK_CON_GAT_GOUT_BLK_CORE_UID_PPMU_G3D2_IPCLKPORT_ACLK,
	CLK_CON_GAT_GOUT_BLK_CORE_UID_PPMU_G3D2_IPCLKPORT_PCLK,
	CLK_CON_GAT_GOUT_BLK_CORE_UID_PPMU_G3D3_IPCLKPORT_ACLK,
	CLK_CON_GAT_GOUT_BLK_CORE_UID_PPMU_G3D3_IPCLKPORT_PCLK,
	CLK_CON_GAT_GOUT_BLK_CORE_UID_RSTNSYNC_CLK_CORE_BUSD_1_IPCLKPORT_CLK,
	CLK_CON_GAT_GOUT_BLK_CORE_UID_RSTNSYNC_CLK_CORE_BUSD_IPCLKPORT_CLK,
	CLK_CON_GAT_GOUT_BLK_CORE_UID_RSTNSYNC_CLK_CORE_BUSP_1_IPCLKPORT_CLK,
	CLK_CON_GAT_GOUT_BLK_CORE_UID_RSTNSYNC_CLK_CORE_BUSP_IPCLKPORT_CLK,
	CLK_CON_GAT_GOUT_BLK_CORE_UID_SYSMMU_G3D0_IPCLKPORT_CLK_S2,
	CLK_CON_GAT_GOUT_BLK_CORE_UID_SYSMMU_G3D1_IPCLKPORT_CLK_S2,
	CLK_CON_GAT_GOUT_BLK_CORE_UID_SYSMMU_G3D2_IPCLKPORT_CLK_S2,
	CLK_CON_GAT_GOUT_BLK_CORE_UID_SYSMMU_G3D3_IPCLKPORT_CLK_S2,
	CLK_CON_GAT_GOUT_BLK_CORE_UID_SYSREG_CORE_IPCLKPORT_PCLK,
	CLK_CON_GAT_GOUT_BLK_CORE_UID_TREX_D_CORE_IPCLKPORT_ACLK,
	CLK_CON_GAT_GOUT_BLK_CORE_UID_TREX_D_CORE_IPCLKPORT_PCLK,
	CLK_CON_GAT_GOUT_BLK_CORE_UID_TREX_P0_CORE_IPCLKPORT_ACLK_CORE,
	CLK_CON_GAT_GOUT_BLK_CORE_UID_TREX_P0_CORE_IPCLKPORT_PCLK,
	CLK_CON_GAT_GOUT_BLK_CORE_UID_TREX_P0_CORE_IPCLKPORT_PCLK_CORE,
	CLK_CON_GAT_GOUT_BLK_CORE_UID_TREX_P1_CORE_IPCLKPORT_PCLK,
	CLK_CON_GAT_GOUT_BLK_CORE_UID_TREX_P1_CORE_IPCLKPORT_PCLK_CORE,
	CLK_CON_GAT_GOUT_BLK_CORE_UID_XIU_D_CORE_IPCLKPORT_ACLK,
	CLK_CON_GAT_GOUT_BLK_CORE_UID_ACE_SLICE_G3D0_IPCLKPORT_I_CLK,
	CLK_CON_GAT_GOUT_BLK_CORE_UID_ACE_SLICE_G3D1_IPCLKPORT_I_CLK,
	CLK_CON_GAT_GOUT_BLK_CORE_UID_ACE_SLICE_G3D2_IPCLKPORT_I_CLK,
	CLK_CON_GAT_GOUT_BLK_CORE_UID_ACE_SLICE_G3D3_IPCLKPORT_I_CLK,
	DMYQCH_CON_CCI_QCH,
	DMYQCH_CON_CMU_CORE_CMUREF_QCH,
	QCH_CON_BDU_QCH,
	QCH_CON_CORE_CMU_CORE_QCH,
	QCH_CON_D_TZPC_CORE_QCH,
	QCH_CON_LHM_ACE_D0_CLUSTER0_QCH,
	QCH_CON_LHM_ACE_D0_G3D_QCH,
	QCH_CON_LHM_ACE_D1_CLUSTER0_QCH,
	QCH_CON_LHM_ACE_D1_G3D_QCH,
	QCH_CON_LHM_ACE_D2_G3D_QCH,
	QCH_CON_LHM_ACE_D3_G3D_QCH,
	QCH_CON_LHM_AXI_G_CSSYS_QCH,
	QCH_CON_LHM_AXI_L_CORE_QCH,
	QCH_CON_LHM_AXI_P_D0BUS1_P0CORE_QCH,
	QCH_CON_LHS_ATB_T_BDU_QCH,
	QCH_CON_LHS_AXI_L_CORE_QCH,
	QCH_CON_LHS_AXI_P_APM_QCH,
	QCH_CON_LHS_AXI_P_CPUCL0_QCH,
	QCH_CON_LHS_AXI_P_CPUCL2_QCH,
	QCH_CON_LHS_AXI_P_G3D_QCH,
	QCH_CON_PPCFW_G3D_QCH,
	QCH_CON_PPC_CPUCL0_0_QCH,
	QCH_CON_PPC_CPUCL0_1_QCH,
	QCH_CON_PPC_CPUCL2_0_QCH,
	QCH_CON_PPC_CPUCL2_1_QCH,
	QCH_CON_PPC_G3D0_QCH,
	QCH_CON_PPC_G3D1_QCH,
	QCH_CON_PPC_G3D2_QCH,
	QCH_CON_PPC_G3D3_QCH,
	QCH_CON_PPC_IRPS0_QCH,
	QCH_CON_PPC_IRPS1_QCH,
	QCH_CON_PPMU_CPUCL0_0_QCH,
	QCH_CON_PPMU_CPUCL0_1_QCH,
	QCH_CON_PPMU_CPUCL2_0_QCH,
	QCH_CON_PPMU_CPUCL2_1_QCH,
	QCH_CON_PPMU_G3D0_QCH,
	QCH_CON_PPMU_G3D1_QCH,
	QCH_CON_PPMU_G3D2_QCH,
	QCH_CON_PPMU_G3D3_QCH,
	QCH_CON_SYSMMU_G3D0_QCH,
	QCH_CON_SYSMMU_G3D1_QCH,
	QCH_CON_SYSMMU_G3D2_QCH,
	QCH_CON_SYSMMU_G3D3_QCH,
	QCH_CON_SYSREG_CORE_QCH,
	QCH_CON_TREX_D_CORE_QCH,
	QCH_CON_TREX_P0_CORE_QCH,
	QCH_CON_TREX_P1_CORE_QCH,
	QCH_CON_ACE_SLICE_G3D0_QCH,
	QCH_CON_ACE_SLICE_G3D1_QCH,
	QCH_CON_ACE_SLICE_G3D2_QCH,
	QCH_CON_ACE_SLICE_G3D3_QCH,
};

/* Parent clock list for CMU_CORE muxes */
PNAME(mout_clkcmu_core_bus_user_p)	= { "oscclk", "dout_cmu_core_bus" };
PNAME(mout_core_cmuref_p)		= { "oscclk", "dout_cmu_cmu_boost" };

static const struct samsung_mux_clock core_mux_clks[] __initconst = {
	MUX(CLK_MOUT_CLKCMU_CORE_BUS_USER, "mout_clkcmu_core_bus_user",
	    mout_clkcmu_core_bus_user_p, PLL_CON0_MUX_CLKCMU_CORE_BUS_USER,
	    4, 1),
	MUX(CLK_MOUT_CORE_CMUREF, "mout_core_cmuref", mout_core_cmuref_p,
	    CLK_CON_MUX_MUX_CORE_CMUREF, 0, 1),
};

static const struct samsung_div_clock core_div_clks[] __initconst = {
	DIV(CLK_DOUT_CORE_BUSP, "dout_core_busp", "mout_clkcmu_core_bus_user",
	    CLK_CON_DIV_DIV_CLK_CORE_BUSP, 0, 3),
};

static const struct samsung_gate_clock core_gate_clks[] __initconst = {
	GATE(CLK_GOUT_CORE_CCI_CLK,
	     "gout_core_cci_clk",
	     "mout_clkcmu_core_bus_user",
	     CLK_CON_GAT_CLK_BLK_CORE_UID_CCI_IPCLKPORT_CLK,
	     21, 0, 0),
	GATE(CLK_GOUT_CORE_CCI_PCLK,
	     "gout_core_cci_pclk",
	     "dout_core_busp",
	     CLK_CON_GAT_CLK_BLK_CORE_UID_CCI_IPCLKPORT_PCLK,
	     21, 0, 0),
	GATE(CLK_GOUT_CORE_CMU_CORE_PCLK,
	     "gout_core_cmu_core_pclk",
	     "dout_core_busp",
	     CLK_CON_GAT_CLK_BLK_CORE_UID_CORE_CMU_CORE_IPCLKPORT_PCLK,
	     21, 0, 0),
	GATE(CLK_GOUT_CORE_RSTNSYNC_OSCCLK,
	     "gout_core_rstnsync_oscclk",
	     "oscclk",
	     CLK_CON_GAT_CLK_BLK_CORE_UID_RSTNSYNC_CLK_CORE_OSCCLK_IPCLKPORT_CLK,
	     21, 0, 0),
	GATE(CLK_GOUT_CORE_APB_ASYNC_SYSMMU_G3D0_PCLKM,
	     "gout_core_apb_async_sysmmu_g3d0_pclkm",
	     "mout_clkcmu_core_bus_user",
	     CLK_CON_GAT_GOUT_BLK_CORE_UID_APB_ASYNC_SYSMMU_G3D0_IPCLKPORT_PCLKM,
	     21, 0, 0),
	GATE(CLK_GOUT_CORE_AXI_ASB_CSSYS_ACLKM,
	     "gout_core_axi_asb_cssys_aclkm",
	     "mout_clkcmu_core_bus_user",
	     CLK_CON_GAT_GOUT_BLK_CORE_UID_AXI_ASB_CSSYS_IPCLKPORT_ACLKM,
	     21, 0, 0),
	GATE(CLK_GOUT_CORE_AXI_ASB_CSSYS_ACLKS,
	     "gout_core_axi_asb_cssys_aclks",
	     "dout_core_busp",
	     CLK_CON_GAT_GOUT_BLK_CORE_UID_AXI_ASB_CSSYS_IPCLKPORT_ACLKS,
	     21, 0, 0),
	GATE(CLK_GOUT_CORE_AXI_ASB_CSSYS_PCLK,
	     "gout_core_axi_asb_cssys_pclk",
	     "dout_core_busp",
	     CLK_CON_GAT_GOUT_BLK_CORE_UID_AXI_ASB_CSSYS_IPCLKPORT_PCLK,
	     21, 0, 0),
	GATE(CLK_GOUT_CORE_BDU_I_CLK,
	     "gout_core_bdu_i_clk",
	     "mout_clkcmu_core_bus_user",
	     CLK_CON_GAT_GOUT_BLK_CORE_UID_BDU_IPCLKPORT_I_CLK,
	     21, 0, 0),
	GATE(CLK_GOUT_CORE_BDU_I_PCLK,
	     "gout_core_bdu_i_pclk",
	     "mout_clkcmu_core_bus_user",
	     CLK_CON_GAT_GOUT_BLK_CORE_UID_BDU_IPCLKPORT_I_PCLK,
	     21, 0, 0),
	GATE(CLK_GOUT_CORE_D_TZPC_CORE_PCLK,
	     "gout_core_d_tzpc_core_pclk",
	     "dout_core_busp",
	     CLK_CON_GAT_GOUT_BLK_CORE_UID_D_TZPC_CORE_IPCLKPORT_PCLK,
	     21, 0, 0),
	GATE(CLK_GOUT_CORE_LHM_ACE_D0_CLUSTER0_I_CLK,
	     "gout_core_lhm_ace_d0_cluster0_i_clk",
	     "mout_clkcmu_core_bus_user",
	     CLK_CON_GAT_GOUT_BLK_CORE_UID_LHM_ACE_D0_CLUSTER0_IPCLKPORT_I_CLK,
	     21, 0, 0),
	GATE(CLK_GOUT_CORE_LHM_ACE_D0_G3D_I_CLK,
	     "gout_core_lhm_ace_d0_g3d_i_clk",
	     "mout_clkcmu_core_bus_user",
	     CLK_CON_GAT_GOUT_BLK_CORE_UID_LHM_ACE_D0_G3D_IPCLKPORT_I_CLK,
	     21, 0, 0),
	GATE(CLK_GOUT_CORE_LHM_ACE_D1_CLUSTER0_I_CLK,
	     "gout_core_lhm_ace_d1_cluster0_i_clk",
	     "mout_clkcmu_core_bus_user",
	     CLK_CON_GAT_GOUT_BLK_CORE_UID_LHM_ACE_D1_CLUSTER0_IPCLKPORT_I_CLK,
	     21, 0, 0),
	GATE(CLK_GOUT_CORE_LHM_ACE_D1_G3D_I_CLK,
	     "gout_core_lhm_ace_d1_g3d_i_clk",
	     "mout_clkcmu_core_bus_user",
	     CLK_CON_GAT_GOUT_BLK_CORE_UID_LHM_ACE_D1_G3D_IPCLKPORT_I_CLK,
	     21, 0, 0),
	GATE(CLK_GOUT_CORE_LHM_ACE_D2_G3D_I_CLK,
	     "gout_core_lhm_ace_d2_g3d_i_clk",
	     "mout_clkcmu_core_bus_user",
	     CLK_CON_GAT_GOUT_BLK_CORE_UID_LHM_ACE_D2_G3D_IPCLKPORT_I_CLK,
	     21, 0, 0),
	GATE(CLK_GOUT_CORE_LHM_ACE_D3_G3D_I_CLK,
	     "gout_core_lhm_ace_d3_g3d_i_clk",
	     "mout_clkcmu_core_bus_user",
	     CLK_CON_GAT_GOUT_BLK_CORE_UID_LHM_ACE_D3_G3D_IPCLKPORT_I_CLK,
	     21, 0, 0),
	GATE(CLK_GOUT_CORE_LHM_AXI_G_CSSYS_I_CLK,
	     "gout_core_lhm_axi_g_cssys_i_clk",
	     "dout_core_busp",
	     CLK_CON_GAT_GOUT_BLK_CORE_UID_LHM_AXI_G_CSSYS_IPCLKPORT_I_CLK,
	     21, 0, 0),
	GATE(CLK_GOUT_CORE_LHM_AXI_L_CORE_I_CLK,
	     "gout_core_lhm_axi_l_core_i_clk",
	     "dout_core_busp",
	     CLK_CON_GAT_GOUT_BLK_CORE_UID_LHM_AXI_L_CORE_IPCLKPORT_I_CLK,
	     21, 0, 0),
	GATE(CLK_GOUT_CORE_LHM_AXI_P_D0BUS1_P0CORE_I_CLK,
	     "gout_core_lhm_axi_p_d0bus1_p0core_i_clk",
	     "mout_clkcmu_core_bus_user",
	     CLK_CON_GAT_GOUT_BLK_CORE_UID_LHM_AXI_P_D0BUS1_P0CORE_IPCLKPORT_I_CLK,
	     21, 0, 0),
	GATE(CLK_GOUT_CORE_LHS_ATB_T_BDU_I_CLK,
	     "gout_core_lhs_atb_t_bdu_i_clk",
	     "mout_clkcmu_core_bus_user",
	     CLK_CON_GAT_GOUT_BLK_CORE_UID_LHS_ATB_T_BDU_IPCLKPORT_I_CLK,
	     21, 0, 0),
	GATE(CLK_GOUT_CORE_LHS_AXI_L_CORE_I_CLK,
	     "gout_core_lhs_axi_l_core_i_clk",
	     "dout_core_busp",
	     CLK_CON_GAT_GOUT_BLK_CORE_UID_LHS_AXI_L_CORE_IPCLKPORT_I_CLK,
	     21, 0, 0),
	GATE(CLK_GOUT_CORE_LHS_AXI_P_APM_I_CLK,
	     "gout_core_lhs_axi_p_apm_i_clk",
	     "dout_core_busp",
	     CLK_CON_GAT_GOUT_BLK_CORE_UID_LHS_AXI_P_APM_IPCLKPORT_I_CLK,
	     21, 0, 0),
	GATE(CLK_GOUT_CORE_LHS_AXI_P_CPUCL0_I_CLK,
	     "gout_core_lhs_axi_p_cpucl0_i_clk",
	     "dout_core_busp",
	     CLK_CON_GAT_GOUT_BLK_CORE_UID_LHS_AXI_P_CPUCL0_IPCLKPORT_I_CLK,
	     21, 0, 0),
	GATE(CLK_GOUT_CORE_LHS_AXI_P_CPUCL2_I_CLK,
	     "gout_core_lhs_axi_p_cpucl2_i_clk",
	     "dout_core_busp",
	     CLK_CON_GAT_GOUT_BLK_CORE_UID_LHS_AXI_P_CPUCL2_IPCLKPORT_I_CLK,
	     21, 0, 0),
	GATE(CLK_GOUT_CORE_LHS_AXI_P_G3D_I_CLK,
	     "gout_core_lhs_axi_p_g3d_i_clk",
	     "dout_core_busp",
	     CLK_CON_GAT_GOUT_BLK_CORE_UID_LHS_AXI_P_G3D_IPCLKPORT_I_CLK,
	     21, 0, 0),
	GATE(CLK_GOUT_CORE_MPACE2AXI_0_CLK,
	     "gout_core_mpace2axi_0_clk",
	     "mout_clkcmu_core_bus_user",
	     CLK_CON_GAT_GOUT_BLK_CORE_UID_MPACE2AXI_0_IPCLKPORT_CLK,
	     21, 0, 0),
	GATE(CLK_GOUT_CORE_MPACE2AXI_1_CLK,
	     "gout_core_mpace2axi_1_clk",
	     "mout_clkcmu_core_bus_user",
	     CLK_CON_GAT_GOUT_BLK_CORE_UID_MPACE2AXI_1_IPCLKPORT_CLK,
	     21, 0, 0),
	GATE(CLK_GOUT_CORE_MPACE_ASB_D0_MIF_I_CLK,
	     "gout_core_mpace_asb_d0_mif_i_clk",
	     "mout_clkcmu_core_bus_user",
	     CLK_CON_GAT_GOUT_BLK_CORE_UID_MPACE_ASB_D0_MIF_IPCLKPORT_I_CLK,
	     21, 0, 0),
	GATE(CLK_GOUT_CORE_MPACE_ASB_D1_MIF_I_CLK,
	     "gout_core_mpace_asb_d1_mif_i_clk",
	     "mout_clkcmu_core_bus_user",
	     CLK_CON_GAT_GOUT_BLK_CORE_UID_MPACE_ASB_D1_MIF_IPCLKPORT_I_CLK,
	     21, 0, 0),
	GATE(CLK_GOUT_CORE_MPACE_ASB_D2_MIF_I_CLK,
	     "gout_core_mpace_asb_d2_mif_i_clk",
	     "mout_clkcmu_core_bus_user",
	     CLK_CON_GAT_GOUT_BLK_CORE_UID_MPACE_ASB_D2_MIF_IPCLKPORT_I_CLK,
	     21, 0, 0),
	GATE(CLK_GOUT_CORE_MPACE_ASB_D3_MIF_I_CLK,
	     "gout_core_mpace_asb_d3_mif_i_clk",
	     "mout_clkcmu_core_bus_user",
	     CLK_CON_GAT_GOUT_BLK_CORE_UID_MPACE_ASB_D3_MIF_IPCLKPORT_I_CLK,
	     21, 0, 0),
	GATE(CLK_GOUT_CORE_PPCFW_G3D_ACLK,
	     "gout_core_ppcfw_g3d_aclk",
	     "mout_clkcmu_core_bus_user",
	     CLK_CON_GAT_GOUT_BLK_CORE_UID_PPCFW_G3D_IPCLKPORT_ACLK,
	     21, 0, 0),
	GATE(CLK_GOUT_CORE_PPCFW_G3D_PCLK,
	     "gout_core_ppcfw_g3d_pclk",
	     "dout_core_busp",
	     CLK_CON_GAT_GOUT_BLK_CORE_UID_PPCFW_G3D_IPCLKPORT_PCLK,
	     21, 0, 0),
	GATE(CLK_GOUT_CORE_PPC_CPUCL0_0_ACLK,
	     "gout_core_ppc_cpucl0_0_aclk",
	     "mout_clkcmu_core_bus_user",
	     CLK_CON_GAT_GOUT_BLK_CORE_UID_PPC_CPUCL0_0_IPCLKPORT_ACLK,
	     21, 0, 0),
	GATE(CLK_GOUT_CORE_PPC_CPUCL0_0_PCLK,
	     "gout_core_ppc_cpucl0_0_pclk",
	     "dout_core_busp",
	     CLK_CON_GAT_GOUT_BLK_CORE_UID_PPC_CPUCL0_0_IPCLKPORT_PCLK,
	     21, 0, 0),
	GATE(CLK_GOUT_CORE_PPC_CPUCL0_1_ACLK,
	     "gout_core_ppc_cpucl0_1_aclk",
	     "mout_clkcmu_core_bus_user",
	     CLK_CON_GAT_GOUT_BLK_CORE_UID_PPC_CPUCL0_1_IPCLKPORT_ACLK,
	     21, 0, 0),
	GATE(CLK_GOUT_CORE_PPC_CPUCL0_1_PCLK,
	     "gout_core_ppc_cpucl0_1_pclk",
	     "dout_core_busp",
	     CLK_CON_GAT_GOUT_BLK_CORE_UID_PPC_CPUCL0_1_IPCLKPORT_PCLK,
	     21, 0, 0),
	GATE(CLK_GOUT_CORE_PPC_CPUCL2_0_ACLK,
	     "gout_core_ppc_cpucl2_0_aclk",
	     "mout_clkcmu_core_bus_user",
	     CLK_CON_GAT_GOUT_BLK_CORE_UID_PPC_CPUCL2_0_IPCLKPORT_ACLK,
	     21, 0, 0),
	GATE(CLK_GOUT_CORE_PPC_CPUCL2_0_PCLK,
	     "gout_core_ppc_cpucl2_0_pclk",
	     "dout_core_busp",
	     CLK_CON_GAT_GOUT_BLK_CORE_UID_PPC_CPUCL2_0_IPCLKPORT_PCLK,
	     21, 0, 0),
	GATE(CLK_GOUT_CORE_PPC_CPUCL2_1_ACLK,
	     "gout_core_ppc_cpucl2_1_aclk",
	     "mout_clkcmu_core_bus_user",
	     CLK_CON_GAT_GOUT_BLK_CORE_UID_PPC_CPUCL2_1_IPCLKPORT_ACLK,
	     21, 0, 0),
	GATE(CLK_GOUT_CORE_PPC_CPUCL2_1_PCLK,
	     "gout_core_ppc_cpucl2_1_pclk",
	     "dout_core_busp",
	     CLK_CON_GAT_GOUT_BLK_CORE_UID_PPC_CPUCL2_1_IPCLKPORT_PCLK,
	     21, 0, 0),
	GATE(CLK_GOUT_CORE_PPC_DEBUG_CCI_ACLK,
	     "gout_core_ppc_debug_cci_aclk",
	     "mout_clkcmu_core_bus_user",
	     CLK_CON_GAT_GOUT_BLK_CORE_UID_PPC_DEBUG_CCI_IPCLKPORT_ACLK,
	     21, 0, 0),
	GATE(CLK_GOUT_CORE_PPC_DEBUG_CCI_PCLK,
	     "gout_core_ppc_debug_cci_pclk",
	     "dout_core_busp",
	     CLK_CON_GAT_GOUT_BLK_CORE_UID_PPC_DEBUG_CCI_IPCLKPORT_PCLK,
	     21, 0, 0),
	GATE(CLK_GOUT_CORE_PPC_G3D0_ACLK,
	     "gout_core_ppc_g3d0_aclk",
	     "mout_clkcmu_core_bus_user",
	     CLK_CON_GAT_GOUT_BLK_CORE_UID_PPC_G3D0_IPCLKPORT_ACLK,
	     21, 0, 0),
	GATE(CLK_GOUT_CORE_PPC_G3D0_PCLK,
	     "gout_core_ppc_g3d0_pclk",
	     "dout_core_busp",
	     CLK_CON_GAT_GOUT_BLK_CORE_UID_PPC_G3D0_IPCLKPORT_PCLK,
	     21, 0, 0),
	GATE(CLK_GOUT_CORE_PPC_G3D1_ACLK,
	     "gout_core_ppc_g3d1_aclk",
	     "mout_clkcmu_core_bus_user",
	     CLK_CON_GAT_GOUT_BLK_CORE_UID_PPC_G3D1_IPCLKPORT_ACLK,
	     21, 0, 0),
	GATE(CLK_GOUT_CORE_PPC_G3D1_PCLK,
	     "gout_core_ppc_g3d1_pclk",
	     "dout_core_busp",
	     CLK_CON_GAT_GOUT_BLK_CORE_UID_PPC_G3D1_IPCLKPORT_PCLK,
	     21, 0, 0),
	GATE(CLK_GOUT_CORE_PPC_G3D2_ACLK,
	     "gout_core_ppc_g3d2_aclk",
	     "mout_clkcmu_core_bus_user",
	     CLK_CON_GAT_GOUT_BLK_CORE_UID_PPC_G3D2_IPCLKPORT_ACLK,
	     21, 0, 0),
	GATE(CLK_GOUT_CORE_PPC_G3D2_PCLK,
	     "gout_core_ppc_g3d2_pclk",
	     "dout_core_busp",
	     CLK_CON_GAT_GOUT_BLK_CORE_UID_PPC_G3D2_IPCLKPORT_PCLK,
	     21, 0, 0),
	GATE(CLK_GOUT_CORE_PPC_G3D3_ACLK,
	     "gout_core_ppc_g3d3_aclk",
	     "mout_clkcmu_core_bus_user",
	     CLK_CON_GAT_GOUT_BLK_CORE_UID_PPC_G3D3_IPCLKPORT_ACLK,
	     21, 0, 0),
	GATE(CLK_GOUT_CORE_PPC_G3D3_PCLK,
	     "gout_core_ppc_g3d3_pclk",
	     "dout_core_busp",
	     CLK_CON_GAT_GOUT_BLK_CORE_UID_PPC_G3D3_IPCLKPORT_PCLK,
	     21, 0, 0),
	GATE(CLK_GOUT_CORE_PPC_IRPS0_ACLK,
	     "gout_core_ppc_irps0_aclk",
	     "mout_clkcmu_core_bus_user",
	     CLK_CON_GAT_GOUT_BLK_CORE_UID_PPC_IRPS0_IPCLKPORT_ACLK,
	     21, 0, 0),
	GATE(CLK_GOUT_CORE_PPC_IRPS0_PCLK,
	     "gout_core_ppc_irps0_pclk",
	     "dout_core_busp",
	     CLK_CON_GAT_GOUT_BLK_CORE_UID_PPC_IRPS0_IPCLKPORT_PCLK,
	     21, 0, 0),
	GATE(CLK_GOUT_CORE_PPC_IRPS1_ACLK,
	     "gout_core_ppc_irps1_aclk",
	     "mout_clkcmu_core_bus_user",
	     CLK_CON_GAT_GOUT_BLK_CORE_UID_PPC_IRPS1_IPCLKPORT_ACLK,
	     21, 0, 0),
	GATE(CLK_GOUT_CORE_PPC_IRPS1_PCLK,
	     "gout_core_ppc_irps1_pclk",
	     "dout_core_busp",
	     CLK_CON_GAT_GOUT_BLK_CORE_UID_PPC_IRPS1_IPCLKPORT_PCLK,
	     21, 0, 0),
	GATE(CLK_GOUT_CORE_PPMU_CPUCL0_0_ACLK,
	     "gout_core_ppmu_cpucl0_0_aclk",
	     "mout_clkcmu_core_bus_user",
	     CLK_CON_GAT_GOUT_BLK_CORE_UID_PPMU_CPUCL0_0_IPCLKPORT_ACLK,
	     21, 0, 0),
	GATE(CLK_GOUT_CORE_PPMU_CPUCL0_0_PCLK,
	     "gout_core_ppmu_cpucl0_0_pclk",
	     "dout_core_busp",
	     CLK_CON_GAT_GOUT_BLK_CORE_UID_PPMU_CPUCL0_0_IPCLKPORT_PCLK,
	     21, 0, 0),
	GATE(CLK_GOUT_CORE_PPMU_CPUCL0_1_ACLK,
	     "gout_core_ppmu_cpucl0_1_aclk",
	     "mout_clkcmu_core_bus_user",
	     CLK_CON_GAT_GOUT_BLK_CORE_UID_PPMU_CPUCL0_1_IPCLKPORT_ACLK,
	     21, 0, 0),
	GATE(CLK_GOUT_CORE_PPMU_CPUCL0_1_PCLK,
	     "gout_core_ppmu_cpucl0_1_pclk",
	     "dout_core_busp",
	     CLK_CON_GAT_GOUT_BLK_CORE_UID_PPMU_CPUCL0_1_IPCLKPORT_PCLK,
	     21, 0, 0),
	GATE(CLK_GOUT_CORE_PPMU_CPUCL2_0_ACLK,
	     "gout_core_ppmu_cpucl2_0_aclk",
	     "mout_clkcmu_core_bus_user",
	     CLK_CON_GAT_GOUT_BLK_CORE_UID_PPMU_CPUCL2_0_IPCLKPORT_ACLK,
	     21, 0, 0),
	GATE(CLK_GOUT_CORE_PPMU_CPUCL2_0_PCLK,
	     "gout_core_ppmu_cpucl2_0_pclk",
	     "dout_core_busp",
	     CLK_CON_GAT_GOUT_BLK_CORE_UID_PPMU_CPUCL2_0_IPCLKPORT_PCLK,
	     21, 0, 0),
	GATE(CLK_GOUT_CORE_PPMU_CPUCL2_1_ACLK,
	     "gout_core_ppmu_cpucl2_1_aclk",
	     "mout_clkcmu_core_bus_user",
	     CLK_CON_GAT_GOUT_BLK_CORE_UID_PPMU_CPUCL2_1_IPCLKPORT_ACLK,
	     21, 0, 0),
	GATE(CLK_GOUT_CORE_PPMU_CPUCL2_1_PCLK,
	     "gout_core_ppmu_cpucl2_1_pclk",
	     "dout_core_busp",
	     CLK_CON_GAT_GOUT_BLK_CORE_UID_PPMU_CPUCL2_1_IPCLKPORT_PCLK,
	     21, 0, 0),
	GATE(CLK_GOUT_CORE_PPMU_G3D0_ACLK,
	     "gout_core_ppmu_g3d0_aclk",
	     "mout_clkcmu_core_bus_user",
	     CLK_CON_GAT_GOUT_BLK_CORE_UID_PPMU_G3D0_IPCLKPORT_ACLK,
	     21, 0, 0),
	GATE(CLK_GOUT_CORE_PPMU_G3D0_PCLK,
	     "gout_core_ppmu_g3d0_pclk",
	     "dout_core_busp",
	     CLK_CON_GAT_GOUT_BLK_CORE_UID_PPMU_G3D0_IPCLKPORT_PCLK,
	     21, 0, 0),
	GATE(CLK_GOUT_CORE_PPMU_G3D1_ACLK,
	     "gout_core_ppmu_g3d1_aclk",
	     "mout_clkcmu_core_bus_user",
	     CLK_CON_GAT_GOUT_BLK_CORE_UID_PPMU_G3D1_IPCLKPORT_ACLK,
	     21, 0, 0),
	GATE(CLK_GOUT_CORE_PPMU_G3D1_PCLK,
	     "gout_core_ppmu_g3d1_pclk",
	     "dout_core_busp",
	     CLK_CON_GAT_GOUT_BLK_CORE_UID_PPMU_G3D1_IPCLKPORT_PCLK,
	     21, 0, 0),
	GATE(CLK_GOUT_CORE_PPMU_G3D2_ACLK,
	     "gout_core_ppmu_g3d2_aclk",
	     "mout_clkcmu_core_bus_user",
	     CLK_CON_GAT_GOUT_BLK_CORE_UID_PPMU_G3D2_IPCLKPORT_ACLK,
	     21, 0, 0),
	GATE(CLK_GOUT_CORE_PPMU_G3D2_PCLK,
	     "gout_core_ppmu_g3d2_pclk",
	     "dout_core_busp",
	     CLK_CON_GAT_GOUT_BLK_CORE_UID_PPMU_G3D2_IPCLKPORT_PCLK,
	     21, 0, 0),
	GATE(CLK_GOUT_CORE_PPMU_G3D3_ACLK,
	     "gout_core_ppmu_g3d3_aclk",
	     "mout_clkcmu_core_bus_user",
	     CLK_CON_GAT_GOUT_BLK_CORE_UID_PPMU_G3D3_IPCLKPORT_ACLK,
	     21, 0, 0),
	GATE(CLK_GOUT_CORE_PPMU_G3D3_PCLK,
	     "gout_core_ppmu_g3d3_pclk",
	     "dout_core_busp",
	     CLK_CON_GAT_GOUT_BLK_CORE_UID_PPMU_G3D3_IPCLKPORT_PCLK,
	     21, 0, 0),
	GATE(CLK_GOUT_CORE_RSTNSYNC_BUSD_1,
	     "gout_core_rstnsync_busd_1",
	     "mout_clkcmu_core_bus_user",
	     CLK_CON_GAT_GOUT_BLK_CORE_UID_RSTNSYNC_CLK_CORE_BUSD_1_IPCLKPORT_CLK,
	     21, 0, 0),
	GATE(CLK_GOUT_CORE_RSTNSYNC_BUSD,
	     "gout_core_rstnsync_busd",
	     "mout_clkcmu_core_bus_user",
	     CLK_CON_GAT_GOUT_BLK_CORE_UID_RSTNSYNC_CLK_CORE_BUSD_IPCLKPORT_CLK,
	     21, 0, 0),
	GATE(CLK_GOUT_CORE_RSTNSYNC_BUSP_1,
	     "gout_core_rstnsync_busp_1",
	     "dout_core_busp",
	     CLK_CON_GAT_GOUT_BLK_CORE_UID_RSTNSYNC_CLK_CORE_BUSP_1_IPCLKPORT_CLK,
	     21, 0, 0),
	GATE(CLK_GOUT_CORE_RSTNSYNC_BUSP,
	     "gout_core_rstnsync_busp",
	     "dout_core_busp",
	     CLK_CON_GAT_GOUT_BLK_CORE_UID_RSTNSYNC_CLK_CORE_BUSP_IPCLKPORT_CLK,
	     21, 0, 0),
	GATE(CLK_GOUT_CORE_SYSMMU_G3D0_CLK_S2,
	     "gout_core_sysmmu_g3d0_clk_s2",
	     "mout_clkcmu_core_bus_user",
	     CLK_CON_GAT_GOUT_BLK_CORE_UID_SYSMMU_G3D0_IPCLKPORT_CLK_S2,
	     21, 0, 0),
	GATE(CLK_GOUT_CORE_SYSMMU_G3D1_CLK_S2,
	     "gout_core_sysmmu_g3d1_clk_s2",
	     "mout_clkcmu_core_bus_user",
	     CLK_CON_GAT_GOUT_BLK_CORE_UID_SYSMMU_G3D1_IPCLKPORT_CLK_S2,
	     21, 0, 0),
	GATE(CLK_GOUT_CORE_SYSMMU_G3D2_CLK_S2,
	     "gout_core_sysmmu_g3d2_clk_s2",
	     "mout_clkcmu_core_bus_user",
	     CLK_CON_GAT_GOUT_BLK_CORE_UID_SYSMMU_G3D2_IPCLKPORT_CLK_S2,
	     21, 0, 0),
	GATE(CLK_GOUT_CORE_SYSMMU_G3D3_CLK_S2,
	     "gout_core_sysmmu_g3d3_clk_s2",
	     "mout_clkcmu_core_bus_user",
	     CLK_CON_GAT_GOUT_BLK_CORE_UID_SYSMMU_G3D3_IPCLKPORT_CLK_S2,
	     21, 0, 0),
	GATE(CLK_GOUT_CORE_SYSREG_CORE_PCLK,
	     "gout_core_sysreg_core_pclk",
	     "dout_core_busp",
	     CLK_CON_GAT_GOUT_BLK_CORE_UID_SYSREG_CORE_IPCLKPORT_PCLK,
	     21, 0, 0),
	GATE(CLK_GOUT_CORE_TREX_D_CORE_ACLK,
	     "gout_core_trex_d_core_aclk",
	     "mout_clkcmu_core_bus_user",
	     CLK_CON_GAT_GOUT_BLK_CORE_UID_TREX_D_CORE_IPCLKPORT_ACLK,
	     21, 0, 0),
	GATE(CLK_GOUT_CORE_TREX_D_CORE_PCLK,
	     "gout_core_trex_d_core_pclk",
	     "dout_core_busp",
	     CLK_CON_GAT_GOUT_BLK_CORE_UID_TREX_D_CORE_IPCLKPORT_PCLK,
	     21, 0, 0),
	GATE(CLK_GOUT_CORE_TREX_P0_CORE_ACLK_CORE,
	     "gout_core_trex_p0_core_aclk_core",
	     "mout_clkcmu_core_bus_user",
	     CLK_CON_GAT_GOUT_BLK_CORE_UID_TREX_P0_CORE_IPCLKPORT_ACLK_CORE,
	     21, 0, 0),
	GATE(CLK_GOUT_CORE_TREX_P0_CORE_PCLK,
	     "gout_core_trex_p0_core_pclk",
	     "dout_core_busp",
	     CLK_CON_GAT_GOUT_BLK_CORE_UID_TREX_P0_CORE_IPCLKPORT_PCLK,
	     21, 0, 0),
	GATE(CLK_GOUT_CORE_TREX_P0_CORE_PCLK_CORE,
	     "gout_core_trex_p0_core_pclk_core",
	     "dout_core_busp",
	     CLK_CON_GAT_GOUT_BLK_CORE_UID_TREX_P0_CORE_IPCLKPORT_PCLK_CORE,
	     21, 0, 0),
	GATE(CLK_GOUT_CORE_TREX_P1_CORE_PCLK,
	     "gout_core_trex_p1_core_pclk",
	     "dout_core_busp",
	     CLK_CON_GAT_GOUT_BLK_CORE_UID_TREX_P1_CORE_IPCLKPORT_PCLK,
	     21, 0, 0),
	GATE(CLK_GOUT_CORE_TREX_P1_CORE_PCLK_CORE,
	     "gout_core_trex_p1_core_pclk_core",
	     "dout_core_busp",
	     CLK_CON_GAT_GOUT_BLK_CORE_UID_TREX_P1_CORE_IPCLKPORT_PCLK_CORE,
	     21, 0, 0),
	GATE(CLK_GOUT_CORE_XIU_D_CORE_ACLK,
	     "gout_core_xiu_d_core_aclk",
	     "mout_clkcmu_core_bus_user",
	     CLK_CON_GAT_GOUT_BLK_CORE_UID_XIU_D_CORE_IPCLKPORT_ACLK,
	     21, 0, 0),
	GATE(CLK_GOUT_CORE_ACE_SLICE_G3D0_I_CLK,
	     "gout_core_ace_slice_g3d0_i_clk",
	     "mout_clkcmu_core_bus_user",
	     CLK_CON_GAT_GOUT_BLK_CORE_UID_ACE_SLICE_G3D0_IPCLKPORT_I_CLK,
	     21, 0, 0),
	GATE(CLK_GOUT_CORE_ACE_SLICE_G3D1_I_CLK,
	     "gout_core_ace_slice_g3d1_i_clk",
	     "mout_clkcmu_core_bus_user",
	     CLK_CON_GAT_GOUT_BLK_CORE_UID_ACE_SLICE_G3D1_IPCLKPORT_I_CLK,
	     21, 0, 0),
	GATE(CLK_GOUT_CORE_ACE_SLICE_G3D2_I_CLK,
	     "gout_core_ace_slice_g3d2_i_clk",
	     "mout_clkcmu_core_bus_user",
	     CLK_CON_GAT_GOUT_BLK_CORE_UID_ACE_SLICE_G3D2_IPCLKPORT_I_CLK,
	     21, 0, 0),
	GATE(CLK_GOUT_CORE_ACE_SLICE_G3D3_I_CLK,
	     "gout_core_ace_slice_g3d3_i_clk",
	     "mout_clkcmu_core_bus_user",
	     CLK_CON_GAT_GOUT_BLK_CORE_UID_ACE_SLICE_G3D3_IPCLKPORT_I_CLK,
	     21, 0, 0),
};

static const struct samsung_cmu_info core_cmu_info __initconst = {
	.mux_clks		= core_mux_clks,
	.nr_mux_clks		= ARRAY_SIZE(core_mux_clks),
	.div_clks		= core_div_clks,
	.nr_div_clks		= ARRAY_SIZE(core_div_clks),
	.gate_clks		= core_gate_clks,
	.nr_gate_clks		= ARRAY_SIZE(core_gate_clks),
	.nr_clk_ids		= CLKS_NR_CORE,
	.clk_regs		= core_clk_regs,
	.nr_clk_regs		= ARRAY_SIZE(core_clk_regs),
	.sysreg_clk_regs        = dcrg_memclk_sysreg,
	.nr_sysreg_clk_regs     = ARRAY_SIZE(dcrg_memclk_sysreg),
	.clk_name		= "bus",
	.auto_clock_gate	= true,
	.gate_dbg_offset	= EXYNOS990_GATE_DBG_OFFSET,
	.drcg_offset		= EXYNOS990_DRCG_EN_OFFSET,
	.memclk_offset		= EXYNOS990_MEMCLK_OFFSET,
};

/* ---- CMU_CPUCL2 ------------------------------------------------------------ */

/* Register Offset definitions for CMU_CPUCL2 (0x1d120000) */
#define PLL_CON0_MUX_CLKCMU_CPUCL2_BUSP_USER					0x0600
#define PLL_CON1_MUX_CLKCMU_CPUCL2_BUSP_USER					0x0604
#define CPUCL2_CMU_CPUCL2_CONTROLLER_OPTION					0x0800
#define CLKOUT_CON_BLK_CPUCL2_CMU_CPUCL2_CLKOUT0				0x0810
#define CLKOUT_CON_BLK_CPUCL2_CMU_CPUCL2_CLKOUT1				0x0814
#define CPUCL2_HCHGEN_CLKMUX_CMUREF						0x0840
#define CLK_CON_MUX_MUX_CPUCL2_CMUREF						0x1000
#define CLK_CON_GAT_CLK_BLK_CPUCL2_UID_CPUCL2_CMU_CPUCL2_IPCLKPORT_PCLK		0x2000
#define CLK_CON_GAT_CLK_BLK_CPUCL2_UID_HPM_CPUCL2_IPCLKPORT_HPM_TARGETCLK_C	0x2004
#define CLK_CON_GAT_CLK_BLK_CPUCL2_UID_RSTNSYNC_CLK_CPUCL2_OSCCLK_IPCLKPORT_CLK	0x2008
#define CLK_CON_GAT_GOUT_BLK_CPUCL2_UID_D_TZPC_CPUCL2_IPCLKPORT_PCLK		0x200c
#define CLK_CON_GAT_GOUT_BLK_CPUCL2_UID_HPM_APBIF_CPUCL2_IPCLKPORT_PCLK		0x2010
#define CLK_CON_GAT_GOUT_BLK_CPUCL2_UID_LHM_AXI_P_CPUCL2_IPCLKPORT_I_CLK	0x2014
#define CLK_CON_GAT_GOUT_BLK_CPUCL2_UID_RSTNSYNC_CLK_CPUCL2_BUSP_IPCLKPORT_CLK	0x2018
#define CLK_CON_GAT_GOUT_BLK_CPUCL2_UID_SYSREG_CPUCL2_IPCLKPORT_PCLK		0x201c
#define DMYQCH_CON_CMU_CPUCL2_CMUREF_QCH					0x3000
#define QCH_CON_CPUCL2_CMU_CPUCL2_QCH						0x3008
#define QCH_CON_D_TZPC_CPUCL2_QCH						0x300c
#define QCH_CON_HPM_APBIF_CPUCL2_QCH						0x3010
#define QCH_CON_LHM_AXI_P_CPUCL2_QCH						0x3014
#define QCH_CON_SYSREG_CPUCL2_QCH						0x3018

static const unsigned long cpucl2_clk_regs[] __initconst = {
	PLL_CON0_MUX_CLKCMU_CPUCL2_BUSP_USER,
	PLL_CON1_MUX_CLKCMU_CPUCL2_BUSP_USER,
	CPUCL2_CMU_CPUCL2_CONTROLLER_OPTION,
	CLKOUT_CON_BLK_CPUCL2_CMU_CPUCL2_CLKOUT0,
	CLKOUT_CON_BLK_CPUCL2_CMU_CPUCL2_CLKOUT1,
	CPUCL2_HCHGEN_CLKMUX_CMUREF,
	CLK_CON_MUX_MUX_CPUCL2_CMUREF,
	CLK_CON_GAT_CLK_BLK_CPUCL2_UID_CPUCL2_CMU_CPUCL2_IPCLKPORT_PCLK,
	CLK_CON_GAT_CLK_BLK_CPUCL2_UID_HPM_CPUCL2_IPCLKPORT_HPM_TARGETCLK_C,
	CLK_CON_GAT_CLK_BLK_CPUCL2_UID_RSTNSYNC_CLK_CPUCL2_OSCCLK_IPCLKPORT_CLK,
	CLK_CON_GAT_GOUT_BLK_CPUCL2_UID_D_TZPC_CPUCL2_IPCLKPORT_PCLK,
	CLK_CON_GAT_GOUT_BLK_CPUCL2_UID_HPM_APBIF_CPUCL2_IPCLKPORT_PCLK,
	CLK_CON_GAT_GOUT_BLK_CPUCL2_UID_LHM_AXI_P_CPUCL2_IPCLKPORT_I_CLK,
	CLK_CON_GAT_GOUT_BLK_CPUCL2_UID_RSTNSYNC_CLK_CPUCL2_BUSP_IPCLKPORT_CLK,
	CLK_CON_GAT_GOUT_BLK_CPUCL2_UID_SYSREG_CPUCL2_IPCLKPORT_PCLK,
	DMYQCH_CON_CMU_CPUCL2_CMUREF_QCH,
	QCH_CON_CPUCL2_CMU_CPUCL2_QCH,
	QCH_CON_D_TZPC_CPUCL2_QCH,
	QCH_CON_HPM_APBIF_CPUCL2_QCH,
	QCH_CON_LHM_AXI_P_CPUCL2_QCH,
	QCH_CON_SYSREG_CPUCL2_QCH,
};

/* Parent clock list for CMU_CPUCL2 muxes */
PNAME(mout_cpucl2_cmuref_p)		= { "oscclk",
					    "dout_cmu_cmu_boost_cpu" };
PNAME(mout_cpucl2_busp_user_p)		= { "oscclk",
					    "dout_cmu_cpucl2_busp" };

static const struct samsung_mux_clock cpucl2_mux_clks[] __initconst = {
	MUX(CLK_MOUT_CPUCL2_BUSP_USER, "mout_cpucl2_busp_user",
	    mout_cpucl2_busp_user_p, PLL_CON0_MUX_CLKCMU_CPUCL2_BUSP_USER,
	    4, 1),
	MUX(CLK_MOUT_CPUCL2_CMUREF, "mout_cpucl2_cmuref",
	    mout_cpucl2_cmuref_p, CLK_CON_MUX_MUX_CPUCL2_CMUREF, 0, 1),
};

static const struct samsung_gate_clock cpucl2_gate_clks[] __initconst = {
	GATE(CLK_GOUT_CPUCL2_CMU_CPUCL2_PCLK,
	     "gout_cpucl2_cmu_cpucl2_pclk", "mout_cpucl2_busp_user",
	     CLK_CON_GAT_CLK_BLK_CPUCL2_UID_CPUCL2_CMU_CPUCL2_IPCLKPORT_PCLK,
	     21, 0, 0),
	GATE(CLK_GOUT_CPUCL2_HPM_TARGETCLK_C, "gout_cpucl2_hpm_targetclk_c",
	     "gout_cmu_hpm",
	     CLK_CON_GAT_CLK_BLK_CPUCL2_UID_HPM_CPUCL2_IPCLKPORT_HPM_TARGETCLK_C,
	     21, 0, 0),
	GATE(CLK_GOUT_CPUCL2_RSTNSYNC_OSCCLK,
	     "gout_cpucl2_rstnsync_oscclk", "oscclk",
	     CLK_CON_GAT_CLK_BLK_CPUCL2_UID_RSTNSYNC_CLK_CPUCL2_OSCCLK_IPCLKPORT_CLK,
	     21, 0, 0),
	GATE(CLK_GOUT_CPUCL2_D_TZPC_PCLK, "gout_cpucl2_d_tzpc_pclk",
	     "mout_cpucl2_busp_user",
	     CLK_CON_GAT_GOUT_BLK_CPUCL2_UID_D_TZPC_CPUCL2_IPCLKPORT_PCLK,
	     21, 0, 0),
	GATE(CLK_GOUT_CPUCL2_HPM_APBIF_PCLK, "gout_cpucl2_hpm_apbif_pclk",
	     "mout_cpucl2_busp_user",
	     CLK_CON_GAT_GOUT_BLK_CPUCL2_UID_HPM_APBIF_CPUCL2_IPCLKPORT_PCLK,
	     21, 0, 0),
	GATE(CLK_GOUT_CPUCL2_LHM_AXI_P_CLK, "gout_cpucl2_lhm_axi_p_clk",
	     "mout_cpucl2_busp_user",
	     CLK_CON_GAT_GOUT_BLK_CPUCL2_UID_LHM_AXI_P_CPUCL2_IPCLKPORT_I_CLK,
	     21, 0, 0),
	GATE(CLK_GOUT_CPUCL2_RSTNSYNC_BUSP, "gout_cpucl2_rstnsync_busp",
	     "mout_cpucl2_busp_user",
	     CLK_CON_GAT_GOUT_BLK_CPUCL2_UID_RSTNSYNC_CLK_CPUCL2_BUSP_IPCLKPORT_CLK,
	     21, 0, 0),
	GATE(CLK_GOUT_CPUCL2_SYSREG_PCLK, "gout_cpucl2_sysreg_pclk",
	     "mout_cpucl2_busp_user",
	     CLK_CON_GAT_GOUT_BLK_CPUCL2_UID_SYSREG_CPUCL2_IPCLKPORT_PCLK,
	     21, 0, 0),
};

static const struct samsung_cmu_info cpucl2_cmu_info __initconst = {
	.mux_clks		= cpucl2_mux_clks,
	.nr_mux_clks		= ARRAY_SIZE(cpucl2_mux_clks),
	.gate_clks		= cpucl2_gate_clks,
	.nr_gate_clks		= ARRAY_SIZE(cpucl2_gate_clks),
	.nr_clk_ids		= CLKS_NR_CPUCL2,
	.clk_regs		= cpucl2_clk_regs,
	.nr_clk_regs		= ARRAY_SIZE(cpucl2_clk_regs),
	.sysreg_clk_regs        = dcrg_sysreg,
	.nr_sysreg_clk_regs     = ARRAY_SIZE(dcrg_sysreg),
	.clk_name		= "busp",
	.auto_clock_gate	= true,
	.gate_dbg_offset	= EXYNOS990_GATE_DBG_OFFSET,
	.drcg_offset		= EXYNOS990_DRCG_EN_OFFSET,
};

/* ---- CMU_G3D ------------------------------------------------------------ */

/* Register Offset definitions for CMU_G3D (0x18400000) */
#define PLL_CON0_MUX_CLKCMU_EMBEDDED_G3D_USER					0x0600
#define PLL_CON1_MUX_CLKCMU_EMBEDDED_G3D_USER					0x0604
#define PLL_CON0_MUX_CLKCMU_G3D_BUS_USER					0x0610
#define PLL_CON1_MUX_CLKCMU_G3D_BUS_USER					0x0614
#define PLL_CON0_MUX_CLKCMU_G3D_SWITCH_USER					0x0620
#define PLL_CON1_MUX_CLKCMU_G3D_SWITCH_USER					0x0624
#define G3D_CMU_G3D_CONTROLLER_OPTION						0x0800
#define G3D_EMBEDDED_CMU_G3D_CONTROLLER_OPTION					0x0804
#define CLKOUT_CON_BLK_G3D_CMU_G3D_CLKOUT0					0x0810
#define CLKOUT_CON_BLK_G3D_CMU_G3D_CLKOUT1					0x0814
#define CLKOUT_CON_BLK_G3D_EMBEDDED_CMU_G3D_CLKOUT0				0x0818
#define CLKOUT_CON_BLK_G3D_EMBEDDED_CMU_G3D_CLKOUT1				0x081c
#define G3D_SHORTSTOP								0x0820
#define G3D_CLKDIVSTEP								0x0830
#define G3D_CLKDIVSTEP_SMPL_FLT							0x0834
#define G3D_CLKDIVSTEP_CON							0x0838
#define CLK_CON_MUX_MUX_CLK_G3D_BUSD						0x1000
#define CLK_CON_DIV_CLK_G3D_ADD_CH_CLK						0x1800
#define CLK_CON_DIV_DIV_CLK_G3D_BUSD						0x1804
#define CLK_CON_DIV_DIV_CLK_G3D_BUSP						0x1808
#define CLK_CON_GAT_CLK_BLK_G3D_UID_ADD_G3D_IPCLKPORT_CH_CLK			0x2000
#define CLK_CON_GAT_CLK_BLK_G3D_UID_ADD_G3D_IPCLKPORT_CLK			0x2004
#define CLK_CON_GAT_CLK_BLK_G3D_UID_ASB_G3D_IPCLKPORT_DDD_G3D_CK_IN		0x2008
#define CLK_CON_GAT_CLK_BLK_G3D_UID_G3D_CMU_G3D_IPCLKPORT_PCLK			0x200c
#define CLK_CON_GAT_CLK_BLK_G3D_UID_GPU_IPCLKPORT_CLK				0x2010
#define CLK_CON_GAT_CLK_BLK_G3D_UID_HPM_G3D_IPCLKPORT_HPM_TARGETCLK_C		0x2014
#define CLK_CON_GAT_GOUT_BLK_G3D_UID_ADD_APBIF_G3D_IPCLKPORT_CLK_CORE		0x2018
#define CLK_CON_GAT_CLK_BLK_G3D_UID_RSTNSYNC_CLK_G3D_OSCCLK_IPCLKPORT_CLK	0x201c
#define CLK_CON_GAT_GOUT_BLK_G3D_UID_ADD_APBIF_G3D_IPCLKPORT_PCLK		0x2024
#define CLK_CON_GAT_GOUT_BLK_G3D_UID_BUSIF_HPMG3D_IPCLKPORT_PCLK		0x2028
#define CLK_CON_GAT_GOUT_BLK_G3D_UID_D_TZPC_G3D_IPCLKPORT_PCLK			0x202c
#define CLK_CON_GAT_GOUT_BLK_G3D_UID_GRAY2BIN_G3D_IPCLKPORT_CLK			0x2030
#define CLK_CON_GAT_GOUT_BLK_G3D_UID_LHM_AXI_P_G3D_IPCLKPORT_I_CLK		0x2034
#define CLK_CON_GAT_GOUT_BLK_G3D_UID_LHM_AXI_P_INT_G3D_IPCLKPORT_I_CLK		0x2038
#define CLK_CON_GAT_GOUT_BLK_G3D_UID_LHS_AXI_P_INT_G3D_IPCLKPORT_I_CLK		0x203c
#define CLK_CON_GAT_GOUT_BLK_G3D_UID_DDD_APBIF_G3D_IPCLKPORT_CK_IN		0x2040
#define CLK_CON_GAT_GOUT_BLK_G3D_UID_RSTNSYNC_CLK_G3D_BUSD_IPCLKPORT_CLK	0x2044
#define CLK_CON_GAT_GOUT_BLK_G3D_UID_RSTNSYNC_CLK_G3D_BUSP_IPCLKPORT_CLK	0x2048
#define CLK_CON_GAT_GOUT_BLK_G3D_UID_SYSREG_G3D_IPCLKPORT_PCLK			0x204c
#define CLK_CON_GAT_GOUT_BLK_G3D_UID_VGEN_LITE_G3D_IPCLKPORT_CLK		0x2050
#define CLK_CON_GAT_GOUT_BLK_G3D_UID_RSTNSYNC_CLK_G3D_BUSD_DD_IPCLKPORT_CLK	0x2054
#define DMYQCH_CON_ADD_G3D_QCH							0x3000
#define QCH_CON_ADD_APBIF_G3D_QCH						0x3020
#define QCH_CON_ASB_G3D_QCH_LH_D0_G3D						0x3024
#define QCH_CON_ASB_G3D_QCH_LH_D1_G3D						0x3028
#define QCH_CON_ASB_G3D_QCH_LH_D2_G3D						0x302c
#define QCH_CON_ASB_G3D_QCH_LH_D3_G3D						0x3030
#define QCH_CON_BUSIF_HPMG3D_QCH						0x3034
#define QCH_CON_D_TZPC_G3D_QCH							0x3038
#define QCH_CON_G3D_CMU_G3D_QCH							0x303c
#define QCH_CON_GPU_QCH								0x3040
#define QCH_CON_LHM_AXI_P_G3D_QCH						0x3044
#define QCH_CON_LHM_AXI_P_INT_G3D_QCH						0x3048
#define QCH_CON_LHS_AXI_P_INT_G3D_QCH						0x304c
#define QCH_CON_RSTNSYNC_CLK_G3D_BUSD_DD_QCH					0x3054
#define QCH_CON_SYSREG_G3D_QCH							0x3058
#define QCH_CON_VGEN_LITE_G3D_QCH						0x305c

static const unsigned long g3d_clk_regs[] __initconst = {
	PLL_CON0_MUX_CLKCMU_EMBEDDED_G3D_USER,
	PLL_CON1_MUX_CLKCMU_EMBEDDED_G3D_USER,
	PLL_CON0_MUX_CLKCMU_G3D_BUS_USER,
	PLL_CON1_MUX_CLKCMU_G3D_BUS_USER,
	PLL_CON0_MUX_CLKCMU_G3D_SWITCH_USER,
	PLL_CON1_MUX_CLKCMU_G3D_SWITCH_USER,
	G3D_CMU_G3D_CONTROLLER_OPTION,
	G3D_EMBEDDED_CMU_G3D_CONTROLLER_OPTION,
	CLKOUT_CON_BLK_G3D_CMU_G3D_CLKOUT0,
	CLKOUT_CON_BLK_G3D_CMU_G3D_CLKOUT1,
	CLKOUT_CON_BLK_G3D_EMBEDDED_CMU_G3D_CLKOUT0,
	CLKOUT_CON_BLK_G3D_EMBEDDED_CMU_G3D_CLKOUT1,
	G3D_SHORTSTOP,
	G3D_CLKDIVSTEP,
	G3D_CLKDIVSTEP_SMPL_FLT,
	G3D_CLKDIVSTEP_CON,
	CLK_CON_MUX_MUX_CLK_G3D_BUSD,
	CLK_CON_DIV_CLK_G3D_ADD_CH_CLK,
	CLK_CON_DIV_DIV_CLK_G3D_BUSD,
	CLK_CON_DIV_DIV_CLK_G3D_BUSP,
	CLK_CON_GAT_CLK_BLK_G3D_UID_ADD_G3D_IPCLKPORT_CH_CLK,
	CLK_CON_GAT_CLK_BLK_G3D_UID_ADD_G3D_IPCLKPORT_CLK,
	CLK_CON_GAT_CLK_BLK_G3D_UID_ASB_G3D_IPCLKPORT_DDD_G3D_CK_IN,
	CLK_CON_GAT_CLK_BLK_G3D_UID_G3D_CMU_G3D_IPCLKPORT_PCLK,
	CLK_CON_GAT_CLK_BLK_G3D_UID_GPU_IPCLKPORT_CLK,
	CLK_CON_GAT_CLK_BLK_G3D_UID_HPM_G3D_IPCLKPORT_HPM_TARGETCLK_C,
	CLK_CON_GAT_GOUT_BLK_G3D_UID_ADD_APBIF_G3D_IPCLKPORT_CLK_CORE,
	CLK_CON_GAT_CLK_BLK_G3D_UID_RSTNSYNC_CLK_G3D_OSCCLK_IPCLKPORT_CLK,
	CLK_CON_GAT_GOUT_BLK_G3D_UID_ADD_APBIF_G3D_IPCLKPORT_PCLK,
	CLK_CON_GAT_GOUT_BLK_G3D_UID_BUSIF_HPMG3D_IPCLKPORT_PCLK,
	CLK_CON_GAT_GOUT_BLK_G3D_UID_D_TZPC_G3D_IPCLKPORT_PCLK,
	CLK_CON_GAT_GOUT_BLK_G3D_UID_GRAY2BIN_G3D_IPCLKPORT_CLK,
	CLK_CON_GAT_GOUT_BLK_G3D_UID_LHM_AXI_P_G3D_IPCLKPORT_I_CLK,
	CLK_CON_GAT_GOUT_BLK_G3D_UID_LHM_AXI_P_INT_G3D_IPCLKPORT_I_CLK,
	CLK_CON_GAT_GOUT_BLK_G3D_UID_LHS_AXI_P_INT_G3D_IPCLKPORT_I_CLK,
	CLK_CON_GAT_GOUT_BLK_G3D_UID_DDD_APBIF_G3D_IPCLKPORT_CK_IN,
	CLK_CON_GAT_GOUT_BLK_G3D_UID_RSTNSYNC_CLK_G3D_BUSD_IPCLKPORT_CLK,
	CLK_CON_GAT_GOUT_BLK_G3D_UID_RSTNSYNC_CLK_G3D_BUSP_IPCLKPORT_CLK,
	CLK_CON_GAT_GOUT_BLK_G3D_UID_SYSREG_G3D_IPCLKPORT_PCLK,
	CLK_CON_GAT_GOUT_BLK_G3D_UID_VGEN_LITE_G3D_IPCLKPORT_CLK,
	CLK_CON_GAT_GOUT_BLK_G3D_UID_RSTNSYNC_CLK_G3D_BUSD_DD_IPCLKPORT_CLK,
	DMYQCH_CON_ADD_G3D_QCH,
	QCH_CON_ADD_APBIF_G3D_QCH,
	QCH_CON_ASB_G3D_QCH_LH_D0_G3D,
	QCH_CON_ASB_G3D_QCH_LH_D1_G3D,
	QCH_CON_ASB_G3D_QCH_LH_D2_G3D,
	QCH_CON_ASB_G3D_QCH_LH_D3_G3D,
	QCH_CON_BUSIF_HPMG3D_QCH,
	QCH_CON_D_TZPC_G3D_QCH,
	QCH_CON_G3D_CMU_G3D_QCH,
	QCH_CON_GPU_QCH,
	QCH_CON_LHM_AXI_P_G3D_QCH,
	QCH_CON_LHM_AXI_P_INT_G3D_QCH,
	QCH_CON_LHS_AXI_P_INT_G3D_QCH,
	QCH_CON_RSTNSYNC_CLK_G3D_BUSD_DD_QCH,
	QCH_CON_SYSREG_G3D_QCH,
	QCH_CON_VGEN_LITE_G3D_QCH,
};

/* Parent clock list for CMU_G3D muxes */
PNAME(mout_embedded_g3d_user_p)		= { "oscclk", "dout_g3d_busd" };
PNAME(mout_g3d_bus_user_p)		= { "oscclk", "gout_cmu_g3d_bus" };
PNAME(mout_g3d_switch_user_p)		= { "oscclk", "dout_cmu_g3d_switch" };
PNAME(mout_g3d_busd_p)			= { "mout_g3d_bus_user", "mout_g3d_switch_user" };

static const struct samsung_mux_clock g3d_mux_clks[] __initconst = {
	MUX(CLK_MOUT_EMBEDDED_G3D_USER, "mout_embedded_g3d_user",
	    mout_embedded_g3d_user_p,
	    PLL_CON0_MUX_CLKCMU_EMBEDDED_G3D_USER, 4, 1),
	MUX(CLK_MOUT_G3D_BUS_USER, "mout_g3d_bus_user",
	    mout_g3d_bus_user_p, PLL_CON0_MUX_CLKCMU_G3D_BUS_USER,
	    4, 1),
	MUX(CLK_MOUT_G3D_SWITCH_USER, "mout_g3d_switch_user",
	    mout_g3d_switch_user_p, PLL_CON0_MUX_CLKCMU_G3D_SWITCH_USER,
	    4, 1),
	MUX(CLK_MOUT_G3D_BUSD, "mout_g3d_busd", mout_g3d_busd_p,
	    CLK_CON_MUX_MUX_CLK_G3D_BUSD, 0, 1),
};

static const struct samsung_div_clock g3d_div_clks[] __initconst = {
	DIV(CLK_DOUT_G3D_BUSP, "dout_g3d_busp", "mout_g3d_busd",
	    CLK_CON_DIV_DIV_CLK_G3D_BUSP, 0, 3),
};

static const struct samsung_fixed_factor_clock g3d_fixed_factor_clks[] __initconst = {
	FFACTOR(CLK_DOUT_G3D_BUSD, "dout_g3d_busd", "mout_g3d_busd", 1, 1, 0),
	FFACTOR(CLK_G3D_ADD_CH_CLK, "clk_g3d_add_ch_clk", "oscclk", 1, 12, 0),
};

static const struct samsung_gate_clock g3d_gate_clks[] __initconst = {
	GATE(CLK_GOUT_G3D_ADD_CH_CLK,
	     "gout_g3d_add_ch_clk", "clk_g3d_add_ch_clk",
	     CLK_CON_GAT_CLK_BLK_G3D_UID_ADD_G3D_IPCLKPORT_CH_CLK,
	     21, 0, 0),
	GATE(CLK_GOUT_G3D_ADD_CLK,
	     "gout_g3d_add_clk", "mout_g3d_busd",
	     CLK_CON_GAT_CLK_BLK_G3D_UID_ADD_G3D_IPCLKPORT_CLK,
	     21, 0, 0),
	GATE(CLK_GOUT_G3D_ASB_DDD_CK_IN,
	     "gout_g3d_asb_ddd_ck_in", "mout_g3d_busd",
	     CLK_CON_GAT_CLK_BLK_G3D_UID_ASB_G3D_IPCLKPORT_DDD_G3D_CK_IN,
	     21, 0, 0),
	GATE(CLK_GOUT_G3D_CMU_PCLK,
	     "gout_g3d_cmu_pclk", "dout_g3d_busp",
	     CLK_CON_GAT_CLK_BLK_G3D_UID_G3D_CMU_G3D_IPCLKPORT_PCLK,
	     21, 0, 0),
	GATE(CLK_GOUT_G3D_GPU_CLK,
	     "gout_g3d_gpu_clk", "mout_embedded_g3d_user",
	     CLK_CON_GAT_CLK_BLK_G3D_UID_GPU_IPCLKPORT_CLK,
	     21, 0, 0),
	GATE(CLK_GOUT_G3D_HPM_TARGETCLK_C,
	     "gout_g3d_hpm_targetclk_c", "gout_cmu_hpm",
	     CLK_CON_GAT_CLK_BLK_G3D_UID_HPM_G3D_IPCLKPORT_HPM_TARGETCLK_C,
	     21, 0, 0),
	GATE(CLK_GOUT_G3D_ADD_APBIF_CLK_CORE,
	     "gout_g3d_add_apbif_clk_core", "mout_g3d_busd",
	     CLK_CON_GAT_GOUT_BLK_G3D_UID_ADD_APBIF_G3D_IPCLKPORT_CLK_CORE,
	     21, 0, 0),
	GATE(CLK_GOUT_G3D_OSCCLK_CLK,
	     "gout_g3d_oscclk_clk", "oscclk",
	     CLK_CON_GAT_CLK_BLK_G3D_UID_RSTNSYNC_CLK_G3D_OSCCLK_IPCLKPORT_CLK,
	     21, 0, 0),
	GATE(CLK_GOUT_G3D_ADD_APBIF_PCLK,
	     "gout_g3d_add_apbif_pclk", "dout_g3d_busp",
	     CLK_CON_GAT_GOUT_BLK_G3D_UID_ADD_APBIF_G3D_IPCLKPORT_PCLK,
	     21, 0, 0),
	GATE(CLK_GOUT_G3D_BUSIF_HPMG3D_PCLK,
	     "gout_g3d_busif_hpmg3d_pclk", "dout_g3d_busp",
	     CLK_CON_GAT_GOUT_BLK_G3D_UID_BUSIF_HPMG3D_IPCLKPORT_PCLK,
	     21, 0, 0),
	GATE(CLK_GOUT_G3D_D_TZPC_PCLK,
	     "gout_g3d_d_tzpc_pclk", "dout_g3d_busp",
	     CLK_CON_GAT_GOUT_BLK_G3D_UID_D_TZPC_G3D_IPCLKPORT_PCLK,
	     21, 0, 0),
	GATE(CLK_GOUT_G3D_GRAY2BIN_CLK,
	     "gout_g3d_gray2bin_clk", "mout_embedded_g3d_user",
	     CLK_CON_GAT_GOUT_BLK_G3D_UID_GRAY2BIN_G3D_IPCLKPORT_CLK,
	     21, 0, 0),
	GATE(CLK_GOUT_G3D_LHM_AXI_P_CLK,
	     "gout_g3d_lhm_axi_p_clk", "dout_g3d_busp",
	     CLK_CON_GAT_GOUT_BLK_G3D_UID_LHM_AXI_P_G3D_IPCLKPORT_I_CLK,
	     21, 0, 0),
	GATE(CLK_GOUT_G3D_LHM_AXI_P_INT_CLK,
	     "gout_g3d_lhm_axi_p_int_clk", "mout_embedded_g3d_user",
	     CLK_CON_GAT_GOUT_BLK_G3D_UID_LHM_AXI_P_INT_G3D_IPCLKPORT_I_CLK,
	     21, 0, 0),
	GATE(CLK_GOUT_G3D_LHS_AXI_P_INT_CLK,
	     "gout_g3d_lhs_axi_p_int_clk", "dout_g3d_busp",
	     CLK_CON_GAT_GOUT_BLK_G3D_UID_LHS_AXI_P_INT_G3D_IPCLKPORT_I_CLK,
	     21, 0, 0),
	GATE(CLK_GOUT_G3D_DDD_APBIF_CK_IN,
	     "gout_g3d_ddd_apbif_ck_in", "mout_g3d_busd",
	     CLK_CON_GAT_GOUT_BLK_G3D_UID_DDD_APBIF_G3D_IPCLKPORT_CK_IN,
	     21, 0, 0),
	GATE(CLK_GOUT_G3D_BUSD_CLK,
	     "gout_g3d_busd_clk", "mout_embedded_g3d_user",
	     CLK_CON_GAT_GOUT_BLK_G3D_UID_RSTNSYNC_CLK_G3D_BUSD_IPCLKPORT_CLK,
	     21, 0, 0),
	GATE(CLK_GOUT_G3D_BUSP_CLK,
	     "gout_g3d_busp_clk", "dout_g3d_busp",
	     CLK_CON_GAT_GOUT_BLK_G3D_UID_RSTNSYNC_CLK_G3D_BUSP_IPCLKPORT_CLK,
	     21, 0, 0),
	GATE(CLK_GOUT_G3D_SYSREG_PCLK,
	     "gout_g3d_sysreg_pclk", "dout_g3d_busp",
	     CLK_CON_GAT_GOUT_BLK_G3D_UID_SYSREG_G3D_IPCLKPORT_PCLK,
	     21, 0, 0),
	GATE(CLK_GOUT_G3D_VGEN_LITE_CLK,
	     "gout_g3d_vgen_lite_clk", "dout_g3d_busp",
	     CLK_CON_GAT_GOUT_BLK_G3D_UID_VGEN_LITE_G3D_IPCLKPORT_CLK,
	     21, 0, 0),
	GATE(CLK_GOUT_G3D_BUSD_DD_CLK,
	     "gout_g3d_busd_dd_clk", "mout_g3d_busd",
	     CLK_CON_GAT_GOUT_BLK_G3D_UID_RSTNSYNC_CLK_G3D_BUSD_DD_IPCLKPORT_CLK,
	     21, 0, 0),
};

static const struct samsung_cmu_info g3d_cmu_info __initconst = {
	.mux_clks	= g3d_mux_clks,
	.nr_mux_clks	= ARRAY_SIZE(g3d_mux_clks),
	.div_clks	= g3d_div_clks,
	.nr_div_clks	= ARRAY_SIZE(g3d_div_clks),
	.fixed_factor_clks = g3d_fixed_factor_clks,
	.nr_fixed_factor_clks = ARRAY_SIZE(g3d_fixed_factor_clks),
	.gate_clks	= g3d_gate_clks,
	.nr_gate_clks	= ARRAY_SIZE(g3d_gate_clks),
	.nr_clk_ids	= CLKS_NR_G3D,
	.clk_regs	= g3d_clk_regs,
	.nr_clk_regs	= ARRAY_SIZE(g3d_clk_regs),
	.sysreg_clk_regs = dcrg_sysreg,
	.nr_sysreg_clk_regs = ARRAY_SIZE(dcrg_sysreg),
	.clk_name	= "bus",
	.auto_clock_gate = true,
	.gate_dbg_offset = EXYNOS990_GATE_DBG_OFFSET,
	.option_offset	= G3D_CMU_G3D_CONTROLLER_OPTION |
			  G3D_EMBEDDED_CMU_G3D_CONTROLLER_OPTION,
	.drcg_offset	= EXYNOS990_DRCG_EN_OFFSET,
};

/* ---- CMU_HSI0 ------------------------------------------------------------ */

/* Register Offset definitions for CMU_HSI0 (0x10a00000) */
#define PLL_CON0_MUX_CLKCMU_HSI0_BUS_USER						0x0600
#define PLL_CON0_MUX_CLKCMU_HSI0_USB31DRD_USER						0x0620
#define PLL_CON0_MUX_CLKCMU_HSI0_USBDP_DEBUG_USER					0x0630
#define PLL_CON0_MUX_CLKCMU_HSI0_DPGTC_USER						0x0610
#define HSI0_CMU_HSI0_CONTROLLER_OPTION							0x0800
#define CLKOUT_CON_BLK_HSI0_CMU_HSI0_CLKOUT0						0x0810
#define CLKOUT_CON_BLK_HSI0_CMU_HSI0_CLKOUT1						0x0814
#define CLK_CON_GAT_GOUT_BLK_HSI0_UID_DP_LINK_IPCLKPORT_I_DP_GTC_CLK			0x2004
#define CLK_CON_GAT_GOUT_BLK_HSI0_UID_PPMU_HSI0_BUS1_IPCLKPORT_ACLK			0x2018
#define CLK_CON_GAT_GOUT_BLK_HSI0_UID_LHS_ACEL_D_HSI0_IPCLKPORT_I_CLK			0x2014
#define CLK_CON_GAT_GOUT_BLK_HSI0_UID_RSTNSYNC_CLK_HSI0_BUS_IPCLKPORT_CLK		0x2020
#define CLK_CON_GAT_GOUT_BLK_HSI0_UID_VGEN_LITE_HSI0_IPCLKPORT_CLK			0x2044
#define CLK_CON_GAT_GOUT_BLK_HSI0_UID_DP_LINK_IPCLKPORT_I_PCLK				0x2008
#define CLK_CON_GAT_GOUT_BLK_HSI0_UID_D_TZPC_HSI0_IPCLKPORT_PCLK			0x200c
#define CLK_CON_GAT_GOUT_BLK_HSI0_UID_LHM_AXI_P_HSI0_IPCLKPORT_I_CLK			0x2010
#define CLK_CON_GAT_GOUT_BLK_HSI0_UID_PPMU_HSI0_BUS1_IPCLKPORT_PCLK			0x201c
#define CLK_CON_GAT_GOUT_BLK_HSI0_UID_SYSMMU_USB_IPCLKPORT_CLK_S2			0x2024
#define CLK_CON_GAT_GOUT_BLK_HSI0_UID_SYSREG_HSI0_IPCLKPORT_PCLK			0x2028
#define CLK_CON_GAT_GOUT_BLK_HSI0_UID_USB31DRD_IPCLKPORT_ACLK_PHYCTRL			0x202c
#define CLK_CON_GAT_GOUT_BLK_HSI0_UID_USB31DRD_IPCLKPORT_I_USB31DRD_REF_CLK_40		0x2034
#define CLK_CON_GAT_GOUT_BLK_HSI0_UID_USB31DRD_IPCLKPORT_I_USBDPPHY_SCL_APB_PCLK	0x203c
#define CLK_CON_GAT_GOUT_BLK_HSI0_UID_USB31DRD_IPCLKPORT_I_USBPCS_APB_CLK		0x2040
#define CLK_CON_GAT_GOUT_BLK_HSI0_UID_USB31DRD_IPCLKPORT_BUS_CLK_EARLY			0x2030
#define CLK_CON_GAT_GOUT_BLK_HSI0_UID_HSI0_CMU_HSI0_IPCLKPORT_PCLK			0x2000
#define CLK_CON_GAT_GOUT_BLK_HSI0_UID_XIU_D_HSI0_IPCLKPORT_ACLK				0x2048
#define CLK_CON_GAT_GOUT_BLK_HSI0_UID_USB31DRD_IPCLKPORT_I_USBDPPHY_REF_SOC_PLL		0x2038
#define DMYQCH_CON_USB31DRD_QCH_REF							0x3000
#define MEMPG_CON_SYSMMU_USB_2								0x3004
#define MEMPG_CON_USB31DRD_0								0x3008
#define QCH_CON_DP_LINK_QCH_GTC_CLK							0x3014
#define QCH_CON_DP_LINK_QCH_PCLK							0x3018
#define QCH_CON_D_TZPC_HSI0_QCH								0x301c
#define QCH_CON_HSI0_CMU_HSI0_QCH							0x3020
#define QCH_CON_LHM_AXI_P_HSI0_QCH							0x3024
#define QCH_CON_LHS_ACEL_D_HSI0_QCH							0x3028
#define QCH_CON_PPMU_HSI0_BUS1_QCH							0x302c
#define QCH_CON_SYSMMU_USB_QCH								0x3030
#define QCH_CON_SYSREG_HSI0_QCH								0x3034
#define QCH_CON_USB31DRD_QCH_APB							0x3038
#define QCH_CON_USB31DRD_QCH_PCS							0x303c
#define QCH_CON_USB31DRD_QCH_SLV_CTRL							0x3040
#define QCH_CON_USB31DRD_QCH_SLV_LINK							0x3044
#define QCH_CON_VGEN_LITE_HSI0_QCH							0x3048

static const unsigned long hsi0_clk_regs[] __initconst = {
	PLL_CON0_MUX_CLKCMU_HSI0_BUS_USER,
	PLL_CON0_MUX_CLKCMU_HSI0_USB31DRD_USER,
	PLL_CON0_MUX_CLKCMU_HSI0_USBDP_DEBUG_USER,
	PLL_CON0_MUX_CLKCMU_HSI0_DPGTC_USER,
	HSI0_CMU_HSI0_CONTROLLER_OPTION,
	CLKOUT_CON_BLK_HSI0_CMU_HSI0_CLKOUT0,
	CLKOUT_CON_BLK_HSI0_CMU_HSI0_CLKOUT1,
	CLK_CON_GAT_GOUT_BLK_HSI0_UID_DP_LINK_IPCLKPORT_I_DP_GTC_CLK,
	CLK_CON_GAT_GOUT_BLK_HSI0_UID_DP_LINK_IPCLKPORT_I_PCLK,
	CLK_CON_GAT_GOUT_BLK_HSI0_UID_PPMU_HSI0_BUS1_IPCLKPORT_ACLK,
	CLK_CON_GAT_GOUT_BLK_HSI0_UID_LHS_ACEL_D_HSI0_IPCLKPORT_I_CLK,
	CLK_CON_GAT_GOUT_BLK_HSI0_UID_RSTNSYNC_CLK_HSI0_BUS_IPCLKPORT_CLK,
	CLK_CON_GAT_GOUT_BLK_HSI0_UID_VGEN_LITE_HSI0_IPCLKPORT_CLK,
	CLK_CON_GAT_GOUT_BLK_HSI0_UID_D_TZPC_HSI0_IPCLKPORT_PCLK,
	CLK_CON_GAT_GOUT_BLK_HSI0_UID_LHM_AXI_P_HSI0_IPCLKPORT_I_CLK,
	CLK_CON_GAT_GOUT_BLK_HSI0_UID_PPMU_HSI0_BUS1_IPCLKPORT_PCLK,
	CLK_CON_GAT_GOUT_BLK_HSI0_UID_SYSMMU_USB_IPCLKPORT_CLK_S2,
	CLK_CON_GAT_GOUT_BLK_HSI0_UID_SYSREG_HSI0_IPCLKPORT_PCLK,
	CLK_CON_GAT_GOUT_BLK_HSI0_UID_USB31DRD_IPCLKPORT_ACLK_PHYCTRL,
	CLK_CON_GAT_GOUT_BLK_HSI0_UID_USB31DRD_IPCLKPORT_I_USB31DRD_REF_CLK_40,
	CLK_CON_GAT_GOUT_BLK_HSI0_UID_USB31DRD_IPCLKPORT_I_USBDPPHY_REF_SOC_PLL,
	CLK_CON_GAT_GOUT_BLK_HSI0_UID_USB31DRD_IPCLKPORT_I_USBDPPHY_SCL_APB_PCLK,
	CLK_CON_GAT_GOUT_BLK_HSI0_UID_USB31DRD_IPCLKPORT_I_USBPCS_APB_CLK,
	CLK_CON_GAT_GOUT_BLK_HSI0_UID_USB31DRD_IPCLKPORT_BUS_CLK_EARLY,
	CLK_CON_GAT_GOUT_BLK_HSI0_UID_HSI0_CMU_HSI0_IPCLKPORT_PCLK,
	CLK_CON_GAT_GOUT_BLK_HSI0_UID_XIU_D_HSI0_IPCLKPORT_ACLK,
	DMYQCH_CON_USB31DRD_QCH_REF,
	MEMPG_CON_SYSMMU_USB_2,
	MEMPG_CON_USB31DRD_0,
	QCH_CON_DP_LINK_QCH_GTC_CLK,
	QCH_CON_DP_LINK_QCH_PCLK,
	QCH_CON_D_TZPC_HSI0_QCH,
	QCH_CON_HSI0_CMU_HSI0_QCH,
	QCH_CON_LHM_AXI_P_HSI0_QCH,
	QCH_CON_LHS_ACEL_D_HSI0_QCH,
	QCH_CON_PPMU_HSI0_BUS1_QCH,
	QCH_CON_SYSMMU_USB_QCH,
	QCH_CON_SYSREG_HSI0_QCH,
	QCH_CON_USB31DRD_QCH_APB,
	QCH_CON_USB31DRD_QCH_PCS,
	QCH_CON_USB31DRD_QCH_SLV_CTRL,
	QCH_CON_USB31DRD_QCH_SLV_LINK,
	QCH_CON_VGEN_LITE_HSI0_QCH,
};

/* Parent clock list for CMU_HSI0 muxes */
PNAME(mout_hsi0_bus_user_p)		= { "oscclk", "dout_cmu_hsi0_bus" };
PNAME(mout_hsi0_usb31drd_user_p)	= { "oscclk", "dout_cmu_hsi0_usb31drd" };
PNAME(mout_hsi0_usbdp_debug_user_p)	= { "oscclk",
					    "dout_cmu_hsi0_usbdp_debug" };
PNAME(mout_hsi0_dpgtc_user_p)		= { "oscclk", "dout_cmu_hsi0_dpgtc" };

static const struct samsung_mux_clock hsi0_mux_clks[] __initconst = {
	MUX(CLK_MOUT_HSI0_BUS_USER, "mout_hsi0_bus_user",
	    mout_hsi0_bus_user_p, PLL_CON0_MUX_CLKCMU_HSI0_BUS_USER,
	    4, 1),
	MUX(CLK_MOUT_HSI0_USB31DRD_USER, "mout_hsi0_usb31drd_user",
	    mout_hsi0_usb31drd_user_p, PLL_CON0_MUX_CLKCMU_HSI0_USB31DRD_USER,
	    4, 1),
	MUX(CLK_MOUT_HSI0_USBDP_DEBUG_USER, "mout_hsi0_usbdp_debug_user",
	    mout_hsi0_usbdp_debug_user_p,
	    PLL_CON0_MUX_CLKCMU_HSI0_USBDP_DEBUG_USER,
	    4, 1),
	MUX(CLK_MOUT_HSI0_DPGTC_USER, "mout_hsi0_dpgtc_user",
	    mout_hsi0_dpgtc_user_p, PLL_CON0_MUX_CLKCMU_HSI0_DPGTC_USER,
	    4, 1),
};

static const struct samsung_gate_clock hsi0_gate_clks[] __initconst = {
	GATE(CLK_GOUT_HSI0_DP_LINK_DP_GTC_CLK,
	     "gout_hsi0_dp_link_dp_gtc_clk", "mout_hsi0_dpgtc_user",
	     CLK_CON_GAT_GOUT_BLK_HSI0_UID_DP_LINK_IPCLKPORT_I_DP_GTC_CLK,
	     21, 0, 0),
	GATE(CLK_GOUT_HSI0_DP_LINK_PCLK,
	     "gout_hsi0_dp_link_pclk", "mout_hsi0_bus_user",
	     CLK_CON_GAT_GOUT_BLK_HSI0_UID_DP_LINK_IPCLKPORT_I_PCLK,
	     21, 0, 0),
	GATE(CLK_GOUT_HSI0_D_TZPC_HSI0_PCLK,
	     "gout_hsi0_d_tzpc_hsi0_pclk", "mout_hsi0_bus_user",
	     CLK_CON_GAT_GOUT_BLK_HSI0_UID_D_TZPC_HSI0_IPCLKPORT_PCLK,
	     21, 0, 0),
	GATE(CLK_GOUT_HSI0_LHM_AXI_P_HSI0_CLK,
	     "gout_hsi0_lhm_axi_p_hsi0_clk", "mout_hsi0_bus_user",
	     CLK_CON_GAT_GOUT_BLK_HSI0_UID_LHM_AXI_P_HSI0_IPCLKPORT_I_CLK,
	     21, 0, 0),
	GATE(CLK_GOUT_HSI0_PPMU_HSI0_BUS1_ACLK,
	     "gout_hsi0_ppmu_hsi0_bus1_aclk", "mout_hsi0_bus_user",
	     CLK_CON_GAT_GOUT_BLK_HSI0_UID_PPMU_HSI0_BUS1_IPCLKPORT_ACLK,
	     21, 0, 0),
	GATE(CLK_GOUT_HSI0_PPMU_HSI0_BUS1_PCLK,
	     "gout_hsi0_ppmu_hsi0_bus1_pclk", "mout_hsi0_bus_user",
	     CLK_CON_GAT_GOUT_BLK_HSI0_UID_PPMU_HSI0_BUS1_IPCLKPORT_PCLK,
	     21, 0, 0),
	GATE(CLK_GOUT_HSI0_CLK_HSI0_BUS_CLK,
	     "gout_hsi0_clk_hsi0_bus_clk", "mout_hsi0_bus_user",
	     CLK_CON_GAT_GOUT_BLK_HSI0_UID_RSTNSYNC_CLK_HSI0_BUS_IPCLKPORT_CLK,
	     21, 0, 0),
	GATE(CLK_GOUT_HSI0_SYSMMU_USB_CLK_S2,
	     "gout_hsi0_sysmmu_usb_clk_s2", "mout_hsi0_bus_user",
	     CLK_CON_GAT_GOUT_BLK_HSI0_UID_SYSMMU_USB_IPCLKPORT_CLK_S2,
	     21, 0, 0),
	GATE(CLK_GOUT_HSI0_SYSREG_HSI0_PCLK,
	     "gout_hsi0_sysreg_hsi0_pclk", "mout_hsi0_bus_user",
	     CLK_CON_GAT_GOUT_BLK_HSI0_UID_SYSREG_HSI0_IPCLKPORT_PCLK,
	     21, 0, 0),
	GATE(CLK_GOUT_HSI0_USB31DRD_ACLK_PHYCTRL,
	     "gout_hsi0_usb31drd_aclk_phyctrl", "mout_hsi0_bus_user",
	     CLK_CON_GAT_GOUT_BLK_HSI0_UID_USB31DRD_IPCLKPORT_ACLK_PHYCTRL,
	     21, 0, 0),
	GATE(CLK_GOUT_HSI0_USB31DRD_BUS_CLK_EARLY,
	     "gout_hsi0_usb31drd_bus_clk_early",
	     "mout_hsi0_bus_user",
	     CLK_CON_GAT_GOUT_BLK_HSI0_UID_USB31DRD_IPCLKPORT_BUS_CLK_EARLY,
	     21, 0, 0),
	GATE(CLK_GOUT_HSI0_USB31DRD_USB31DRD_REF_CLK_40,
	     "gout_hsi0_usb31drd_usb31drd_ref_clk_40",
	     "mout_hsi0_usb31drd_user",
	     CLK_CON_GAT_GOUT_BLK_HSI0_UID_USB31DRD_IPCLKPORT_I_USB31DRD_REF_CLK_40,
	     21, 0, 0),
	GATE(CLK_GOUT_HSI0_USB31DRD_USBDPPHY_REF_SOC_PLL,
	     "gout_hsi0_usb31drd_usbdpphy_ref_soc_pll",
	     "mout_hsi0_usbdp_debug_user",
	     CLK_CON_GAT_GOUT_BLK_HSI0_UID_USB31DRD_IPCLKPORT_I_USBDPPHY_REF_SOC_PLL,
	     21, 0, 0),
	GATE(CLK_GOUT_HSI0_USB31DRD_USBDPPHY_SCL_APB,
	     "gout_hsi0_usb31drd_ipclkport_i_usbdpphy_scl_apb_pclk",
	     "mout_hsi0_bus_user",
	     CLK_CON_GAT_GOUT_BLK_HSI0_UID_USB31DRD_IPCLKPORT_I_USBDPPHY_SCL_APB_PCLK,
	     21, 0, 0),
	GATE(CLK_GOUT_HSI0_USB31DRD_USBPCS_APB_CLK,
	     "gout_hsi0_usb31drd_usbpcs_apb_clk",
	     "mout_hsi0_bus_user",
	     CLK_CON_GAT_GOUT_BLK_HSI0_UID_USB31DRD_IPCLKPORT_I_USBPCS_APB_CLK,
	     21, 0, 0),
	GATE(CLK_GOUT_HSI0_VGEN_LITE_HSI0_CLK,
	     "gout_hsi0_vgen_lite_ipclkport_clk", "mout_hsi0_bus_user",
	     CLK_CON_GAT_GOUT_BLK_HSI0_UID_VGEN_LITE_HSI0_IPCLKPORT_CLK,
	     21, 0, 0),
	GATE(CLK_GOUT_HSI0_CMU_HSI0_PCLK,
	     "gout_hsi0_cmu_hsi0_pclk", "mout_hsi0_bus_user",
	     CLK_CON_GAT_GOUT_BLK_HSI0_UID_HSI0_CMU_HSI0_IPCLKPORT_PCLK,
	     21, 0, 0),
	GATE(CLK_GOUT_HSI0_XIU_D_HSI0_ACLK,
	     "gout_hsi0_xiu_d_hsi0_aclk", "mout_hsi0_bus_user",
	     CLK_CON_GAT_GOUT_BLK_HSI0_UID_XIU_D_HSI0_IPCLKPORT_ACLK,
	     21, 0, 0),
	GATE(CLK_GOUT_HSI0_LHS_ACEL_D_HSI0_CLK,
	     "gout_hsi0_lhs_acel_d_hsi0_clk", "mout_hsi0_bus_user",
	     CLK_CON_GAT_GOUT_BLK_HSI0_UID_LHS_ACEL_D_HSI0_IPCLKPORT_I_CLK,
	     21, 0, 0),
};

static const struct samsung_cmu_info hsi0_cmu_info __initconst = {
	.mux_clks = hsi0_mux_clks,
	.nr_mux_clks = ARRAY_SIZE(hsi0_mux_clks),
	.gate_clks = hsi0_gate_clks,
	.nr_gate_clks = ARRAY_SIZE(hsi0_gate_clks),
	.nr_clk_ids = CLKS_NR_HSI0,
	.clk_regs = hsi0_clk_regs,
	.nr_clk_regs = ARRAY_SIZE(hsi0_clk_regs),
	.sysreg_clk_regs = dcrg_memclk_sysreg,
	.nr_sysreg_clk_regs = ARRAY_SIZE(dcrg_memclk_sysreg),
	.clk_name		= "bus",
	.auto_clock_gate = true,
	.gate_dbg_offset = EXYNOS990_GATE_DBG_OFFSET,
	.option_offset = HSI0_CMU_HSI0_CONTROLLER_OPTION,
	.drcg_offset = EXYNOS990_DRCG_EN_OFFSET,
	.memclk_offset = EXYNOS990_MEMCLK_OFFSET,
};

/* ---- CMU_HSI1 ------------------------------------------------------------ */

/* Register Offset definitions for CMU_HSI1 (0x13000000) */
#define PLL_CON0_MUX_CLKCMU_HSI1_BUS_USER					0x0600
#define PLL_CON1_MUX_CLKCMU_HSI1_BUS_USER					0x0604
#define PLL_CON0_MUX_CLKCMU_HSI1_MMC_CARD_USER					0x0610
#define PLL_CON1_MUX_CLKCMU_HSI1_MMC_CARD_USER					0x0614
#define PLL_CON0_MUX_CLKCMU_HSI1_PCIE_USER					0x0620
#define PLL_CON1_MUX_CLKCMU_HSI1_PCIE_USER					0x0624
#define PLL_CON0_MUX_CLKCMU_HSI1_UFS_CARD_USER					0x0630
#define PLL_CON1_MUX_CLKCMU_HSI1_UFS_CARD_USER					0x0634
#define PLL_CON0_MUX_CLKCMU_HSI1_UFS_EMBD_USER					0x0640
#define PLL_CON1_MUX_CLKCMU_HSI1_UFS_EMBD_USER					0x0644
#define HSI1_CMU_HSI1_CONTROLLER_OPTION						0x0800
#define CLKOUT_CON_BLK_HSI1_CMU_HSI1_CLKOUT0					0x0810
#define CLKOUT_CON_BLK_HSI1_CMU_HSI1_CLKOUT1					0x0814
#define CLK_CON_GAT_GOUT_HSI1_PCIE_GEN2_PHY_REFCLK_IN				0x2000
#define CLK_CON_GAT_GOUT_HSI1_PCIE_GEN4_PHY_REFCLK_IN				0x2004
#define CLK_CON_GAT_GOUT_BLK_HSI1_UID_D_TZPC_HSI1_IPCLKPORT_PCLK		0x2008
#define CLK_CON_GAT_GOUT_BLK_HSI1_UID_GPIO_HSI1_IPCLKPORT_PCLK			0x200c
#define CLK_CON_GAT_GOUT_BLK_HSI1_UID_HSI1_CMU_HSI1_IPCLKPORT_PCLK		0x2010
#define CLK_CON_GAT_GOUT_BLK_HSI1_UID_LHM_AXI_P_HSI1_IPCLKPORT_I_CLK		0x2014
#define CLK_CON_GAT_GOUT_BLK_HSI1_UID_LHS_ACEL_D_HSI1_IPCLKPORT_I_CLK		0x2018
#define CLK_CON_GAT_GOUT_BLK_HSI1_UID_MMC_CARD_IPCLKPORT_I_ACLK			0x201c
#define CLK_CON_GAT_GOUT_BLK_HSI1_UID_MMC_CARD_IPCLKPORT_SDCLKIN		0x2020
#define CLK_CON_GAT_GOUT_BLK_HSI1_UID_PCIE_GEN2_IPCLKPORT_DBI_ACLK		0x2024
#define CLK_CON_GAT_GOUT_HSI1_PCIE_GEN2_PHY_PCLK				0x2028
#define CLK_CON_GAT_GOUT_BLK_HSI1_UID_PCIE_GEN2_IPCLKPORT_MSTR_ACLK		0x202c
#define CLK_CON_GAT_GOUT_HSI1_PCIE_GEN2_SUB_CTRL_CLK				0x2030
#define CLK_CON_GAT_GOUT_HSI1_PCIE_GEN2_PIPE2_PCLK				0x2034
#define CLK_CON_GAT_GOUT_BLK_HSI1_UID_PCIE_GEN2_IPCLKPORT_SLV_ACLK		0x2038
#define CLK_CON_GAT_GOUT_HSI1_PCIE_GEN4_DBI_ACLK				0x203c
#define CLK_CON_GAT_GOUT_HSI1_PCIE_GEN4_MSTR_ACLK				0x2040
#define CLK_CON_GAT_GOUT_HSI1_PCIE_GEN4_SLV_ACLK				0x2044
#define CLK_CON_GAT_GOUT_HSI1_PCIE_GEN4_SUB_CTRL_CLK				0x2048
#define CLK_CON_GAT_GOUT_HSI1_PCIE_GEN4_PCS_PCLK				0x204c
#define CLK_CON_GAT_GOUT_HSI1_PCIE_GEN4_SF_PCLK					0x2050
#define CLK_CON_GAT_GOUT_BLK_HSI1_UID_PCIE_IA_GEN2_IPCLKPORT_I_CLK		0x2054
#define CLK_CON_GAT_GOUT_BLK_HSI1_UID_PCIE_IA_GEN4_0_IPCLKPORT_I_CLK		0x2058
#define CLK_CON_GAT_GOUT_BLK_HSI1_UID_PPMU_HSI1_IPCLKPORT_ACLK			0x205c
#define CLK_CON_GAT_GOUT_BLK_HSI1_UID_PPMU_HSI1_IPCLKPORT_PCLK			0x2060
#define CLK_CON_GAT_GOUT_BLK_HSI1_UID_RSTNSYNC_CLK_HSI1_BUS_IPCLKPORT_CLK	0x2064
#define CLK_CON_GAT_GOUT_BLK_HSI1_UID_RSTNSYNC_CLK_HSI1_OSCCLK_IPCLKPORT_CLK	0x2068
#define CLK_CON_GAT_GOUT_BLK_HSI1_UID_SYSMMU_HSI1_IPCLKPORT_CLK_S2		0x206c
#define CLK_CON_GAT_GOUT_BLK_HSI1_UID_SYSREG_HSI1_IPCLKPORT_PCLK		0x2070
#define CLK_CON_GAT_GOUT_BLK_HSI1_UID_UFS_CARD_IPCLKPORT_I_ACLK			0x2074
#define CLK_CON_GAT_GOUT_BLK_HSI1_UID_UFS_CARD_IPCLKPORT_I_CLK_UNIPRO		0x2078
#define CLK_CON_GAT_GOUT_BLK_HSI1_UID_UFS_CARD_IPCLKPORT_I_FMP_CLK		0x207c
#define CLK_CON_GAT_GOUT_BLK_HSI1_UID_UFS_EMBD_IPCLKPORT_I_ACLK			0x2080
#define CLK_CON_GAT_GOUT_BLK_HSI1_UID_UFS_EMBD_IPCLKPORT_I_CLK_UNIPRO		0x2084
#define CLK_CON_GAT_GOUT_BLK_HSI1_UID_UFS_EMBD_IPCLKPORT_I_FMP_CLK		0x2088
#define CLK_CON_GAT_GOUT_BLK_HSI1_UID_VGEN_LITE_HSI1_IPCLKPORT_CLK		0x208c
#define CLK_CON_GAT_GOUT_BLK_HSI1_UID_XIU_D_HSI1_IPCLKPORT_ACLK			0x2090
#define CLK_CON_GAT_GOUT_BLK_HSI1_UID_XIU_P_HSI1_IPCLKPORT_ACLK			0x2094
#define DMYQCH_CON_PCIE_GEN2_QCH_REF						0x3000
#define DMYQCH_CON_PCIE_GEN4_0_QCH_REF						0x3004
#define MEMPG_CON_MMC_CARD_1							0x3008
#define MEMPG_CON_PCIE_GEN4_0_3							0x300c
#define MEMPG_CON_SYSMMU_HSI1_0							0x3010
#define MEMPG_CON_UFS_CARD_2							0x3014
#define MEMPG_CON_UFS_EMBD_2							0x3018
#define QCH_CON_D_TZPC_HSI1_QCH							0x3024
#define QCH_CON_GPIO_HSI1_QCH							0x3028
#define QCH_CON_HSI1_CMU_HSI1_QCH						0x302c
#define QCH_CON_LHM_AXI_P_HSI1_QCH						0x3030
#define QCH_CON_LHS_ACEL_D_HSI1_QCH						0x3034
#define QCH_CON_MMC_CARD_QCH							0x3038
#define QCH_CON_PCIE_GEN2_QCH_APB						0x303c
#define QCH_CON_PCIE_GEN2_QCH_DBI						0x3040
#define QCH_CON_PCIE_GEN2_QCH_MSTR						0x3044
#define QCH_CON_PCIE_GEN2_QCH_PCS						0x3048
#define QCH_CON_PCIE_GEN2_QCH_PHY						0x304c
#define QCH_CON_PCIE_GEN4_0_QCH_APB						0x3050
#define QCH_CON_PCIE_GEN4_0_QCH_AXI						0x3054
#define QCH_CON_PCIE_GEN4_0_QCH_DBI						0x3058
#define QCH_CON_PCIE_GEN4_0_QCH_PCS_APB						0x305c
#define QCH_CON_PCIE_GEN4_0_QCH_PMA_APB						0x3060
#define QCH_CON_PCIE_IA_GEN2_QCH						0x3064
#define QCH_CON_PCIE_IA_GEN4_0_QCH						0x3068
#define QCH_CON_PPMU_HSI1_QCH							0x306c
#define QCH_CON_SYSMMU_HSI1_QCH							0x3070
#define QCH_CON_SYSREG_HSI1_QCH							0x3074
#define QCH_CON_UFS_CARD_QCH							0x3078
#define QCH_CON_UFS_CARD_QCH_FMP						0x307c
#define QCH_CON_UFS_EMBD_QCH							0x3080
#define QCH_CON_UFS_EMBD_QCH_FMP						0x3084
#define QCH_CON_VGEN_LITE_HSI1_QCH						0x3088

static const unsigned long hsi1_clk_regs[] __initconst = {
	PLL_CON0_MUX_CLKCMU_HSI1_BUS_USER,
	PLL_CON1_MUX_CLKCMU_HSI1_BUS_USER,
	PLL_CON0_MUX_CLKCMU_HSI1_MMC_CARD_USER,
	PLL_CON1_MUX_CLKCMU_HSI1_MMC_CARD_USER,
	PLL_CON0_MUX_CLKCMU_HSI1_PCIE_USER,
	PLL_CON1_MUX_CLKCMU_HSI1_PCIE_USER,
	PLL_CON0_MUX_CLKCMU_HSI1_UFS_CARD_USER,
	PLL_CON1_MUX_CLKCMU_HSI1_UFS_CARD_USER,
	PLL_CON0_MUX_CLKCMU_HSI1_UFS_EMBD_USER,
	PLL_CON1_MUX_CLKCMU_HSI1_UFS_EMBD_USER,
	HSI1_CMU_HSI1_CONTROLLER_OPTION,
	CLKOUT_CON_BLK_HSI1_CMU_HSI1_CLKOUT0,
	CLKOUT_CON_BLK_HSI1_CMU_HSI1_CLKOUT1,
	CLK_CON_GAT_GOUT_HSI1_PCIE_GEN2_PHY_REFCLK_IN,
	CLK_CON_GAT_GOUT_HSI1_PCIE_GEN4_PHY_REFCLK_IN,
	CLK_CON_GAT_GOUT_BLK_HSI1_UID_D_TZPC_HSI1_IPCLKPORT_PCLK,
	CLK_CON_GAT_GOUT_BLK_HSI1_UID_GPIO_HSI1_IPCLKPORT_PCLK,
	CLK_CON_GAT_GOUT_BLK_HSI1_UID_HSI1_CMU_HSI1_IPCLKPORT_PCLK,
	CLK_CON_GAT_GOUT_BLK_HSI1_UID_LHM_AXI_P_HSI1_IPCLKPORT_I_CLK,
	CLK_CON_GAT_GOUT_BLK_HSI1_UID_LHS_ACEL_D_HSI1_IPCLKPORT_I_CLK,
	CLK_CON_GAT_GOUT_BLK_HSI1_UID_MMC_CARD_IPCLKPORT_I_ACLK,
	CLK_CON_GAT_GOUT_BLK_HSI1_UID_MMC_CARD_IPCLKPORT_SDCLKIN,
	CLK_CON_GAT_GOUT_BLK_HSI1_UID_PCIE_GEN2_IPCLKPORT_DBI_ACLK,
	CLK_CON_GAT_GOUT_HSI1_PCIE_GEN2_PHY_PCLK,
	CLK_CON_GAT_GOUT_BLK_HSI1_UID_PCIE_GEN2_IPCLKPORT_MSTR_ACLK,
	CLK_CON_GAT_GOUT_HSI1_PCIE_GEN2_SUB_CTRL_CLK,
	CLK_CON_GAT_GOUT_HSI1_PCIE_GEN2_PIPE2_PCLK,
	CLK_CON_GAT_GOUT_BLK_HSI1_UID_PCIE_GEN2_IPCLKPORT_SLV_ACLK,
	CLK_CON_GAT_GOUT_HSI1_PCIE_GEN4_DBI_ACLK,
	CLK_CON_GAT_GOUT_HSI1_PCIE_GEN4_MSTR_ACLK,
	CLK_CON_GAT_GOUT_HSI1_PCIE_GEN4_SLV_ACLK,
	CLK_CON_GAT_GOUT_HSI1_PCIE_GEN4_SUB_CTRL_CLK,
	CLK_CON_GAT_GOUT_HSI1_PCIE_GEN4_PCS_PCLK,
	CLK_CON_GAT_GOUT_HSI1_PCIE_GEN4_SF_PCLK,
	CLK_CON_GAT_GOUT_BLK_HSI1_UID_PCIE_IA_GEN2_IPCLKPORT_I_CLK,
	CLK_CON_GAT_GOUT_BLK_HSI1_UID_PCIE_IA_GEN4_0_IPCLKPORT_I_CLK,
	CLK_CON_GAT_GOUT_BLK_HSI1_UID_PPMU_HSI1_IPCLKPORT_ACLK,
	CLK_CON_GAT_GOUT_BLK_HSI1_UID_PPMU_HSI1_IPCLKPORT_PCLK,
	CLK_CON_GAT_GOUT_BLK_HSI1_UID_RSTNSYNC_CLK_HSI1_BUS_IPCLKPORT_CLK,
	CLK_CON_GAT_GOUT_BLK_HSI1_UID_RSTNSYNC_CLK_HSI1_OSCCLK_IPCLKPORT_CLK,
	CLK_CON_GAT_GOUT_BLK_HSI1_UID_SYSMMU_HSI1_IPCLKPORT_CLK_S2,
	CLK_CON_GAT_GOUT_BLK_HSI1_UID_SYSREG_HSI1_IPCLKPORT_PCLK,
	CLK_CON_GAT_GOUT_BLK_HSI1_UID_UFS_CARD_IPCLKPORT_I_ACLK,
	CLK_CON_GAT_GOUT_BLK_HSI1_UID_UFS_CARD_IPCLKPORT_I_CLK_UNIPRO,
	CLK_CON_GAT_GOUT_BLK_HSI1_UID_UFS_CARD_IPCLKPORT_I_FMP_CLK,
	CLK_CON_GAT_GOUT_BLK_HSI1_UID_UFS_EMBD_IPCLKPORT_I_ACLK,
	CLK_CON_GAT_GOUT_BLK_HSI1_UID_UFS_EMBD_IPCLKPORT_I_CLK_UNIPRO,
	CLK_CON_GAT_GOUT_BLK_HSI1_UID_UFS_EMBD_IPCLKPORT_I_FMP_CLK,
	CLK_CON_GAT_GOUT_BLK_HSI1_UID_VGEN_LITE_HSI1_IPCLKPORT_CLK,
	CLK_CON_GAT_GOUT_BLK_HSI1_UID_XIU_D_HSI1_IPCLKPORT_ACLK,
	CLK_CON_GAT_GOUT_BLK_HSI1_UID_XIU_P_HSI1_IPCLKPORT_ACLK,
	DMYQCH_CON_PCIE_GEN2_QCH_REF,
	DMYQCH_CON_PCIE_GEN4_0_QCH_REF,
	MEMPG_CON_MMC_CARD_1,
	MEMPG_CON_PCIE_GEN4_0_3,
	MEMPG_CON_SYSMMU_HSI1_0,
	MEMPG_CON_UFS_CARD_2,
	MEMPG_CON_UFS_EMBD_2,
	QCH_CON_D_TZPC_HSI1_QCH,
	QCH_CON_GPIO_HSI1_QCH,
	QCH_CON_HSI1_CMU_HSI1_QCH,
	QCH_CON_LHM_AXI_P_HSI1_QCH,
	QCH_CON_LHS_ACEL_D_HSI1_QCH,
	QCH_CON_MMC_CARD_QCH,
	QCH_CON_PCIE_GEN2_QCH_APB,
	QCH_CON_PCIE_GEN2_QCH_DBI,
	QCH_CON_PCIE_GEN2_QCH_MSTR,
	QCH_CON_PCIE_GEN2_QCH_PCS,
	QCH_CON_PCIE_GEN2_QCH_PHY,
	QCH_CON_PCIE_GEN4_0_QCH_APB,
	QCH_CON_PCIE_GEN4_0_QCH_AXI,
	QCH_CON_PCIE_GEN4_0_QCH_DBI,
	QCH_CON_PCIE_GEN4_0_QCH_PCS_APB,
	QCH_CON_PCIE_GEN4_0_QCH_PMA_APB,
	QCH_CON_PCIE_IA_GEN2_QCH,
	QCH_CON_PCIE_IA_GEN4_0_QCH,
	QCH_CON_PPMU_HSI1_QCH,
	QCH_CON_SYSMMU_HSI1_QCH,
	QCH_CON_SYSREG_HSI1_QCH,
	QCH_CON_UFS_CARD_QCH,
	QCH_CON_UFS_CARD_QCH_FMP,
	QCH_CON_UFS_EMBD_QCH,
	QCH_CON_UFS_EMBD_QCH_FMP,
	QCH_CON_VGEN_LITE_HSI1_QCH,
};

/* Parent clock list for CMU_HSI1 muxes */
PNAME(mout_hsi1_bus_user_p)		= { "oscclk", "dout_cmu_hsi1_bus" };
PNAME(mout_hsi1_mmc_card_user_p)	= { "oscclk", "dout_cmu_hsi1_mmc_card" };
PNAME(mout_hsi1_pcie_user_p)		= { "oscclk", "dout_cmu_hsi1_pcie" };
PNAME(mout_hsi1_ufs_card_user_p)	= { "oscclk", "dout_cmu_hsi1_ufs_card" };
PNAME(mout_hsi1_ufs_embd_user_p)	= { "oscclk", "dout_cmu_hsi1_ufs_embd" };

static const struct samsung_mux_clock hsi1_mux_clks[] __initconst = {
	MUX(CLK_MOUT_HSI1_BUS_USER, "mout_hsi1_bus_user",
	    mout_hsi1_bus_user_p, PLL_CON0_MUX_CLKCMU_HSI1_BUS_USER,
	    4, 1),
	MUX_F(CLK_MOUT_HSI1_MMC_CARD_USER, "mout_hsi1_mmc_card_user",
	      mout_hsi1_mmc_card_user_p, PLL_CON0_MUX_CLKCMU_HSI1_MMC_CARD_USER,
	      4, 1, CLK_SET_RATE_PARENT, 0),
	MUX(CLK_MOUT_HSI1_PCIE_USER, "mout_hsi1_pcie_user",
	    mout_hsi1_pcie_user_p, PLL_CON0_MUX_CLKCMU_HSI1_PCIE_USER,
	    4, 1),
	MUX(CLK_MOUT_HSI1_UFS_CARD_USER, "mout_hsi1_ufs_card_user",
	    mout_hsi1_ufs_card_user_p, PLL_CON0_MUX_CLKCMU_HSI1_UFS_CARD_USER,
	    4, 1),
	MUX(CLK_MOUT_HSI1_UFS_EMBD_USER, "mout_hsi1_ufs_embd_user",
	    mout_hsi1_ufs_embd_user_p, PLL_CON0_MUX_CLKCMU_HSI1_UFS_EMBD_USER,
	    4, 1),
};

static const struct samsung_gate_clock hsi1_gate_clks[] __initconst = {
	GATE(CLK_GOUT_HSI1_PCIE_GEN2_PHY_REFCLK_IN,
	     "gout_hsi1_pcie_gen2_phy_refclk_in", "mout_hsi1_pcie_user",
	     CLK_CON_GAT_GOUT_HSI1_PCIE_GEN2_PHY_REFCLK_IN,
	     21, 0, 0),
	GATE(CLK_GOUT_HSI1_PCIE_GEN4_PHY_REFCLK_IN,
	     "gout_hsi1_pcie_gen4_phy_refclk_in", "mout_hsi1_pcie_user",
	     CLK_CON_GAT_GOUT_HSI1_PCIE_GEN4_PHY_REFCLK_IN,
	     21, 0, 0),
	GATE(CLK_GOUT_HSI1_D_TZPC_HSI1_PCLK,
	     "gout_hsi1_d_tzpc_hsi1_pclk", "mout_hsi1_bus_user",
	     CLK_CON_GAT_GOUT_BLK_HSI1_UID_D_TZPC_HSI1_IPCLKPORT_PCLK,
	     21, 0, 0),
	GATE(CLK_GOUT_HSI1_GPIO_HSI1_PCLK,
	     "gout_hsi1_gpio_hsi1_pclk", "mout_hsi1_bus_user",
	     CLK_CON_GAT_GOUT_BLK_HSI1_UID_GPIO_HSI1_IPCLKPORT_PCLK,
	     21, 0, 0),
	GATE(CLK_GOUT_HSI1_CMU_HSI1_PCLK,
	     "gout_hsi1_cmu_hsi1_pclk", "mout_hsi1_bus_user",
	     CLK_CON_GAT_GOUT_BLK_HSI1_UID_HSI1_CMU_HSI1_IPCLKPORT_PCLK,
	     21, 0, 0),
	GATE(CLK_GOUT_HSI1_LHM_AXI_P_HSI1_CLK,
	     "gout_hsi1_lhm_axi_p_hsi1_clk", "mout_hsi1_bus_user",
	     CLK_CON_GAT_GOUT_BLK_HSI1_UID_LHM_AXI_P_HSI1_IPCLKPORT_I_CLK,
	     21, 0, 0),
	GATE(CLK_GOUT_HSI1_LHS_ACEL_D_HSI1_CLK,
	     "gout_hsi1_lhs_acel_d_hsi1_clk", "mout_hsi1_bus_user",
	     CLK_CON_GAT_GOUT_BLK_HSI1_UID_LHS_ACEL_D_HSI1_IPCLKPORT_I_CLK,
	     21, 0, 0),
	GATE(CLK_GOUT_HSI1_MMC_CARD_I_ACLK,
	     "gout_hsi1_mmc_card_i_aclk", "mout_hsi1_bus_user",
	     CLK_CON_GAT_GOUT_BLK_HSI1_UID_MMC_CARD_IPCLKPORT_I_ACLK,
	     21, 0, 0),
	GATE(CLK_GOUT_HSI1_MMC_CARD_SDCLKIN,
	     "gout_hsi1_mmc_card_sdclkin", "mout_hsi1_mmc_card_user",
	     CLK_CON_GAT_GOUT_BLK_HSI1_UID_MMC_CARD_IPCLKPORT_SDCLKIN,
	     21, CLK_SET_RATE_PARENT, 0),
	GATE(CLK_GOUT_HSI1_PCIE_GEN2_DBI_ACLK,
	     "gout_hsi1_pcie_gen2_dbi_aclk", "mout_hsi1_bus_user",
	     CLK_CON_GAT_GOUT_BLK_HSI1_UID_PCIE_GEN2_IPCLKPORT_DBI_ACLK,
	     21, 0, 0),
	GATE(CLK_GOUT_HSI1_PCIE_GEN2_PHY_PCLK,
	     "gout_hsi1_pcie_gen2_phy_pclk", "mout_hsi1_bus_user",
	     CLK_CON_GAT_GOUT_HSI1_PCIE_GEN2_PHY_PCLK,
	     21, 0, 0),
	GATE(CLK_GOUT_HSI1_PCIE_GEN2_MSTR_ACLK,
	     "gout_hsi1_pcie_gen2_mstr_aclk", "mout_hsi1_bus_user",
	     CLK_CON_GAT_GOUT_BLK_HSI1_UID_PCIE_GEN2_IPCLKPORT_MSTR_ACLK,
	     21, 0, 0),
	GATE(CLK_GOUT_HSI1_PCIE_GEN2_SUB_CTRL_CLK,
	     "gout_hsi1_pcie_gen2_sub_ctrl_clk", "mout_hsi1_bus_user",
	     CLK_CON_GAT_GOUT_HSI1_PCIE_GEN2_SUB_CTRL_CLK,
	     21, 0, 0),
	GATE(CLK_GOUT_HSI1_PCIE_GEN2_PIPE2_PCLK,
	     "gout_hsi1_pcie_gen2_pipe2_pclk", "mout_hsi1_bus_user",
	     CLK_CON_GAT_GOUT_HSI1_PCIE_GEN2_PIPE2_PCLK,
	     21, 0, 0),
	GATE(CLK_GOUT_HSI1_PCIE_GEN2_SLV_ACLK,
	     "gout_hsi1_pcie_gen2_slv_aclk", "mout_hsi1_bus_user",
	     CLK_CON_GAT_GOUT_BLK_HSI1_UID_PCIE_GEN2_IPCLKPORT_SLV_ACLK,
	     21, 0, 0),
	GATE(CLK_GOUT_HSI1_PCIE_GEN4_DBI_ACLK,
	     "gout_hsi1_pcie_gen4_dbi_aclk", "mout_hsi1_bus_user",
	     CLK_CON_GAT_GOUT_HSI1_PCIE_GEN4_DBI_ACLK,
	     21, 0, 0),
	GATE(CLK_GOUT_HSI1_PCIE_GEN4_MSTR_ACLK,
	     "gout_hsi1_pcie_gen4_mstr_aclk", "mout_hsi1_bus_user",
	     CLK_CON_GAT_GOUT_HSI1_PCIE_GEN4_MSTR_ACLK,
	     21, 0, 0),
	GATE(CLK_GOUT_HSI1_PCIE_GEN4_SLV_ACLK,
	     "gout_hsi1_pcie_gen4_slv_aclk", "mout_hsi1_bus_user",
	     CLK_CON_GAT_GOUT_HSI1_PCIE_GEN4_SLV_ACLK,
	     21, 0, 0),
	GATE(CLK_GOUT_HSI1_PCIE_GEN4_SUB_CTRL_CLK,
	     "gout_hsi1_pcie_gen4_sub_ctrl_clk", "mout_hsi1_bus_user",
	     CLK_CON_GAT_GOUT_HSI1_PCIE_GEN4_SUB_CTRL_CLK,
	     21, 0, 0),
	GATE(CLK_GOUT_HSI1_PCIE_GEN4_PCS_PCLK,
	     "gout_hsi1_pcie_gen4_pcs_pclk", "mout_hsi1_bus_user",
	     CLK_CON_GAT_GOUT_HSI1_PCIE_GEN4_PCS_PCLK,
	     21, 0, 0),
	GATE(CLK_GOUT_HSI1_PCIE_GEN4_SF_PCLK,
	     "gout_hsi1_pcie_gen4_sf_pclk", "mout_hsi1_bus_user",
	     CLK_CON_GAT_GOUT_HSI1_PCIE_GEN4_SF_PCLK,
	     21, 0, 0),
	GATE(CLK_GOUT_HSI1_PCIE_IA_GEN2_CLK,
	     "gout_hsi1_pcie_ia_gen2_clk", "mout_hsi1_bus_user",
	     CLK_CON_GAT_GOUT_BLK_HSI1_UID_PCIE_IA_GEN2_IPCLKPORT_I_CLK,
	     21, 0, 0),
	GATE(CLK_GOUT_HSI1_PCIE_IA_GEN4_CLK,
	     "gout_hsi1_pcie_ia_gen4_clk", "mout_hsi1_bus_user",
	     CLK_CON_GAT_GOUT_BLK_HSI1_UID_PCIE_IA_GEN4_0_IPCLKPORT_I_CLK,
	     21, 0, 0),
	GATE(CLK_GOUT_HSI1_PPMU_HSI1_ACLK,
	     "gout_hsi1_ppmu_hsi1_aclk", "mout_hsi1_bus_user",
	     CLK_CON_GAT_GOUT_BLK_HSI1_UID_PPMU_HSI1_IPCLKPORT_ACLK,
	     21, 0, 0),
	GATE(CLK_GOUT_HSI1_PPMU_HSI1_PCLK,
	     "gout_hsi1_ppmu_hsi1_pclk", "mout_hsi1_bus_user",
	     CLK_CON_GAT_GOUT_BLK_HSI1_UID_PPMU_HSI1_IPCLKPORT_PCLK,
	     21, 0, 0),
	GATE(CLK_GOUT_HSI1_CLK_HSI1_BUS_CLK,
	     "gout_hsi1_clk_hsi1_bus_clk", "mout_hsi1_bus_user",
	     CLK_CON_GAT_GOUT_BLK_HSI1_UID_RSTNSYNC_CLK_HSI1_BUS_IPCLKPORT_CLK,
	     21, 0, 0),
	GATE(CLK_GOUT_HSI1_CLK_HSI1_OSCCLK,
	     "gout_hsi1_clk_hsi1_oscclk", "oscclk",
	     CLK_CON_GAT_GOUT_BLK_HSI1_UID_RSTNSYNC_CLK_HSI1_OSCCLK_IPCLKPORT_CLK,
	     21, 0, 0),
	GATE(CLK_GOUT_HSI1_SYSMMU_HSI1_CLK_S2,
	     "gout_hsi1_sysmmu_hsi1_clk_s2", "mout_hsi1_bus_user",
	     CLK_CON_GAT_GOUT_BLK_HSI1_UID_SYSMMU_HSI1_IPCLKPORT_CLK_S2,
	     21, 0, 0),
	GATE(CLK_GOUT_HSI1_SYSREG_HSI1_PCLK,
	     "gout_hsi1_sysreg_hsi1_pclk", "mout_hsi1_bus_user",
	     CLK_CON_GAT_GOUT_BLK_HSI1_UID_SYSREG_HSI1_IPCLKPORT_PCLK,
	     21, CLK_IS_CRITICAL, 0),
	GATE(CLK_GOUT_HSI1_UFS_CARD_I_ACLK,
	     "gout_hsi1_ufs_card_i_aclk", "mout_hsi1_bus_user",
	     CLK_CON_GAT_GOUT_BLK_HSI1_UID_UFS_CARD_IPCLKPORT_I_ACLK,
	     21, 0, 0),
	GATE(CLK_GOUT_HSI1_UFS_CARD_I_CLK_UNIPRO,
	     "gout_hsi1_ufs_card_i_clk_unipro", "mout_hsi1_ufs_card_user",
	     CLK_CON_GAT_GOUT_BLK_HSI1_UID_UFS_CARD_IPCLKPORT_I_CLK_UNIPRO,
	     21, 0, 0),
	GATE(CLK_GOUT_HSI1_UFS_CARD_I_FMP_CLK,
	     "gout_hsi1_ufs_card_i_fmp_clk", "mout_hsi1_bus_user",
	     CLK_CON_GAT_GOUT_BLK_HSI1_UID_UFS_CARD_IPCLKPORT_I_FMP_CLK,
	     21, 0, 0),
	GATE(CLK_GOUT_HSI1_UFS_EMBD_I_ACLK,
	     "gout_hsi1_ufs_embd_i_aclk", "mout_hsi1_bus_user",
	     CLK_CON_GAT_GOUT_BLK_HSI1_UID_UFS_EMBD_IPCLKPORT_I_ACLK,
	     21, CLK_IS_CRITICAL, 0),
	GATE(CLK_GOUT_HSI1_UFS_EMBD_I_CLK_UNIPRO,
	     "gout_hsi1_ufs_embd_i_clk_unipro", "mout_hsi1_ufs_embd_user",
	     CLK_CON_GAT_GOUT_BLK_HSI1_UID_UFS_EMBD_IPCLKPORT_I_CLK_UNIPRO,
	     21, CLK_IS_CRITICAL, 0),
	GATE(CLK_GOUT_HSI1_UFS_EMBD_I_FMP_CLK,
	     "gout_hsi1_ufs_embd_i_fmp_clk", "mout_hsi1_bus_user",
	     CLK_CON_GAT_GOUT_BLK_HSI1_UID_UFS_EMBD_IPCLKPORT_I_FMP_CLK,
	     21, CLK_IS_CRITICAL, 0),
	GATE(CLK_GOUT_HSI1_VGEN_LITE_HSI1_CLK,
	     "gout_hsi1_vgen_lite_hsi1_clk", "mout_hsi1_bus_user",
	     CLK_CON_GAT_GOUT_BLK_HSI1_UID_VGEN_LITE_HSI1_IPCLKPORT_CLK,
	     21, 0, 0),
	GATE(CLK_GOUT_HSI1_XIU_D_HSI1_ACLK,
	     "gout_hsi1_xiu_d_hsi1_aclk", "mout_hsi1_bus_user",
	     CLK_CON_GAT_GOUT_BLK_HSI1_UID_XIU_D_HSI1_IPCLKPORT_ACLK,
	     21, 0, 0),
	GATE(CLK_GOUT_HSI1_XIU_P_HSI1_ACLK,
	     "gout_hsi1_xiu_p_hsi1_aclk", "mout_hsi1_bus_user",
	     CLK_CON_GAT_GOUT_BLK_HSI1_UID_XIU_P_HSI1_IPCLKPORT_ACLK,
	     21, 0, 0),
};

static const struct samsung_cmu_info hsi1_cmu_info __initconst = {
	.mux_clks	 = hsi1_mux_clks,
	.nr_mux_clks	 = ARRAY_SIZE(hsi1_mux_clks),
	.gate_clks	 = hsi1_gate_clks,
	.nr_gate_clks	 = ARRAY_SIZE(hsi1_gate_clks),
	.nr_clk_ids	 = CLKS_NR_HSI1,
	.clk_regs	 = hsi1_clk_regs,
	.nr_clk_regs	 = ARRAY_SIZE(hsi1_clk_regs),
	.sysreg_clk_regs = dcrg_memclk_sysreg,
	.nr_sysreg_clk_regs = ARRAY_SIZE(dcrg_memclk_sysreg),
	.clk_name	 = "bus",
	.auto_clock_gate = true,
	.gate_dbg_offset = EXYNOS990_GATE_DBG_OFFSET,
	.option_offset	 = HSI1_CMU_HSI1_CONTROLLER_OPTION,
	.drcg_offset	 = EXYNOS990_DRCG_EN_OFFSET,
	.memclk_offset	 = EXYNOS990_MEMCLK_OFFSET,
};

/* ---- CMU_HSI2 ------------------------------------------------------------ */

/* Register Offset definitions for CMU_HSI2 (0x13c00000) */
#define PLL_CON0_MUX_CLKCMU_HSI2_BUS_USER					0x0600
#define PLL_CON1_MUX_CLKCMU_HSI2_BUS_USER					0x0604
#define PLL_CON0_MUX_CLKCMU_HSI2_PCIE_USER					0x0610
#define PLL_CON1_MUX_CLKCMU_HSI2_PCIE_USER					0x0614
#define HSI2_CMU_HSI2_CONTROLLER_OPTION						0x0800
#define CLKOUT_CON_BLK_HSI2_CMU_HSI2_CLKOUT0					0x0810
#define CLKOUT_CON_BLK_HSI2_CMU_HSI2_CLKOUT1					0x0814
#define CLK_CON_GAT_CLK_BLK_HSI2_UID_HSI2_CMU_HSI2_IPCLKPORT_PCLK		0x2000
#define CLK_CON_GAT_CLK_BLK_HSI2_UID_RSTNSYNC_CLK_HSI2_OSCCLK_IPCLKPORT_CLK	0x2004
#define CLK_CON_GAT_GOUT_BLK_HSI2_UID_D_TZPC_HSI2_IPCLKPORT_PCLK		0x2008
#define CLK_CON_GAT_GOUT_BLK_HSI2_UID_GPIO_HSI2_IPCLKPORT_PCLK			0x200c
#define CLK_CON_GAT_GOUT_BLK_HSI2_UID_LHM_AXI_P_HSI2_IPCLKPORT_I_CLK		0x2010
#define CLK_CON_GAT_GOUT_BLK_HSI2_UID_LHS_ACEL_D_HSI2_IPCLKPORT_I_CLK		0x2014
#define CLK_CON_GAT_GOUT_HSI2_PCIE_GEN4_DBI_ACLK				0x2018
#define CLK_CON_GAT_GOUT_HSI2_PCIE_GEN4_MSTR_ACLK				0x201c
#define CLK_CON_GAT_GOUT_HSI2_PCIE_GEN4_SLV_ACLK				0x2020
#define CLK_CON_GAT_GOUT_HSI2_PCIE_GEN4_SUB_CTRL_CLK				0x2024
#define CLK_CON_GAT_GOUT_HSI2_PCIE_GEN4_PHY_REFCLK				0x2028
#define CLK_CON_GAT_GOUT_HSI2_PCIE_GEN4_PCS_PCLK				0x202c
#define CLK_CON_GAT_GOUT_HSI2_PCIE_GEN4_SF_PCLK					0x2030
#define CLK_CON_GAT_GOUT_BLK_HSI2_UID_PCIE_IA_GEN4_1_IPCLKPORT_I_CLK		0x2034
#define CLK_CON_GAT_GOUT_BLK_HSI2_UID_PPMU_HSI2_IPCLKPORT_ACLK			0x2038
#define CLK_CON_GAT_GOUT_BLK_HSI2_UID_PPMU_HSI2_IPCLKPORT_PCLK			0x203c
#define CLK_CON_GAT_GOUT_BLK_HSI2_UID_RSTNSYNC_CLK_HSI2_BUS_IPCLKPORT_CLK	0x2040
#define CLK_CON_GAT_GOUT_BLK_HSI2_UID_SYSMMU_HSI2_IPCLKPORT_CLK_S2		0x2044
#define CLK_CON_GAT_GOUT_BLK_HSI2_UID_SYSREG_HSI2_IPCLKPORT_PCLK		0x2048
#define CLK_CON_GAT_GOUT_BLK_HSI2_UID_VGEN_LITE_PCIE_GEN4_1_IPCLKPORT_CLK	0x204c
#define CLK_CON_GAT_GOUT_BLK_HSI2_UID_XIU_P_HSI2_IPCLKPORT_ACLK			0x2050
#define DMYQCH_CON_PCIE_GEN4_1_QCH_REF						0x3000
#define MEMPG_CON_PCIE_GEN4_1_1							0x3004
#define MEMPG_CON_SYSMMU_HSI2_0							0x3008
#define QCH_CON_D_TZPC_HSI2_QCH							0x3014
#define QCH_CON_GPIO_HSI2_QCH							0x3018
#define QCH_CON_HSI2_CMU_HSI2_QCH						0x301c
#define QCH_CON_LHM_AXI_P_HSI2_QCH						0x3020
#define QCH_CON_LHS_ACEL_D_HSI2_QCH						0x3024
#define QCH_CON_PCIE_GEN4_1_QCH_APB						0x3028
#define QCH_CON_PCIE_GEN4_1_QCH_AXI						0x302c
#define QCH_CON_PCIE_GEN4_1_QCH_DBI						0x3030
#define QCH_CON_PCIE_GEN4_1_QCH_PCS_APB						0x3034
#define QCH_CON_PCIE_GEN4_1_QCH_PMA_APB						0x3038
#define QCH_CON_PCIE_IA_GEN4_1_QCH						0x303c
#define QCH_CON_PPMU_HSI2_QCH							0x3040
#define QCH_CON_SYSMMU_HSI2_QCH							0x3044
#define QCH_CON_SYSREG_HSI2_QCH							0x3048
#define QCH_CON_VGEN_LITE_PCIE_GEN4_1_QCH					0x304c

static const unsigned long hsi2_clk_regs[] __initconst = {
	PLL_CON0_MUX_CLKCMU_HSI2_BUS_USER,
	PLL_CON1_MUX_CLKCMU_HSI2_BUS_USER,
	PLL_CON0_MUX_CLKCMU_HSI2_PCIE_USER,
	PLL_CON1_MUX_CLKCMU_HSI2_PCIE_USER,
	HSI2_CMU_HSI2_CONTROLLER_OPTION,
	CLKOUT_CON_BLK_HSI2_CMU_HSI2_CLKOUT0,
	CLKOUT_CON_BLK_HSI2_CMU_HSI2_CLKOUT1,
	CLK_CON_GAT_CLK_BLK_HSI2_UID_HSI2_CMU_HSI2_IPCLKPORT_PCLK,
	CLK_CON_GAT_CLK_BLK_HSI2_UID_RSTNSYNC_CLK_HSI2_OSCCLK_IPCLKPORT_CLK,
	CLK_CON_GAT_GOUT_BLK_HSI2_UID_D_TZPC_HSI2_IPCLKPORT_PCLK,
	CLK_CON_GAT_GOUT_BLK_HSI2_UID_GPIO_HSI2_IPCLKPORT_PCLK,
	CLK_CON_GAT_GOUT_BLK_HSI2_UID_LHM_AXI_P_HSI2_IPCLKPORT_I_CLK,
	CLK_CON_GAT_GOUT_BLK_HSI2_UID_LHS_ACEL_D_HSI2_IPCLKPORT_I_CLK,
	CLK_CON_GAT_GOUT_HSI2_PCIE_GEN4_DBI_ACLK,
	CLK_CON_GAT_GOUT_HSI2_PCIE_GEN4_MSTR_ACLK,
	CLK_CON_GAT_GOUT_HSI2_PCIE_GEN4_SLV_ACLK,
	CLK_CON_GAT_GOUT_HSI2_PCIE_GEN4_SUB_CTRL_CLK,
	CLK_CON_GAT_GOUT_HSI2_PCIE_GEN4_PHY_REFCLK,
	CLK_CON_GAT_GOUT_HSI2_PCIE_GEN4_PCS_PCLK,
	CLK_CON_GAT_GOUT_HSI2_PCIE_GEN4_SF_PCLK,
	CLK_CON_GAT_GOUT_BLK_HSI2_UID_PCIE_IA_GEN4_1_IPCLKPORT_I_CLK,
	CLK_CON_GAT_GOUT_BLK_HSI2_UID_PPMU_HSI2_IPCLKPORT_ACLK,
	CLK_CON_GAT_GOUT_BLK_HSI2_UID_PPMU_HSI2_IPCLKPORT_PCLK,
	CLK_CON_GAT_GOUT_BLK_HSI2_UID_RSTNSYNC_CLK_HSI2_BUS_IPCLKPORT_CLK,
	CLK_CON_GAT_GOUT_BLK_HSI2_UID_SYSMMU_HSI2_IPCLKPORT_CLK_S2,
	CLK_CON_GAT_GOUT_BLK_HSI2_UID_SYSREG_HSI2_IPCLKPORT_PCLK,
	CLK_CON_GAT_GOUT_BLK_HSI2_UID_VGEN_LITE_PCIE_GEN4_1_IPCLKPORT_CLK,
	CLK_CON_GAT_GOUT_BLK_HSI2_UID_XIU_P_HSI2_IPCLKPORT_ACLK,
	DMYQCH_CON_PCIE_GEN4_1_QCH_REF,
	MEMPG_CON_PCIE_GEN4_1_1,
	MEMPG_CON_SYSMMU_HSI2_0,
	QCH_CON_D_TZPC_HSI2_QCH,
	QCH_CON_GPIO_HSI2_QCH,
	QCH_CON_HSI2_CMU_HSI2_QCH,
	QCH_CON_LHM_AXI_P_HSI2_QCH,
	QCH_CON_LHS_ACEL_D_HSI2_QCH,
	QCH_CON_PCIE_GEN4_1_QCH_APB,
	QCH_CON_PCIE_GEN4_1_QCH_AXI,
	QCH_CON_PCIE_GEN4_1_QCH_DBI,
	QCH_CON_PCIE_GEN4_1_QCH_PCS_APB,
	QCH_CON_PCIE_GEN4_1_QCH_PMA_APB,
	QCH_CON_PCIE_IA_GEN4_1_QCH,
	QCH_CON_PPMU_HSI2_QCH,
	QCH_CON_SYSMMU_HSI2_QCH,
	QCH_CON_SYSREG_HSI2_QCH,
	QCH_CON_VGEN_LITE_PCIE_GEN4_1_QCH,
};

/* Parent clock list for CMU_HSI2 muxes */
PNAME(mout_hsi2_bus_user_p)		= { "oscclk", "dout_cmu_hsi2_bus" };
PNAME(mout_hsi2_pcie_user_p)		= { "oscclk", "dout_cmu_hsi2_pcie" };

static const struct samsung_mux_clock hsi2_mux_clks[] __initconst = {
	MUX(CLK_MOUT_HSI2_BUS_USER, "mout_hsi2_bus_user",
	    mout_hsi2_bus_user_p, PLL_CON0_MUX_CLKCMU_HSI2_BUS_USER,
	    4, 1),
	MUX(CLK_MOUT_HSI2_PCIE_USER, "mout_hsi2_pcie_user",
	    mout_hsi2_pcie_user_p, PLL_CON0_MUX_CLKCMU_HSI2_PCIE_USER,
	    4, 1),
};

static const struct samsung_gate_clock hsi2_gate_clks[] __initconst = {
	GATE(CLK_GOUT_HSI2_CMU_HSI2_PCLK,
	     "gout_hsi2_cmu_hsi2_pclk", "mout_hsi2_bus_user",
	     CLK_CON_GAT_CLK_BLK_HSI2_UID_HSI2_CMU_HSI2_IPCLKPORT_PCLK,
	     21, 0, 0),
	GATE(CLK_GOUT_HSI2_CLK_HSI2_OSCCLK,
	     "gout_hsi2_clk_hsi2_oscclk", "oscclk",
	     CLK_CON_GAT_CLK_BLK_HSI2_UID_RSTNSYNC_CLK_HSI2_OSCCLK_IPCLKPORT_CLK,
	     21, 0, 0),
	GATE(CLK_GOUT_HSI2_D_TZPC_HSI2_PCLK,
	     "gout_hsi2_d_tzpc_hsi2_pclk", "mout_hsi2_bus_user",
	     CLK_CON_GAT_GOUT_BLK_HSI2_UID_D_TZPC_HSI2_IPCLKPORT_PCLK,
	     21, 0, 0),
	GATE(CLK_GOUT_HSI2_GPIO_HSI2_PCLK,
	     "gout_hsi2_gpio_hsi2_pclk", "mout_hsi2_bus_user",
	     CLK_CON_GAT_GOUT_BLK_HSI2_UID_GPIO_HSI2_IPCLKPORT_PCLK,
	     21, 0, 0),
	GATE(CLK_GOUT_HSI2_LHM_AXI_P_HSI2_CLK,
	     "gout_hsi2_lhm_axi_p_hsi2_clk", "mout_hsi2_bus_user",
	     CLK_CON_GAT_GOUT_BLK_HSI2_UID_LHM_AXI_P_HSI2_IPCLKPORT_I_CLK,
	     21, 0, 0),
	GATE(CLK_GOUT_HSI2_LHS_ACEL_D_HSI2_CLK,
	     "gout_hsi2_lhs_acel_d_hsi2_clk", "mout_hsi2_bus_user",
	     CLK_CON_GAT_GOUT_BLK_HSI2_UID_LHS_ACEL_D_HSI2_IPCLKPORT_I_CLK,
	     21, 0, 0),
	GATE(CLK_GOUT_HSI2_PCIE_GEN4_DBI_ACLK,
	     "gout_hsi2_pcie_gen4_dbi_aclk", "mout_hsi2_bus_user",
	     CLK_CON_GAT_GOUT_HSI2_PCIE_GEN4_DBI_ACLK,
	     21, 0, 0),
	GATE(CLK_GOUT_HSI2_PCIE_GEN4_MSTR_ACLK,
	     "gout_hsi2_pcie_gen4_mstr_aclk", "mout_hsi2_bus_user",
	     CLK_CON_GAT_GOUT_HSI2_PCIE_GEN4_MSTR_ACLK,
	     21, 0, 0),
	GATE(CLK_GOUT_HSI2_PCIE_GEN4_SLV_ACLK,
	     "gout_hsi2_pcie_gen4_slv_aclk", "mout_hsi2_bus_user",
	     CLK_CON_GAT_GOUT_HSI2_PCIE_GEN4_SLV_ACLK,
	     21, 0, 0),
	GATE(CLK_GOUT_HSI2_PCIE_GEN4_SUB_CTRL_CLK,
	     "gout_hsi2_pcie_gen4_sub_ctrl_clk", "mout_hsi2_bus_user",
	     CLK_CON_GAT_GOUT_HSI2_PCIE_GEN4_SUB_CTRL_CLK,
	     21, 0, 0),
	GATE(CLK_GOUT_HSI2_PCIE_GEN4_PHY_REFCLK,
	     "gout_hsi2_pcie_gen4_phy_refclk", "mout_hsi2_pcie_user",
	     CLK_CON_GAT_GOUT_HSI2_PCIE_GEN4_PHY_REFCLK,
	     21, 0, 0),
	GATE(CLK_GOUT_HSI2_PCIE_GEN4_PCS_PCLK,
	     "gout_hsi2_pcie_gen4_pcs_pclk", "mout_hsi2_bus_user",
	     CLK_CON_GAT_GOUT_HSI2_PCIE_GEN4_PCS_PCLK,
	     21, 0, 0),
	GATE(CLK_GOUT_HSI2_PCIE_GEN4_SF_PCLK,
	     "gout_hsi2_pcie_gen4_sf_pclk", "mout_hsi2_bus_user",
	     CLK_CON_GAT_GOUT_HSI2_PCIE_GEN4_SF_PCLK,
	     21, 0, 0),
	GATE(CLK_GOUT_HSI2_PCIE_IA_GEN4_CLK,
	     "gout_hsi2_pcie_ia_gen4_clk", "mout_hsi2_bus_user",
	     CLK_CON_GAT_GOUT_BLK_HSI2_UID_PCIE_IA_GEN4_1_IPCLKPORT_I_CLK,
	     21, 0, 0),
	GATE(CLK_GOUT_HSI2_PPMU_HSI2_ACLK,
	     "gout_hsi2_ppmu_hsi2_aclk", "mout_hsi2_bus_user",
	     CLK_CON_GAT_GOUT_BLK_HSI2_UID_PPMU_HSI2_IPCLKPORT_ACLK,
	     21, 0, 0),
	GATE(CLK_GOUT_HSI2_PPMU_HSI2_PCLK,
	     "gout_hsi2_ppmu_hsi2_pclk", "mout_hsi2_bus_user",
	     CLK_CON_GAT_GOUT_BLK_HSI2_UID_PPMU_HSI2_IPCLKPORT_PCLK,
	     21, 0, 0),
	GATE(CLK_GOUT_HSI2_CLK_HSI2_BUS_CLK,
	     "gout_hsi2_clk_hsi2_bus_clk", "mout_hsi2_bus_user",
	     CLK_CON_GAT_GOUT_BLK_HSI2_UID_RSTNSYNC_CLK_HSI2_BUS_IPCLKPORT_CLK,
	     21, 0, 0),
	GATE(CLK_GOUT_HSI2_SYSMMU_HSI2_CLK_S2,
	     "gout_hsi2_sysmmu_hsi2_clk_s2", "mout_hsi2_bus_user",
	     CLK_CON_GAT_GOUT_BLK_HSI2_UID_SYSMMU_HSI2_IPCLKPORT_CLK_S2,
	     21, 0, 0),
	GATE(CLK_GOUT_HSI2_SYSREG_HSI2_PCLK,
	     "gout_hsi2_sysreg_hsi2_pclk", "mout_hsi2_bus_user",
	     CLK_CON_GAT_GOUT_BLK_HSI2_UID_SYSREG_HSI2_IPCLKPORT_PCLK,
	     21, 0, 0),
	GATE(CLK_GOUT_HSI2_VGEN_LITE_PCIE_CLK,
	     "gout_hsi2_vgen_lite_pcie_clk", "mout_hsi2_bus_user",
	     CLK_CON_GAT_GOUT_BLK_HSI2_UID_VGEN_LITE_PCIE_GEN4_1_IPCLKPORT_CLK,
	     21, 0, 0),
	GATE(CLK_GOUT_HSI2_XIU_P_HSI2_ACLK,
	     "gout_hsi2_xiu_p_hsi2_aclk", "mout_hsi2_bus_user",
	     CLK_CON_GAT_GOUT_BLK_HSI2_UID_XIU_P_HSI2_IPCLKPORT_ACLK,
	     21, 0, 0),
};

static const struct samsung_cmu_info hsi2_cmu_info __initconst = {
	.mux_clks	 = hsi2_mux_clks,
	.nr_mux_clks	 = ARRAY_SIZE(hsi2_mux_clks),
	.gate_clks	 = hsi2_gate_clks,
	.nr_gate_clks	 = ARRAY_SIZE(hsi2_gate_clks),
	.nr_clk_ids	 = CLKS_NR_HSI2,
	.clk_regs	 = hsi2_clk_regs,
	.nr_clk_regs	 = ARRAY_SIZE(hsi2_clk_regs),
	.sysreg_clk_regs = dcrg_memclk_sysreg,
	.nr_sysreg_clk_regs = ARRAY_SIZE(dcrg_memclk_sysreg),
	.clk_name	 = "bus",
	.auto_clock_gate = true,
	.gate_dbg_offset = EXYNOS990_GATE_DBG_OFFSET,
	.option_offset   = HSI2_CMU_HSI2_CONTROLLER_OPTION,
	.drcg_offset	 = EXYNOS990_DRCG_EN_OFFSET,
	.memclk_offset	 = EXYNOS990_MEMCLK_OFFSET,
};

/* ---- CMU_PERIC0 --------------------------------------------------------- */

/* Register Offset definitions for CMU_PERIC0 (0x10400000) */
#define PLL_CON0_MUX_CLKCMU_PERIC0_BUS_USER						0x0600
#define PLL_CON1_MUX_CLKCMU_PERIC0_BUS_USER						0x0604
#define PLL_CON0_MUX_CLKCMU_PERIC0_UART_DBG						0x0610
#define PLL_CON1_MUX_CLKCMU_PERIC0_UART_DBG						0x0614
#define PLL_CON0_MUX_CLKCMU_PERIC0_USI00_USI_USER					0x0620
#define PLL_CON1_MUX_CLKCMU_PERIC0_USI00_USI_USER					0x0624
#define PLL_CON0_MUX_CLKCMU_PERIC0_USI01_USI_USER					0x0630
#define PLL_CON1_MUX_CLKCMU_PERIC0_USI01_USI_USER					0x0634
#define PLL_CON0_MUX_CLKCMU_PERIC0_USI02_USI_USER					0x0640
#define PLL_CON1_MUX_CLKCMU_PERIC0_USI02_USI_USER					0x0644
#define PLL_CON0_MUX_CLKCMU_PERIC0_USI03_USI_USER					0x0650
#define PLL_CON1_MUX_CLKCMU_PERIC0_USI03_USI_USER					0x0654
#define PLL_CON0_MUX_CLKCMU_PERIC0_USI04_USI_USER					0x0660
#define PLL_CON1_MUX_CLKCMU_PERIC0_USI04_USI_USER					0x0664
#define PLL_CON0_MUX_CLKCMU_PERIC0_USI05_USI_USER					0x0670
#define PLL_CON1_MUX_CLKCMU_PERIC0_USI05_USI_USER					0x0674
#define PLL_CON0_MUX_CLKCMU_PERIC0_USI13_USI_USER					0x0680
#define PLL_CON1_MUX_CLKCMU_PERIC0_USI13_USI_USER					0x0684
#define PLL_CON0_MUX_CLKCMU_PERIC0_USI14_USI_USER					0x0690
#define PLL_CON1_MUX_CLKCMU_PERIC0_USI14_USI_USER					0x0694
#define PLL_CON0_MUX_CLKCMU_PERIC0_USI15_USI_USER					0x06a0
#define PLL_CON1_MUX_CLKCMU_PERIC0_USI15_USI_USER					0x06a4
#define PLL_CON0_MUX_CLKCMU_PERIC0_USI_I2C_USER						0x06b0
#define PLL_CON1_MUX_CLKCMU_PERIC0_USI_I2C_USER						0x06b4
#define PERIC0_CMU_PERIC0_CONTROLLER_OPTION						0x0800
#define CLKOUT_CON_BLK_PERIC0_CMU_PERIC0_CLKOUT0					0x0810
#define CLKOUT_CON_BLK_PERIC0_CMU_PERIC0_CLKOUT1					0x0814
#define CLK_CON_DIV_DIV_CLK_PERIC0_UART_DBG						0x1800
#define CLK_CON_DIV_DIV_CLK_PERIC0_USI00_USI						0x1804
#define CLK_CON_DIV_DIV_CLK_PERIC0_USI01_USI						0x1808
#define CLK_CON_DIV_DIV_CLK_PERIC0_USI02_USI						0x180c
#define CLK_CON_DIV_DIV_CLK_PERIC0_USI03_USI						0x1810
#define CLK_CON_DIV_DIV_CLK_PERIC0_USI04_USI						0x1814
#define CLK_CON_DIV_DIV_CLK_PERIC0_USI05_USI						0x1818
#define CLK_CON_DIV_DIV_CLK_PERIC0_USI13_USI						0x181c
#define CLK_CON_DIV_DIV_CLK_PERIC0_USI14_USI						0x1820
#define CLK_CON_DIV_DIV_CLK_PERIC0_USI15_USI						0x1824
#define CLK_CON_DIV_DIV_CLK_PERIC0_USI_I2C						0x1828
#define CLK_CON_GAT_CLK_BLK_PERIC0_UID_PERIC0_CMU_PERIC0_IPCLKPORT_PCLK			0x2004
#define CLK_CON_GAT_CLK_BLK_PERIC0_UID_RSTNSYNC_CLK_PERIC0_OSCCLK_IPCLKPORT_CLK		0x2008
#define CLK_CON_GAT_GOUT_BLK_PERIC0_UID_D_TZPC_PERIC0_IPCLKPORT_PCLK			0x200c
#define CLK_CON_GAT_GOUT_BLK_PERIC0_UID_GPIO_PERIC0_IPCLKPORT_PCLK			0x2010
#define CLK_CON_GAT_GOUT_BLK_PERIC0_UID_LHM_AXI_P_PERIC0_IPCLKPORT_I_CLK		0x2014
#define CLK_CON_GAT_GOUT_BLK_PERIC0_UID_PERIC0_TOP0_IPCLKPORT_IPCLK_10			0x2018
#define CLK_CON_GAT_GOUT_BLK_PERIC0_UID_PERIC0_TOP0_IPCLKPORT_IPCLK_11			0x201c
#define CLK_CON_GAT_GOUT_BLK_PERIC0_UID_PERIC0_TOP0_IPCLKPORT_IPCLK_12			0x2020
#define CLK_CON_GAT_GOUT_BLK_PERIC0_UID_PERIC0_TOP0_IPCLKPORT_IPCLK_13			0x2024
#define CLK_CON_GAT_GOUT_BLK_PERIC0_UID_PERIC0_TOP0_IPCLKPORT_IPCLK_14			0x2028
#define CLK_CON_GAT_GOUT_BLK_PERIC0_UID_PERIC0_TOP0_IPCLKPORT_IPCLK_15			0x202c
#define CLK_CON_GAT_GOUT_BLK_PERIC0_UID_PERIC0_TOP0_IPCLKPORT_IPCLK_4			0x2030
#define CLK_CON_GAT_GOUT_BLK_PERIC0_UID_PERIC0_TOP0_IPCLKPORT_IPCLK_5			0x2034
#define CLK_CON_GAT_GOUT_BLK_PERIC0_UID_PERIC0_TOP0_IPCLKPORT_IPCLK_6			0x2038
#define CLK_CON_GAT_GOUT_BLK_PERIC0_UID_PERIC0_TOP0_IPCLKPORT_IPCLK_7			0x203c
#define CLK_CON_GAT_GOUT_BLK_PERIC0_UID_PERIC0_TOP0_IPCLKPORT_IPCLK_8			0x2040
#define CLK_CON_GAT_GOUT_BLK_PERIC0_UID_PERIC0_TOP0_IPCLKPORT_IPCLK_9			0x2044
#define CLK_CON_GAT_GOUT_BLK_PERIC0_UID_PERIC0_TOP0_IPCLKPORT_PCLK_10			0x2048
#define CLK_CON_GAT_GOUT_BLK_PERIC0_UID_PERIC0_TOP0_IPCLKPORT_PCLK_11			0x204c
#define CLK_CON_GAT_GOUT_BLK_PERIC0_UID_PERIC0_TOP0_IPCLKPORT_PCLK_12			0x2050
#define CLK_CON_GAT_GOUT_BLK_PERIC0_UID_PERIC0_TOP0_IPCLKPORT_PCLK_13			0x2054
#define CLK_CON_GAT_GOUT_BLK_PERIC0_UID_PERIC0_TOP0_IPCLKPORT_PCLK_14			0x2058
#define CLK_CON_GAT_GOUT_BLK_PERIC0_UID_PERIC0_TOP0_IPCLKPORT_PCLK_15			0x205c
#define CLK_CON_GAT_GOUT_BLK_PERIC0_UID_PERIC0_TOP0_IPCLKPORT_PCLK_4			0x2060
#define CLK_CON_GAT_GOUT_BLK_PERIC0_UID_PERIC0_TOP0_IPCLKPORT_PCLK_5			0x2064
#define CLK_CON_GAT_GOUT_BLK_PERIC0_UID_PERIC0_TOP0_IPCLKPORT_PCLK_6			0x2068
#define CLK_CON_GAT_GOUT_BLK_PERIC0_UID_PERIC0_TOP0_IPCLKPORT_PCLK_7			0x206c
#define CLK_CON_GAT_GOUT_BLK_PERIC0_UID_PERIC0_TOP0_IPCLKPORT_PCLK_8			0x2070
#define CLK_CON_GAT_GOUT_BLK_PERIC0_UID_PERIC0_TOP0_IPCLKPORT_PCLK_9			0x2074
#define CLK_CON_GAT_GOUT_BLK_PERIC0_UID_PERIC0_TOP1_IPCLKPORT_IPCLK_0			0x2078
#define CLK_CON_GAT_GOUT_BLK_PERIC0_UID_PERIC0_TOP1_IPCLKPORT_IPCLK_3			0x207c
#define CLK_CON_GAT_GOUT_BLK_PERIC0_UID_PERIC0_TOP1_IPCLKPORT_IPCLK_4			0x2080
#define CLK_CON_GAT_GOUT_BLK_PERIC0_UID_PERIC0_TOP1_IPCLKPORT_IPCLK_5			0x2084
#define CLK_CON_GAT_GOUT_BLK_PERIC0_UID_PERIC0_TOP1_IPCLKPORT_IPCLK_6			0x2088
#define CLK_CON_GAT_GOUT_BLK_PERIC0_UID_PERIC0_TOP1_IPCLKPORT_IPCLK_7			0x208c
#define CLK_CON_GAT_GOUT_BLK_PERIC0_UID_PERIC0_TOP1_IPCLKPORT_IPCLK_8			0x2090
#define CLK_CON_GAT_GOUT_BLK_PERIC0_UID_PERIC0_TOP1_IPCLKPORT_PCLK_0			0x2094
#define CLK_CON_GAT_GOUT_BLK_PERIC0_UID_PERIC0_TOP1_IPCLKPORT_PCLK_15			0x2098
#define CLK_CON_GAT_GOUT_BLK_PERIC0_UID_PERIC0_TOP1_IPCLKPORT_PCLK_3			0x209c
#define CLK_CON_GAT_GOUT_BLK_PERIC0_UID_PERIC0_TOP1_IPCLKPORT_PCLK_4			0x20a0
#define CLK_CON_GAT_GOUT_BLK_PERIC0_UID_PERIC0_TOP1_IPCLKPORT_PCLK_5			0x20a4
#define CLK_CON_GAT_GOUT_BLK_PERIC0_UID_PERIC0_TOP1_IPCLKPORT_PCLK_6			0x20a8
#define CLK_CON_GAT_GOUT_BLK_PERIC0_UID_PERIC0_TOP1_IPCLKPORT_PCLK_7			0x20ac
#define CLK_CON_GAT_GOUT_BLK_PERIC0_UID_PERIC0_TOP1_IPCLKPORT_PCLK_8			0x20b0
#define CLK_CON_GAT_GOUT_BLK_PERIC0_UID_RSTNSYNC_CLK_PERIC0_BUSP_IPCLKPORT_CLK		0x20b4
#define CLK_CON_GAT_GOUT_BLK_PERIC0_UID_RSTNSYNC_CLK_PERIC0_UART_DBG_IPCLKPORT_CLK	0x20b8
#define CLK_CON_GAT_GOUT_BLK_PERIC0_UID_RSTNSYNC_CLK_PERIC0_USI00_USI_IPCLKPORT_CLK	0x20bc
#define CLK_CON_GAT_GOUT_BLK_PERIC0_UID_RSTNSYNC_CLK_PERIC0_USI01_USI_IPCLKPORT_CLK	0x20c0
#define CLK_CON_GAT_GOUT_BLK_PERIC0_UID_RSTNSYNC_CLK_PERIC0_USI02_USI_IPCLKPORT_CLK	0x20c4
#define CLK_CON_GAT_GOUT_BLK_PERIC0_UID_RSTNSYNC_CLK_PERIC0_USI03_USI_IPCLKPORT_CLK	0x20c8
#define CLK_CON_GAT_GOUT_BLK_PERIC0_UID_RSTNSYNC_CLK_PERIC0_USI04_USI_IPCLKPORT_CLK	0x20cc
#define CLK_CON_GAT_GOUT_BLK_PERIC0_UID_RSTNSYNC_CLK_PERIC0_USI05_USI_IPCLKPORT_CLK	0x20d0
#define CLK_CON_GAT_GOUT_BLK_PERIC0_UID_RSTNSYNC_CLK_PERIC0_USI13_USI_IPCLKPORT_CLK	0x20d4
#define CLK_CON_GAT_GOUT_BLK_PERIC0_UID_RSTNSYNC_CLK_PERIC0_USI14_USI_IPCLKPORT_CLK	0x20d8
#define CLK_CON_GAT_GOUT_BLK_PERIC0_UID_RSTNSYNC_CLK_PERIC0_USI15_USI_IPCLKPORT_CLK	0x20dc
#define CLK_CON_GAT_GOUT_BLK_PERIC0_UID_RSTNSYNC_CLK_PERIC0_USI_I2C_IPCLKPORT_CLK	0x20e0
#define CLK_CON_GAT_GOUT_BLK_PERIC0_UID_SYSREG_PERIC0_IPCLKPORT_PCLK			0x20e4
#define QCH_CON_D_TZPC_PERIC0_QCH							0x3004
#define QCH_CON_GPIO_PERIC0_QCH								0x3008
#define QCH_CON_LHM_AXI_P_PERIC0_QCH							0x300c
#define QCH_CON_PERIC0_CMU_PERIC0_QCH							0x3010
#define QCH_CON_PERIC0_TOP0_QCH_UART_DBG						0x3014
#define QCH_CON_PERIC0_TOP0_QCH_USI00_I2C						0x3018
#define QCH_CON_PERIC0_TOP0_QCH_USI00_USI						0x301c
#define QCH_CON_PERIC0_TOP0_QCH_USI01_I2C						0x3020
#define QCH_CON_PERIC0_TOP0_QCH_USI01_USI						0x3024
#define QCH_CON_PERIC0_TOP0_QCH_USI02_I2C						0x3028
#define QCH_CON_PERIC0_TOP0_QCH_USI02_USI						0x302c
#define QCH_CON_PERIC0_TOP0_QCH_USI03_I2C						0x3030
#define QCH_CON_PERIC0_TOP0_QCH_USI03_USI						0x3034
#define QCH_CON_PERIC0_TOP0_QCH_USI04_I2C						0x3038
#define QCH_CON_PERIC0_TOP0_QCH_USI04_USI						0x303c
#define QCH_CON_PERIC0_TOP0_QCH_USI05_USI						0x3040
#define QCH_CON_PERIC0_TOP1_QCH_PWM							0x3044
#define QCH_CON_PERIC0_TOP1_QCH_USI05_I2C						0x3048
#define QCH_CON_PERIC0_TOP1_QCH_USI13_I2C						0x304c
#define QCH_CON_PERIC0_TOP1_QCH_USI13_USI						0x3050
#define QCH_CON_PERIC0_TOP1_QCH_USI14_I2C						0x3054
#define QCH_CON_PERIC0_TOP1_QCH_USI14_USI						0x3058
#define QCH_CON_PERIC0_TOP1_QCH_USI15_I2C						0x305c
#define QCH_CON_PERIC0_TOP1_QCH_USI15_USI						0x3060
#define QCH_CON_SYSREG_PERIC0_QCH							0x3064

static const unsigned long peric0_clk_regs[] __initconst = {
	PLL_CON0_MUX_CLKCMU_PERIC0_BUS_USER,
	PLL_CON1_MUX_CLKCMU_PERIC0_BUS_USER,
	PLL_CON0_MUX_CLKCMU_PERIC0_UART_DBG,
	PLL_CON1_MUX_CLKCMU_PERIC0_UART_DBG,
	PLL_CON0_MUX_CLKCMU_PERIC0_USI00_USI_USER,
	PLL_CON1_MUX_CLKCMU_PERIC0_USI00_USI_USER,
	PLL_CON0_MUX_CLKCMU_PERIC0_USI01_USI_USER,
	PLL_CON1_MUX_CLKCMU_PERIC0_USI01_USI_USER,
	PLL_CON0_MUX_CLKCMU_PERIC0_USI02_USI_USER,
	PLL_CON1_MUX_CLKCMU_PERIC0_USI02_USI_USER,
	PLL_CON0_MUX_CLKCMU_PERIC0_USI03_USI_USER,
	PLL_CON1_MUX_CLKCMU_PERIC0_USI03_USI_USER,
	PLL_CON0_MUX_CLKCMU_PERIC0_USI04_USI_USER,
	PLL_CON1_MUX_CLKCMU_PERIC0_USI04_USI_USER,
	PLL_CON0_MUX_CLKCMU_PERIC0_USI05_USI_USER,
	PLL_CON1_MUX_CLKCMU_PERIC0_USI05_USI_USER,
	PLL_CON0_MUX_CLKCMU_PERIC0_USI13_USI_USER,
	PLL_CON1_MUX_CLKCMU_PERIC0_USI13_USI_USER,
	PLL_CON0_MUX_CLKCMU_PERIC0_USI14_USI_USER,
	PLL_CON1_MUX_CLKCMU_PERIC0_USI14_USI_USER,
	PLL_CON0_MUX_CLKCMU_PERIC0_USI15_USI_USER,
	PLL_CON1_MUX_CLKCMU_PERIC0_USI15_USI_USER,
	PLL_CON0_MUX_CLKCMU_PERIC0_USI_I2C_USER,
	PLL_CON1_MUX_CLKCMU_PERIC0_USI_I2C_USER,
	PERIC0_CMU_PERIC0_CONTROLLER_OPTION,
	CLKOUT_CON_BLK_PERIC0_CMU_PERIC0_CLKOUT0,
	CLKOUT_CON_BLK_PERIC0_CMU_PERIC0_CLKOUT1,
	CLK_CON_DIV_DIV_CLK_PERIC0_UART_DBG,
	CLK_CON_DIV_DIV_CLK_PERIC0_USI00_USI,
	CLK_CON_DIV_DIV_CLK_PERIC0_USI01_USI,
	CLK_CON_DIV_DIV_CLK_PERIC0_USI02_USI,
	CLK_CON_DIV_DIV_CLK_PERIC0_USI03_USI,
	CLK_CON_DIV_DIV_CLK_PERIC0_USI04_USI,
	CLK_CON_DIV_DIV_CLK_PERIC0_USI05_USI,
	CLK_CON_DIV_DIV_CLK_PERIC0_USI13_USI,
	CLK_CON_DIV_DIV_CLK_PERIC0_USI14_USI,
	CLK_CON_DIV_DIV_CLK_PERIC0_USI15_USI,
	CLK_CON_DIV_DIV_CLK_PERIC0_USI_I2C,
	CLK_CON_GAT_CLK_BLK_PERIC0_UID_PERIC0_CMU_PERIC0_IPCLKPORT_PCLK,
	CLK_CON_GAT_CLK_BLK_PERIC0_UID_RSTNSYNC_CLK_PERIC0_OSCCLK_IPCLKPORT_CLK,
	CLK_CON_GAT_GOUT_BLK_PERIC0_UID_D_TZPC_PERIC0_IPCLKPORT_PCLK,
	CLK_CON_GAT_GOUT_BLK_PERIC0_UID_GPIO_PERIC0_IPCLKPORT_PCLK,
	CLK_CON_GAT_GOUT_BLK_PERIC0_UID_LHM_AXI_P_PERIC0_IPCLKPORT_I_CLK,
	CLK_CON_GAT_GOUT_BLK_PERIC0_UID_PERIC0_TOP0_IPCLKPORT_IPCLK_10,
	CLK_CON_GAT_GOUT_BLK_PERIC0_UID_PERIC0_TOP0_IPCLKPORT_IPCLK_11,
	CLK_CON_GAT_GOUT_BLK_PERIC0_UID_PERIC0_TOP0_IPCLKPORT_IPCLK_12,
	CLK_CON_GAT_GOUT_BLK_PERIC0_UID_PERIC0_TOP0_IPCLKPORT_IPCLK_13,
	CLK_CON_GAT_GOUT_BLK_PERIC0_UID_PERIC0_TOP0_IPCLKPORT_IPCLK_14,
	CLK_CON_GAT_GOUT_BLK_PERIC0_UID_PERIC0_TOP0_IPCLKPORT_IPCLK_15,
	CLK_CON_GAT_GOUT_BLK_PERIC0_UID_PERIC0_TOP0_IPCLKPORT_IPCLK_4,
	CLK_CON_GAT_GOUT_BLK_PERIC0_UID_PERIC0_TOP0_IPCLKPORT_IPCLK_5,
	CLK_CON_GAT_GOUT_BLK_PERIC0_UID_PERIC0_TOP0_IPCLKPORT_IPCLK_6,
	CLK_CON_GAT_GOUT_BLK_PERIC0_UID_PERIC0_TOP0_IPCLKPORT_IPCLK_7,
	CLK_CON_GAT_GOUT_BLK_PERIC0_UID_PERIC0_TOP0_IPCLKPORT_IPCLK_8,
	CLK_CON_GAT_GOUT_BLK_PERIC0_UID_PERIC0_TOP0_IPCLKPORT_IPCLK_9,
	CLK_CON_GAT_GOUT_BLK_PERIC0_UID_PERIC0_TOP0_IPCLKPORT_PCLK_10,
	CLK_CON_GAT_GOUT_BLK_PERIC0_UID_PERIC0_TOP0_IPCLKPORT_PCLK_11,
	CLK_CON_GAT_GOUT_BLK_PERIC0_UID_PERIC0_TOP0_IPCLKPORT_PCLK_12,
	CLK_CON_GAT_GOUT_BLK_PERIC0_UID_PERIC0_TOP0_IPCLKPORT_PCLK_13,
	CLK_CON_GAT_GOUT_BLK_PERIC0_UID_PERIC0_TOP0_IPCLKPORT_PCLK_14,
	CLK_CON_GAT_GOUT_BLK_PERIC0_UID_PERIC0_TOP0_IPCLKPORT_PCLK_15,
	CLK_CON_GAT_GOUT_BLK_PERIC0_UID_PERIC0_TOP0_IPCLKPORT_PCLK_4,
	CLK_CON_GAT_GOUT_BLK_PERIC0_UID_PERIC0_TOP0_IPCLKPORT_PCLK_5,
	CLK_CON_GAT_GOUT_BLK_PERIC0_UID_PERIC0_TOP0_IPCLKPORT_PCLK_6,
	CLK_CON_GAT_GOUT_BLK_PERIC0_UID_PERIC0_TOP0_IPCLKPORT_PCLK_7,
	CLK_CON_GAT_GOUT_BLK_PERIC0_UID_PERIC0_TOP0_IPCLKPORT_PCLK_8,
	CLK_CON_GAT_GOUT_BLK_PERIC0_UID_PERIC0_TOP0_IPCLKPORT_PCLK_9,
	CLK_CON_GAT_GOUT_BLK_PERIC0_UID_PERIC0_TOP1_IPCLKPORT_IPCLK_0,
	CLK_CON_GAT_GOUT_BLK_PERIC0_UID_PERIC0_TOP1_IPCLKPORT_IPCLK_3,
	CLK_CON_GAT_GOUT_BLK_PERIC0_UID_PERIC0_TOP1_IPCLKPORT_IPCLK_4,
	CLK_CON_GAT_GOUT_BLK_PERIC0_UID_PERIC0_TOP1_IPCLKPORT_IPCLK_5,
	CLK_CON_GAT_GOUT_BLK_PERIC0_UID_PERIC0_TOP1_IPCLKPORT_IPCLK_6,
	CLK_CON_GAT_GOUT_BLK_PERIC0_UID_PERIC0_TOP1_IPCLKPORT_IPCLK_7,
	CLK_CON_GAT_GOUT_BLK_PERIC0_UID_PERIC0_TOP1_IPCLKPORT_IPCLK_8,
	CLK_CON_GAT_GOUT_BLK_PERIC0_UID_PERIC0_TOP1_IPCLKPORT_PCLK_0,
	CLK_CON_GAT_GOUT_BLK_PERIC0_UID_PERIC0_TOP1_IPCLKPORT_PCLK_15,
	CLK_CON_GAT_GOUT_BLK_PERIC0_UID_PERIC0_TOP1_IPCLKPORT_PCLK_3,
	CLK_CON_GAT_GOUT_BLK_PERIC0_UID_PERIC0_TOP1_IPCLKPORT_PCLK_4,
	CLK_CON_GAT_GOUT_BLK_PERIC0_UID_PERIC0_TOP1_IPCLKPORT_PCLK_5,
	CLK_CON_GAT_GOUT_BLK_PERIC0_UID_PERIC0_TOP1_IPCLKPORT_PCLK_6,
	CLK_CON_GAT_GOUT_BLK_PERIC0_UID_PERIC0_TOP1_IPCLKPORT_PCLK_7,
	CLK_CON_GAT_GOUT_BLK_PERIC0_UID_PERIC0_TOP1_IPCLKPORT_PCLK_8,
	CLK_CON_GAT_GOUT_BLK_PERIC0_UID_RSTNSYNC_CLK_PERIC0_BUSP_IPCLKPORT_CLK,
	CLK_CON_GAT_GOUT_BLK_PERIC0_UID_RSTNSYNC_CLK_PERIC0_UART_DBG_IPCLKPORT_CLK,
	CLK_CON_GAT_GOUT_BLK_PERIC0_UID_RSTNSYNC_CLK_PERIC0_USI00_USI_IPCLKPORT_CLK,
	CLK_CON_GAT_GOUT_BLK_PERIC0_UID_RSTNSYNC_CLK_PERIC0_USI01_USI_IPCLKPORT_CLK,
	CLK_CON_GAT_GOUT_BLK_PERIC0_UID_RSTNSYNC_CLK_PERIC0_USI02_USI_IPCLKPORT_CLK,
	CLK_CON_GAT_GOUT_BLK_PERIC0_UID_RSTNSYNC_CLK_PERIC0_USI03_USI_IPCLKPORT_CLK,
	CLK_CON_GAT_GOUT_BLK_PERIC0_UID_RSTNSYNC_CLK_PERIC0_USI04_USI_IPCLKPORT_CLK,
	CLK_CON_GAT_GOUT_BLK_PERIC0_UID_RSTNSYNC_CLK_PERIC0_USI05_USI_IPCLKPORT_CLK,
	CLK_CON_GAT_GOUT_BLK_PERIC0_UID_RSTNSYNC_CLK_PERIC0_USI13_USI_IPCLKPORT_CLK,
	CLK_CON_GAT_GOUT_BLK_PERIC0_UID_RSTNSYNC_CLK_PERIC0_USI14_USI_IPCLKPORT_CLK,
	CLK_CON_GAT_GOUT_BLK_PERIC0_UID_RSTNSYNC_CLK_PERIC0_USI15_USI_IPCLKPORT_CLK,
	CLK_CON_GAT_GOUT_BLK_PERIC0_UID_RSTNSYNC_CLK_PERIC0_USI_I2C_IPCLKPORT_CLK,
	CLK_CON_GAT_GOUT_BLK_PERIC0_UID_SYSREG_PERIC0_IPCLKPORT_PCLK,
	QCH_CON_D_TZPC_PERIC0_QCH,
	QCH_CON_GPIO_PERIC0_QCH,
	QCH_CON_LHM_AXI_P_PERIC0_QCH,
	QCH_CON_PERIC0_CMU_PERIC0_QCH,
	QCH_CON_PERIC0_TOP0_QCH_UART_DBG,
	QCH_CON_PERIC0_TOP0_QCH_USI00_I2C,
	QCH_CON_PERIC0_TOP0_QCH_USI00_USI,
	QCH_CON_PERIC0_TOP0_QCH_USI01_I2C,
	QCH_CON_PERIC0_TOP0_QCH_USI01_USI,
	QCH_CON_PERIC0_TOP0_QCH_USI02_I2C,
	QCH_CON_PERIC0_TOP0_QCH_USI02_USI,
	QCH_CON_PERIC0_TOP0_QCH_USI03_I2C,
	QCH_CON_PERIC0_TOP0_QCH_USI03_USI,
	QCH_CON_PERIC0_TOP0_QCH_USI04_I2C,
	QCH_CON_PERIC0_TOP0_QCH_USI04_USI,
	QCH_CON_PERIC0_TOP0_QCH_USI05_USI,
	QCH_CON_PERIC0_TOP1_QCH_PWM,
	QCH_CON_PERIC0_TOP1_QCH_USI05_I2C,
	QCH_CON_PERIC0_TOP1_QCH_USI13_I2C,
	QCH_CON_PERIC0_TOP1_QCH_USI13_USI,
	QCH_CON_PERIC0_TOP1_QCH_USI14_I2C,
	QCH_CON_PERIC0_TOP1_QCH_USI14_USI,
	QCH_CON_PERIC0_TOP1_QCH_USI15_I2C,
	QCH_CON_PERIC0_TOP1_QCH_USI15_USI,
	QCH_CON_SYSREG_PERIC0_QCH,
};

/* Parent clock list for CMU_PERIC0 muxes */
PNAME(mout_peric0_bus_user_p) = { "oscclk", "dout_cmu_peric0_bus" };
PNAME(mout_peric0_nonbususer_p) = { "oscclk", "dout_cmu_peric0_ip" };

static const struct samsung_mux_clock peric0_mux_clks[] __initconst = {
	MUX(CLK_MOUT_PERIC0_BUS_USER, "mout_peric0_bus_user",
	    mout_peric0_bus_user_p, PLL_CON0_MUX_CLKCMU_PERIC0_BUS_USER,
	    4, 1),
	nMUX(CLK_MOUT_PERIC0_UART_DBG, "mout_peric0_uart_dbg",
	     mout_peric0_nonbususer_p, PLL_CON0_MUX_CLKCMU_PERIC0_UART_DBG,
	     4, 1),
	nMUX(CLK_MOUT_PERIC0_USI00_USI_USER, "mout_peric0_usi00_usi_user",
	     mout_peric0_nonbususer_p, PLL_CON0_MUX_CLKCMU_PERIC0_USI00_USI_USER,
	     4, 1),
	nMUX(CLK_MOUT_PERIC0_USI01_USI_USER, "mout_peric0_usi01_usi_user",
	     mout_peric0_nonbususer_p, PLL_CON0_MUX_CLKCMU_PERIC0_USI01_USI_USER,
	     4, 1),
	nMUX(CLK_MOUT_PERIC0_USI02_USI_USER, "mout_peric0_usi02_usi_user",
	     mout_peric0_nonbususer_p, PLL_CON0_MUX_CLKCMU_PERIC0_USI02_USI_USER,
	     4, 1),
	nMUX(CLK_MOUT_PERIC0_USI03_USI_USER, "mout_peric0_usi03_usi_user",
	     mout_peric0_nonbususer_p, PLL_CON0_MUX_CLKCMU_PERIC0_USI03_USI_USER,
	     4, 1),
	nMUX(CLK_MOUT_PERIC0_USI04_USI_USER, "mout_peric0_usi04_usi_user",
	     mout_peric0_nonbususer_p, PLL_CON0_MUX_CLKCMU_PERIC0_USI04_USI_USER,
	     4, 1),
	nMUX(CLK_MOUT_PERIC0_USI05_USI_USER, "mout_peric0_usi05_usi_user",
	     mout_peric0_nonbususer_p, PLL_CON0_MUX_CLKCMU_PERIC0_USI05_USI_USER,
	     4, 1),
	nMUX(CLK_MOUT_PERIC0_USI13_USI_USER, "mout_peric0_usi13_usi_user",
	     mout_peric0_nonbususer_p, PLL_CON0_MUX_CLKCMU_PERIC0_USI13_USI_USER,
	     4, 1),
	nMUX(CLK_MOUT_PERIC0_USI14_USI_USER, "mout_peric0_usi14_usi_user",
	     mout_peric0_nonbususer_p, PLL_CON0_MUX_CLKCMU_PERIC0_USI14_USI_USER,
	     4, 1),
	nMUX(CLK_MOUT_PERIC0_USI15_USI_USER, "mout_peric0_usi15_usi_user",
	     mout_peric0_nonbususer_p, PLL_CON0_MUX_CLKCMU_PERIC0_USI15_USI_USER,
	     4, 1),
	MUX(CLK_MOUT_PERIC0_USI_I2C_USER, "mout_peric0_usi_i2c_user",
	    mout_peric0_nonbususer_p, PLL_CON0_MUX_CLKCMU_PERIC0_USI_I2C_USER,
	    4, 1),
};

static const struct samsung_div_clock peric0_div_clks[] __initconst = {
	DIV(CLK_DOUT_PERIC0_UART_DBG, "dout_peric0_uart_dbg",
	    "mout_peric0_uart_dbg",
	    CLK_CON_DIV_DIV_CLK_PERIC0_UART_DBG,
	    0, 4),
	DIV_F(CLK_DOUT_PERIC0_USI00_USI, "dout_peric0_usi00_usi",
	      "mout_peric0_usi00_usi_user",
	      CLK_CON_DIV_DIV_CLK_PERIC0_USI00_USI, 0, 4,
	      CLK_SET_RATE_PARENT, 0),
	DIV_F(CLK_DOUT_PERIC0_USI01_USI, "dout_peric0_usi01_usi",
	      "mout_peric0_usi01_usi_user",
	      CLK_CON_DIV_DIV_CLK_PERIC0_USI01_USI, 0, 4,
	      CLK_SET_RATE_PARENT, 0),
	DIV_F(CLK_DOUT_PERIC0_USI02_USI, "dout_peric0_usi02_usi",
	      "mout_peric0_usi02_usi_user",
	      CLK_CON_DIV_DIV_CLK_PERIC0_USI02_USI, 0, 4,
	      CLK_SET_RATE_PARENT, 0),
	DIV_F(CLK_DOUT_PERIC0_USI03_USI, "dout_peric0_usi03_usi",
	      "mout_peric0_usi03_usi_user",
	      CLK_CON_DIV_DIV_CLK_PERIC0_USI03_USI, 0, 4,
	      CLK_SET_RATE_PARENT, 0),
	DIV_F(CLK_DOUT_PERIC0_USI04_USI, "dout_peric0_usi04_usi",
	      "mout_peric0_usi04_usi_user",
	      CLK_CON_DIV_DIV_CLK_PERIC0_USI04_USI, 0, 4,
	      CLK_SET_RATE_PARENT, 0),
	DIV_F(CLK_DOUT_PERIC0_USI05_USI, "dout_peric0_usi05_usi",
	      "mout_peric0_usi05_usi_user",
	      CLK_CON_DIV_DIV_CLK_PERIC0_USI05_USI, 0, 4,
	      CLK_SET_RATE_PARENT, 0),
	DIV_F(CLK_DOUT_PERIC0_USI13_USI, "dout_peric0_usi13_usi",
	      "mout_peric0_usi13_usi_user",
	      CLK_CON_DIV_DIV_CLK_PERIC0_USI13_USI, 0, 4,
	      CLK_SET_RATE_PARENT, 0),
	DIV_F(CLK_DOUT_PERIC0_USI14_USI, "dout_peric0_usi14_usi",
	      "mout_peric0_usi14_usi_user",
	      CLK_CON_DIV_DIV_CLK_PERIC0_USI14_USI, 0, 4,
	      CLK_SET_RATE_PARENT, 0),
	DIV_F(CLK_DOUT_PERIC0_USI15_USI, "dout_peric0_usi15_usi",
	      "mout_peric0_usi15_usi_user",
	      CLK_CON_DIV_DIV_CLK_PERIC0_USI15_USI, 0, 4,
	      CLK_SET_RATE_PARENT, 0),
	DIV(CLK_DOUT_PERIC0_USI_I2C, "dout_peric0_usi_i2c",
	    "mout_peric0_usi_i2c_user",
	    CLK_CON_DIV_DIV_CLK_PERIC0_USI_I2C,
	    0, 4),
};

static const struct samsung_gate_clock peric0_gate_clks[] __initconst = {
	GATE(CLK_GOUT_PERIC0_CMU_PCLK, "gout_peric0_cmu_pclk",
	     "mout_peric0_bus_user",
	     CLK_CON_GAT_CLK_BLK_PERIC0_UID_PERIC0_CMU_PERIC0_IPCLKPORT_PCLK,
	     21, 0, 0),
	GATE(CLK_GOUT_PERIC0_OSCCLK_CLK, "gout_peric0_oscclk_clk",
	     "oscclk",
	     CLK_CON_GAT_CLK_BLK_PERIC0_UID_RSTNSYNC_CLK_PERIC0_OSCCLK_IPCLKPORT_CLK,
	     21, 0, 0),
	GATE(CLK_GOUT_PERIC0_D_TZPC_PCLK, "gout_peric0_d_tpzc_pclk",
	     "mout_peric0_bus_user",
	     CLK_CON_GAT_GOUT_BLK_PERIC0_UID_D_TZPC_PERIC0_IPCLKPORT_PCLK,
	     21, 0, 0),
	GATE(CLK_GOUT_PERIC0_GPIO_PCLK, "gout_peric0_gpio_pclk",
	     "mout_peric0_bus_user",
	     CLK_CON_GAT_GOUT_BLK_PERIC0_UID_GPIO_PERIC0_IPCLKPORT_PCLK,
	     21, 0, 0),
	GATE(CLK_GOUT_PERIC0_LHM_AXI_P_CLK, "gout_peric0_lhm_axi_p_clk",
	     "mout_peric0_bus_user",
	     CLK_CON_GAT_GOUT_BLK_PERIC0_UID_LHM_AXI_P_PERIC0_IPCLKPORT_I_CLK,
	     21, 0, 0),
	GATE(CLK_GOUT_PERIC0_TOP0_IPCLK_10, "gout_peric0_top0_ipclk_10",
	     "dout_peric0_usi_i2c",
	     CLK_CON_GAT_GOUT_BLK_PERIC0_UID_PERIC0_TOP0_IPCLKPORT_IPCLK_10,
	     21, 0, 0),
	GATE(CLK_GOUT_PERIC0_TOP0_IPCLK_11, "gout_peric0_top0_ipclk_11",
	     "dout_peric0_usi03_usi",
	     CLK_CON_GAT_GOUT_BLK_PERIC0_UID_PERIC0_TOP0_IPCLKPORT_IPCLK_11,
	     21, 0, 0),
	GATE(CLK_GOUT_PERIC0_TOP0_IPCLK_12, "gout_peric0_top0_ipclk_12",
	     "dout_peric0_usi_i2c",
	     CLK_CON_GAT_GOUT_BLK_PERIC0_UID_PERIC0_TOP0_IPCLKPORT_IPCLK_12,
	     21, 0, 0),
	GATE(CLK_GOUT_PERIC0_TOP0_IPCLK_13, "gout_peric0_top0_ipclk_13",
	     "dout_peric0_usi04_usi",
	     CLK_CON_GAT_GOUT_BLK_PERIC0_UID_PERIC0_TOP0_IPCLKPORT_IPCLK_13,
	     21, 0, 0),
	GATE(CLK_GOUT_PERIC0_TOP0_IPCLK_14, "gout_peric0_top0_ipclk_14",
	     "dout_peric0_usi_i2c",
	     CLK_CON_GAT_GOUT_BLK_PERIC0_UID_PERIC0_TOP0_IPCLKPORT_IPCLK_14,
	     21, 0, 0),
	GATE(CLK_GOUT_PERIC0_TOP0_IPCLK_15, "gout_peric0_top0_ipclk_15",
	     "dout_peric0_usi05_usi",
	     CLK_CON_GAT_GOUT_BLK_PERIC0_UID_PERIC0_TOP0_IPCLKPORT_IPCLK_15,
	     21, 0, 0),
	GATE(CLK_GOUT_PERIC0_TOP0_IPCLK_4, "gout_peric0_top0_ipclk_4",
	     "dout_peric0_uart_dbg",
	     CLK_CON_GAT_GOUT_BLK_PERIC0_UID_PERIC0_TOP0_IPCLKPORT_IPCLK_4,
	     21, 0, 0),
	GATE(CLK_GOUT_PERIC0_TOP0_IPCLK_5, "gout_peric0_top0_ipclk_5",
	     "dout_peric0_usi00_usi",
	     CLK_CON_GAT_GOUT_BLK_PERIC0_UID_PERIC0_TOP0_IPCLKPORT_IPCLK_5,
	     21, 0, 0),
	GATE(CLK_GOUT_PERIC0_TOP0_IPCLK_6, "gout_peric0_top0_ipclk_6",
	     "dout_peric0_usi_i2c",
	     CLK_CON_GAT_GOUT_BLK_PERIC0_UID_PERIC0_TOP0_IPCLKPORT_IPCLK_6,
	     21, 0, 0),
	GATE(CLK_GOUT_PERIC0_TOP0_IPCLK_7, "gout_peric0_top0_ipclk_7",
	     "dout_peric0_usi01_usi",
	     CLK_CON_GAT_GOUT_BLK_PERIC0_UID_PERIC0_TOP0_IPCLKPORT_IPCLK_7,
	     21, 0, 0),
	GATE(CLK_GOUT_PERIC0_TOP0_IPCLK_8, "gout_peric0_top0_ipclk_8",
	     "dout_peric0_usi_i2c",
	     CLK_CON_GAT_GOUT_BLK_PERIC0_UID_PERIC0_TOP0_IPCLKPORT_IPCLK_8,
	     21, 0, 0),
	GATE(CLK_GOUT_PERIC0_TOP0_IPCLK_9, "gout_peric0_top0_ipclk_9",
	     "dout_peric0_usi02_usi",
	     CLK_CON_GAT_GOUT_BLK_PERIC0_UID_PERIC0_TOP0_IPCLKPORT_IPCLK_9,
	     21, 0, 0),
	GATE(CLK_GOUT_PERIC0_TOP0_PCLK_10, "gout_peric0_top0_pclk_10",
	     "mout_peric0_bus_user",
	     CLK_CON_GAT_GOUT_BLK_PERIC0_UID_PERIC0_TOP0_IPCLKPORT_PCLK_10,
	     21, 0, 0),
	GATE(CLK_GOUT_PERIC0_TOP0_PCLK_11, "gout_peric0_top0_pclk_11",
	     "mout_peric0_bus_user",
	     CLK_CON_GAT_GOUT_BLK_PERIC0_UID_PERIC0_TOP0_IPCLKPORT_PCLK_11,
	     21, 0, 0),
	GATE(CLK_GOUT_PERIC0_TOP0_PCLK_12, "gout_peric0_top0_pclk_12",
	     "mout_peric0_bus_user",
	     CLK_CON_GAT_GOUT_BLK_PERIC0_UID_PERIC0_TOP0_IPCLKPORT_PCLK_12,
	     21, 0, 0),
	GATE(CLK_GOUT_PERIC0_TOP0_PCLK_13, "gout_peric0_top0_pclk_13",
	     "mout_peric0_bus_user",
	     CLK_CON_GAT_GOUT_BLK_PERIC0_UID_PERIC0_TOP0_IPCLKPORT_PCLK_13,
	     21, 0, 0),
	GATE(CLK_GOUT_PERIC0_TOP0_PCLK_14, "gout_peric0_top0_pclk_14",
	     "mout_peric0_bus_user",
	     CLK_CON_GAT_GOUT_BLK_PERIC0_UID_PERIC0_TOP0_IPCLKPORT_PCLK_14,
	     21, 0, 0),
	GATE(CLK_GOUT_PERIC0_TOP0_PCLK_15, "gout_peric0_top0_pclk_15",
	     "mout_peric0_bus_user",
	     CLK_CON_GAT_GOUT_BLK_PERIC0_UID_PERIC0_TOP0_IPCLKPORT_PCLK_15,
	     21, 0, 0),
	GATE(CLK_GOUT_PERIC0_TOP0_PCLK_4, "gout_peric0_top0_pclk_4",
	     "mout_peric0_bus_user",
	     CLK_CON_GAT_GOUT_BLK_PERIC0_UID_PERIC0_TOP0_IPCLKPORT_PCLK_4,
	     21, 0, 0),
	GATE(CLK_GOUT_PERIC0_TOP0_PCLK_5, "gout_peric0_top0_pclk_5",
	     "mout_peric0_bus_user",
	     CLK_CON_GAT_GOUT_BLK_PERIC0_UID_PERIC0_TOP0_IPCLKPORT_PCLK_5,
	     21, 0, 0),
	GATE(CLK_GOUT_PERIC0_TOP0_PCLK_6, "gout_peric0_top0_pclk_6",
	     "mout_peric0_bus_user",
	     CLK_CON_GAT_GOUT_BLK_PERIC0_UID_PERIC0_TOP0_IPCLKPORT_PCLK_6,
	     21, 0, 0),
	GATE(CLK_GOUT_PERIC0_TOP0_PCLK_7, "gout_peric0_top0_pclk_7",
	     "mout_peric0_bus_user",
	     CLK_CON_GAT_GOUT_BLK_PERIC0_UID_PERIC0_TOP0_IPCLKPORT_PCLK_7,
	     21, 0, 0),
	GATE(CLK_GOUT_PERIC0_TOP0_PCLK_8, "gout_peric0_top0_pclk_8",
	     "mout_peric0_bus_user",
	     CLK_CON_GAT_GOUT_BLK_PERIC0_UID_PERIC0_TOP0_IPCLKPORT_PCLK_8,
	     21, 0, 0),
	GATE(CLK_GOUT_PERIC0_TOP0_PCLK_9, "gout_peric0_top0_pclk_9",
	     "mout_peric0_bus_user",
	     CLK_CON_GAT_GOUT_BLK_PERIC0_UID_PERIC0_TOP0_IPCLKPORT_PCLK_9,
	     21, 0, 0),
	GATE(CLK_GOUT_PERIC0_TOP1_IPCLK_0, "gout_peric0_top1_ipclk_0",
	     "dout_peric0_usi_i2c",
	     CLK_CON_GAT_GOUT_BLK_PERIC0_UID_PERIC0_TOP1_IPCLKPORT_IPCLK_0,
	     21, 0, 0),
	GATE(CLK_GOUT_PERIC0_TOP1_IPCLK_3, "gout_peric0_top1_ipclk_3",
	     "dout_peric0_usi13_usi",
	     CLK_CON_GAT_GOUT_BLK_PERIC0_UID_PERIC0_TOP1_IPCLKPORT_IPCLK_3,
	     21, 0, 0),
	GATE(CLK_GOUT_PERIC0_TOP1_IPCLK_4, "gout_peric0_top1_ipclk_4",
	     "dout_peric0_usi_i2c",
	     CLK_CON_GAT_GOUT_BLK_PERIC0_UID_PERIC0_TOP1_IPCLKPORT_IPCLK_4,
	     21, 0, 0),
	GATE(CLK_GOUT_PERIC0_TOP1_IPCLK_5, "gout_peric0_top1_ipclk_5",
	     "dout_peric0_usi14_usi",
	     CLK_CON_GAT_GOUT_BLK_PERIC0_UID_PERIC0_TOP1_IPCLKPORT_IPCLK_5,
	     21, 0, 0),
	GATE(CLK_GOUT_PERIC0_TOP1_IPCLK_6, "gout_peric0_top1_ipclk_6",
	     "dout_peric0_usi_i2c",
	     CLK_CON_GAT_GOUT_BLK_PERIC0_UID_PERIC0_TOP1_IPCLKPORT_IPCLK_6,
	     21, 0, 0),
	GATE(CLK_GOUT_PERIC0_TOP1_IPCLK_7, "gout_peric0_top1_ipclk_7",
	     "dout_peric0_usi15_usi",
	     CLK_CON_GAT_GOUT_BLK_PERIC0_UID_PERIC0_TOP1_IPCLKPORT_IPCLK_7,
	     21, 0, 0),
	GATE(CLK_GOUT_PERIC0_TOP1_IPCLK_8, "gout_peric0_top1_ipclk_8",
	     "dout_peric0_usi_i2c",
	     CLK_CON_GAT_GOUT_BLK_PERIC0_UID_PERIC0_TOP1_IPCLKPORT_IPCLK_8,
	     21, 0, 0),
	GATE(CLK_GOUT_PERIC0_TOP1_PCLK_0, "gout_peric0_top1_pclk_0",
	     "mout_peric0_bus_user",
	     CLK_CON_GAT_GOUT_BLK_PERIC0_UID_PERIC0_TOP1_IPCLKPORT_PCLK_0,
	     21, 0, 0),
	GATE(CLK_GOUT_PERIC0_TOP1_PCLK_15, "gout_peric0_top1_pclk_15",
	     "mout_peric0_bus_user",
	     CLK_CON_GAT_GOUT_BLK_PERIC0_UID_PERIC0_TOP1_IPCLKPORT_PCLK_15,
	     21, 0, 0),
	GATE(CLK_GOUT_PERIC0_TOP1_PCLK_3, "gout_peric0_top1_pclk_3",
	     "mout_peric0_bus_user",
	     CLK_CON_GAT_GOUT_BLK_PERIC0_UID_PERIC0_TOP1_IPCLKPORT_PCLK_3,
	     21, 0, 0),
	GATE(CLK_GOUT_PERIC0_TOP1_PCLK_4, "gout_peric0_top1_pclk_4",
	     "mout_peric0_bus_user",
	     CLK_CON_GAT_GOUT_BLK_PERIC0_UID_PERIC0_TOP1_IPCLKPORT_PCLK_4,
	     21, 0, 0),
	GATE(CLK_GOUT_PERIC0_TOP1_PCLK_5, "gout_peric0_top1_pclk_5",
	     "mout_peric0_bus_user",
	     CLK_CON_GAT_GOUT_BLK_PERIC0_UID_PERIC0_TOP1_IPCLKPORT_PCLK_5,
	     21, 0, 0),
	GATE(CLK_GOUT_PERIC0_TOP1_PCLK_6, "gout_peric0_top1_pclk_6",
	     "mout_peric0_bus_user",
	     CLK_CON_GAT_GOUT_BLK_PERIC0_UID_PERIC0_TOP1_IPCLKPORT_PCLK_6,
	     21, 0, 0),
	GATE(CLK_GOUT_PERIC0_TOP1_PCLK_7, "gout_peric0_top1_pclk_7",
	     "mout_peric0_bus_user",
	     CLK_CON_GAT_GOUT_BLK_PERIC0_UID_PERIC0_TOP1_IPCLKPORT_PCLK_7,
	     21, 0, 0),
	GATE(CLK_GOUT_PERIC0_TOP1_PCLK_8, "gout_peric0_top1_pclk_8",
	     "mout_peric0_bus_user",
	     CLK_CON_GAT_GOUT_BLK_PERIC0_UID_PERIC0_TOP1_IPCLKPORT_PCLK_8,
	     21, 0, 0),
	GATE(CLK_GOUT_PERIC0_BUSP_CLK, "gout_peric0_busp_clk",
	     "mout_peric0_bus_user",
	     CLK_CON_GAT_GOUT_BLK_PERIC0_UID_RSTNSYNC_CLK_PERIC0_BUSP_IPCLKPORT_CLK,
	     21, 0, 0),
	GATE(CLK_GOUT_PERIC0_UART_DBG_CLK, "gout_peric0_uart_dbg_clk",
	     "dout_peric0_uart_dbg",
	     CLK_CON_GAT_GOUT_BLK_PERIC0_UID_RSTNSYNC_CLK_PERIC0_UART_DBG_IPCLKPORT_CLK,
	     21, 0, 0),
	GATE(CLK_GOUT_PERIC0_USI00_USI_CLK, "gout_peric0_usi00_usi_clk",
	     "dout_peric0_usi00_usi",
	     CLK_CON_GAT_GOUT_BLK_PERIC0_UID_RSTNSYNC_CLK_PERIC0_USI00_USI_IPCLKPORT_CLK,
	     21, 0, 0),
	GATE(CLK_GOUT_PERIC0_USI01_USI_CLK, "gout_peric0_usi01_usi_clk",
	     "dout_peric0_usi01_usi",
	     CLK_CON_GAT_GOUT_BLK_PERIC0_UID_RSTNSYNC_CLK_PERIC0_USI01_USI_IPCLKPORT_CLK,
	     21, 0, 0),
	GATE(CLK_GOUT_PERIC0_USI02_USI_CLK, "gout_peric0_usi02_usi_clk",
	     "dout_peric0_usi02_usi",
	     CLK_CON_GAT_GOUT_BLK_PERIC0_UID_RSTNSYNC_CLK_PERIC0_USI02_USI_IPCLKPORT_CLK,
	     21, 0, 0),
	GATE(CLK_GOUT_PERIC0_USI03_USI_CLK, "gout_peric0_usi03_usi_clk",
	     "dout_peric0_usi03_usi",
	     CLK_CON_GAT_GOUT_BLK_PERIC0_UID_RSTNSYNC_CLK_PERIC0_USI03_USI_IPCLKPORT_CLK,
	     21, 0, 0),
	GATE(CLK_GOUT_PERIC0_USI04_USI_CLK, "gout_peric0_usi04_usi_clk",
	     "dout_peric0_usi04_usi",
	     CLK_CON_GAT_GOUT_BLK_PERIC0_UID_RSTNSYNC_CLK_PERIC0_USI04_USI_IPCLKPORT_CLK,
	     21, 0, 0),
	GATE(CLK_GOUT_PERIC0_USI05_USI_CLK, "gout_peric0_usi05_usi_clk",
	     "dout_peric0_usi05_usi",
	     CLK_CON_GAT_GOUT_BLK_PERIC0_UID_RSTNSYNC_CLK_PERIC0_USI05_USI_IPCLKPORT_CLK,
	     21, 0, 0),
	GATE(CLK_GOUT_PERIC0_USI13_USI_CLK, "gout_peric0_usi13_usi_clk",
	     "dout_peric0_usi13_usi",
	     CLK_CON_GAT_GOUT_BLK_PERIC0_UID_RSTNSYNC_CLK_PERIC0_USI13_USI_IPCLKPORT_CLK,
	     21, 0, 0),
	GATE(CLK_GOUT_PERIC0_USI14_USI_CLK, "gout_peric0_usi14_usi_clk",
	     "dout_peric0_usi14_usi",
	     CLK_CON_GAT_GOUT_BLK_PERIC0_UID_RSTNSYNC_CLK_PERIC0_USI14_USI_IPCLKPORT_CLK,
	     21, 0, 0),
	GATE(CLK_GOUT_PERIC0_USI15_USI_CLK, "gout_peric0_usi15_usi_clk",
	     "dout_peric0_usi15_usi",
	     CLK_CON_GAT_GOUT_BLK_PERIC0_UID_RSTNSYNC_CLK_PERIC0_USI15_USI_IPCLKPORT_CLK,
	     21, 0, 0),
	GATE(CLK_GOUT_PERIC0_USI_I2C_CLK, "gout_peric0_usi_i2c_clk",
	     "dout_peric0_usi_i2c",
	     CLK_CON_GAT_GOUT_BLK_PERIC0_UID_RSTNSYNC_CLK_PERIC0_USI_I2C_IPCLKPORT_CLK,
	     21, 0, 0),
	GATE(CLK_GOUT_PERIC0_SYSREG_PCLK, "gout_peric0_sysreg_pclk",
	     "mout_peric0_bus_user",
	     CLK_CON_GAT_GOUT_BLK_PERIC0_UID_SYSREG_PERIC0_IPCLKPORT_PCLK,
	     21, 0, 0)
};

static const struct samsung_cmu_info peric0_cmu_info __initconst = {
	.mux_clks	= peric0_mux_clks,
	.nr_mux_clks	= ARRAY_SIZE(peric0_mux_clks),
	.div_clks	= peric0_div_clks,
	.nr_div_clks	= ARRAY_SIZE(peric0_div_clks),
	.gate_clks	= peric0_gate_clks,
	.nr_gate_clks	= ARRAY_SIZE(peric0_gate_clks),
	.nr_clk_ids	= CLKS_NR_PERIC0,
	.clk_regs	= peric0_clk_regs,
	.nr_clk_regs	= ARRAY_SIZE(peric0_clk_regs),
	.sysreg_clk_regs = dcrg_sysreg,
	.nr_sysreg_clk_regs = ARRAY_SIZE(dcrg_sysreg),
	.clk_name	= "bus",
	.auto_clock_gate = true,
	.gate_dbg_offset = EXYNOS990_GATE_DBG_OFFSET,
	.option_offset	= PERIC0_CMU_PERIC0_CONTROLLER_OPTION,
	.drcg_offset	= EXYNOS990_DRCG_EN_OFFSET,
};

/* ---- CMU_PERIC1 --------------------------------------------------------- */

/* Register Offset definitions for CMU_PERIC1 (0x10700000) */
#define PLL_CON0_MUX_CLKCMU_PERIC1_BUS_USER						0x0600
#define PLL_CON1_MUX_CLKCMU_PERIC1_BUS_USER						0x0604
#define PLL_CON0_MUX_CLKCMU_PERIC1_UART_BT_USER						0x0610
#define PLL_CON1_MUX_CLKCMU_PERIC1_UART_BT_USER						0x0614
#define PLL_CON0_MUX_CLKCMU_PERIC1_USI06_USI_USER					0x0620
#define PLL_CON1_MUX_CLKCMU_PERIC1_USI06_USI_USER					0x0624
#define PLL_CON0_MUX_CLKCMU_PERIC1_USI07_USI_USER					0x0630
#define PLL_CON1_MUX_CLKCMU_PERIC1_USI07_USI_USER					0x0634
#define PLL_CON0_MUX_CLKCMU_PERIC1_USI08_USI_USER					0x0640
#define PLL_CON1_MUX_CLKCMU_PERIC1_USI08_USI_USER					0x0644
#define PLL_CON0_MUX_CLKCMU_PERIC1_USI09_USI_USER					0x0650
#define PLL_CON1_MUX_CLKCMU_PERIC1_USI09_USI_USER					0x0654
#define PLL_CON0_MUX_CLKCMU_PERIC1_USI10_USI_USER					0x0660
#define PLL_CON1_MUX_CLKCMU_PERIC1_USI10_USI_USER					0x0664
#define PLL_CON0_MUX_CLKCMU_PERIC1_USI11_USI_USER					0x0670
#define PLL_CON1_MUX_CLKCMU_PERIC1_USI11_USI_USER					0x0674
#define PLL_CON0_MUX_CLKCMU_PERIC1_USI12_USI_USER					0x0680
#define PLL_CON1_MUX_CLKCMU_PERIC1_USI12_USI_USER					0x0684
#define PLL_CON0_MUX_CLKCMU_PERIC1_USI16_USI_USER					0x0690
#define PLL_CON1_MUX_CLKCMU_PERIC1_USI16_USI_USER					0x0694
#define PLL_CON0_MUX_CLKCMU_PERIC1_USI17_USI_USER					0x06a0
#define PLL_CON1_MUX_CLKCMU_PERIC1_USI17_USI_USER					0x06a4
#define PLL_CON0_MUX_CLKCMU_PERIC1_USI18_USI_USER					0x06b0
#define PLL_CON1_MUX_CLKCMU_PERIC1_USI18_USI_USER					0x06b4
#define PLL_CON0_MUX_CLKCMU_PERIC1_USI_I2C_USER						0x06c0
#define PLL_CON1_MUX_CLKCMU_PERIC1_USI_I2C_USER						0x06c4
#define PERIC1_CMU_PERIC1_CONTROLLER_OPTION						0x0800
#define CLKOUT_CON_BLK_PERIC1_CMU_PERIC1_CLKOUT0					0x0810
#define CLKOUT_CON_BLK_PERIC1_CMU_PERIC1_CLKOUT1					0x0814
#define CLK_CON_DIV_DIV_CLK_PERIC1_UART_BT						0x1800
#define CLK_CON_DIV_DIV_CLK_PERIC1_USI06_USI						0x1804
#define CLK_CON_DIV_DIV_CLK_PERIC1_USI07_USI						0x1808
#define CLK_CON_DIV_DIV_CLK_PERIC1_USI08_USI						0x180c
#define CLK_CON_DIV_DIV_CLK_PERIC1_USI09_USI						0x1810
#define CLK_CON_DIV_DIV_CLK_PERIC1_USI10_USI						0x1814
#define CLK_CON_DIV_DIV_CLK_PERIC1_USI11_USI						0x1818
#define CLK_CON_DIV_DIV_CLK_PERIC1_USI12_USI						0x181c
#define CLK_CON_DIV_DIV_CLK_PERIC1_USI16_USI						0x1820
#define CLK_CON_DIV_DIV_CLK_PERIC1_USI17_USI						0x1824
#define CLK_CON_DIV_DIV_CLK_PERIC1_USI18_USI						0x1828
#define CLK_CON_DIV_DIV_CLK_PERIC1_USI_I2C						0x182c
#define CLK_CON_GAT_CLK_BLK_PERIC1_UID_PERIC1_CMU_PERIC1_IPCLKPORT_PCLK			0x2004
#define CLK_CON_GAT_CLK_BLK_PERIC1_UID_RSTNSYNC_CLK_PERIC1_UART_BT_IPCLKPORT_CLK	0x2008
#define CLK_CON_GAT_CLK_BLK_PERIC1_UID_RSTNSYNC_CLK_PERIC1_USI12_USI_IPCLKPORT_CLK	0x200c
#define CLK_CON_GAT_CLK_BLK_PERIC1_UID_RSTNSYNC_CLK_PERIC1_USI18_USI_IPCLKPORT_CLK	0x2010
#define CLK_CON_GAT_GOUT_BLK_PERIC1_UID_D_TZPC_PERIC1_IPCLKPORT_PCLK			0x2014
#define CLK_CON_GAT_GOUT_BLK_PERIC1_UID_GPIO_PERIC1_IPCLKPORT_PCLK			0x2018
#define CLK_CON_GAT_GOUT_BLK_PERIC1_UID_LHM_AXI_P_CSISPERIC1_IPCLKPORT_I_CLK		0x201c
#define CLK_CON_GAT_GOUT_BLK_PERIC1_UID_LHM_AXI_P_PERIC1_IPCLKPORT_I_CLK		0x2020
#define CLK_CON_GAT_GOUT_BLK_PERIC1_UID_PERIC1_TOP0_IPCLKPORT_IPCLK_10			0x2024
#define CLK_CON_GAT_GOUT_BLK_PERIC1_UID_PERIC1_TOP0_IPCLKPORT_IPCLK_11			0x2028
#define CLK_CON_GAT_GOUT_BLK_PERIC1_UID_PERIC1_TOP0_IPCLKPORT_IPCLK_12			0x202c
#define CLK_CON_GAT_GOUT_BLK_PERIC1_UID_PERIC1_TOP0_IPCLKPORT_IPCLK_13			0x2030
#define CLK_CON_GAT_GOUT_BLK_PERIC1_UID_PERIC1_TOP0_IPCLKPORT_IPCLK_14			0x2034
#define CLK_CON_GAT_GOUT_BLK_PERIC1_UID_PERIC1_TOP0_IPCLKPORT_IPCLK_15			0x2038
#define CLK_CON_GAT_GOUT_BLK_PERIC1_UID_PERIC1_TOP0_IPCLKPORT_IPCLK_4			0x203c
#define CLK_CON_GAT_GOUT_BLK_PERIC1_UID_PERIC1_TOP0_IPCLKPORT_PCLK_10			0x2040
#define CLK_CON_GAT_GOUT_BLK_PERIC1_UID_PERIC1_TOP0_IPCLKPORT_PCLK_11			0x2044
#define CLK_CON_GAT_GOUT_BLK_PERIC1_UID_PERIC1_TOP0_IPCLKPORT_PCLK_12			0x2048
#define CLK_CON_GAT_GOUT_BLK_PERIC1_UID_PERIC1_TOP0_IPCLKPORT_PCLK_13			0x204c
#define CLK_CON_GAT_GOUT_BLK_PERIC1_UID_PERIC1_TOP0_IPCLKPORT_PCLK_14			0x2050
#define CLK_CON_GAT_GOUT_BLK_PERIC1_UID_PERIC1_TOP0_IPCLKPORT_PCLK_15			0x2054
#define CLK_CON_GAT_GOUT_BLK_PERIC1_UID_PERIC1_TOP0_IPCLKPORT_PCLK_4			0x2058
#define CLK_CON_GAT_GOUT_BLK_PERIC1_UID_PERIC1_TOP1_IPCLKPORT_IPCLK_0			0x205c
#define CLK_CON_GAT_GOUT_BLK_PERIC1_UID_PERIC1_TOP1_IPCLKPORT_IPCLK_1			0x2060
#define CLK_CON_GAT_GOUT_BLK_PERIC1_UID_PERIC1_TOP1_IPCLKPORT_IPCLK_10			0x2064
#define CLK_CON_GAT_GOUT_BLK_PERIC1_UID_PERIC1_TOP1_IPCLKPORT_IPCLK_12			0x206c
#define CLK_CON_GAT_GOUT_BLK_PERIC1_UID_PERIC1_TOP1_IPCLKPORT_IPCLK_13			0x2070
#define CLK_CON_GAT_GOUT_BLK_PERIC1_UID_PERIC1_TOP1_IPCLKPORT_IPCLK_14			0x2074
#define CLK_CON_GAT_GOUT_BLK_PERIC1_UID_PERIC1_TOP1_IPCLKPORT_IPCLK_15			0x2078
#define CLK_CON_GAT_GOUT_BLK_PERIC1_UID_PERIC1_TOP1_IPCLKPORT_IPCLK_2			0x207c
#define CLK_CON_GAT_GOUT_BLK_PERIC1_UID_PERIC1_TOP1_IPCLKPORT_IPCLK_3			0x2080
#define CLK_CON_GAT_GOUT_BLK_PERIC1_UID_PERIC1_TOP1_IPCLKPORT_IPCLK_4			0x2084
#define CLK_CON_GAT_GOUT_BLK_PERIC1_UID_PERIC1_TOP1_IPCLKPORT_IPCLK_5			0x2088
#define CLK_CON_GAT_GOUT_BLK_PERIC1_UID_PERIC1_TOP1_IPCLKPORT_IPCLK_6			0x208c
#define CLK_CON_GAT_GOUT_BLK_PERIC1_UID_PERIC1_TOP1_IPCLKPORT_IPCLK_7			0x2090
#define CLK_CON_GAT_GOUT_BLK_PERIC1_UID_PERIC1_TOP1_IPCLKPORT_IPCLK_9			0x2098
#define CLK_CON_GAT_GOUT_BLK_PERIC1_UID_PERIC1_TOP1_IPCLKPORT_PCLK_0			0x209c
#define CLK_CON_GAT_GOUT_BLK_PERIC1_UID_PERIC1_TOP1_IPCLKPORT_PCLK_1			0x20a0
#define CLK_CON_GAT_GOUT_BLK_PERIC1_UID_PERIC1_TOP1_IPCLKPORT_PCLK_10			0x20a4
#define CLK_CON_GAT_GOUT_BLK_PERIC1_UID_PERIC1_TOP1_IPCLKPORT_PCLK_12			0x20ac
#define CLK_CON_GAT_GOUT_BLK_PERIC1_UID_PERIC1_TOP1_IPCLKPORT_PCLK_13			0x20b0
#define CLK_CON_GAT_GOUT_BLK_PERIC1_UID_PERIC1_TOP1_IPCLKPORT_PCLK_14			0x20b4
#define CLK_CON_GAT_GOUT_BLK_PERIC1_UID_PERIC1_TOP1_IPCLKPORT_PCLK_15			0x20b8
#define CLK_CON_GAT_GOUT_BLK_PERIC1_UID_PERIC1_TOP1_IPCLKPORT_PCLK_2			0x20bc
#define CLK_CON_GAT_GOUT_BLK_PERIC1_UID_PERIC1_TOP1_IPCLKPORT_PCLK_3			0x20c0
#define CLK_CON_GAT_GOUT_BLK_PERIC1_UID_PERIC1_TOP1_IPCLKPORT_PCLK_4			0x20c4
#define CLK_CON_GAT_GOUT_BLK_PERIC1_UID_PERIC1_TOP1_IPCLKPORT_PCLK_5			0x20c8
#define CLK_CON_GAT_GOUT_BLK_PERIC1_UID_PERIC1_TOP1_IPCLKPORT_PCLK_6			0x20cc
#define CLK_CON_GAT_GOUT_BLK_PERIC1_UID_PERIC1_TOP1_IPCLKPORT_PCLK_7			0x20d0
#define CLK_CON_GAT_GOUT_BLK_PERIC1_UID_PERIC1_TOP1_IPCLKPORT_PCLK_9			0x20d8
#define CLK_CON_GAT_GOUT_BLK_PERIC1_UID_RSTNSYNC_CLK_PERIC1_BUSP_IPCLKPORT_CLK		0x20dc
#define CLK_CON_GAT_GOUT_BLK_PERIC1_UID_RSTNSYNC_CLK_PERIC1_OSCCLK_IPCLKPORT_CLK	0x20e0
#define CLK_CON_GAT_GOUT_BLK_PERIC1_UID_RSTNSYNC_CLK_PERIC1_USI06_USI_IPCLKPORT_CLK	0x20e4
#define CLK_CON_GAT_GOUT_BLK_PERIC1_UID_RSTNSYNC_CLK_PERIC1_USI07_USI_IPCLKPORT_CLK	0x20e8
#define CLK_CON_GAT_GOUT_BLK_PERIC1_UID_RSTNSYNC_CLK_PERIC1_USI08_USI_IPCLKPORT_CLK	0x20ec
#define CLK_CON_GAT_GOUT_BLK_PERIC1_UID_RSTNSYNC_CLK_PERIC1_USI09_USI_IPCLKPORT_CLK	0x20f0
#define CLK_CON_GAT_GOUT_BLK_PERIC1_UID_RSTNSYNC_CLK_PERIC1_USI10_USI_IPCLKPORT_CLK	0x20f4
#define CLK_CON_GAT_GOUT_BLK_PERIC1_UID_RSTNSYNC_CLK_PERIC1_USI11_USI_IPCLKPORT_CLK	0x20f8
#define CLK_CON_GAT_GOUT_BLK_PERIC1_UID_RSTNSYNC_CLK_PERIC1_USI16_USI_IPCLKPORT_CLK	0x20fc
#define CLK_CON_GAT_GOUT_BLK_PERIC1_UID_RSTNSYNC_CLK_PERIC1_USI17_USI_IPCLKPORT_CLK	0x2100
#define CLK_CON_GAT_GOUT_BLK_PERIC1_UID_RSTNSYNC_CLK_PERIC1_USI_I2C_IPCLKPORT_CLK	0x2104
#define CLK_CON_GAT_GOUT_BLK_PERIC1_UID_SYSREG_PERIC1_IPCLKPORT_PCLK			0x2108
#define CLK_CON_GAT_GOUT_BLK_PERIC1_UID_USI16_I3C_IPCLKPORT_I_PCLK			0x210c
#define CLK_CON_GAT_GOUT_BLK_PERIC1_UID_USI16_I3C_IPCLKPORT_I_SCLK			0x2110
#define CLK_CON_GAT_GOUT_BLK_PERIC1_UID_USI17_I3C_IPCLKPORT_I_PCLK			0x2114
#define CLK_CON_GAT_GOUT_BLK_PERIC1_UID_USI17_I3C_IPCLKPORT_I_SCLK			0x2118
#define CLK_CON_GAT_GOUT_BLK_PERIC1_UID_XIU_P_PERIC1_IPCLKPORT_ACLK			0x211c
#define DMYQCH_CON_USI16_I3C_QCH_S							0x3008
#define DMYQCH_CON_USI17_I3C_QCH_S							0x300c
#define QCH_CON_D_TZPC_PERIC1_QCH							0x3018
#define QCH_CON_GPIO_PERIC1_QCH								0x301c
#define QCH_CON_LHM_AXI_P_CSISPERIC1_QCH						0x3020
#define QCH_CON_LHM_AXI_P_PERIC1_QCH							0x3024
#define QCH_CON_PERIC1_CMU_PERIC1_QCH							0x3028
#define QCH_CON_PERIC1_TOP0_QCH_UART_BT							0x302c
#define QCH_CON_PERIC1_TOP0_QCH_USI06_I2C						0x3030
#define QCH_CON_PERIC1_TOP0_QCH_USI06_USI						0x3034
#define QCH_CON_PERIC1_TOP0_QCH_USI07_I2C						0x3038
#define QCH_CON_PERIC1_TOP0_QCH_USI07_USI						0x303c
#define QCH_CON_PERIC1_TOP0_QCH_USI08_I2C						0x3040
#define QCH_CON_PERIC1_TOP0_QCH_USI08_USI						0x3044
#define QCH_CON_PERIC1_TOP1_QCH_USI09_I2C						0x3048
#define QCH_CON_PERIC1_TOP1_QCH_USI09_USI						0x304c
#define QCH_CON_PERIC1_TOP1_QCH_USI10_I2C						0x3050
#define QCH_CON_PERIC1_TOP1_QCH_USI10_USI						0x3054
#define QCH_CON_PERIC1_TOP1_QCH_USI11_I2C						0x3058
#define QCH_CON_PERIC1_TOP1_QCH_USI11_USI						0x305c
#define QCH_CON_PERIC1_TOP1_QCH_USI12_I2C						0x3060
#define QCH_CON_PERIC1_TOP1_QCH_USI12_USI						0x3064
#define QCH_CON_PERIC1_TOP1_QCH_USI16_I2C						0x3068
#define QCH_CON_PERIC1_TOP1_QCH_USI16_USI						0x3070
#define QCH_CON_PERIC1_TOP1_QCH_USI17_I2C						0x3074
#define QCH_CON_PERIC1_TOP1_QCH_USI17_USI						0x307c
#define QCH_CON_PERIC1_TOP1_QCH_USI18_I2C						0x3080
#define QCH_CON_PERIC1_TOP1_QCH_USI18_USI						0x3084
#define QCH_CON_SYSREG_PERIC1_QCH							0x3088
#define QCH_CON_USI16_I3C_QCH_P								0x308c
#define QCH_CON_USI17_I3C_QCH_P								0x3090

static const unsigned long peric1_clk_regs[] __initconst = {
	PLL_CON0_MUX_CLKCMU_PERIC1_BUS_USER,
	PLL_CON1_MUX_CLKCMU_PERIC1_BUS_USER,
	PLL_CON0_MUX_CLKCMU_PERIC1_UART_BT_USER,
	PLL_CON1_MUX_CLKCMU_PERIC1_UART_BT_USER,
	PLL_CON0_MUX_CLKCMU_PERIC1_USI06_USI_USER,
	PLL_CON1_MUX_CLKCMU_PERIC1_USI06_USI_USER,
	PLL_CON0_MUX_CLKCMU_PERIC1_USI07_USI_USER,
	PLL_CON1_MUX_CLKCMU_PERIC1_USI07_USI_USER,
	PLL_CON0_MUX_CLKCMU_PERIC1_USI08_USI_USER,
	PLL_CON1_MUX_CLKCMU_PERIC1_USI08_USI_USER,
	PLL_CON0_MUX_CLKCMU_PERIC1_USI09_USI_USER,
	PLL_CON1_MUX_CLKCMU_PERIC1_USI09_USI_USER,
	PLL_CON0_MUX_CLKCMU_PERIC1_USI10_USI_USER,
	PLL_CON1_MUX_CLKCMU_PERIC1_USI10_USI_USER,
	PLL_CON0_MUX_CLKCMU_PERIC1_USI11_USI_USER,
	PLL_CON1_MUX_CLKCMU_PERIC1_USI11_USI_USER,
	PLL_CON0_MUX_CLKCMU_PERIC1_USI12_USI_USER,
	PLL_CON1_MUX_CLKCMU_PERIC1_USI12_USI_USER,
	PLL_CON0_MUX_CLKCMU_PERIC1_USI16_USI_USER,
	PLL_CON1_MUX_CLKCMU_PERIC1_USI16_USI_USER,
	PLL_CON0_MUX_CLKCMU_PERIC1_USI17_USI_USER,
	PLL_CON1_MUX_CLKCMU_PERIC1_USI17_USI_USER,
	PLL_CON0_MUX_CLKCMU_PERIC1_USI18_USI_USER,
	PLL_CON1_MUX_CLKCMU_PERIC1_USI18_USI_USER,
	PLL_CON0_MUX_CLKCMU_PERIC1_USI_I2C_USER,
	PLL_CON1_MUX_CLKCMU_PERIC1_USI_I2C_USER,
	PERIC1_CMU_PERIC1_CONTROLLER_OPTION,
	CLKOUT_CON_BLK_PERIC1_CMU_PERIC1_CLKOUT0,
	CLKOUT_CON_BLK_PERIC1_CMU_PERIC1_CLKOUT1,
	CLK_CON_DIV_DIV_CLK_PERIC1_UART_BT,
	CLK_CON_DIV_DIV_CLK_PERIC1_USI06_USI,
	CLK_CON_DIV_DIV_CLK_PERIC1_USI07_USI,
	CLK_CON_DIV_DIV_CLK_PERIC1_USI08_USI,
	CLK_CON_DIV_DIV_CLK_PERIC1_USI09_USI,
	CLK_CON_DIV_DIV_CLK_PERIC1_USI10_USI,
	CLK_CON_DIV_DIV_CLK_PERIC1_USI11_USI,
	CLK_CON_DIV_DIV_CLK_PERIC1_USI12_USI,
	CLK_CON_DIV_DIV_CLK_PERIC1_USI16_USI,
	CLK_CON_DIV_DIV_CLK_PERIC1_USI17_USI,
	CLK_CON_DIV_DIV_CLK_PERIC1_USI18_USI,
	CLK_CON_DIV_DIV_CLK_PERIC1_USI_I2C,
	CLK_CON_GAT_CLK_BLK_PERIC1_UID_PERIC1_CMU_PERIC1_IPCLKPORT_PCLK,
	CLK_CON_GAT_CLK_BLK_PERIC1_UID_RSTNSYNC_CLK_PERIC1_UART_BT_IPCLKPORT_CLK,
	CLK_CON_GAT_CLK_BLK_PERIC1_UID_RSTNSYNC_CLK_PERIC1_USI12_USI_IPCLKPORT_CLK,
	CLK_CON_GAT_CLK_BLK_PERIC1_UID_RSTNSYNC_CLK_PERIC1_USI18_USI_IPCLKPORT_CLK,
	CLK_CON_GAT_GOUT_BLK_PERIC1_UID_D_TZPC_PERIC1_IPCLKPORT_PCLK,
	CLK_CON_GAT_GOUT_BLK_PERIC1_UID_GPIO_PERIC1_IPCLKPORT_PCLK,
	CLK_CON_GAT_GOUT_BLK_PERIC1_UID_LHM_AXI_P_CSISPERIC1_IPCLKPORT_I_CLK,
	CLK_CON_GAT_GOUT_BLK_PERIC1_UID_LHM_AXI_P_PERIC1_IPCLKPORT_I_CLK,
	CLK_CON_GAT_GOUT_BLK_PERIC1_UID_PERIC1_TOP0_IPCLKPORT_IPCLK_10,
	CLK_CON_GAT_GOUT_BLK_PERIC1_UID_PERIC1_TOP0_IPCLKPORT_IPCLK_11,
	CLK_CON_GAT_GOUT_BLK_PERIC1_UID_PERIC1_TOP0_IPCLKPORT_IPCLK_12,
	CLK_CON_GAT_GOUT_BLK_PERIC1_UID_PERIC1_TOP0_IPCLKPORT_IPCLK_13,
	CLK_CON_GAT_GOUT_BLK_PERIC1_UID_PERIC1_TOP0_IPCLKPORT_IPCLK_14,
	CLK_CON_GAT_GOUT_BLK_PERIC1_UID_PERIC1_TOP0_IPCLKPORT_IPCLK_15,
	CLK_CON_GAT_GOUT_BLK_PERIC1_UID_PERIC1_TOP0_IPCLKPORT_IPCLK_4,
	CLK_CON_GAT_GOUT_BLK_PERIC1_UID_PERIC1_TOP0_IPCLKPORT_PCLK_10,
	CLK_CON_GAT_GOUT_BLK_PERIC1_UID_PERIC1_TOP0_IPCLKPORT_PCLK_11,
	CLK_CON_GAT_GOUT_BLK_PERIC1_UID_PERIC1_TOP0_IPCLKPORT_PCLK_12,
	CLK_CON_GAT_GOUT_BLK_PERIC1_UID_PERIC1_TOP0_IPCLKPORT_PCLK_13,
	CLK_CON_GAT_GOUT_BLK_PERIC1_UID_PERIC1_TOP0_IPCLKPORT_PCLK_14,
	CLK_CON_GAT_GOUT_BLK_PERIC1_UID_PERIC1_TOP0_IPCLKPORT_PCLK_15,
	CLK_CON_GAT_GOUT_BLK_PERIC1_UID_PERIC1_TOP0_IPCLKPORT_PCLK_4,
	CLK_CON_GAT_GOUT_BLK_PERIC1_UID_PERIC1_TOP1_IPCLKPORT_IPCLK_0,
	CLK_CON_GAT_GOUT_BLK_PERIC1_UID_PERIC1_TOP1_IPCLKPORT_IPCLK_1,
	CLK_CON_GAT_GOUT_BLK_PERIC1_UID_PERIC1_TOP1_IPCLKPORT_IPCLK_10,
	CLK_CON_GAT_GOUT_BLK_PERIC1_UID_PERIC1_TOP1_IPCLKPORT_IPCLK_12,
	CLK_CON_GAT_GOUT_BLK_PERIC1_UID_PERIC1_TOP1_IPCLKPORT_IPCLK_13,
	CLK_CON_GAT_GOUT_BLK_PERIC1_UID_PERIC1_TOP1_IPCLKPORT_IPCLK_14,
	CLK_CON_GAT_GOUT_BLK_PERIC1_UID_PERIC1_TOP1_IPCLKPORT_IPCLK_15,
	CLK_CON_GAT_GOUT_BLK_PERIC1_UID_PERIC1_TOP1_IPCLKPORT_IPCLK_2,
	CLK_CON_GAT_GOUT_BLK_PERIC1_UID_PERIC1_TOP1_IPCLKPORT_IPCLK_3,
	CLK_CON_GAT_GOUT_BLK_PERIC1_UID_PERIC1_TOP1_IPCLKPORT_IPCLK_4,
	CLK_CON_GAT_GOUT_BLK_PERIC1_UID_PERIC1_TOP1_IPCLKPORT_IPCLK_5,
	CLK_CON_GAT_GOUT_BLK_PERIC1_UID_PERIC1_TOP1_IPCLKPORT_IPCLK_6,
	CLK_CON_GAT_GOUT_BLK_PERIC1_UID_PERIC1_TOP1_IPCLKPORT_IPCLK_7,
	CLK_CON_GAT_GOUT_BLK_PERIC1_UID_PERIC1_TOP1_IPCLKPORT_IPCLK_9,
	CLK_CON_GAT_GOUT_BLK_PERIC1_UID_PERIC1_TOP1_IPCLKPORT_PCLK_0,
	CLK_CON_GAT_GOUT_BLK_PERIC1_UID_PERIC1_TOP1_IPCLKPORT_PCLK_1,
	CLK_CON_GAT_GOUT_BLK_PERIC1_UID_PERIC1_TOP1_IPCLKPORT_PCLK_10,
	CLK_CON_GAT_GOUT_BLK_PERIC1_UID_PERIC1_TOP1_IPCLKPORT_PCLK_12,
	CLK_CON_GAT_GOUT_BLK_PERIC1_UID_PERIC1_TOP1_IPCLKPORT_PCLK_13,
	CLK_CON_GAT_GOUT_BLK_PERIC1_UID_PERIC1_TOP1_IPCLKPORT_PCLK_14,
	CLK_CON_GAT_GOUT_BLK_PERIC1_UID_PERIC1_TOP1_IPCLKPORT_PCLK_15,
	CLK_CON_GAT_GOUT_BLK_PERIC1_UID_PERIC1_TOP1_IPCLKPORT_PCLK_2,
	CLK_CON_GAT_GOUT_BLK_PERIC1_UID_PERIC1_TOP1_IPCLKPORT_PCLK_3,
	CLK_CON_GAT_GOUT_BLK_PERIC1_UID_PERIC1_TOP1_IPCLKPORT_PCLK_4,
	CLK_CON_GAT_GOUT_BLK_PERIC1_UID_PERIC1_TOP1_IPCLKPORT_PCLK_5,
	CLK_CON_GAT_GOUT_BLK_PERIC1_UID_PERIC1_TOP1_IPCLKPORT_PCLK_6,
	CLK_CON_GAT_GOUT_BLK_PERIC1_UID_PERIC1_TOP1_IPCLKPORT_PCLK_7,
	CLK_CON_GAT_GOUT_BLK_PERIC1_UID_PERIC1_TOP1_IPCLKPORT_PCLK_9,
	CLK_CON_GAT_GOUT_BLK_PERIC1_UID_RSTNSYNC_CLK_PERIC1_BUSP_IPCLKPORT_CLK,
	CLK_CON_GAT_GOUT_BLK_PERIC1_UID_RSTNSYNC_CLK_PERIC1_OSCCLK_IPCLKPORT_CLK,
	CLK_CON_GAT_GOUT_BLK_PERIC1_UID_RSTNSYNC_CLK_PERIC1_USI06_USI_IPCLKPORT_CLK,
	CLK_CON_GAT_GOUT_BLK_PERIC1_UID_RSTNSYNC_CLK_PERIC1_USI07_USI_IPCLKPORT_CLK,
	CLK_CON_GAT_GOUT_BLK_PERIC1_UID_RSTNSYNC_CLK_PERIC1_USI08_USI_IPCLKPORT_CLK,
	CLK_CON_GAT_GOUT_BLK_PERIC1_UID_RSTNSYNC_CLK_PERIC1_USI09_USI_IPCLKPORT_CLK,
	CLK_CON_GAT_GOUT_BLK_PERIC1_UID_RSTNSYNC_CLK_PERIC1_USI10_USI_IPCLKPORT_CLK,
	CLK_CON_GAT_GOUT_BLK_PERIC1_UID_RSTNSYNC_CLK_PERIC1_USI11_USI_IPCLKPORT_CLK,
	CLK_CON_GAT_GOUT_BLK_PERIC1_UID_RSTNSYNC_CLK_PERIC1_USI16_USI_IPCLKPORT_CLK,
	CLK_CON_GAT_GOUT_BLK_PERIC1_UID_RSTNSYNC_CLK_PERIC1_USI17_USI_IPCLKPORT_CLK,
	CLK_CON_GAT_GOUT_BLK_PERIC1_UID_RSTNSYNC_CLK_PERIC1_USI_I2C_IPCLKPORT_CLK,
	CLK_CON_GAT_GOUT_BLK_PERIC1_UID_SYSREG_PERIC1_IPCLKPORT_PCLK,
	CLK_CON_GAT_GOUT_BLK_PERIC1_UID_USI16_I3C_IPCLKPORT_I_PCLK,
	CLK_CON_GAT_GOUT_BLK_PERIC1_UID_USI16_I3C_IPCLKPORT_I_SCLK,
	CLK_CON_GAT_GOUT_BLK_PERIC1_UID_USI17_I3C_IPCLKPORT_I_PCLK,
	CLK_CON_GAT_GOUT_BLK_PERIC1_UID_USI17_I3C_IPCLKPORT_I_SCLK,
	CLK_CON_GAT_GOUT_BLK_PERIC1_UID_XIU_P_PERIC1_IPCLKPORT_ACLK,
	DMYQCH_CON_USI16_I3C_QCH_S,
	DMYQCH_CON_USI17_I3C_QCH_S,
	QCH_CON_D_TZPC_PERIC1_QCH,
	QCH_CON_GPIO_PERIC1_QCH,
	QCH_CON_LHM_AXI_P_CSISPERIC1_QCH,
	QCH_CON_LHM_AXI_P_PERIC1_QCH,
	QCH_CON_PERIC1_CMU_PERIC1_QCH,
	QCH_CON_PERIC1_TOP0_QCH_UART_BT,
	QCH_CON_PERIC1_TOP0_QCH_USI06_I2C,
	QCH_CON_PERIC1_TOP0_QCH_USI06_USI,
	QCH_CON_PERIC1_TOP0_QCH_USI07_I2C,
	QCH_CON_PERIC1_TOP0_QCH_USI07_USI,
	QCH_CON_PERIC1_TOP0_QCH_USI08_I2C,
	QCH_CON_PERIC1_TOP0_QCH_USI08_USI,
	QCH_CON_PERIC1_TOP1_QCH_USI09_I2C,
	QCH_CON_PERIC1_TOP1_QCH_USI09_USI,
	QCH_CON_PERIC1_TOP1_QCH_USI10_I2C,
	QCH_CON_PERIC1_TOP1_QCH_USI10_USI,
	QCH_CON_PERIC1_TOP1_QCH_USI11_I2C,
	QCH_CON_PERIC1_TOP1_QCH_USI11_USI,
	QCH_CON_PERIC1_TOP1_QCH_USI12_I2C,
	QCH_CON_PERIC1_TOP1_QCH_USI12_USI,
	QCH_CON_PERIC1_TOP1_QCH_USI16_I2C,
	QCH_CON_PERIC1_TOP1_QCH_USI16_USI,
	QCH_CON_PERIC1_TOP1_QCH_USI17_I2C,
	QCH_CON_PERIC1_TOP1_QCH_USI17_USI,
	QCH_CON_PERIC1_TOP1_QCH_USI18_I2C,
	QCH_CON_PERIC1_TOP1_QCH_USI18_USI,
	QCH_CON_SYSREG_PERIC1_QCH,
	QCH_CON_USI16_I3C_QCH_P,
	QCH_CON_USI17_I3C_QCH_P,
};

/* Parent clock list for CMU_PERIC1 muxes */
PNAME(mout_peric1_bus_user_p)  = { "oscclk", "dout_cmu_peric1_bus" };
PNAME(mout_peric1_nonbususer_p) = { "oscclk", "dout_cmu_peric1_ip" };

static const struct samsung_mux_clock peric1_mux_clks[] __initconst = {
	MUX(CLK_MOUT_PERIC1_BUS_USER, "mout_peric1_bus_user",
	    mout_peric1_bus_user_p, PLL_CON0_MUX_CLKCMU_PERIC1_BUS_USER,
	    4, 1),
	nMUX(CLK_MOUT_PERIC1_UART_BT_USER, "mout_peric1_uart_bt_user",
	     mout_peric1_nonbususer_p, PLL_CON0_MUX_CLKCMU_PERIC1_UART_BT_USER,
	     4, 1),
	nMUX(CLK_MOUT_PERIC1_USI06_USI_USER, "mout_peric1_usi06_usi_user",
	     mout_peric1_nonbususer_p, PLL_CON0_MUX_CLKCMU_PERIC1_USI06_USI_USER,
	     4, 1),
	nMUX(CLK_MOUT_PERIC1_USI07_USI_USER, "mout_peric1_usi07_usi_user",
	     mout_peric1_nonbususer_p, PLL_CON0_MUX_CLKCMU_PERIC1_USI07_USI_USER,
	     4, 1),
	nMUX(CLK_MOUT_PERIC1_USI08_USI_USER, "mout_peric1_usi08_usi_user",
	     mout_peric1_nonbususer_p, PLL_CON0_MUX_CLKCMU_PERIC1_USI08_USI_USER,
	     4, 1),
	nMUX(CLK_MOUT_PERIC1_USI09_USI_USER, "mout_peric1_usi09_usi_user",
	     mout_peric1_nonbususer_p, PLL_CON0_MUX_CLKCMU_PERIC1_USI09_USI_USER,
	     4, 1),
	nMUX(CLK_MOUT_PERIC1_USI10_USI_USER, "mout_peric1_usi10_usi_user",
	     mout_peric1_nonbususer_p, PLL_CON0_MUX_CLKCMU_PERIC1_USI10_USI_USER,
	     4, 1),
	nMUX(CLK_MOUT_PERIC1_USI11_USI_USER, "mout_peric1_usi11_usi_user",
	     mout_peric1_nonbususer_p, PLL_CON0_MUX_CLKCMU_PERIC1_USI11_USI_USER,
	     4, 1),
	nMUX(CLK_MOUT_PERIC1_USI12_USI_USER, "mout_peric1_usi12_usi_user",
	     mout_peric1_nonbususer_p, PLL_CON0_MUX_CLKCMU_PERIC1_USI12_USI_USER,
	     4, 1),
	nMUX(CLK_MOUT_PERIC1_USI18_USI_USER, "mout_peric1_usi18_usi_user",
	     mout_peric1_nonbususer_p, PLL_CON0_MUX_CLKCMU_PERIC1_USI18_USI_USER,
	     4, 1),
	nMUX(CLK_MOUT_PERIC1_USI16_USI_USER, "mout_peric1_usi16_usi_user",
	     mout_peric1_nonbususer_p, PLL_CON0_MUX_CLKCMU_PERIC1_USI16_USI_USER,
	     4, 1),
	nMUX(CLK_MOUT_PERIC1_USI17_USI_USER, "mout_peric1_usi17_usi_user",
	     mout_peric1_nonbususer_p, PLL_CON0_MUX_CLKCMU_PERIC1_USI17_USI_USER,
	     4, 1),
	MUX(CLK_MOUT_PERIC1_USI_I2C_USER, "mout_peric1_usi_i2c_user",
	    mout_peric1_nonbususer_p, PLL_CON0_MUX_CLKCMU_PERIC1_USI_I2C_USER,
	    4, 1),
};

static const struct samsung_div_clock peric1_div_clks[] __initconst = {
	DIV(CLK_DOUT_PERIC1_UART_BT, "dout_peric1_uart_bt",
	    "mout_peric1_uart_bt_user",
	    CLK_CON_DIV_DIV_CLK_PERIC1_UART_BT,
	    0, 4),
	DIV_F(CLK_DOUT_PERIC1_USI06_USI, "dout_peric1_usi06_usi",
	      "mout_peric1_usi06_usi_user",
	      CLK_CON_DIV_DIV_CLK_PERIC1_USI06_USI, 0, 4,
	      CLK_SET_RATE_PARENT, 0),
	DIV_F(CLK_DOUT_PERIC1_USI07_USI, "dout_peric1_usi07_usi",
	      "mout_peric1_usi07_usi_user",
	      CLK_CON_DIV_DIV_CLK_PERIC1_USI07_USI, 0, 4,
	      CLK_SET_RATE_PARENT, 0),
	DIV_F(CLK_DOUT_PERIC1_USI08_USI, "dout_peric1_usi08_usi",
	      "mout_peric1_usi08_usi_user",
	      CLK_CON_DIV_DIV_CLK_PERIC1_USI08_USI, 0, 4,
	      CLK_SET_RATE_PARENT, 0),
	DIV_F(CLK_DOUT_PERIC1_USI18_USI, "dout_peric1_usi18_usi",
	      "mout_peric1_usi18_usi_user",
	      CLK_CON_DIV_DIV_CLK_PERIC1_USI18_USI, 0, 4,
	      CLK_SET_RATE_PARENT, 0),
	DIV_F(CLK_DOUT_PERIC1_USI12_USI, "dout_peric1_usi12_usi",
	      "mout_peric1_usi12_usi_user",
	      CLK_CON_DIV_DIV_CLK_PERIC1_USI12_USI, 0, 4,
	      CLK_SET_RATE_PARENT, 0),
	DIV_F(CLK_DOUT_PERIC1_USI09_USI, "dout_peric1_usi09_usi",
	      "mout_peric1_usi09_usi_user",
	      CLK_CON_DIV_DIV_CLK_PERIC1_USI09_USI, 0, 4,
	      CLK_SET_RATE_PARENT, 0),
	DIV_F(CLK_DOUT_PERIC1_USI10_USI, "dout_peric1_usi10_usi",
	      "mout_peric1_usi10_usi_user",
	      CLK_CON_DIV_DIV_CLK_PERIC1_USI10_USI, 0, 4,
	      CLK_SET_RATE_PARENT, 0),
	DIV_F(CLK_DOUT_PERIC1_USI11_USI, "dout_peric1_usi11_usi",
	      "mout_peric1_usi11_usi_user",
	      CLK_CON_DIV_DIV_CLK_PERIC1_USI11_USI, 0, 4,
	      CLK_SET_RATE_PARENT, 0),
	DIV_F(CLK_DOUT_PERIC1_USI16_USI, "dout_peric1_usi16_usi",
	      "mout_peric1_usi16_usi_user",
	      CLK_CON_DIV_DIV_CLK_PERIC1_USI16_USI, 0, 4,
	      CLK_SET_RATE_PARENT, 0),
	DIV_F(CLK_DOUT_PERIC1_USI17_USI, "dout_peric1_usi17_usi",
	      "mout_peric1_usi17_usi_user",
	      CLK_CON_DIV_DIV_CLK_PERIC1_USI17_USI, 0, 4,
	      CLK_SET_RATE_PARENT, 0),
	DIV(CLK_DOUT_PERIC1_USI_I2C, "dout_peric1_usi_i2c",
	    "mout_peric1_usi_i2c_user",
	    CLK_CON_DIV_DIV_CLK_PERIC1_USI_I2C,
	    0, 4),
};

static const struct samsung_gate_clock peric1_gate_clks[] __initconst = {
	GATE(CLK_GOUT_PERIC1_CMU_PCLK, "gout_peric1_cmu_pclk",
	     "mout_peric1_bus_user",
	     CLK_CON_GAT_CLK_BLK_PERIC1_UID_PERIC1_CMU_PERIC1_IPCLKPORT_PCLK,
	     21, 0, 0),
	GATE(CLK_GOUT_PERIC1_UART_BT_CLK, "gout_peric1_uart_bt_clk",
	     "dout_peric1_uart_bt",
	     CLK_CON_GAT_CLK_BLK_PERIC1_UID_RSTNSYNC_CLK_PERIC1_UART_BT_IPCLKPORT_CLK,
	     21, 0, 0),
	GATE(CLK_GOUT_PERIC1_USI12_USI_CLK, "gout_peric1_usi12_usi_clk",
	     "dout_peric1_usi12_usi",
	     CLK_CON_GAT_CLK_BLK_PERIC1_UID_RSTNSYNC_CLK_PERIC1_USI12_USI_IPCLKPORT_CLK,
	     21, 0, 0),
	GATE(CLK_GOUT_PERIC1_USI18_USI_CLK, "gout_peric1_usi18_usi_clk",
	     "dout_peric1_usi18_usi",
	     CLK_CON_GAT_CLK_BLK_PERIC1_UID_RSTNSYNC_CLK_PERIC1_USI18_USI_IPCLKPORT_CLK,
	     21, 0, 0),
	GATE(CLK_GOUT_PERIC1_D_TZPC_PCLK, "gout_peric1_d_tzpc_pclk",
	     "dout_peric1_bus_user",
	     CLK_CON_GAT_GOUT_BLK_PERIC1_UID_D_TZPC_PERIC1_IPCLKPORT_PCLK,
	     21, 0, 0),
	GATE(CLK_GOUT_PERIC1_GPIO_PCLK, "gout_peric1_gpio_pclk",
	     "mout_peric1_bus_user",
	     CLK_CON_GAT_GOUT_BLK_PERIC1_UID_GPIO_PERIC1_IPCLKPORT_PCLK,
	     21, 0, 0),
	GATE(CLK_GOUT_PERIC1_LHM_AXI_P_CSIS_CLK, "gout_peric1_lhm_axi_p_csis_clk",
	     "mout_peric1_bus_user",
	     CLK_CON_GAT_GOUT_BLK_PERIC1_UID_LHM_AXI_P_CSISPERIC1_IPCLKPORT_I_CLK,
	     21, 0, 0),
	GATE(CLK_GOUT_PERIC1_LHM_AXI_P_CLK, "gout_peric1_lhm_axi_p_clk",
	     "mout_peric1_bus_user",
	     CLK_CON_GAT_GOUT_BLK_PERIC1_UID_LHM_AXI_P_PERIC1_IPCLKPORT_I_CLK,
	     21, 0, 0),
	GATE(CLK_GOUT_PERIC1_TOP0_IPCLK_10, "gout_peric1_top0_ipclk_10",
	     "dout_peric1_usi06_usi",
	     CLK_CON_GAT_GOUT_BLK_PERIC1_UID_PERIC1_TOP0_IPCLKPORT_IPCLK_10,
	     21, 0, 0),
	GATE(CLK_GOUT_PERIC1_TOP0_IPCLK_11, "gout_peric1_top0_ipclk_11",
	     "dout_peric1_usi_i2c",
	     CLK_CON_GAT_GOUT_BLK_PERIC1_UID_PERIC1_TOP0_IPCLKPORT_IPCLK_11,
	     21, 0, 0),
	GATE(CLK_GOUT_PERIC1_TOP0_IPCLK_12, "gout_peric1_top0_ipclk_12",
	     "dout_peric1_usi07_usi",
	     CLK_CON_GAT_GOUT_BLK_PERIC1_UID_PERIC1_TOP0_IPCLKPORT_IPCLK_12,
	     21, 0, 0),
	GATE(CLK_GOUT_PERIC1_TOP0_IPCLK_13, "gout_peric1_top0_ipclk_13",
	     "dout_peric1_usi_i2c",
	     CLK_CON_GAT_GOUT_BLK_PERIC1_UID_PERIC1_TOP0_IPCLKPORT_IPCLK_13,
	     21, 0, 0),
	GATE(CLK_GOUT_PERIC1_TOP0_IPCLK_14, "gout_peric1_top0_ipclk_14",
	     "dout_peric1_usi08_usi",
	     CLK_CON_GAT_GOUT_BLK_PERIC1_UID_PERIC1_TOP0_IPCLKPORT_IPCLK_14,
	     21, 0, 0),
	GATE(CLK_GOUT_PERIC1_TOP0_IPCLK_15, "gout_peric1_top0_ipclk_15",
	     "dout_peric1_usi_i2c",
	     CLK_CON_GAT_GOUT_BLK_PERIC1_UID_PERIC1_TOP0_IPCLKPORT_IPCLK_15,
	     21, 0, 0),
	GATE(CLK_GOUT_PERIC1_TOP0_IPCLK_4, "gout_peric1_top0_ipclk_4",
	     "dout_peric1_uart_bt",
	     CLK_CON_GAT_GOUT_BLK_PERIC1_UID_PERIC1_TOP0_IPCLKPORT_IPCLK_4,
	     21, 0, 0),
	GATE(CLK_GOUT_PERIC1_TOP0_PCLK_10, "gout_peric1_top0_pclk_10",
	     "mout_peric1_bus_user",
	     CLK_CON_GAT_GOUT_BLK_PERIC1_UID_PERIC1_TOP0_IPCLKPORT_PCLK_10,
	     21, 0, 0),
	GATE(CLK_GOUT_PERIC1_TOP0_PCLK_11, "gout_peric1_top0_pclk_11",
	     "mout_peric1_bus_user",
	     CLK_CON_GAT_GOUT_BLK_PERIC1_UID_PERIC1_TOP0_IPCLKPORT_PCLK_11,
	     21, 0, 0),
	GATE(CLK_GOUT_PERIC1_TOP0_PCLK_12, "gout_peric1_top0_pclk_12",
	     "mout_peric1_bus_user",
	     CLK_CON_GAT_GOUT_BLK_PERIC1_UID_PERIC1_TOP0_IPCLKPORT_PCLK_12,
	     21, 0, 0),
	GATE(CLK_GOUT_PERIC1_TOP0_PCLK_13, "gout_peric1_top0_pclk_13",
	     "mout_peric1_bus_user",
	     CLK_CON_GAT_GOUT_BLK_PERIC1_UID_PERIC1_TOP0_IPCLKPORT_PCLK_13,
	     21, 0, 0),
	GATE(CLK_GOUT_PERIC1_TOP0_PCLK_14, "gout_peric1_top0_pclk_14",
	     "mout_peric1_bus_user",
	     CLK_CON_GAT_GOUT_BLK_PERIC1_UID_PERIC1_TOP0_IPCLKPORT_PCLK_14,
	     21, 0, 0),
	GATE(CLK_GOUT_PERIC1_TOP0_PCLK_15, "gout_peric1_top0_pclk_15",
	     "mout_peric1_bus_user",
	     CLK_CON_GAT_GOUT_BLK_PERIC1_UID_PERIC1_TOP0_IPCLKPORT_PCLK_15,
	     21, 0, 0),
	GATE(CLK_GOUT_PERIC1_TOP0_PCLK_4, "gout_peric1_top0_pclk_4",
	     "mout_peric1_bus_user",
	     CLK_CON_GAT_GOUT_BLK_PERIC1_UID_PERIC1_TOP0_IPCLKPORT_PCLK_4,
	     21, 0, 0),
	GATE(CLK_GOUT_PERIC1_TOP1_IPCLK_0, "gout_peric1_top1_ipclk_0",
	     "dout_peric1_usi09_usi",
	     CLK_CON_GAT_GOUT_BLK_PERIC1_UID_PERIC1_TOP1_IPCLKPORT_IPCLK_0,
	     21, 0, 0),
	GATE(CLK_GOUT_PERIC1_TOP1_IPCLK_1, "gout_peric1_top1_ipclk_1",
	     "dout_peric1_usi_i2c",
	     CLK_CON_GAT_GOUT_BLK_PERIC1_UID_PERIC1_TOP1_IPCLKPORT_IPCLK_1,
	     21, 0, 0),
	GATE(CLK_GOUT_PERIC1_TOP1_IPCLK_10, "gout_peric1_top1_ipclk_10",
	     "dout_peric1_usi_i2c",
	     CLK_CON_GAT_GOUT_BLK_PERIC1_UID_PERIC1_TOP1_IPCLKPORT_IPCLK_10,
	     21, 0, 0),
	GATE(CLK_GOUT_PERIC1_TOP1_IPCLK_12, "gout_peric1_top1_ipclk_12",
	     "dout_peric1_usi12_usi",
	     CLK_CON_GAT_GOUT_BLK_PERIC1_UID_PERIC1_TOP1_IPCLKPORT_IPCLK_12,
	     21, 0, 0),
	GATE(CLK_GOUT_PERIC1_TOP1_IPCLK_13, "gout_peric1_top1_ipclk_13",
	     "dout_peric1_usi_i2c",
	     CLK_CON_GAT_GOUT_BLK_PERIC1_UID_PERIC1_TOP1_IPCLKPORT_IPCLK_13,
	     21, 0, 0),
	GATE(CLK_GOUT_PERIC1_TOP1_IPCLK_14, "gout_peric1_top1_ipclk_14",
	     "dout_peric1_usi18_usi",
	     CLK_CON_GAT_GOUT_BLK_PERIC1_UID_PERIC1_TOP1_IPCLKPORT_IPCLK_14,
	     21, 0, 0),
	GATE(CLK_GOUT_PERIC1_TOP1_IPCLK_15, "gout_peric1_top1_ipclk_15",
	     "dout_peric1_usi_i2c",
	     CLK_CON_GAT_GOUT_BLK_PERIC1_UID_PERIC1_TOP1_IPCLKPORT_IPCLK_15,
	     21, 0, 0),
	GATE(CLK_GOUT_PERIC1_TOP1_IPCLK_2, "gout_peric1_top1_ipclk_2",
	     "dout_peric1_usi10_usi",
	     CLK_CON_GAT_GOUT_BLK_PERIC1_UID_PERIC1_TOP1_IPCLKPORT_IPCLK_2,
	     21, 0, 0),
	GATE(CLK_GOUT_PERIC1_TOP1_IPCLK_3, "gout_peric1_top1_ipclk_3",
	     "dout_peric1_usi_i2c",
	     CLK_CON_GAT_GOUT_BLK_PERIC1_UID_PERIC1_TOP1_IPCLKPORT_IPCLK_3,
	     21, 0, 0),
	GATE(CLK_GOUT_PERIC1_TOP1_IPCLK_4, "gout_peric1_top1_ipclk_4",
	     "dout_peric1_usi11_usi",
	     CLK_CON_GAT_GOUT_BLK_PERIC1_UID_PERIC1_TOP1_IPCLKPORT_IPCLK_4,
	     21, 0, 0),
	GATE(CLK_GOUT_PERIC1_TOP1_IPCLK_5, "gout_peric1_top1_ipclk_5",
	     "dout_peric1_usi_i2c",
	     CLK_CON_GAT_GOUT_BLK_PERIC1_UID_PERIC1_TOP1_IPCLKPORT_IPCLK_5,
	     21, 0, 0),
	GATE(CLK_GOUT_PERIC1_TOP1_IPCLK_6, "gout_peric1_top1_ipclk_6",
	     "dout_peric1_usi16_usi",
	     CLK_CON_GAT_GOUT_BLK_PERIC1_UID_PERIC1_TOP1_IPCLKPORT_IPCLK_6,
	     21, 0, 0),
	GATE(CLK_GOUT_PERIC1_TOP1_IPCLK_7, "gout_peric1_top1_ipclk_7",
	     "dout_peric1_usi_i2c",
	     CLK_CON_GAT_GOUT_BLK_PERIC1_UID_PERIC1_TOP1_IPCLKPORT_IPCLK_7,
	     21, 0, 0),
	GATE(CLK_GOUT_PERIC1_TOP1_IPCLK_9, "gout_peric1_top1_ipclk_9",
	     "dout_peric1_usi17_usi",
	     CLK_CON_GAT_GOUT_BLK_PERIC1_UID_PERIC1_TOP1_IPCLKPORT_IPCLK_9,
	     21, 0, 0),
	GATE(CLK_GOUT_PERIC1_TOP1_PCLK_0, "gout_peric1_top1_pclk_0",
	     "mout_peric1_bus_user",
	     CLK_CON_GAT_GOUT_BLK_PERIC1_UID_PERIC1_TOP1_IPCLKPORT_PCLK_0,
	     21, 0, 0),
	GATE(CLK_GOUT_PERIC1_TOP1_PCLK_1, "gout_peric1_top1_pclk_1",
	     "mout_peric1_bus_user",
	     CLK_CON_GAT_GOUT_BLK_PERIC1_UID_PERIC1_TOP1_IPCLKPORT_PCLK_1,
	     21, 0, 0),
	GATE(CLK_GOUT_PERIC1_TOP1_PCLK_10, "gout_peric1_top1_pclk_10",
	     "dout_peric1_bus_user",
	     CLK_CON_GAT_GOUT_BLK_PERIC1_UID_PERIC1_TOP1_IPCLKPORT_PCLK_10,
	     21, 0, 0),
	GATE(CLK_GOUT_PERIC1_TOP1_PCLK_12, "gout_peric1_top1_pclk_12",
	     "dout_peric1_bus_user",
	     CLK_CON_GAT_GOUT_BLK_PERIC1_UID_PERIC1_TOP1_IPCLKPORT_PCLK_12,
	     21, 0, 0),
	GATE(CLK_GOUT_PERIC1_TOP1_PCLK_13, "gout_peric1_top1_pclk_13",
	     "mout_peric1_bus_user",
	     CLK_CON_GAT_GOUT_BLK_PERIC1_UID_PERIC1_TOP1_IPCLKPORT_PCLK_13,
	     21, 0, 0),
	GATE(CLK_GOUT_PERIC1_TOP1_PCLK_14, "gout_peric1_top1_pclk_14",
	     "mout_peric1_bus_user",
	     CLK_CON_GAT_GOUT_BLK_PERIC1_UID_PERIC1_TOP1_IPCLKPORT_PCLK_14,
	     21, 0, 0),
	GATE(CLK_GOUT_PERIC1_TOP1_PCLK_15, "gout_peric1_top1_pclk_15",
	     "mout_peric1_bus_user",
	     CLK_CON_GAT_GOUT_BLK_PERIC1_UID_PERIC1_TOP1_IPCLKPORT_PCLK_15,
	     21, 0, 0),
	GATE(CLK_GOUT_PERIC1_TOP1_PCLK_2, "gout_peric1_top1_pclk_2",
	     "mout_peric1_bus_user",
	     CLK_CON_GAT_GOUT_BLK_PERIC1_UID_PERIC1_TOP1_IPCLKPORT_PCLK_2,
	     21, 0, 0),
	GATE(CLK_GOUT_PERIC1_TOP1_PCLK_3, "gout_peric1_top1_pclk_3",
	     "mout_peric1_bus_user",
	     CLK_CON_GAT_GOUT_BLK_PERIC1_UID_PERIC1_TOP1_IPCLKPORT_PCLK_3,
	     21, 0, 0),
	GATE(CLK_GOUT_PERIC1_TOP1_PCLK_4, "gout_peric1_top1_pclk_4",
	     "mout_peric1_bus_user",
	     CLK_CON_GAT_GOUT_BLK_PERIC1_UID_PERIC1_TOP1_IPCLKPORT_PCLK_4,
	     21, 0, 0),
	GATE(CLK_GOUT_PERIC1_TOP1_PCLK_5, "gout_peric1_top1_pclk_5",
	     "mout_peric1_bus_user",
	     CLK_CON_GAT_GOUT_BLK_PERIC1_UID_PERIC1_TOP1_IPCLKPORT_PCLK_5,
	     21, 0, 0),
	GATE(CLK_GOUT_PERIC1_TOP1_PCLK_6, "gout_peric1_top1_pclk_6",
	     "mout_peric1_bus_user",
	     CLK_CON_GAT_GOUT_BLK_PERIC1_UID_PERIC1_TOP1_IPCLKPORT_PCLK_6,
	     21, 0, 0),
	GATE(CLK_GOUT_PERIC1_TOP1_PCLK_7, "gout_peric1_top1_pclk_7",
	     "mout_peric1_bus_user",
	     CLK_CON_GAT_GOUT_BLK_PERIC1_UID_PERIC1_TOP1_IPCLKPORT_PCLK_7,
	     21, 0, 0),
	GATE(CLK_GOUT_PERIC1_TOP1_PCLK_9, "gout_peric1_top1_pclk_9",
	     "dout_peric1_bus_user",
	     CLK_CON_GAT_GOUT_BLK_PERIC1_UID_PERIC1_TOP1_IPCLKPORT_PCLK_9,
	     21, 0, 0),
	GATE(CLK_GOUT_PERIC1_BUSP_CLK, "gout_peric1_busp_clk",
	     "mout_peric1_bus_user",
	     CLK_CON_GAT_GOUT_BLK_PERIC1_UID_RSTNSYNC_CLK_PERIC1_BUSP_IPCLKPORT_CLK,
	     21, 0, 0),
	GATE(CLK_GOUT_PERIC1_OSCCLK_CLK, "gout_peric1_oscclk_clk",
	     "oscclk",
	     CLK_CON_GAT_GOUT_BLK_PERIC1_UID_RSTNSYNC_CLK_PERIC1_OSCCLK_IPCLKPORT_CLK,
	     21, 0, 0),
	GATE(CLK_GOUT_PERIC1_USI06_USI_CLK, "gout_peric1_usi06_usi_clk",
	     "dout_peric1_usi06_usi",
	     CLK_CON_GAT_GOUT_BLK_PERIC1_UID_RSTNSYNC_CLK_PERIC1_USI06_USI_IPCLKPORT_CLK,
	     21, 0, 0),
	GATE(CLK_GOUT_PERIC1_USI07_USI_CLK, "gout_peric1_usi07_usi_clk",
	     "dout_peric1_usi07_usi",
	     CLK_CON_GAT_GOUT_BLK_PERIC1_UID_RSTNSYNC_CLK_PERIC1_USI07_USI_IPCLKPORT_CLK,
	     21, 0, 0),
	GATE(CLK_GOUT_PERIC1_USI08_USI_CLK, "gout_peric1_usi08_usi_clk",
	     "dout_peric1_usi08_usi",
	     CLK_CON_GAT_GOUT_BLK_PERIC1_UID_RSTNSYNC_CLK_PERIC1_USI08_USI_IPCLKPORT_CLK,
	     21, 0, 0),
	GATE(CLK_GOUT_PERIC1_USI09_USI_CLK, "gout_peric1_usi09_usi_clk",
	     "dout_peric1_usi09_usi",
	     CLK_CON_GAT_GOUT_BLK_PERIC1_UID_RSTNSYNC_CLK_PERIC1_USI09_USI_IPCLKPORT_CLK,
	     21, 0, 0),
	GATE(CLK_GOUT_PERIC1_USI10_USI_CLK, "gout_peric1_usi10_usi_clk",
	     "dout_peric1_usi10_usi",
	     CLK_CON_GAT_GOUT_BLK_PERIC1_UID_RSTNSYNC_CLK_PERIC1_USI10_USI_IPCLKPORT_CLK,
	     21, 0, 0),
	GATE(CLK_GOUT_PERIC1_USI11_USI_CLK, "gout_peric1_usi11_usi_clk",
	     "dout_peric1_usi11_usi",
	     CLK_CON_GAT_GOUT_BLK_PERIC1_UID_RSTNSYNC_CLK_PERIC1_USI11_USI_IPCLKPORT_CLK,
	     21, 0, 0),
	GATE(CLK_GOUT_PERIC1_USI16_USI_CLK, "gout_peric1_usi16_usi_clk",
	     "dout_peric1_usi16_usi",
	     CLK_CON_GAT_GOUT_BLK_PERIC1_UID_RSTNSYNC_CLK_PERIC1_USI16_USI_IPCLKPORT_CLK,
	     21, 0, 0),
	GATE(CLK_GOUT_PERIC1_USI17_USI_CLK, "gout_peric1_usi17_usi_clk",
	     "dout_peric1_usi17_usi",
	     CLK_CON_GAT_GOUT_BLK_PERIC1_UID_RSTNSYNC_CLK_PERIC1_USI17_USI_IPCLKPORT_CLK,
	     21, 0, 0),
	GATE(CLK_GOUT_PERIC1_USI_I2C_CLK, "gout_peric1_usi_i2c_clk",
	     "dout_peric1_usi_i2c",
	     CLK_CON_GAT_GOUT_BLK_PERIC1_UID_RSTNSYNC_CLK_PERIC1_USI_I2C_IPCLKPORT_CLK,
	     21, 0, 0),
	GATE(CLK_GOUT_PERIC1_SYSREG_PCLK, "gout_peric1_sysreg_pclk",
	     "mout_peric1_bus_user",
	     CLK_CON_GAT_GOUT_BLK_PERIC1_UID_SYSREG_PERIC1_IPCLKPORT_PCLK,
	     21, 0, 0),
	GATE(CLK_GOUT_PERIC1_USI16_I3C_PCLK, "gout_peric1_usi16_i3c_pclk",
	     "mout_peric1_bus_user",
	     CLK_CON_GAT_GOUT_BLK_PERIC1_UID_USI16_I3C_IPCLKPORT_I_PCLK,
	     21, 0, 0),
	GATE(CLK_GOUT_PERIC1_USI16_I3C_SCLK, "gout_peric1_usi16_i3c_sclk",
	     "dout_peric1_usi_i2c",
	     CLK_CON_GAT_GOUT_BLK_PERIC1_UID_USI16_I3C_IPCLKPORT_I_SCLK,
	     21, 0, 0),
	GATE(CLK_GOUT_PERIC1_USI17_I3C_PCLK, "gout_peric1_usi17_i3c_pclk",
	     "dout_peric1_bus_user",
	     CLK_CON_GAT_GOUT_BLK_PERIC1_UID_USI17_I3C_IPCLKPORT_I_PCLK,
	     21, 0, 0),
	GATE(CLK_GOUT_PERIC1_USI17_I3C_SCLK, "gout_peric1_usi17_i3c_sclk",
	     "dout_peric1_usi_i2c",
	     CLK_CON_GAT_GOUT_BLK_PERIC1_UID_USI17_I3C_IPCLKPORT_I_SCLK,
	     21, 0, 0),
	GATE(CLK_GOUT_PERIC1_XIU_P_ACLK, "gout_peric1_xiu_p_aclk",
	     "mout_peric1_bus_user",
	     CLK_CON_GAT_GOUT_BLK_PERIC1_UID_XIU_P_PERIC1_IPCLKPORT_ACLK,
	     21, 0, 0),
};

static const struct samsung_cmu_info peric1_cmu_info __initconst = {
	.mux_clks	= peric1_mux_clks,
	.nr_mux_clks	= ARRAY_SIZE(peric1_mux_clks),
	.div_clks	= peric1_div_clks,
	.nr_div_clks	= ARRAY_SIZE(peric1_div_clks),
	.gate_clks	= peric1_gate_clks,
	.nr_gate_clks	= ARRAY_SIZE(peric1_gate_clks),
	.nr_clk_ids	= CLKS_NR_PERIC1,
	.clk_regs	= peric1_clk_regs,
	.nr_clk_regs	= ARRAY_SIZE(peric1_clk_regs),
	.sysreg_clk_regs = dcrg_sysreg,
	.nr_sysreg_clk_regs = ARRAY_SIZE(dcrg_sysreg),
	.clk_name	= "bus",
	.auto_clock_gate = true,
	.gate_dbg_offset = EXYNOS990_GATE_DBG_OFFSET,
	.option_offset	= PERIC1_CMU_PERIC1_CONTROLLER_OPTION,
	.drcg_offset	= EXYNOS990_DRCG_EN_OFFSET,
};

/* ---- CMU_PERIS ----------------------------------------------------------- */

/* Register Offset definitions for CMU_PERIS (0x10020000) */
#define PLL_CON0_MUX_CLKCMU_PERIS_BUS_USER					0x0600
#define PLL_CON1_MUX_CLKCMU_PERIS_BUS_USER					0x0604
#define PERIS_CMU_PERIS_CONTROLLER_OPTION					0x0800
#define CLKOUT_CON_BLK_PERIS_CMU_PERIS_CLKOUT0					0x0810
#define CLKOUT_CON_BLK_PERIS_CMU_PERIS_CLKOUT1					0x0814
#define PERIS_HCHGEN_CLKMUX							0x0850
#define CLK_CON_MUX_MUX_CLK_PERIS_GIC						0x1000
#define CLK_CON_GAT_GOUT_BLK_PERIS_UID_SYSREG_PERIS_IPCLKPORT_PCLK		0x203c
#define CLK_CON_GAT_GOUT_BLK_PERIS_UID_WDT_CLUSTER2_IPCLKPORT_PCLK		0x204c
#define CLK_CON_GAT_GOUT_BLK_PERIS_UID_WDT_CLUSTER0_IPCLKPORT_PCLK		0x2048
#define CLK_CON_GAT_CLK_BLK_PERIS_UID_PERIS_CMU_PERIS_IPCLKPORT_PCLK		0x200c
#define CLK_CON_GAT_GOUT_BLK_PERIS_UID_RSTNSYNC_CLK_PERIS_BUSP_IPCLKPORT_CLK	0x2034
#define CLK_CON_GAT_CLK_BLK_PERIS_UID_RSTNSYNC_CLK_PERIS_OSCCLK_IPCLKPORT_CLK	0x2010
#define CLK_CON_GAT_GOUT_BLK_PERIS_UID_RSTNSYNC_CLK_PERIS_GIC_IPCLKPORT_CLK	0x2038
#define CLK_CON_GAT_GOUT_BLK_PERIS_UID_AD_AXI_P_PERIS_IPCLKPORT_ACLKM		0x2014
#define CLK_CON_GAT_GOUT_BLK_PERIS_UID_OTP_CON_BIRA_IPCLKPORT_PCLK		0x2028
#define CLK_CON_GAT_GOUT_BLK_PERIS_UID_GIC_IPCLKPORT_CLK			0x201c
#define CLK_CON_GAT_GOUT_BLK_PERIS_UID_LHM_AXI_P_PERIS_IPCLKPORT_I_CLK		0x2020
#define CLK_CON_GAT_GOUT_BLK_PERIS_UID_MCT_IPCLKPORT_PCLK			0x2024
#define CLK_CON_GAT_GOUT_BLK_PERIS_UID_OTP_CON_TOP_IPCLKPORT_PCLK		0x2030
#define CLK_CON_GAT_GOUT_BLK_PERIS_UID_D_TZPC_PERIS_IPCLKPORT_PCLK		0x2018
#define CLK_CON_GAT_GOUT_BLK_PERIS_UID_TMU_SUB_IPCLKPORT_PCLK			0x2040
#define CLK_CON_GAT_GOUT_BLK_PERIS_UID_TMU_TOP_IPCLKPORT_PCLK			0x2044
#define CLK_CON_GAT_CLK_BLK_PERIS_UID_OTP_CON_BIRA_IPCLKPORT_I_OSCCLK		0x2000
#define CLK_CON_GAT_CLK_BLK_PERIS_UID_OTP_CON_TOP_IPCLKPORT_I_OSCCLK		0x2008
#define QCH_CON_D_TZPC_PERIS_QCH						0x3004
#define QCH_CON_GIC_QCH								0x3008
#define QCH_CON_LHM_AXI_P_PERIS_QCH						0x300c
#define QCH_CON_MCT_QCH								0x3010
#define QCH_CON_OTP_CON_BIRA_QCH						0x3014
#define QCH_CON_OTP_CON_TOP_QCH							0x301c
#define QCH_CON_PERIS_CMU_PERIS_QCH						0x3020
#define QCH_CON_SYSREG_PERIS_QCH						0x3024
#define QCH_CON_TMU_SUB_QCH							0x3028
#define QCH_CON_TMU_TOP_QCH							0x302c
#define QCH_CON_WDT_CLUSTER0_QCH						0x3030
#define QCH_CON_WDT_CLUSTER2_QCH						0x3034

static const unsigned long peris_clk_regs[] __initconst = {
	PLL_CON0_MUX_CLKCMU_PERIS_BUS_USER,
	PLL_CON1_MUX_CLKCMU_PERIS_BUS_USER,
	PERIS_CMU_PERIS_CONTROLLER_OPTION,
	CLKOUT_CON_BLK_PERIS_CMU_PERIS_CLKOUT0,
	CLKOUT_CON_BLK_PERIS_CMU_PERIS_CLKOUT1,
	PERIS_HCHGEN_CLKMUX,
	CLK_CON_MUX_MUX_CLK_PERIS_GIC,
	CLK_CON_GAT_GOUT_BLK_PERIS_UID_SYSREG_PERIS_IPCLKPORT_PCLK,
	CLK_CON_GAT_GOUT_BLK_PERIS_UID_WDT_CLUSTER2_IPCLKPORT_PCLK,
	CLK_CON_GAT_GOUT_BLK_PERIS_UID_WDT_CLUSTER0_IPCLKPORT_PCLK,
	CLK_CON_GAT_CLK_BLK_PERIS_UID_PERIS_CMU_PERIS_IPCLKPORT_PCLK,
	CLK_CON_GAT_GOUT_BLK_PERIS_UID_RSTNSYNC_CLK_PERIS_BUSP_IPCLKPORT_CLK,
	CLK_CON_GAT_CLK_BLK_PERIS_UID_RSTNSYNC_CLK_PERIS_OSCCLK_IPCLKPORT_CLK,
	CLK_CON_GAT_GOUT_BLK_PERIS_UID_RSTNSYNC_CLK_PERIS_GIC_IPCLKPORT_CLK,
	CLK_CON_GAT_GOUT_BLK_PERIS_UID_AD_AXI_P_PERIS_IPCLKPORT_ACLKM,
	CLK_CON_GAT_GOUT_BLK_PERIS_UID_OTP_CON_BIRA_IPCLKPORT_PCLK,
	CLK_CON_GAT_GOUT_BLK_PERIS_UID_GIC_IPCLKPORT_CLK,
	CLK_CON_GAT_GOUT_BLK_PERIS_UID_LHM_AXI_P_PERIS_IPCLKPORT_I_CLK,
	CLK_CON_GAT_GOUT_BLK_PERIS_UID_MCT_IPCLKPORT_PCLK,
	CLK_CON_GAT_GOUT_BLK_PERIS_UID_OTP_CON_TOP_IPCLKPORT_PCLK,
	CLK_CON_GAT_GOUT_BLK_PERIS_UID_D_TZPC_PERIS_IPCLKPORT_PCLK,
	CLK_CON_GAT_GOUT_BLK_PERIS_UID_TMU_SUB_IPCLKPORT_PCLK,
	CLK_CON_GAT_GOUT_BLK_PERIS_UID_TMU_TOP_IPCLKPORT_PCLK,
	CLK_CON_GAT_CLK_BLK_PERIS_UID_OTP_CON_BIRA_IPCLKPORT_I_OSCCLK,
	CLK_CON_GAT_CLK_BLK_PERIS_UID_OTP_CON_TOP_IPCLKPORT_I_OSCCLK,
	QCH_CON_D_TZPC_PERIS_QCH,
	QCH_CON_GIC_QCH,
	QCH_CON_LHM_AXI_P_PERIS_QCH,
	QCH_CON_MCT_QCH,
	QCH_CON_OTP_CON_BIRA_QCH,
	QCH_CON_OTP_CON_TOP_QCH,
	QCH_CON_PERIS_CMU_PERIS_QCH,
	QCH_CON_SYSREG_PERIS_QCH,
	QCH_CON_TMU_SUB_QCH,
	QCH_CON_TMU_TOP_QCH,
	QCH_CON_WDT_CLUSTER0_QCH,
	QCH_CON_WDT_CLUSTER2_QCH,
};

/* Parent clock list for CMU_PERIS muxes */
PNAME(mout_peris_bus_user_p)		= { "oscclk", "mout_cmu_peris_bus" };
PNAME(mout_peris_clk_peris_gic_p)	= { "mout_peris_bus_user", "oscclk" };

static const struct samsung_mux_clock peris_mux_clks[] __initconst = {
	MUX(CLK_MOUT_PERIS_BUS_USER, "mout_peris_bus_user",
	    mout_peris_bus_user_p, PLL_CON0_MUX_CLKCMU_PERIS_BUS_USER,
	    4, 1),
	MUX(CLK_MOUT_PERIS_CLK_PERIS_GIC, "mout_peris_clk_peris_gic",
	    mout_peris_clk_peris_gic_p, CLK_CON_MUX_MUX_CLK_PERIS_GIC,
	    4, 1),
};

static const struct samsung_gate_clock peris_gate_clks[] __initconst = {
	GATE(CLK_GOUT_PERIS_SYSREG_PERIS_PCLK,
	     "gout_peris_sysreg_peris_pclk", "mout_peris_bus_user",
	     CLK_CON_GAT_GOUT_BLK_PERIS_UID_SYSREG_PERIS_IPCLKPORT_PCLK,
	     21, 0, 0),
	GATE(CLK_GOUT_PERIS_WDT_CLUSTER2_PCLK,
	     "gout_peris_wdt_cluster2_pclk", "mout_peris_bus_user",
	     CLK_CON_GAT_GOUT_BLK_PERIS_UID_WDT_CLUSTER2_IPCLKPORT_PCLK,
	     21, 0, 0),
	GATE(CLK_GOUT_PERIS_WDT_CLUSTER0_PCLK,
	     "gout_peris_wdt_cluster0_pclk", "mout_peris_bus_user",
	     CLK_CON_GAT_GOUT_BLK_PERIS_UID_WDT_CLUSTER0_IPCLKPORT_PCLK,
	     21, 0, 0),
	GATE(CLK_CLK_PERIS_PERIS_CMU_PERIS_PCLK,
	     "clk_peris_peris_cmu_peris_pclk", "mout_peris_bus_user",
	     CLK_CON_GAT_CLK_BLK_PERIS_UID_PERIS_CMU_PERIS_IPCLKPORT_PCLK,
	     21, 0, 0),
	GATE(CLK_GOUT_PERIS_CLK_PERIS_BUSP_CLK,
	     "gout_peris_clk_peris_busp_clk", "mout_peris_bus_user",
	     CLK_CON_GAT_GOUT_BLK_PERIS_UID_RSTNSYNC_CLK_PERIS_BUSP_IPCLKPORT_CLK,
	     21, 0, 0),
	GATE(CLK_GOUT_PERIS_CLK_PERIS_OSCCLK_CLK,
	     "gout_peris_clk_peris_oscclk_clk", "oscclk",
	     CLK_CON_GAT_CLK_BLK_PERIS_UID_RSTNSYNC_CLK_PERIS_OSCCLK_IPCLKPORT_CLK,
	     21, 0, 0),
	GATE(CLK_GOUT_PERIS_CLK_PERIS_GIC_CLK,
	     "gout_peris_clk_peris_gic_clk", "mout_peris_clk_peris_gic",
	     CLK_CON_GAT_GOUT_BLK_PERIS_UID_RSTNSYNC_CLK_PERIS_GIC_IPCLKPORT_CLK,
	     21, 0, 0),
	GATE(CLK_GOUT_PERIS_AD_AXI_P_PERIS_ACLKM,
	     "gout_peris_ad_axi_p_peris_aclkm", "mout_peris_clk_peris_gic",
	     CLK_CON_GAT_GOUT_BLK_PERIS_UID_AD_AXI_P_PERIS_IPCLKPORT_ACLKM,
	     21, 0, 0),
	GATE(CLK_GOUT_PERIS_OTP_CON_BIRA_PCLK,
	     "gout_peris_otp_con_bira_pclk", "mout_peris_bus_user",
	     CLK_CON_GAT_GOUT_BLK_PERIS_UID_OTP_CON_BIRA_IPCLKPORT_PCLK,
	     21, 0, 0),
	GATE(CLK_GOUT_PERIS_GIC_CLK,
	     "gout_peris_gic_clk", "mout_peris_clk_peris_gic",
	     CLK_CON_GAT_GOUT_BLK_PERIS_UID_GIC_IPCLKPORT_CLK,
	     21, 0, 0),
	GATE(CLK_GOUT_PERIS_LHM_AXI_P_PERIS_CLK,
	     "gout_peris_lhm_axi_p_peris_clk", "mout_peris_bus_user",
	     CLK_CON_GAT_GOUT_BLK_PERIS_UID_LHM_AXI_P_PERIS_IPCLKPORT_I_CLK,
	     21, 0, 0),
	GATE(CLK_GOUT_PERIS_MCT_PCLK,
	     "gout_peris_mct_pclk", "mout_peris_bus_user",
	     CLK_CON_GAT_GOUT_BLK_PERIS_UID_MCT_IPCLKPORT_PCLK,
	     21, 0, 0),
	GATE(CLK_GOUT_PERIS_OTP_CON_TOP_PCLK,
	     "gout_peris_otp_con_top_pclk", "mout_peris_bus_user",
	     CLK_CON_GAT_GOUT_BLK_PERIS_UID_OTP_CON_TOP_IPCLKPORT_PCLK,
	     21, 0, 0),
	GATE(CLK_GOUT_PERIS_D_TZPC_PERIS_PCLK,
	     "gout_peris_d_tzpc_peris_pclk", "mout_peris_bus_user",
	     CLK_CON_GAT_GOUT_BLK_PERIS_UID_D_TZPC_PERIS_IPCLKPORT_PCLK,
	     21, 0, 0),
	GATE(CLK_GOUT_PERIS_TMU_SUB_PCLK,
	     "gout_peris_tmu_sub_pclk", "mout_peris_bus_user",
	     CLK_CON_GAT_GOUT_BLK_PERIS_UID_TMU_SUB_IPCLKPORT_PCLK,
	     21, 0, 0),
	GATE(CLK_GOUT_PERIS_TMU_TOP_PCLK,
	     "gout_peris_tmu_top_pclk", "mout_peris_bus_user",
	     CLK_CON_GAT_GOUT_BLK_PERIS_UID_TMU_TOP_IPCLKPORT_PCLK,
	     21, 0, 0),
	GATE(CLK_GOUT_PERIS_OTP_CON_BIRA_OSCCLK,
	     "gout_peris_otp_con_bira_oscclk", "oscclk",
	     CLK_CON_GAT_CLK_BLK_PERIS_UID_OTP_CON_BIRA_IPCLKPORT_I_OSCCLK,
	     21, 0, 0),
	GATE(CLK_GOUT_PERIS_OTP_CON_TOP_OSCCLK,
	     "gout_peris_otp_con_top_oscclk", "oscclk",
	     CLK_CON_GAT_CLK_BLK_PERIS_UID_OTP_CON_TOP_IPCLKPORT_I_OSCCLK,
	     21, 0, 0),
};

static const struct samsung_cmu_info peris_cmu_info __initconst = {
	.mux_clks = peris_mux_clks,
	.nr_mux_clks = ARRAY_SIZE(peris_mux_clks),
	.gate_clks = peris_gate_clks,
	.nr_gate_clks = ARRAY_SIZE(peris_gate_clks),
	.nr_clk_ids = CLKS_NR_PERIS,
	.clk_regs = peris_clk_regs,
	.nr_clk_regs = ARRAY_SIZE(peris_clk_regs),
	.sysreg_clk_regs = dcrg_sysreg,
	.nr_sysreg_clk_regs = ARRAY_SIZE(dcrg_sysreg),
	.auto_clock_gate = true,
	.gate_dbg_offset = EXYNOS990_GATE_DBG_OFFSET,
	.option_offset = PERIS_CMU_PERIS_CONTROLLER_OPTION,
	.drcg_offset = EXYNOS990_DRCG_EN_OFFSET,
};

static void __init exynos990_cmu_peris_init(struct device_node *np)
{
	exynos_arm64_register_cmu(NULL, np, &peris_cmu_info);
}

/* Register CMU_PERIS early, as it's a dependency for the MCT. */
CLK_OF_DECLARE(exynos990_cmu_peris, "samsung,exynos990-cmu-peris",
	       exynos990_cmu_peris_init);

/* ----- platform_driver ----- */

static int __init exynos990_cmu_probe(struct platform_device *pdev)
{
	const struct samsung_cmu_info *info;
	struct device *dev = &pdev->dev;

	if (of_property_present(dev->of_node, "power-domains"))
		return exynos_arm64_register_cmu_pm(pdev, true);

	info = of_device_get_match_data(dev);
	exynos_arm64_register_cmu(dev, dev->of_node, info);

	return 0;
}

static const struct of_device_id exynos990_cmu_of_match[] = {
	{
		.compatible = "samsung,exynos990-cmu-cpucl0",
		.data = &cpucl0_cmu_info,
	}, {
		.compatible = "samsung,exynos990-cmu-cpucl1",
		.data = &cpucl1_cmu_info,
	}, {
		.compatible = "samsung,exynos990-cmu-mif",
		.data = &mif_cmu_info,
	}, {
		.compatible = "samsung,exynos990-cmu-mif1",
		.data = &mif1_cmu_info,
	}, {
		.compatible = "samsung,exynos990-cmu-mif2",
		.data = &mif2_cmu_info,
	}, {
		.compatible = "samsung,exynos990-cmu-mif3",
		.data = &mif3_cmu_info,
	}, {
		.compatible = "samsung,exynos990-cmu-apm",
		.data = &apm_cmu_info,
	}, {
		.compatible = "samsung,exynos990-cmu-cmgp",
		.data = &cmgp_cmu_info,
	}, {
		.compatible = "samsung,exynos990-cmu-core",
		.data = &core_cmu_info,
	}, {
		.compatible = "samsung,exynos990-cmu-cpucl2",
		.data = &cpucl2_cmu_info,
	}, {
		.compatible = "samsung,exynos990-cmu-g3d",
		.data = &g3d_cmu_info,
	}, {
		.compatible = "samsung,exynos990-cmu-hsi0",
		.data = &hsi0_cmu_info,
	}, {
		.compatible = "samsung,exynos990-cmu-hsi1",
		.data = &hsi1_cmu_info,
	}, {
		.compatible = "samsung,exynos990-cmu-hsi2",
		.data = &hsi2_cmu_info,
	}, {
		.compatible = "samsung,exynos990-cmu-peric0",
		.data = &peric0_cmu_info,
	}, {
		.compatible = "samsung,exynos990-cmu-peric1",
		.data = &peric1_cmu_info,
	},
	{ },
};

static const struct dev_pm_ops exynos990_cmu_pm_ops = {
	SET_RUNTIME_PM_OPS(exynos_arm64_cmu_suspend, exynos_arm64_cmu_resume,
			   NULL)
	SET_NOIRQ_SYSTEM_SLEEP_PM_OPS(pm_runtime_force_suspend, pm_runtime_force_resume)
};

static struct platform_driver exynos990_cmu_driver __refdata = {
	.driver	= {
		.name = "exynos990-cmu",
		.of_match_table = exynos990_cmu_of_match,
		.suppress_bind_attrs = true,
		.pm = &exynos990_cmu_pm_ops,
	},
	.probe = exynos990_cmu_probe,
};

static int __init exynos990_cmu_init(void)
{
	return platform_driver_register(&exynos990_cmu_driver);
}

core_initcall(exynos990_cmu_init);
