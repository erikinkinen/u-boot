/* SPDX-License-Identifier: GPL-2.0+ */

#ifndef __DT_BINDINGS_MEDIATEK_MT6768_CLK_H
#define __DT_BINDINGS_MEDIATEK_MT6768_CLK_H

/* PLL sources for MSDC0 */
#define CLK_APMIXED_MAINPLL			3
#define CLK_APMIXED_UNIV2PLL			6
#define CLK_APMIXED_MSDCPLL			7

/* MSDC0 parent clocks */
#define CLK_TOP_CLK26M				0
#define CLK_TOP_MSDCPLL				39
#define CLK_TOP_SYSPLL1_D2			2
#define CLK_TOP_SYSPLL2_D2			7
#define CLK_TOP_SYSPLL4_D2			14
#define CLK_TOP_UNIVPLL1_D2			23
#define CLK_TOP_UNIVPLL1_D4			24
#define CLK_TOP_UNIVPLL_D5			30

/* MSDC0 selectors and outputs */
#define CLK_TOP_MSDC50_0_SEL			93
#define CLK_TOP_MSDC50_0			60
#define CLK_TOP_MSDC50_0_HCLK_SEL		92
#define CLK_TOP_MSDC50_0_HCLK			135

/* MSDC0 gates */
#define CLK_INFRA_MSDC0				28
#define CLK_INFRA_MSDC0_SRC			76

#endif
