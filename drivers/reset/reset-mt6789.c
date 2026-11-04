// SPDX-License-Identifier: GPL-2.0+
/* MT6789 infracfg set/clear reset banks. */
#include <asm/io.h>
#include <dm.h>
#include <dt-bindings/reset/mediatek,mt6789-resets.h>
#include <reset-uclass.h>
#include <linux/bitops.h>

struct mt6789_reset_priv {
	void __iomem *base;
};

static const u8 reset_bits[] = {
	[MT6789_INFRA_RST0_LVTS_AP_SWRST] = 0,
	[MT6789_INFRA_RST1_UFSHCI_SWRST] = 15,
	[MT6789_INFRA_RST2_UNIPRO_SWRST] = 7,
	[MT6789_INFRA_RST3_UFS_CRYPTO_SWRST] = 21,
};

static int mt6789_reset_request(struct reset_ctl *rst)
{
	return rst->id < ARRAY_SIZE(reset_bits) ? 0 : -EINVAL;
}

static int mt6789_reset_update(struct reset_ctl *rst, bool assert)
{
	struct mt6789_reset_priv *priv = dev_get_priv(rst->dev);
	u32 offset;

	if (rst->id >= ARRAY_SIZE(reset_bits))
		return -EINVAL;
	offset = 0x120 + rst->id * 0x10 + (assert ? 0 : 4);
	writel(BIT(reset_bits[rst->id]), priv->base + offset);
	return 0;
}

static int mt6789_reset_assert(struct reset_ctl *rst)
{
	return mt6789_reset_update(rst, true);
}

static int mt6789_reset_deassert(struct reset_ctl *rst)
{
	return mt6789_reset_update(rst, false);
}

static const struct reset_ops mt6789_reset_ops = {
	.request = mt6789_reset_request,
	.rst_assert = mt6789_reset_assert,
	.rst_deassert = mt6789_reset_deassert,
};

static int mt6789_reset_probe(struct udevice *dev)
{
	struct mt6789_reset_priv *priv = dev_get_priv(dev);

	priv->base = dev_read_addr_ptr(dev);
	return priv->base ? 0 : -EINVAL;
}

U_BOOT_DRIVER(mt6789_reset) = {
	.name = "mt6789-reset",
	.id = UCLASS_RESET,
	.probe = mt6789_reset_probe,
	.priv_auto = sizeof(struct mt6789_reset_priv),
	.ops = &mt6789_reset_ops,
};
