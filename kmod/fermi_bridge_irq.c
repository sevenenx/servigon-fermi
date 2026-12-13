// SPDX-License-Identifier: MIT
/* fermi_bridge_irq.c - GF108M Hardware MSI Interrupt Engine with Storm Guard */
#include "fermi_bridge_priv.h"

#define NV_PMC_INTR_0     0x000100U
#define NV_PMC_INTR_1     0x000104U
#define NV_PMC_INTR_EN_0  0x000140U
#define NV_PMC_INTR_EN_1  0x000144U
#define NV_PMC_INTR_MSK_0 0x000640U
#define NV_PMC_INTR_MSK_1 0x000644U
#define NV_XVE_MSI_REARM  0x088068U
#define NV_PGRAPH_INTR    0x400100U
#define NV_PGRAPH_NS_INTR 0x400120U
#define NV_PGRAPH_NS_EN   0x400124U
#define NV_PGRAPH_INTR_EN 0x40013CU
#define NV_PMC_GR_BIT     0x00001000U

int fermi_bridge_irq_set(struct fermi_dev *fdev, int enable, u32 mode)
{
	u32 m = mode ? (mode & 3U) : 3U;

	if (!fdev || !fdev->bar0)
		return -ENODEV;
	if (!enable) {
		atomic_set(&fdev->irq_armed, 0);
		writel(0, fdev->bar0 + NV_PMC_INTR_EN_0);
		writel(0, fdev->bar0 + NV_PMC_INTR_EN_1);
		readl(fdev->bar0 + NV_PMC_INTR_EN_0);
		return 0;
	}
	if (!fdev->msi_enabled)
		return -ENODEV;
	fdev->irq_mode = m;
	atomic_set(&fdev->spurious_run, 0);
	writel(0, fdev->bar0 + NV_PMC_INTR_EN_0);
	writel(0, fdev->bar0 + NV_PMC_INTR_EN_1);
	writel((m & 1U) ? NV_PMC_GR_BIT : 0U, fdev->bar0 + NV_PMC_INTR_MSK_0);
	writel((m & 2U) ? NV_PMC_GR_BIT : 0U, fdev->bar0 + NV_PMC_INTR_MSK_1);
	writel(0xFFFFFFFFU, fdev->bar0 + NV_PGRAPH_INTR);
	writel(0xFFFFFFFFU, fdev->bar0 + NV_PGRAPH_NS_INTR);
	writel((m & 1U) ? 0x00000001U : 0U, fdev->bar0 + NV_PGRAPH_INTR_EN);
	writel((m & 2U) ? 0x00000002U : 0U, fdev->bar0 + NV_PGRAPH_NS_EN);
	atomic_set(&fdev->irq_armed, 1);
	writel((m & 1U) ? 1U : 0U, fdev->bar0 + NV_PMC_INTR_EN_0);
	writel((m & 2U) ? 1U : 0U, fdev->bar0 + NV_PMC_INTR_EN_1);
	writeb(0xFF, fdev->bar0 + NV_XVE_MSI_REARM);
	return 0;
}

