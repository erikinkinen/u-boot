// SPDX-License-Identifier: GPL-2.0+
/* MT6877 infrastructure clock gates needed by UFS and PMIC wrapper. */

#include <dm.h>
#include <dt-bindings/clock/mediatek,mt6877-clk.h>

#include "clk-mtk.h"

static const ulong ext_rates[] = { 26000000 };

static const struct mtk_gate_regs ifrao0_regs = {
	.set_ofs = 0x80,
	.clr_ofs = 0x84,
	.sta_ofs = 0x90,
};

static const struct mtk_gate_regs ifrao2_regs = {
	.set_ofs = 0xa4,
	.clr_ofs = 0xa8,
	.sta_ofs = 0xac,
};

static const struct mtk_gate gates[] = {
	GATE_FLAGS(CLK_IFRAO_PMIC_TMR, 0, &ifrao0_regs, 0,
		   CLK_GATE_SETCLR | CLK_PARENT_EXT),
	GATE_FLAGS(CLK_IFRAO_PMIC_AP, 0, &ifrao0_regs, 1,
		   CLK_GATE_SETCLR | CLK_PARENT_EXT),
	GATE_FLAGS(CLK_IFRAO_UNIPRO_SYSCLK, 0, &ifrao2_regs, 11,
		   CLK_GATE_SETCLR | CLK_PARENT_EXT),
	GATE_FLAGS(CLK_IFRAO_UFS_MP_SAP_BCLK, 0, &ifrao2_regs, 13,
		   CLK_GATE_SETCLR | CLK_PARENT_EXT),
	GATE_FLAGS(CLK_IFRAO_UFS, 0, &ifrao2_regs, 28,
		   CLK_GATE_SETCLR | CLK_PARENT_EXT),
	GATE_FLAGS(CLK_IFRAO_AES_UFSFDE, 0, &ifrao2_regs, 29,
		   CLK_GATE_SETCLR | CLK_PARENT_EXT),
};

static const int gate_map[] = {
	[0 ... CLK_IFRAO_NR_CLK - 1] = -1,
	[CLK_IFRAO_PMIC_TMR] = 0,
	[CLK_IFRAO_PMIC_AP] = 1,
	[CLK_IFRAO_UNIPRO_SYSCLK] = 2,
	[CLK_IFRAO_UFS_MP_SAP_BCLK] = 3,
	[CLK_IFRAO_UFS] = 4,
	[CLK_IFRAO_AES_UFSFDE] = 5,
};

static const struct mtk_clk_tree infra_tree = {
	.ext_clk_rates = ext_rates,
	.num_ext_clks = ARRAY_SIZE(ext_rates),
	.id_offs_map = gate_map,
	.id_offs_map_size = ARRAY_SIZE(gate_map),
	.gates = gates,
	.num_gates = ARRAY_SIZE(gates),
	.type = MTK_CLK_TREE_INFRASYS,
};

static const struct udevice_id mt6877_clk_ids[] = {
	{ .compatible = "mediatek,mt6877-infracfg-ao", .data = (ulong)&infra_tree },
	{ }
};

U_BOOT_DRIVER(mt6877_clk) = {
	.name = "mt6877-clk",
	.id = UCLASS_CLK,
	.of_match = mt6877_clk_ids,
	.probe = mtk_clk_probe,
	.priv_auto = sizeof(struct mtk_clk_priv),
	.ops = &mtk_clk_ops,
};
