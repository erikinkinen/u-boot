/* SPDX-License-Identifier: GPL-2.0+ */

#ifndef __DT_BINDINGS_MEDIATEK_MT6763_CLK_H
#define __DT_BINDINGS_MEDIATEK_MT6763_CLK_H

/* PLL sources for MSDC0 */
#define CLK_APMIXED_MAINPLL			4
#define CLK_APMIXED_UNIVPLL			5
#define CLK_APMIXED_MSDCPLL			6

/* MSDC0 parent clocks and selectors */
#define CLK_TOP_CLK26M				106
#define CLK_TOP_MSDCPLL_CK			90
#define CLK_TOP_MSDCPLL_D2			91
#define CLK_TOP_SYSPLL1_D2			46
#define CLK_TOP_SYSPLL2_D2			50
#define CLK_TOP_UNIVPLL1_D2			66
#define CLK_TOP_UNIVPLL1_D4			67
#define CLK_TOP_MUX_MSDC50_0			12
#define CLK_TOP_MUX_MSDC50_0_HCLK		11

/* MSDC0 gates */
#define CLK_INFRACFG_AO_MSDC0_CG		29
#define CLK_INFRACFG_AO_MSDC0_SCK_CG		32

#endif
