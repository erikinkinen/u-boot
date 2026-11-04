/* SPDX-License-Identifier: GPL-2.0+ */

#ifndef __DT_BINDINGS_MEDIATEK_MT6789_CLK_H
#define __DT_BINDINGS_MEDIATEK_MT6789_CLK_H

/* PLL sources for UFS */
#define CLK_APMIXED_MAINPLL			4
#define CLK_APMIXED_UNIVPLL			5
#define CLK_APMIXED_MSDCPLL			6

/* UFS parent clocks */
#define CLK_TOP_F26M				63
#define CLK_TOP_MSDCPLL_D2			52
#define CLK_TOP_MAINPLL_D4			1
#define CLK_TOP_MAINPLL_D4_D2			2
#define CLK_TOP_MAINPLL_D4_D4			3
#define CLK_TOP_MAINPLL_D4_D8			4
#define CLK_TOP_MAINPLL_D5_D2			7
#define CLK_TOP_MAINPLL_D6			10
#define CLK_TOP_MAINPLL_D6_D2			11
#define CLK_TOP_UNIVPLL_D4_D2			19
#define CLK_TOP_UNIVPLL_D4_D4			20
#define CLK_TOP_UNIVPLL_D6			25

/* UFS selectors and outputs */
#define CLK_TOP_UFS_SEL				134
#define CLK_TOP_UFS				84
#define CLK_TOP_AES_UFSFDE_SEL			133
#define CLK_TOP_AES_UFSFDE			83

/* UFS host and UniPro gates */
#define CLK_IFRAO_UFS				47
#define CLK_IFRAO_UFS_AES			48
#define CLK_IFRAO_UFS_SAP_BCLK			43
#define CLK_IFRAO_UNIPRO_SYSCLK			41
#define CLK_IFRAO_UNIPRO_TICK			42

#endif
