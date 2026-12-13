// SPDX-License-Identifier: MIT
/* fermi_bridge_dma.c - 40-Bit Coherent Host GTT Page Allocator for GF108M */
#include "fermi_bridge_priv.h"

void fermi_buf_release(struct kref *ref)
{
	struct fermi_dma_buf *buf = container_of(ref, struct fermi_dma_buf, ref);
	struct fermi_dev *fdev = buf->fdev;
	uint32_t i;

	for (i = 0; i < buf->n_pages; i++) {
		if (buf->dma_addrs && buf->dma_addrs[i] &&
		    !dma_mapping_error(&fdev->pdev->dev, buf->dma_addrs[i]))
			dma_unmap_page(&fdev->pdev->dev, buf->dma_addrs[i],
				       PAGE_SIZE, DMA_BIDIRECTIONAL);
		if (buf->pages && buf->pages[i])
			__free_page(buf->pages[i]);
	}
	mutex_lock(&fdev->gtt_lock);
	if (fdev->gtt_used >= buf->size)
		fdev->gtt_used -= buf->size;
	if (fdev->active_bufs > 0)
		fdev->active_bufs--;
	mutex_unlock(&fdev->gtt_lock);
	kvfree(buf->dma_addrs);
	kvfree(buf->pages);
	kfree(buf);
}

struct fermi_dma_buf *fermi_get_buf(struct fermi_file_ctx *ctx, uint32_t h)
{
	struct fermi_dma_buf *buf = NULL;

	if (h == 0 || h > FERMI_BRIDGE_MAX_BUFS)
		return NULL;
	mutex_lock(&ctx->lock);
	buf = ctx->bufs[h - 1U];
	if (buf)
		kref_get(&buf->ref);
	mutex_unlock(&ctx->lock);
	return buf;
}

static int fermi_alloc_pages(struct fermi_dma_buf *buf)
{
	struct device *dev = &buf->fdev->pdev->dev;
	uint32_t i;

	buf->pages = kvcalloc(buf->n_pages, sizeof(struct page *), GFP_KERNEL);
	buf->dma_addrs = kvcalloc(buf->n_pages, sizeof(dma_addr_t), GFP_KERNEL);
	if (!buf->pages || !buf->dma_addrs)
		return -ENOMEM;
	for (i = 0; i < buf->n_pages; i++) {
		struct page *pg = alloc_page(GFP_KERNEL | __GFP_ZERO);
		dma_addr_t da;

		if (!pg)
			return -ENOMEM;
		da = dma_map_page(dev, pg, 0, PAGE_SIZE, DMA_BIDIRECTIONAL);
		if (dma_mapping_error(dev, da) || (da >> 40) != 0) {
			if (!dma_mapping_error(dev, da))
				dma_unmap_page(dev, da, PAGE_SIZE, DMA_BIDIRECTIONAL);
			__free_page(pg);
			return -EIO;
		}
		buf->pages[i] = pg;
		buf->dma_addrs[i] = da;
	}
	return 0;
}

