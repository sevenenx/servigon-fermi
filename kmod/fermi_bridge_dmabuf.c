// SPDX-License-Identifier: MIT
/* fermi_bridge_dmabuf.c - Linux dma-buf Exporter & Device mmap for GF108M */
#include "fermi_bridge_priv.h"

static int fermi_map_buf_pages(struct fermi_dma_buf *buf, struct vm_area_struct *vma,
			       uint32_t pgoff)
{
	size_t len = vma->vm_end - vma->vm_start;
	uint32_t i, n;
	int err = 0;

	if (len == 0 || (len & ~PAGE_MASK) != 0)
		return -EINVAL;
	n = (uint32_t)(len >> PAGE_SHIFT);
	if (pgoff >= buf->n_pages || n > buf->n_pages - pgoff)
		return -EINVAL;
	vm_flags_set(vma, VM_DONTCOPY | VM_DONTEXPAND | VM_DONTDUMP);
	for (i = 0; i < n && !err; i++)
		err = vm_insert_page(vma, vma->vm_start + ((unsigned long)i << PAGE_SHIFT),
				     buf->pages[pgoff + i]);
	return err;
}

int fermi_dma_mmap(struct fermi_file_ctx *ctx, struct vm_area_struct *vma)
{
	uint64_t off = ((uint64_t)vma->vm_pgoff) << PAGE_SHIFT;
	size_t len = vma->vm_end - vma->vm_start;
	struct fermi_dma_buf *buf;
	int err;

	if (off == FERMI_BRIDGE_MMAP_BAR0 || off == FERMI_BRIDGE_MMAP_BAR1_WC) {
		int bar = (off == FERMI_BRIDGE_MMAP_BAR0) ? 0 : 1;
		resource_size_t phys = pci_resource_start(ctx->fdev->pdev, bar);
		resource_size_t blen = pci_resource_len(ctx->fdev->pdev, bar);

		if (len == 0 || len > blen)
			return -EINVAL;
		vma->vm_page_prot = bar ? pgprot_writecombine(vma->vm_page_prot)
					: pgprot_noncached(vma->vm_page_prot);
		return io_remap_pfn_range(vma, vma->vm_start, phys >> PAGE_SHIFT,
					  len, vma->vm_page_prot);
	}
	if ((off & ((1ULL << FERMI_BRIDGE_MMAP_SHIFT) - 1ULL)) != 0)
		return -EINVAL;
	buf = fermi_get_buf(ctx, (uint32_t)(off >> FERMI_BRIDGE_MMAP_SHIFT));
	if (!buf)
		return -ENOENT;
	err = fermi_map_buf_pages(buf, vma, 0);
	kref_put(&buf->ref, fermi_buf_release);
	return err;
}

static struct sg_table *fermi_db_map(struct dma_buf_attachment *att,
				     enum dma_data_direction dir)
{
	struct fermi_dma_buf *buf = att->dmabuf->priv;
	struct sg_table *sgt = kzalloc(sizeof(*sgt), GFP_KERNEL);
	int err;

	if (!sgt)
		return ERR_PTR(-ENOMEM);
	err = sg_alloc_table_from_pages(sgt, buf->pages, buf->n_pages,
					0, buf->size, GFP_KERNEL);
	if (err) {
		kfree(sgt);
		return ERR_PTR(err);
	}
	err = dma_map_sgtable(att->dev, sgt, dir, 0);
	if (err) {
		sg_free_table(sgt);
		kfree(sgt);
		return ERR_PTR(err);
	}
	return sgt;
}

static void fermi_db_unmap(struct dma_buf_attachment *att,
			   struct sg_table *sgt, enum dma_data_direction dir)
{
	dma_unmap_sgtable(att->dev, sgt, dir, 0);
	sg_free_table(sgt);
	kfree(sgt);
}

static int fermi_db_mmap(struct dma_buf *dmabuf, struct vm_area_struct *vma)
{
	return fermi_map_buf_pages(dmabuf->priv, vma, (uint32_t)vma->vm_pgoff);
}

static int fermi_db_sync(struct dma_buf *dmabuf, enum dma_data_direction dir)
{
	(void)dmabuf;
	(void)dir;
	return 0;
}

static void fermi_db_release(struct dma_buf *dmabuf)
{
	struct fermi_dma_buf *buf = dmabuf->priv;

	if (buf)
		kref_put(&buf->ref, fermi_buf_release);
}

static const struct dma_buf_ops fermi_db_ops = {
	.map_dma_buf      = fermi_db_map,
	.unmap_dma_buf    = fermi_db_unmap,
	.mmap             = fermi_db_mmap,
	.begin_cpu_access = fermi_db_sync,
	.end_cpu_access   = fermi_db_sync,
	.release          = fermi_db_release,
};

long fermi_dmabuf_ioctl_export(struct fermi_file_ctx *ctx, unsigned long arg)
{
	DEFINE_DMA_BUF_EXPORT_INFO(exp);
	struct fermi_dma_export req;
	struct fermi_dma_buf *buf;
	struct dma_buf *dmabuf;
	int fd;

	if (copy_from_user(&req, (void __user *)arg, sizeof(req)))
		return -EFAULT;
	buf = fermi_get_buf(ctx, req.handle);
	if (!buf)
		return -ENOENT;
	exp.ops = &fermi_db_ops;
	exp.size = buf->size;
	exp.flags = O_CLOEXEC | O_RDWR;
	exp.priv = buf;
	dmabuf = dma_buf_export(&exp);
	if (IS_ERR(dmabuf)) {
		kref_put(&buf->ref, fermi_buf_release);
		return PTR_ERR(dmabuf);
	}
	fd = dma_buf_fd(dmabuf, O_CLOEXEC | O_RDWR);
	if (fd < 0) {
		dma_buf_put(dmabuf);
		return fd;
	}
	req.dmabuf_fd = fd;
	return copy_to_user((void __user *)arg, &req, sizeof(req)) ? -EFAULT : 0;
}
