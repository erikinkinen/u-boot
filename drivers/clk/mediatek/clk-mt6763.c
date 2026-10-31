// SPDX-License-Identifier: GPL-2.0+
/* MT6763 clock paths needed for MSDC0. Preserve firmware PLL programming. */
#include <dm.h>
#include <dt-bindings/clock/mediatek,mt6763-clk.h>
#include <linux/bitops.h>

#include "clk-mtk.h"

static const ulong ext_rates[] = { 26000000 };

static const struct mtk_pll_data plls[] = {
	{
		.id = CLK_APMIXED_MAINPLL,
		.reg = 0x220,
		.pwr_reg = (0x220) + 0xc,
		.en_mask = BIT(0),
		.rst_bar_mask = BIT(24),
		.fmax = 3800000000ULL,
		.pcwbits = 22,
		.pcwibits = 8,
		.pd_reg = (0x220) + 4,
		.pd_shift = 24,
		.pcw_reg = (0x220) + 4
	},
	{
		.id = CLK_APMIXED_UNIVPLL,
		.reg = 0x230,
		.pwr_reg = (0x230) + 0xc,
		.en_mask = BIT(0),
		.rst_bar_mask = BIT(24),
		.fmax = 3800000000ULL,
		.pcwbits = 22,
		.pcwibits = 8,
		.pd_reg = (0x230) + 4,
		.pd_shift = 24,
		.pcw_reg = (0x230) + 4
	},
	{
		.id = CLK_APMIXED_MSDCPLL,
		.reg = 0x250,
		.pwr_reg = (0x250) + 0xc,
		.en_mask = BIT(0),
		.rst_bar_mask = BIT(24),
		.fmax = 3800000000ULL,
		.pcwbits = 22,
		.pcwibits = 8,
		.pd_reg = (0x250) + 4,
		.pd_shift = 24,
		.pcw_reg = (0x250) + 4
	},
};

static const int pll_map[] = {
	[0 ... CLK_APMIXED_MSDCPLL] = -1,
	[CLK_APMIXED_MAINPLL] = 0,
	[CLK_APMIXED_UNIVPLL] = 1,
	[CLK_APMIXED_MSDCPLL] = 2,
};

static const struct mtk_fixed_clk fixed[] = {
	FIXED_CLK(CLK_TOP_CLK26M, 0, CLK_PARENT_EXT, 26000000),
};

static const struct mtk_fixed_factor factors[] = {
	FACTOR(CLK_TOP_SYSPLL1_D2, CLK_APMIXED_MAINPLL, 1, 4, CLK_PARENT_APMIXED),
	FACTOR(CLK_TOP_SYSPLL2_D2, CLK_APMIXED_MAINPLL, 1, 6, CLK_PARENT_APMIXED),
	FACTOR(CLK_TOP_UNIVPLL1_D2, CLK_APMIXED_UNIVPLL, 1, 4, CLK_PARENT_APMIXED),
	FACTOR(CLK_TOP_UNIVPLL1_D4, CLK_APMIXED_UNIVPLL, 1, 8, CLK_PARENT_APMIXED),
	FACTOR(CLK_TOP_MSDCPLL_CK, CLK_APMIXED_MSDCPLL, 1, 1, CLK_PARENT_APMIXED),
	FACTOR(CLK_TOP_MSDCPLL_D2, CLK_APMIXED_MSDCPLL, 1, 2, CLK_PARENT_APMIXED),
};

static const struct mtk_parent hclk_parents[] = {
	TOP_PARENT(CLK_TOP_CLK26M),
	TOP_PARENT(CLK_TOP_SYSPLL1_D2),
	TOP_PARENT(CLK_TOP_SYSPLL2_D2),
};

static const struct mtk_parent source_parents[] = {
	TOP_PARENT(CLK_TOP_CLK26M),
	TOP_PARENT(CLK_TOP_MSDCPLL_CK),
	TOP_PARENT(CLK_TOP_MSDCPLL_D2),
	TOP_PARENT(CLK_TOP_UNIVPLL1_D4),
	TOP_PARENT(CLK_TOP_SYSPLL2_D2),
	TOP_PARENT(CLK_TOP_UNIVPLL1_D2),
};

