// SPDX-License-Identifier: MIT
/* fermi_bridge_vram.c - Zero-MMU, Zero-BAR3 Pure PRAMIN + 60 FPS Dirty-Span 64b Upload */
#include "fermi_bridge_priv.h"

#define NV_PBUS_BAR0_WIN   0x001700U
#define NV_PRAMIN_BASE     0x700000U
#define NV_PBFB_FLUSH      0x070000U
#define NV_PBFB_MEM_AMOUNT 0x10F20CU

static inline u32 v_rd(struct fermi_dev *d, u32 r) { return readl(d->bar0 + r); }
static inline void v_wr(struct fermi_dev *d, u32 r, u32 v) { writel(v, d->bar0 + r); }

void fermi_vram_flush(struct fermi_dev *d)
{
	int t;
	if (!d || !d->bar0) return;
	v_wr(d, NV_PBFB_FLUSH, 1U);
	for (t = 0; t < 2000; t++) {
		if (!(v_rd(d, NV_PBFB_FLUSH) & 3U))
			break;
		udelay(2);
	}
}

void fermi_vram_wr32(struct fermi_dev *d, u64 phys, u32 val)
{
	u32 old_win = v_rd(d, NV_PBUS_BAR0_WIN);
	v_wr(d, NV_PBUS_BAR0_WIN, (u32)(phys >> 16));
	v_wr(d, NV_PRAMIN_BASE + (u32)(phys & 0xFFFFU), val);
	v_wr(d, NV_PBUS_BAR0_WIN, old_win);
}

u32 fermi_vram_rd32(struct fermi_dev *d, u64 phys)
{
	u32 old_win = v_rd(d, NV_PBUS_BAR0_WIN), val;
	v_wr(d, NV_PBUS_BAR0_WIN, (u32)(phys >> 16));
	val = v_rd(d, NV_PRAMIN_BASE + (u32)(phys & 0xFFFFU));
	v_wr(d, NV_PBUS_BAR0_WIN, old_win);
	return val;
}

void fermi_vram_zero(struct fermi_dev *d, u64 phys, u32 bytes)
{
	u32 off = 0, i;
	while (off < bytes) {
		u64 p = phys + off;
		u32 old_win = v_rd(d, NV_PBUS_BAR0_WIN);
		u32 wo = (u32)(p & 0xFFFFU);
		u32 chunk = min_t(u32, bytes - off, 0x10000U - wo);
		v_wr(d, NV_PBUS_BAR0_WIN, (u32)(p >> 16));
		for (i = 0; i + 8U <= chunk; i += 8U)
			writeq(0ULL, d->bar0 + NV_PRAMIN_BASE + wo + i);
		for (; i + 4U <= chunk; i += 4U)
			v_wr(d, NV_PRAMIN_BASE + wo + i, 0U);
		v_wr(d, NV_PBUS_BAR0_WIN, old_win);
		off += chunk;
		cond_resched();
	}
}

static void pramin_write_span(struct fermi_dev *d, u32 *cur_win, u64 phys, const u8 *s, u32 bytes)
{
	u32 off = 0, i;
	while (off < bytes) {
		u64 p = phys + off;
		u32 win = (u32)(p >> 16);
		u32 wo = (u32)(p & 0xFFFFU);
		u32 chunk = min_t(u32, bytes - off, 0x10000U - wo);
		if (win != *cur_win) {
			v_wr(d, NV_PBUS_BAR0_WIN, win);
			*cur_win = win;
		}
		for (i = 0; i + 8U <= chunk; i += 8U) {
			u64 q;
			memcpy(&q, s + off + i, 8U);
			writeq(q, d->bar0 + NV_PRAMIN_BASE + wo + i);
		}
		for (; i + 4U <= chunk; i += 4U) {
			u32 w;
			memcpy(&w, s + off + i, 4U);
			v_wr(d, NV_PRAMIN_BASE + wo + i, w);
		}
		off += chunk;
	}
}

void fermi_vram_copy_in(struct fermi_dev *d, u64 phys, const void *src, u32 bytes)
{
	u32 old_win = v_rd(d, NV_PBUS_BAR0_WIN), cur_win = old_win;
	pramin_write_span(d, &cur_win, phys, src, bytes);
	v_wr(d, NV_PBUS_BAR0_WIN, old_win);
}

