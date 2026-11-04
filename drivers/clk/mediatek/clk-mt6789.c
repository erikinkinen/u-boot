// SPDX-License-Identifier: GPL-2.0+
/* MT6789 UFS clock paths. PLL rates are inherited from firmware. */
#include <dm.h>
#include <dm/lists.h>
#include <dt-bindings/clock/mediatek,mt6789-clk.h>
#include <linux/bitops.h>

#include "clk-mtk.h"

static const ulong ext_rates[] = { 26000000 };

static const struct mtk_pll_data plls[] = {
	{
		.id = CLK_APMIXED_MAINPLL,
		.reg = 0x340,
		.pwr_reg = (0x340) + 0xc,
		.en_mask = (0xff000000) | BIT(0),
		.rst_bar_mask = BIT(23),
		.fmax = 3800000000ULL,
		.pcwbits = 22,
		.pcwibits = 8,
		.pd_reg = (0x340) + 4,
		.pd_shift = 24,
		.pcw_reg = (0x340) + 4
	},
	{
		.id = CLK_APMIXED_UNIVPLL,
		.reg = 0x308,
		.pwr_reg = (0x308) + 0xc,
		.en_mask = (0xff000000) | BIT(0),
		.rst_bar_mask = BIT(23),
		.fmax = 3800000000ULL,
		.pcwbits = 22,
		.pcwibits = 8,
		.pd_reg = (0x308) + 4,
		.pd_shift = 24,
		.pcw_reg = (0x308) + 4
	},
	{
		.id = CLK_APMIXED_MSDCPLL,
		.reg = 0x350,
		.pwr_reg = (0x350) + 0xc,
		.en_mask = (0) | BIT(0),
		.rst_bar_mask = 0,
		.fmax = 3800000000ULL,
		.pcwbits = 22,
		.pcwibits = 8,
		.pd_reg = (0x350) + 4,
		.pd_shift = 24,
		.pcw_reg = (0x350) + 4
	},
};

static const int pll_map[] = {
	[0 ... CLK_APMIXED_MSDCPLL] = -1,
	[CLK_APMIXED_MAINPLL] = 0,
	[CLK_APMIXED_UNIVPLL] = 1,
	[CLK_APMIXED_MSDCPLL] = 2,
};

static const struct mtk_fixed_clk fixed[] = {
	FIXED_CLK(CLK_TOP_F26M, 0, CLK_PARENT_EXT, 26000000),
};

#define PLL_FACTOR(_id, _parent, _div) \
	FACTOR(_id, _parent, 1, _div, CLK_PARENT_APMIXED)

static const struct mtk_fixed_factor factors[] = {
	PLL_FACTOR(CLK_TOP_MAINPLL_D4, CLK_APMIXED_MAINPLL, 4),
	PLL_FACTOR(CLK_TOP_MAINPLL_D4_D2, CLK_APMIXED_MAINPLL, 8),
	PLL_FACTOR(CLK_TOP_MAINPLL_D4_D4, CLK_APMIXED_MAINPLL, 16),
	PLL_FACTOR(CLK_TOP_MAINPLL_D4_D8, CLK_APMIXED_MAINPLL, 32),
	PLL_FACTOR(CLK_TOP_MAINPLL_D6, CLK_APMIXED_MAINPLL, 6),
	PLL_FACTOR(CLK_TOP_MAINPLL_D6_D2, CLK_APMIXED_MAINPLL, 12),
	PLL_FACTOR(CLK_TOP_MAINPLL_D5_D2, CLK_APMIXED_MAINPLL, 10),
	PLL_FACTOR(CLK_TOP_UNIVPLL_D4_D2, CLK_APMIXED_UNIVPLL, 8),
	PLL_FACTOR(CLK_TOP_UNIVPLL_D6, CLK_APMIXED_UNIVPLL, 6),
	PLL_FACTOR(CLK_TOP_UNIVPLL_D4_D4, CLK_APMIXED_UNIVPLL, 16),
	PLL_FACTOR(CLK_TOP_MSDCPLL_D2, CLK_APMIXED_MSDCPLL, 2),
	FACTOR(CLK_TOP_AES_UFSFDE, CLK_TOP_AES_UFSFDE_SEL, 1, 1, CLK_PARENT_TOPCKGEN),
	FACTOR(CLK_TOP_UFS, CLK_TOP_UFS_SEL, 1, 1, CLK_PARENT_TOPCKGEN),
};

static const struct mtk_parent aes_parents[] = {
	TOP_PARENT(CLK_TOP_F26M),
	TOP_PARENT(CLK_TOP_MAINPLL_D4),
	TOP_PARENT(CLK_TOP_MAINPLL_D4_D2),
	TOP_PARENT(CLK_TOP_MAINPLL_D6),
	TOP_PARENT(CLK_TOP_MAINPLL_D4_D4),
	TOP_PARENT(CLK_TOP_UNIVPLL_D4_D2),
	TOP_PARENT(CLK_TOP_UNIVPLL_D6),
};