static const struct mtk_composite muxes[] = {
	MUX_CLR_SET_UPD_FLAGS(CLK_TOP_MUX_MSDC50_0_HCLK, hclk_parents,
			      0x70, 0x74, 0x78, 8, 2, 15, 0x4, 12, CLK_MUX_SETCLR_UPD),
	MUX_CLR_SET_UPD_FLAGS(CLK_TOP_MUX_MSDC50_0, source_parents,
			      0x70, 0x74, 0x78, 16, 3, 23, 0x4, 13, CLK_MUX_SETCLR_UPD),
};

static const int top_map[] = {
	[0 ... CLK_TOP_MUX_MSDC50_0] = -1,
	[CLK_TOP_CLK26M] = 0,
	[CLK_TOP_SYSPLL1_D2] = 1,
	[CLK_TOP_SYSPLL2_D2] = 2,
	[CLK_TOP_UNIVPLL1_D2] = 3,
	[CLK_TOP_UNIVPLL1_D4] = 4,
	[CLK_TOP_MSDCPLL_CK] = 5,
	[CLK_TOP_MSDCPLL_D2] = 6,
	[CLK_TOP_MUX_MSDC50_0_HCLK] = 7,
	[CLK_TOP_MUX_MSDC50_0] = 8,
};

static const struct mtk_gate_regs infra1_regs = {
	.set_ofs = 0x88, .clr_ofs = 0x8c, .sta_ofs = 0x94,
};

static const struct mtk_gate gates[] = {
	GATE_FLAGS(CLK_INFRACFG_AO_MSDC0_CG, CLK_TOP_MUX_MSDC50_0_HCLK,
		   &infra1_regs, 2, CLK_GATE_SETCLR | CLK_PARENT_TOPCKGEN),
	GATE_FLAGS(CLK_INFRACFG_AO_MSDC0_SCK_CG, CLK_TOP_MUX_MSDC50_0,
		   &infra1_regs, 6, CLK_GATE_SETCLR | CLK_PARENT_TOPCKGEN),
};

static const int infra_map[] = {
	[0 ... CLK_INFRACFG_AO_MSDC0_SCK_CG] = -1,
	[CLK_INFRACFG_AO_MSDC0_CG] = 0,
	[CLK_INFRACFG_AO_MSDC0_SCK_CG] = 1,
};

static const struct mtk_clk_tree pll_tree = {
	.pll_parent = EXT_PARENT(0),
	.ext_clk_rates = ext_rates, .num_ext_clks = ARRAY_SIZE(ext_rates),
	.id_offs_map = pll_map, .id_offs_map_size = ARRAY_SIZE(pll_map),
	.plls = plls, .num_plls = ARRAY_SIZE(plls),
	.type = MTK_CLK_TREE_APMIXED,
};

static const struct mtk_clk_tree top_tree = {
	.ext_clk_rates = ext_rates, .num_ext_clks = ARRAY_SIZE(ext_rates),
	.id_offs_map = top_map, .id_offs_map_size = ARRAY_SIZE(top_map),
	.fclks = fixed, .num_fclks = ARRAY_SIZE(fixed),
	.fdivs_offs = 1, .fdivs = factors, .num_fdivs = ARRAY_SIZE(factors),
	.muxes_offs = 7, .muxes = muxes, .num_muxes = ARRAY_SIZE(muxes),
	.type = MTK_CLK_TREE_TOPCKGEN,
};

static const struct mtk_clk_tree infra_tree = {
	.id_offs_map = infra_map, .id_offs_map_size = ARRAY_SIZE(infra_map),
	.gates = gates, .num_gates = ARRAY_SIZE(gates),
	.type = MTK_CLK_TREE_INFRASYS,
};

static const struct udevice_id mt6763_clk_ids[] = {
	{ .compatible = "mediatek,mt6763-apmixed", .data = (ulong)&pll_tree },
	{ .compatible = "mediatek,mt6763-topckgen", .data = (ulong)&top_tree },
	{ .compatible = "mediatek,mt6763-infracfg_ao", .data = (ulong)&infra_tree },
	{ }
};

U_BOOT_DRIVER(mt6763_clk) = {
	.name = "mt6763-clk",
	.id = UCLASS_CLK,
	.of_match = mt6763_clk_ids,
	.probe = mtk_clk_probe,
	.priv_auto = sizeof(struct mtk_clk_priv),
	.ops = &mtk_clk_ops,
};
