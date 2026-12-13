// SPDX-License-Identifier: MIT
/* fermi_bridge_main.c - Minimal Ring-0 PCI/DMA-BUF/MSI Micro-Bridge for GF108M (01:00.0) */
#include <linux/module.h>
#include "fermi_bridge_priv.h"

#define FERMI_PCI_VID 0x10DE
#define FERMI_PCI_DID 0x0DEF

static struct fermi_dev *g_fdev;

static int fermi_open(struct inode *ino, struct file *filp)
{
	struct fermi_file_ctx *ctx;
	(void)ino;
	if (!g_fdev) return -ENODEV;
	ctx = kzalloc(sizeof(*ctx), GFP_KERNEL);
	if (!ctx) return -ENOMEM;
	ctx->fdev = g_fdev;
	ctx->seen_irq = (uint64_t)atomic64_read(&g_fdev->irq_cnt);
	mutex_init(&ctx->lock);
	filp->private_data = ctx;
	return 0;
}

static int fermi_release(struct inode *ino, struct file *filp)
{
	struct fermi_file_ctx *ctx = filp->private_data;
	(void)ino;
	if (!ctx) return 0;
	if (ctx->armed_irq) fermi_bridge_irq_set(ctx->fdev, 0, 0);
	fermi_dma_release_all(ctx);
	kfree(ctx);
	return 0;
}

static long fermi_ioctl_info(struct fermi_dev *fdev, unsigned long arg)
{
	struct fermi_bridge_info info = { 0 };
	u16 lnksta = 0;

	info.abi_version = FERMI_BRIDGE_ABI_VER;
	info.vendor_id = fdev->pdev->vendor;
	info.device_id = fdev->pdev->device;
	info.pci_bus = fdev->pdev->bus ? fdev->pdev->bus->number : 0;
	info.pci_devfn = fdev->pdev->devfn;
	info.bar0_phys = pci_resource_start(fdev->pdev, 0);
	info.bar0_size = pci_resource_len(fdev->pdev, 0);
	info.bar1_phys = pci_resource_start(fdev->pdev, 1);
	info.bar1_size = pci_resource_len(fdev->pdev, 1);
	info.msi_enabled = (uint32_t)(fdev->msi_enabled ? 1U : 0U) |
			   (uint32_t)(atomic_read(&fdev->irq_armed) ? 2U : 0U) |
			   (uint32_t)(fdev->kms_active ? 4U : 0U);
	info.irq_num = (uint32_t)fdev->irq_num;
	info.irq_count = (uint64_t)atomic64_read(&fdev->irq_cnt);
	mutex_lock(&fdev->gtt_lock);
	info.gtt_used_bytes = fdev->gtt_used;
	info.active_bufs = fdev->active_bufs;
	mutex_unlock(&fdev->gtt_lock);
	info.gtt_max_bytes = FERMI_BRIDGE_MAX_GTT;
	pcie_capability_read_word(fdev->pdev, PCI_EXP_LNKSTA, &lnksta);
	info.pcie_link_gen = lnksta & PCI_EXP_LNKSTA_CLS;
	return copy_to_user((void __user *)arg, &info, sizeof(info)) ? -EFAULT : 0;
}

static long fermi_ioctl(struct file *filp, unsigned int cmd, unsigned long arg)
{
	struct fermi_file_ctx *ctx = filp->private_data;
	struct fermi_irq_ctl ic;

	switch (cmd) {
	case FERMI_IOC_INFO:          return fermi_ioctl_info(ctx->fdev, arg);
	case FERMI_IOC_ALLOC_DMA:     return fermi_dma_ioctl_alloc(ctx, arg);
	case FERMI_IOC_GET_PAGES:     return fermi_dma_ioctl_pages(ctx, arg);
	case FERMI_IOC_FREE_DMA:      return fermi_dma_ioctl_free(ctx, arg);
	case FERMI_IOC_EXPORT_DMABUF: return fermi_dmabuf_ioctl_export(ctx, arg);
	case FERMI_IOC_IRQ_CTL:
		if (copy_from_user(&ic, (void __user *)arg, sizeof(ic)))
			return -EFAULT;
		ctx->armed_irq = ic.enable ? 1 : 0;
		return fermi_bridge_irq_set(ctx->fdev, ctx->armed_irq, ic.mask);
	case FERMI_IOC_WAIT_IRQ:      return fermi_ioctl_wait_irq(ctx, arg);
	default:                      return -ENOTTY;
	}
}

static int fermi_mmap_op(struct file *filp, struct vm_area_struct *vma)
{
	return fermi_dma_mmap(filp->private_data, vma);
}

static const struct file_operations fermi_fops = {
	.owner = THIS_MODULE, .open = fermi_open, .release = fermi_release,
	.read = fermi_irq_read, .unlocked_ioctl = fermi_ioctl,
	.poll = fermi_irq_poll, .mmap = fermi_mmap_op,
};