irqreturn_t fermi_bridge_isr(int irq, void *data)
{
	struct fermi_dev *fdev = data;
	u32 s0, s1, g0 = 0, g1 = 0;

	(void)irq;
	if (!fdev->bar0)
		return IRQ_NONE;
	s0 = readl(fdev->bar0 + NV_PMC_INTR_0);
	s1 = readl(fdev->bar0 + NV_PMC_INTR_1);
	if (!s0 && !s1)
		return IRQ_NONE;
	writel(0, fdev->bar0 + NV_PMC_INTR_EN_0);
	writel(0, fdev->bar0 + NV_PMC_INTR_EN_1);
	if (s0 & NV_PMC_GR_BIT) {
		g0 = readl(fdev->bar0 + NV_PGRAPH_INTR);
		if (g0)
			writel(g0, fdev->bar0 + NV_PGRAPH_INTR);
	}
	if (s1 & NV_PMC_GR_BIT) {
		g1 = readl(fdev->bar0 + NV_PGRAPH_NS_INTR);
		if (g1)
			writel(g1, fdev->bar0 + NV_PGRAPH_NS_INTR);
	}
	if (s0 & ~NV_PMC_GR_BIT)
		writel(NV_PMC_GR_BIT, fdev->bar0 + NV_PMC_INTR_MSK_0);
	if (s1 & ~NV_PMC_GR_BIT)
		writel(NV_PMC_GR_BIT, fdev->bar0 + NV_PMC_INTR_MSK_1);
	fdev->last_intr = (s0 & 0xFFFFU) | ((s1 & 0xFFFFU) << 16);
	if (g0 || g1) {
		atomic_set(&fdev->spurious_run, 0);
		atomic64_inc(&fdev->irq_cnt);
	} else if (atomic_inc_return(&fdev->spurious_run) > 256) {
		atomic_set(&fdev->irq_armed, 0);
		dev_warn_ratelimited(&fdev->pdev->dev,
				     "fermi_bridge: MSI storm guard disarmed (s0=0x%x s1=0x%x)\n",
				     s0, s1);
		wake_up_interruptible_all(&fdev->irq_wq);
		return IRQ_HANDLED;
	}
	if (atomic_read(&fdev->irq_armed)) {
		u32 m = fdev->irq_mode ? fdev->irq_mode : 3U;

		writel((m & 1U) ? 1U : 0U, fdev->bar0 + NV_PMC_INTR_EN_0);
		writel((m & 2U) ? 1U : 0U, fdev->bar0 + NV_PMC_INTR_EN_1);
		writeb(0xFF, fdev->bar0 + NV_XVE_MSI_REARM);
	}
	wake_up_interruptible_all(&fdev->irq_wq);
	return IRQ_HANDLED;
}

long fermi_ioctl_wait_irq(struct fermi_file_ctx *ctx, unsigned long arg)
{
	struct fermi_dev *fdev = ctx->fdev;
	struct fermi_irq_wait req;
	long rem;

	if (copy_from_user(&req, (void __user *)arg, sizeof(req)))
		return -EFAULT;
	if (req.timeout_ms == 0 || req.timeout_ms > 10000U)
		req.timeout_ms = 1000U;
	rem = wait_event_interruptible_timeout(
		fdev->irq_wq,
		(uint64_t)atomic64_read(&fdev->irq_cnt) >= req.min_seq,
		msecs_to_jiffies(req.timeout_ms));
	if (rem < 0)
		return rem;
	req.irq_count = (uint64_t)atomic64_read(&fdev->irq_cnt);
	req.last_intr = fdev->last_intr;
	ctx->seen_irq = req.irq_count;
	if (copy_to_user((void __user *)arg, &req, sizeof(req)))
		return -EFAULT;
	return rem == 0 ? -ETIMEDOUT : 0;
}

ssize_t fermi_irq_read(struct file *filp, char __user *ubuf, size_t len, loff_t *ppos)
{
	struct fermi_file_ctx *ctx = filp->private_data;
	struct fermi_dev *fdev = ctx->fdev;
	uint64_t cnt;
	int err;

	(void)ppos;
	if (len < sizeof(cnt))
		return -EINVAL;
	cnt = (uint64_t)atomic64_read(&fdev->irq_cnt);
	if (cnt <= ctx->seen_irq) {
		if (filp->f_flags & O_NONBLOCK)
			return -EAGAIN;
		err = wait_event_interruptible(
			fdev->irq_wq,
			(uint64_t)atomic64_read(&fdev->irq_cnt) > ctx->seen_irq);
		if (err)
			return err;
		cnt = (uint64_t)atomic64_read(&fdev->irq_cnt);
	}
	ctx->seen_irq = cnt;
	if (copy_to_user(ubuf, &cnt, sizeof(cnt)))
		return -EFAULT;
	return sizeof(cnt);
}

__poll_t fermi_irq_poll(struct file *filp, poll_table *wait)
{
	struct fermi_file_ctx *ctx = filp->private_data;

	poll_wait(filp, &ctx->fdev->irq_wq, wait);
	return (uint64_t)atomic64_read(&ctx->fdev->irq_cnt) > ctx->seen_irq
		? (EPOLLIN | EPOLLRDNORM) : 0;
}
