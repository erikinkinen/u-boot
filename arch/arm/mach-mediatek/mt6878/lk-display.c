// SPDX-License-Identifier: GPL-2.0+
#include <bootm.h>
#include <hang.h>

#include <asm/io.h>
#include <linux/bitops.h>
#include <linux/iopoll.h>

#define MT6878_OVL0_2L_BASE	0x14002000
#define MT6878_OVL0_2L_LAYERS	2
#define OVL_INTEN		0x004
#define OVL_INTSTA		0x008
#define OVL_EN			0x00c
#define OVL_ENABLE		BIT(0)
#define OVL_RST			0x014
#define OVL_RESET		(BIT(28) | BIT(0))
#define OVL_SRC_CON		0x02c
#define OVL_RDMA_CTRL(n)	(0x0c0 + 0x20 * (n))
#define OVL_FLOW_CTRL_DBG	0x240
#define OVL_STATE_MASK		GENMASK(9, 0)
#define OVL_STATE_IDLE		BIT(0)
#define OVL_STATE_WAIT_SOF	BIT(1)

static int ovl_wait_idle(void __iomem *ovl)
{
	u32 state;

	/* With the engine disabled, no new start of frame can arrive. */
	return readl_poll_sleep_timeout(ovl + OVL_FLOW_CTRL_DBG, state,
					(state & OVL_STATE_MASK) == OVL_STATE_IDLE ||
					(state & OVL_STATE_MASK) == OVL_STATE_WAIT_SOF,
					10, 20000);
}

void board_quiesce_devices(void)
{
	void __iomem *ovl = (void __iomem *)MT6878_OVL0_2L_BASE;
	u32 enabled = readl(ovl + OVL_EN) & OVL_ENABLE;
	int i;

	writel(0, ovl + OVL_INTEN);
	clrbits_le32(ovl + OVL_EN, OVL_ENABLE);
	writel(0, ovl + OVL_SRC_CON);
	for (i = 0; i < MT6878_OVL0_2L_LAYERS; i++)
		writel(0, ovl + OVL_RDMA_CTRL(i));
	writel(0, ovl + OVL_INTSTA);
	if (!enabled || !ovl_wait_idle(ovl))
		return;

	/* A frame left in flight by LK may need an overlay reset. */
	writel(OVL_RESET, ovl + OVL_RST);
	writel(0, ovl + OVL_RST);
	if (ovl_wait_idle(ovl)) {
		printf("OVL0_2L still busy (%#x), refusing OS handoff\n",
		       readl(ovl + OVL_FLOW_CTRL_DBG));
		hang();
	}
}