static int fermi_probe(struct pci_dev *pdev, const struct pci_device_id *id)
{
	struct fermi_dev *fdev;
	int err;

	(void)id;
	if (pci_domain_nr(pdev->bus) != 0 || pdev->bus->number != 1 || pdev->devfn != 0) return -ENODEV;
	fdev = kzalloc(sizeof(*fdev), GFP_KERNEL);
	if (!fdev) return -ENOMEM;
	fdev->pdev = pdev;
	mutex_init(&fdev->gtt_lock);
	mutex_init(&fdev->disp_lock);
	init_waitqueue_head(&fdev->irq_wq);
	if ((err = pci_enable_device(pdev)) != 0) goto err_free;
	pci_set_master(pdev);
	if ((err = dma_set_mask_and_coherent(&pdev->dev, DMA_BIT_MASK(40))) != 0) goto err_dis;
	fdev->bar0 = pci_iomap_range(pdev, 0, 0, 0x800000);
	if (!fdev->bar0) { err = -ENOMEM; goto err_dis; }
	fermi_bridge_irq_set(fdev, 0, 0);
	if (pci_alloc_irq_vectors(pdev, 1, 1, PCI_IRQ_MSI) == 1) {
		fdev->irq_num = pci_irq_vector(pdev, 0);
		if (request_irq(fdev->irq_num, fermi_bridge_isr, 0, "fermi_bridge", fdev) == 0)
			fdev->msi_enabled = 1;
		else
			pci_free_irq_vectors(pdev);
	}
	if ((err = alloc_chrdev_region(&fdev->devt, 0, 1, "fermi_bridge")) != 0) goto err_irq;
	cdev_init(&fdev->cdev, &fermi_fops);
	fdev->cdev.owner = THIS_MODULE;
	if ((err = cdev_add(&fdev->cdev, fdev->devt, 1)) != 0) goto err_chr;
	fdev->cls = class_create("fermi_bridge");
	if (IS_ERR(fdev->cls)) { err = PTR_ERR(fdev->cls); goto err_cdev; }
	fdev->devnode = device_create(fdev->cls, &pdev->dev, fdev->devt, NULL, "fermi0");
	if (IS_ERR(fdev->devnode)) { err = PTR_ERR(fdev->devnode); goto err_cls; }
	pci_set_drvdata(pdev, fdev);
	g_fdev = fdev;
	if (fermi_kms_init(fdev) != 0)
		dev_warn(&pdev->dev, "fermi_bridge: DRM/KMS init skipped (pure /dev/fermi0 mode)\n");
	dev_info(&pdev->dev, "fermi_bridge v4.1 ready (/dev/fermi0, KMS=%d, EVO=%d, MSI=%d irq=%d, 40b DMA)\n",
		 fdev->kms_active, fdev->evo_ready, fdev->msi_enabled, fdev->irq_num);
	return 0;
err_cls:  class_destroy(fdev->cls);
err_cdev: cdev_del(&fdev->cdev);
err_chr:  unregister_chrdev_region(fdev->devt, 1);
err_irq:
	if (fdev->msi_enabled) { free_irq(fdev->irq_num, fdev); pci_free_irq_vectors(pdev); }
	pci_iounmap(pdev, fdev->bar0);
err_dis:  pci_disable_device(pdev);
err_free: kfree(fdev);
	return err;
}

static void fermi_remove(struct pci_dev *pdev)
{
	struct fermi_dev *fdev = pci_get_drvdata(pdev);

	if (!fdev)
		return;
	g_fdev = NULL;
	fermi_kms_fini(fdev);
	fermi_bridge_irq_set(fdev, 0, 0);
	device_destroy(fdev->cls, fdev->devt);
	class_destroy(fdev->cls);
	cdev_del(&fdev->cdev);
	unregister_chrdev_region(fdev->devt, 1);
	if (fdev->msi_enabled) { free_irq(fdev->irq_num, fdev); pci_free_irq_vectors(pdev); }
	pci_iounmap(pdev, fdev->bar0);
	pci_disable_device(pdev);
	kfree(fdev);
}

static int fermi_pm_resume(struct device *dev)
{
	struct fermi_dev *fdev = dev_get_drvdata(dev);
	if (fdev) fermi_kms_resume(fdev);
	return 0;
}

static DEFINE_SIMPLE_DEV_PM_OPS(fermi_pm_ops, NULL, fermi_pm_resume);

static const struct pci_device_id fermi_ids[] = {
	{ PCI_DEVICE(FERMI_PCI_VID, FERMI_PCI_DID) }, { 0 }
};
MODULE_DEVICE_TABLE(pci, fermi_ids);

static struct pci_driver fermi_pci_drv = {
	.name = "fermi_bridge", .id_table = fermi_ids,
	.probe = fermi_probe, .remove = fermi_remove,
	.driver = { .pm = pm_sleep_ptr(&fermi_pm_ops) },
};
module_pci_driver(fermi_pci_drv);

MODULE_LICENSE("Dual MIT/GPL");
MODULE_AUTHOR("Fermi-Servigon");
MODULE_DESCRIPTION("Minimal Ring-0 PCI/DMA-BUF/MSI Micro-Bridge for GF108M (01:00.0)");
MODULE_IMPORT_NS("DMA_BUF");
