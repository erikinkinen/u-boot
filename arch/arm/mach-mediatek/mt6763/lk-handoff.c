// SPDX-License-Identifier: GPL-2.0+
#include <init.h>
#include <hang.h>
#include <wdt.h>
#include <asm/io.h>
#include <linux/bitops.h>
#include <linux/iopoll.h>

#define MT6763_PCM_CON1		((void __iomem *)0x1000601c)
#define MT6763_SPM_WRITE_KEY	0x0b160000
#define MT6763_PCM_WDT_EN		BIT(8)

#define MT6763_OVL0_BASE		0x14008000
#define MT6763_OVL2L_BASE		0x14009000
#define MT6763_RDMA0_BASE		0x1400b000
#define OVL_INTEN		0x004
#define OVL_INTSTA		0x008
#define OVL_EN			0x00c
#define OVL_FLOW_CTRL_DBG		0x240
#define OVL_ENGINE_EN		BIT(0)
#define OVL_STATE_MASK		GENMASK(9, 0)
#define RDMA_INTEN		0x000
#define RDMA_INTSTA		0x004
#define RDMA_GLOBAL_CON		0x010
#define RDMA_ENGINE_EN		BIT(0)
#define RDMA_SOFT_RESET		BIT(4)
#define RDMA_RESET_STATE_MASK	GENMASK(10, 8)
#define RDMA_RESET_IDLE		BIT(8)

static int stop_overlay(void __iomem *base)
{
	u32 enabled = readl(base + OVL_EN) & OVL_ENGINE_EN;
	u32 state;

	writel(0, base + OVL_INTEN);
	clrbits_le32(base + OVL_EN, OVL_ENGINE_EN);
	writel(0, base + OVL_INTSTA);
	/* Inactive engines may be clock gated and have no observable FSM. */
	if (!enabled)
		return 0;

	return readl_poll_sleep_timeout(base + OVL_FLOW_CTRL_DBG, state,
					(state & OVL_STATE_MASK) == 1 ||
					(state & OVL_STATE_MASK) == 2, 10, 20000);
}

static int stop_scanout(void)
{
	void __iomem *rdma = (void __iomem *)MT6763_RDMA0_BASE;
	u32 enabled = readl(rdma + RDMA_GLOBAL_CON) & RDMA_ENGINE_EN;
	u32 state;
	int ret;

	ret = stop_overlay((void __iomem *)MT6763_OVL0_BASE);
	if (ret)
		return ret;
	ret = stop_overlay((void __iomem *)MT6763_OVL2L_BASE);
	if (ret)
		return ret;

	clrbits_le32(rdma + RDMA_GLOBAL_CON, RDMA_ENGINE_EN);
	writel(0, rdma + RDMA_INTEN);
	writel(0, rdma + RDMA_INTSTA);
	if (!enabled)
		return 0;

	/* Match the downstream RDMA reset handshake, preserving other fields. */
	setbits_le32(rdma + RDMA_GLOBAL_CON, RDMA_SOFT_RESET);
	ret = readl_poll_sleep_timeout(rdma + RDMA_GLOBAL_CON, state,
				       (state & RDMA_RESET_STATE_MASK) != RDMA_RESET_IDLE, 10,
				       100000);
	clrbits_le32(rdma + RDMA_GLOBAL_CON, RDMA_SOFT_RESET);
	if (ret)
		return ret;

	return readl_poll_sleep_timeout(rdma + RDMA_GLOBAL_CON, state,
					(state & RDMA_RESET_STATE_MASK) == RDMA_RESET_IDLE, 10,
					100000);
}

void board_preboot_os(void)
{
	int ret = wdt_stop_all();
	u32 con1 = readl(MT6763_PCM_CON1);

	printf("WDT:   Stopped before OS handoff (%d)\n", ret);
	if (ret) {
		printf("Watchdog stop failed; refusing OS handoff\n");
		hang();
	}
	/*
	 * LK also leaves the independent SPM PCM watchdog enabled. Its
	 * inherited program starts a 30-second countdown on the first EINT;
	 * an OS without the vendor SPM completion protocol will then reset.
	 * Stop that watchdog too, without resetting PCM or changing its other
	 * power-management controls. An OS SPM driver may take ownership later.
	 */
	if (con1 & MT6763_PCM_WDT_EN)
		writel(MT6763_SPM_WRITE_KEY |
		       ((con1 & 0xffff) & ~MT6763_PCM_WDT_EN), MT6763_PCM_CON1);

	con1 = readl(MT6763_PCM_CON1);
	printf("WDT:   SPM PCM watchdog %s at OS handoff (CON1=%08x)\n",
	       con1 & MT6763_PCM_WDT_EN ? "still enabled" : "stopped", con1);
	if (con1 & MT6763_PCM_WDT_EN) {
		printf("PCM watchdog stop failed; refusing OS handoff\n");
		hang();
	}

	/* Stop LK's scanout before Linux replaces the display IOMMU mapping. */
	ret = stop_scanout();
	if (ret) {
		printf("Display scanout did not stop (%d); refusing OS handoff\n", ret);
		hang();
	}
}