static const struct mtk_parent ufs_parents[] = {
	TOP_PARENT(CLK_TOP_F26M),
	TOP_PARENT(CLK_TOP_MAINPLL_D4_D4),
	TOP_PARENT(CLK_TOP_MAINPLL_D4_D8),
	TOP_PARENT(CLK_TOP_UNIVPLL_D4_D4),
	TOP_PARENT(CLK_TOP_MAINPLL_D6_D2),
	TOP_PARENT(CLK_TOP_MAINPLL_D5_D2),
	TOP_PARENT(CLK_TOP_MSDCPLL_D2),
};

static const struct mtk_composite muxes[] = {
	MUX_CLR_SET_UPD_FLAGS(CLK_TOP_AES_UFSFDE_SEL, aes_parents,
			      0xd0, 0xd4, 0xd8, 16, 3, 23, 0x8, 19, CLK_MUX_SETCLR_UPD),
	MUX_CLR_SET_UPD_FLAGS(CLK_TOP_UFS_SEL, ufs_parents,
			      0xd0, 0xd4, 0xd8, 24, 3, 31, 0x8, 20, CLK_MUX_SETCLR_UPD),
};

static const int top_map[] = {
	[0 ... CLK_TOP_UFS_SEL] = -1,
	[CLK_TOP_F26M] = 0,
	[CLK_TOP_MAINPLL_D4] = 1,
	[CLK_TOP_MAINPLL_D4_D2] = 2,
	[CLK_TOP_MAINPLL_D4_D4] = 3,
	[CLK_TOP_MAINPLL_D4_D8] = 4,
	[CLK_TOP_MAINPLL_D6] = 5,
	[CLK_TOP_MAINPLL_D6_D2] = 6,
	[CLK_TOP_MAINPLL_D5_D2] = 7,
	[CLK_TOP_UNIVPLL_D4_D2] = 8,
	[CLK_TOP_UNIVPLL_D6] = 9,
	[CLK_TOP_UNIVPLL_D4_D4] = 10,
	[CLK_TOP_MSDCPLL_D2] = 11,
	[CLK_TOP_AES_UFSFDE] = 12,
	[CLK_TOP_UFS] = 13,
	[CLK_TOP_AES_UFSFDE_SEL] = 14,
	[CLK_TOP_UFS_SEL] = 15,
};

static const struct mtk_gate_regs infra2_regs = {
	.set_ofs = 0xa4, .clr_ofs = 0xa8, .sta_ofs = 0xac,
};

#define UFS_GATE(_id, _parent, _bit) \
	GATE_FLAGS(_id, _parent, &infra2_regs, _bit, CLK_GATE_SETCLR | CLK_PARENT_TOPCKGEN)

static const struct mtk_gate gates[] = {
	UFS_GATE(CLK_IFRAO_UNIPRO_SYSCLK, CLK_TOP_UFS, 11),
	UFS_GATE(CLK_IFRAO_UNIPRO_TICK, CLK_TOP_F26M, 12),
	UFS_GATE(CLK_IFRAO_UFS_SAP_BCLK, CLK_TOP_F26M, 13),
	UFS_GATE(CLK_IFRAO_UFS, CLK_TOP_UFS, 28),
	UFS_GATE(CLK_IFRAO_UFS_AES, CLK_TOP_AES_UFSFDE, 29),
};

static const int infra_map[] = {
	[0 ... CLK_IFRAO_UFS_AES] = -1,
	[CLK_IFRAO_UNIPRO_SYSCLK] = 0,
	[CLK_IFRAO_UNIPRO_TICK] = 1,
	[CLK_IFRAO_UFS_SAP_BCLK] = 2,
	[CLK_IFRAO_UFS] = 3,
	[CLK_IFRAO_UFS_AES] = 4,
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
	.muxes_offs = 14, .muxes = muxes, .num_muxes = ARRAY_SIZE(muxes),
	.type = MTK_CLK_TREE_TOPCKGEN,
};

static const struct mtk_clk_tree infra_tree = {
	.id_offs_map = infra_map, .id_offs_map_size = ARRAY_SIZE(infra_map),
	.gates = gates, .num_gates = ARRAY_SIZE(gates),
	.type = MTK_CLK_TREE_INFRASYS,
};

static const struct udevice_id mt6789_clk_ids[] = {
	{ .compatible = "mediatek,mt6789-apmixedsys", .data = (ulong)&pll_tree },
	{ .compatible = "mediatek,mt6789-topckgen", .data = (ulong)&top_tree },
	{ .compatible = "mediatek,mt6789-infracfg_ao", .data = (ulong)&infra_tree },
	{}
};

static int mt6789_clk_bind(struct udevice *dev)
{
	struct udevice *rst;

	if (!IS_ENABLED(CONFIG_RESET_MT6789) ||
	    dev_get_driver_data(dev) != (ulong)&infra_tree)
		return 0;

	return device_bind_driver_to_node(dev, "mt6789-reset", "reset",
					 dev_ofnode(dev), &rst);
}

U_BOOT_DRIVER(mt6789_clk) = {
	.name = "mt6789-clk",
	.id = UCLASS_CLK,
	.of_match = mt6789_clk_ids,
	.bind = mt6789_clk_bind,
	.probe = mtk_clk_probe,
	.priv_auto = sizeof(struct mtk_clk_priv),
	.ops = &mtk_clk_ops,
};