long fermi_dma_ioctl_alloc(struct fermi_file_ctx *ctx, unsigned long arg)
{
	struct fermi_dev *fdev = ctx->fdev;
	struct fermi_dma_alloc req;
	struct fermi_dma_buf *buf;
	uint32_t slot = FERMI_BRIDGE_MAX_BUFS, i;
	uint64_t sz;
	int err;

	if (copy_from_user(&req, (void __user *)arg, sizeof(req)))
		return -EFAULT;
	if (req.size == 0 || req.size > FERMI_BRIDGE_MAX_ALLOC || req.flags != 0)
		return -EINVAL;
	sz = PAGE_ALIGN(req.size);
	mutex_lock(&fdev->gtt_lock);
	if (fdev->gtt_used + sz > FERMI_BRIDGE_MAX_GTT) {
		mutex_unlock(&fdev->gtt_lock);
		return -ENOMEM;
	}
	fdev->gtt_used += sz;
	fdev->active_bufs++;
	mutex_unlock(&fdev->gtt_lock);
	buf = kzalloc(sizeof(*buf), GFP_KERNEL);
	if (!buf) {
		mutex_lock(&fdev->gtt_lock);
		fdev->gtt_used -= sz;
		fdev->active_bufs--;
		mutex_unlock(&fdev->gtt_lock);
		return -ENOMEM;
	}
	kref_init(&buf->ref);
	buf->fdev = fdev;
	buf->size = sz;
	buf->n_pages = (uint32_t)(sz >> PAGE_SHIFT);
	if ((err = fermi_alloc_pages(buf)) != 0)
		goto err_put;
	mutex_lock(&ctx->lock);
	for (i = 0; i < FERMI_BRIDGE_MAX_BUFS; i++)
		if (!ctx->bufs[i]) { slot = i; buf->handle = i + 1U; ctx->bufs[i] = buf; break; }
	mutex_unlock(&ctx->lock);
	if (slot >= FERMI_BRIDGE_MAX_BUFS) { err = -ENOSPC; goto err_put; }
	req.size = sz;
	req.handle = buf->handle;
	req.n_pages = buf->n_pages;
	req.mmap_offset = ((uint64_t)buf->handle) << FERMI_BRIDGE_MMAP_SHIFT;
	req.first_dma_addr = (uint64_t)buf->dma_addrs[0];
	if (copy_to_user((void __user *)arg, &req, sizeof(req))) {
		mutex_lock(&ctx->lock);
		ctx->bufs[slot] = NULL;
		mutex_unlock(&ctx->lock);
		kref_put(&buf->ref, fermi_buf_release);
		return -EFAULT;
	}
	return 0;
err_put:
	kref_put(&buf->ref, fermi_buf_release);
	return err;
}

long fermi_dma_ioctl_pages(struct fermi_file_ctx *ctx, unsigned long arg)
{
	struct fermi_dma_pages req;
	struct fermi_dma_buf *buf;
	uint64_t tmp[64];
	uint32_t done = 0;

	if (copy_from_user(&req, (void __user *)arg, sizeof(req)))
		return -EFAULT;
	if (!req.user_ptr)
		return -EINVAL;
	buf = fermi_get_buf(ctx, req.handle);
	if (!buf)
		return -ENOENT;
	if (req.start_page > buf->n_pages || req.count > buf->n_pages - req.start_page) {
		kref_put(&buf->ref, fermi_buf_release);
		return -EINVAL;
	}
	while (done < req.count) {
		uint32_t k, chunk = min_t(uint32_t, req.count - done, 64U);

		for (k = 0; k < chunk; k++)
			tmp[k] = (uint64_t)buf->dma_addrs[req.start_page + done + k];
		if (copy_to_user((void __user *)(uintptr_t)(req.user_ptr + (uint64_t)done * 8ULL),
				 tmp, chunk * 8U)) {
			kref_put(&buf->ref, fermi_buf_release);
			return -EFAULT;
		}
		done += chunk;
	}
	kref_put(&buf->ref, fermi_buf_release);
	return 0;
}

long fermi_dma_ioctl_free(struct fermi_file_ctx *ctx, unsigned long arg)
{
	struct fermi_dma_free req;
	struct fermi_dma_buf *buf;

	if (copy_from_user(&req, (void __user *)arg, sizeof(req)))
		return -EFAULT;
	if (req.handle == 0 || req.handle > FERMI_BRIDGE_MAX_BUFS)
		return -EINVAL;
	mutex_lock(&ctx->lock);
	buf = ctx->bufs[req.handle - 1U];
	ctx->bufs[req.handle - 1U] = NULL;
	mutex_unlock(&ctx->lock);
	if (!buf)
		return -ENOENT;
	kref_put(&buf->ref, fermi_buf_release);
	return 0;
}

void fermi_dma_release_all(struct fermi_file_ctx *ctx)
{
	uint32_t i;

	mutex_lock(&ctx->lock);
	for (i = 0; i < FERMI_BRIDGE_MAX_BUFS; i++) {
		if (ctx->bufs[i]) {
			kref_put(&ctx->bufs[i]->ref, fermi_buf_release);
			ctx->bufs[i] = NULL;
		}
	}
	mutex_unlock(&ctx->lock);
}
