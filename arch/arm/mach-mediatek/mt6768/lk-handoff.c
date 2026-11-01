// SPDX-License-Identifier: GPL-2.0+
#include <init.h>
#include <hang.h>
#include <wdt.h>
#include <asm/io.h>
#include <linux/bitops.h>
#include <linux/iopoll.h>

#define MT6768_OVL0_BASE		0x1400b000
#define MT6768_OVL2L_BASE		0x1400c000
#define MT6768_RDMA0_BASE		0x1400d000
#define OVL_INTEN		0x004
#define OVL_INTSTA		0x008
#define OVL_EN			0x00c
#define OVL_RST			0x014
#define OVL_FLOW_CTRL_DBG		0x240
#define RDMA_INTEN		0x000
#define RDMA_INTSTA		0x004
#define RDMA_GLOBAL_CON		0x010
#define RDMA_SOFT_RESET		BIT(4)
#define RDMA_RESET_STATE_MASK	GENMASK(10, 8)
#define RDMA_RESET_IDLE		BIT(8)

static int stop_overlay(void __iomem *base)
{
	u32 enabled = readl(base + OVL_EN) & BIT(0);
	u32 state;
	int ret;

	writel(0, base + OVL_INTEN);
	clrbits_le32(base + OVL_EN, BIT(0));
	writel(0, base + OVL_INTSTA);
	if (!enabled)
		return 0;
	ret = readl_poll_sleep_timeout(base + OVL_FLOW_CTRL_DBG, state,
				       (state & GENMASK(9, 0)) == 1 ||
				       (state & GENMASK(9, 0)) == 2, 10, 20000);
	if (!ret)
		return 0;
	/* A stopped inherited pipeline can need the separate OVL reset step. */
	writel(1, base + OVL_RST);
	writel(0, base + OVL_RST);
	ret = readl_poll_sleep_timeout(base + OVL_FLOW_CTRL_DBG, state,
				       state & GENMASK(1, 0), 10, 20000);
	if (ret)
		printf("OVL %p did not become idle: %#x\n", base, state);
	return ret;
}

static int stop_scanout(void)
{
	void __iomem *rdma = (void __iomem *)MT6768_RDMA0_BASE;
	u32 enabled = readl(rdma + RDMA_GLOBAL_CON) & BIT(0);
	u32 state;
	int ret;

	ret = stop_overlay((void __iomem *)MT6768_OVL0_BASE);
	if (ret)
		return ret;
	ret = stop_overlay((void __iomem *)MT6768_OVL2L_BASE);
	if (ret)
		return ret;
	clrbits_le32(rdma + RDMA_GLOBAL_CON, BIT(0));
	writel(0, rdma + RDMA_INTEN);
	writel(0, rdma + RDMA_INTSTA);
	if (!enabled)
		return 0;
	setbits_le32(rdma + RDMA_GLOBAL_CON, RDMA_SOFT_RESET);
	ret = readl_poll_sleep_timeout(rdma + RDMA_GLOBAL_CON, state,
				       (state & RDMA_RESET_STATE_MASK) != RDMA_RESET_IDLE, 10,
				       100000);
	clrbits_le32(rdma + RDMA_GLOBAL_CON, RDMA_SOFT_RESET);
	if (ret) {
		printf("RDMA reset assertion timed out: %#x\n", state);
		return ret;
	}
	ret = readl_poll_sleep_timeout(rdma + RDMA_GLOBAL_CON, state,
				       (state & RDMA_RESET_STATE_MASK) == RDMA_RESET_IDLE, 10,
				       100000);
	if (ret)
		printf("RDMA reset completion timed out: %#x\n", state);
	return ret;
}

void board_preboot_os(void)
{
	int ret = wdt_stop_all();

	if (ret) {
		printf("Watchdog stop failed (%d); refusing OS handoff\n", ret);
		hang();
	}
	/* Stop LK bus masters before the OS replaces the display IOMMU tables. */
	ret = stop_scanout();
	if (ret) {
		printf("Display scanout did not stop (%d); refusing OS handoff\n", ret);
		hang();
	}
}
