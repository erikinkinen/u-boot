// SPDX-License-Identifier: GPL-2.0+
/* MediaTek mobile MUSB gadget glue; PHY layout follows Linux mediatek.c. */
#include <dm.h>
#include <generic-phy.h>
#include <linux/usb/gadget.h>
#include "musb_uboot.h"

#define MTK_USB_L1INTM	0xa4
#define MTK_MUSB_RXTOGEN	0x82
#define MTK_MUSB_TXTOGEN	0x86

struct mtk_mobile_glue {
	struct musb_host_data mdata;
	struct device dev;
	struct phy phy;
};

static struct musb_fifo_cfg mtk_mobile_fifos[] = {
	MUSB_EP_FIFO_SINGLE(1, FIFO_TX, 512),
	MUSB_EP_FIFO_SINGLE(1, FIFO_RX, 512),
	MUSB_EP_FIFO_SINGLE(2, FIFO_TX, 512),
	MUSB_EP_FIFO_SINGLE(2, FIFO_RX, 512),
	MUSB_EP_FIFO_SINGLE(3, FIFO_TX, 512),
	MUSB_EP_FIFO_SINGLE(3, FIFO_RX, 512),
	MUSB_EP_FIFO_SINGLE(4, FIFO_TX, 512),
	MUSB_EP_FIFO_SINGLE(4, FIFO_RX, 512),
	MUSB_EP_FIFO_SINGLE(5, FIFO_TX, 512),
	MUSB_EP_FIFO_SINGLE(5, FIFO_RX, 512),
	MUSB_EP_FIFO_SINGLE(6, FIFO_TX, 1024),
	MUSB_EP_FIFO_SINGLE(6, FIFO_RX, 1024),
	MUSB_EP_FIFO_SINGLE(7, FIFO_TX, 512),
	MUSB_EP_FIFO_SINGLE(7, FIFO_RX, 64),
};

static struct musb_hdrc_config mtk_mobile_config = {
	.fifo_cfg = mtk_mobile_fifos,
	.fifo_cfg_size = ARRAY_SIZE(mtk_mobile_fifos),
	.multipoint = true,
	.dyn_fifo = true,
	.num_eps = 8,
	.ram_bits = 11,
};

static irqreturn_t mtk_mobile_interrupt(int irq, void *data)
{
	struct musb *musb = data;

	/* MediaTek interrupt status registers are write-one-to-clear. */
	musb->int_usb = musb_readb(musb->mregs, MUSB_INTRUSB);
	musb_writeb(musb->mregs, MUSB_INTRUSB, musb->int_usb);
	musb->int_tx = musb_readw(musb->mregs, MUSB_INTRTX);
	musb_writew(musb->mregs, MUSB_INTRTX, musb->int_tx);
	musb->int_rx = musb_readw(musb->mregs, MUSB_INTRRX);
	musb_writew(musb->mregs, MUSB_INTRRX, musb->int_rx);

	if (musb->int_usb & MUSB_INTR_RESET) {
		musb_ep_select(musb->mregs, 0);
		musb_writeb(musb->mregs, MUSB_FADDR, 0);
	}

	if (musb->int_usb || musb->int_tx || musb->int_rx)
		return musb_interrupt(musb);

	return IRQ_NONE;
}

static int mtk_mobile_init(struct musb *musb)
{
	musb->isr = mtk_mobile_interrupt;
	musb_writew(musb->mregs, MTK_MUSB_TXTOGEN, 0xffff);
	musb_writew(musb->mregs, MTK_MUSB_RXTOGEN, 0xffff);
	/* TX, RX and common interrupts only: this driver does not use DMA. */
	musb_writel(musb->mregs, MTK_USB_L1INTM, GENMASK(2, 0));
	return 0;
}

static const struct musb_platform_ops mtk_mobile_ops = {
	.init = mtk_mobile_init,
};

static int mtk_mobile_probe(struct udevice *dev)
{
	struct mtk_mobile_glue *glue = dev_get_priv(dev);
	struct musb_hdrc_platform_data pdata = {
		.mode = MUSB_PERIPHERAL,
		.platform_ops = &mtk_mobile_ops,
		.config = &mtk_mobile_config,
	};
	void *base = dev_read_addr_ptr(dev);
	int ret;

	if (!base)
		return -EINVAL;

	ret = generic_phy_get_by_name(dev, "usb", &glue->phy);
	if (ret)
		return ret;
	ret = generic_phy_init(&glue->phy);
	if (ret)
		return ret;
	ret = generic_phy_power_on(&glue->phy);
	if (ret)
		goto exit_phy;

	glue->mdata.host = musb_init_controller(&pdata, &glue->dev, base);
	if (!glue->mdata.host) {
		ret = -EIO;
		goto power_off;
	}
	ret = usb_add_gadget_udc(&glue->dev, &glue->mdata.host->g);
	if (!ret)
		return 0;

	musb_stop(glue->mdata.host);
	free(glue->mdata.host);
power_off:
	generic_phy_power_off(&glue->phy);
exit_phy:
	generic_phy_exit(&glue->phy);
	return ret;
}

static int mtk_mobile_remove(struct udevice *dev)
{
	struct mtk_mobile_glue *glue = dev_get_priv(dev);

	usb_del_gadget_udc(&glue->mdata.host->g);
	musb_stop(glue->mdata.host);
	free(glue->mdata.host);
	generic_phy_power_off(&glue->phy);
	return generic_phy_exit(&glue->phy);
}

static int mtk_mobile_handle_interrupts(struct udevice *dev)
{
	struct mtk_mobile_glue *glue = dev_get_priv(dev);

	glue->mdata.host->isr(0, glue->mdata.host);
	return 0;
}

static const struct usb_gadget_generic_ops mtk_mobile_gadget_ops = {
	.handle_interrupts = mtk_mobile_handle_interrupts,
};

static const struct udevice_id mtk_mobile_ids[] = {
	{ .compatible = "mediatek,mt6763-musb" },
	{ .compatible = "mediatek,mt6768-musb" },
	{ .compatible = "mediatek,mt6789-musb" },
	{ }
};

U_BOOT_DRIVER(mtk_mobile_musb) = {
	.name = "mtk-mobile-musb",
	.id = UCLASS_USB_GADGET_GENERIC,
	.of_match = mtk_mobile_ids,
	.ops = &mtk_mobile_gadget_ops,
	.probe = mtk_mobile_probe,
	.remove = mtk_mobile_remove,
	.priv_auto = sizeof(struct mtk_mobile_glue),
};