int fermi_vram_probe(struct fermi_dev *d)
{
	u64 test_addr = FERMI_DISP_VRAM_BASE + FERMI_DISP_PB_OFF + 0xFF0U;
	u32 orig, rb;

	if (!d || !d->bar0) return -ENODEV;
	if (!v_rd(d, NV_PBFB_MEM_AMOUNT)) {
		dev_warn(&d->pdev->dev, "fermi_bridge: DDR3 not initialized yet (run fermi-devinit); skipping PRAMIN/EVO\n");
		return -EAGAIN;
	}
	mutex_lock(&d->disp_lock);
	orig = fermi_vram_rd32(d, test_addr);
	fermi_vram_wr32(d, test_addr, 0x5A3CC3A5U);
	fermi_vram_flush(d);
	rb = fermi_vram_rd32(d, test_addr);
	fermi_vram_wr32(d, test_addr, orig);
	fermi_vram_flush(d);
	mutex_unlock(&d->disp_lock);
	if (rb != 0x5A3CC3A5U) {
		dev_warn(&d->pdev->dev, "fermi_bridge: PRAMIN VRAM probe failed (got 0x%08x)\n", rb);
		return -EIO;
	}
	d->vram_ready = 1;
	return 0;
}

void fermi_vram_fini(struct fermi_dev *d)
{
	int i;
	if (!d) return;
	for (i = 0; i < (int)FERMI_HEADS; i++) {
		vfree(d->fb_shadow[i]);
		d->fb_shadow[i] = NULL;
		d->fb_shadow_pitch[i] = 0;
		d->fb_shadow_h[i] = 0;
	}
}

void fermi_evo_upload_fb(struct fermi_dev *d, u8 head, const void *src, u32 src_pitch, u32 w, u32 h)
{
	u64 base;
	u32 dst_pitch, row, qwords, y, old_win, cur_win, dirty = 0;
	int full = 0;

	if (!d || !d->vram_ready || !src || head >= FERMI_HEADS) return;
	base = FERMI_DISP_VRAM_BASE + (head ? FERMI_DISP_FB1_OFF : FERMI_DISP_FB0_OFF);
	dst_pitch = d->head_pitch[head] ? d->head_pitch[head] : ALIGN(w * 4U, 256U);
	row = min(src_pitch, dst_pitch) & ~7U;
	if (!row) return;
	if ((u64)dst_pitch * h > FERMI_DISP_FB_MAXSZ) h = FERMI_DISP_FB_MAXSZ / dst_pitch;
	mutex_lock(&d->disp_lock);
	if (!d->fb_shadow[head])
		d->fb_shadow[head] = vzalloc(FERMI_DISP_FB_MAXSZ);
	if (!d->fb_shadow[head] || d->fb_shadow_pitch[head] != dst_pitch || d->fb_shadow_h[head] != h) {
		d->fb_shadow_pitch[head] = dst_pitch;
		d->fb_shadow_h[head] = h;
		full = 1;
	}
	old_win = v_rd(d, NV_PBUS_BAR0_WIN);
	cur_win = old_win;
	qwords = row >> 3;
	for (y = 0; y < h; y++) {
		const u8 *sr = (const u8 *)src + (size_t)y * src_pitch;
		u8 *sh = d->fb_shadow[head] ? (d->fb_shadow[head] + (size_t)y * dst_pitch) : NULL;
		if (full || !sh) {
			if (sh) memcpy(sh, sr, row);
			pramin_write_span(d, &cur_win, base + (u64)y * dst_pitch, sr, row);
			dirty = 1;
		} else if (memcmp(sh, sr, row) != 0) {
			const u64 *sq = (const u64 *)sr;
			u64 *oq = (u64 *)sh;
			u32 x0 = 0, x1 = qwords - 1U;
			while (x0 < qwords && sq[x0] == oq[x0]) x0++;
			while (x1 > x0 && sq[x1] == oq[x1]) x1--;
			memcpy(sh + x0 * 8U, sr + x0 * 8U, (x1 - x0 + 1U) * 8U);
			pramin_write_span(d, &cur_win, base + (u64)y * dst_pitch + x0 * 8U,
					  sr + x0 * 8U, (x1 - x0 + 1U) * 8U);
			dirty = 1;
		}
		if ((y & 63U) == 63U) {
			v_wr(d, NV_PBUS_BAR0_WIN, old_win);
			cur_win = old_win;
			cond_resched();
		}
	}
	v_wr(d, NV_PBUS_BAR0_WIN, old_win);
	if (dirty) fermi_vram_flush(d);
	mutex_unlock(&d->disp_lock);
}
