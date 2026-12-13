// SPDX-License-Identifier: MIT
/* fermi_bridge_evo.c - GF108M VPLL0/1, NV_PDISP EVO 0x857D Core (Pure PRAMIN, Zero BAR3/MMU) */
#include "fermi_bridge_priv.h"

#define EVO_DMA_HANDLE 0x00000001U /* RAMHT[1] -> VRAM pitch DMAOBJ at inst+0x1000 */

static inline u32 e_rd(struct fermi_dev *d, u32 r) { return readl(d->bar0 + r); }
static inline void e_wr(struct fermi_dev *d, u32 r, u32 v) { writel(v, d->bar0 + r); }
static inline void e_msk(struct fermi_dev *d, u32 r, u32 m, u32 v) { e_wr(d, r, (e_rd(d, r) & ~m) | (v & m)); }

int fermi_evo_init(struct fermi_dev *d)
{
	u32 i, t;
	u64 inst = FERMI_DISP_VRAM_BASE + FERMI_DISP_INST_OFF;
	u64 pb   = FERMI_DISP_VRAM_BASE + FERMI_DISP_PB_OFF;

	if (!d || !d->bar0) return -ENODEV;
	if (fermi_vram_probe(d) != 0) return -EIO;
	mutex_lock(&d->disp_lock);
	/* Build EVO instmem (RAMHT @ +0x0000, GF100 VRAM pitch DMAOBJ @ +0x1000) via PRAMIN */
	fermi_vram_zero(d, inst, 0x2000U);
	fermi_vram_zero(d, pb, 0x1000U);
	fermi_vram_wr32(d, inst + 0x1000ULL, 0x0019003DU); /* kind=PITCH, priv=US, VRAM, RW, oclass=0x3D */
	fermi_vram_wr32(d, inst + 0x1004ULL, 0x3FFFFFFFU); /* limit_lo (1 GiB VRAM) */
	fermi_vram_wr32(d, inst + 0x1008ULL, 0x00000000U); /* start_lo */
	fermi_vram_wr32(d, inst + 0x100CULL, 0x00000000U);
	fermi_vram_wr32(d, inst + 0x1010ULL, 0x00000000U);
	fermi_vram_wr32(d, inst + 0x1014ULL, 0x00020000U); /* flags5 */
	fermi_vram_wr32(d, inst + 0x0008ULL, EVO_DMA_HANDLE); /* RAMHT[1].handle */
	fermi_vram_wr32(d, inst + 0x000CULL, 0x00400000U);    /* RAMHT[1].ctx = 0x1000 << 10 */
	fermi_vram_flush(d);
	/* nv50_disp_init: copy capability regs (NEVER modify SOR0/DAC0!) */
	e_wr(d, 0x610184U, e_rd(d, 0x614004U));
	for (i = 0; i < FERMI_HEADS; i++) {
		e_wr(d, 0x610190U + i * 0x10U, e_rd(d, 0x616100U + i * 0x800U));
		e_wr(d, 0x610194U + i * 0x10U, e_rd(d, 0x616104U + i * 0x800U));
		e_wr(d, 0x610198U + i * 0x10U, e_rd(d, 0x616108U + i * 0x800U));
		e_wr(d, 0x61019CU + i * 0x10U, e_rd(d, 0x61610CU + i * 0x800U));
	}
	for (i = 0; i < 3; i++) e_wr(d, 0x6101D0U + i * 4U, e_rd(d, 0x61A000U + i * 0x800U));
	for (i = 0; i < 4; i++) e_wr(d, 0x6101E0U + i * 4U, e_rd(d, 0x61C000U + i * 0x800U));
	for (i = 0; i < 3; i++) e_wr(d, 0x6101F0U + i * 4U, e_rd(d, 0x61E000U + i * 0x800U));
	if (e_rd(d, 0x610024U) & 0x100U) {
		e_wr(d, 0x610024U, 0x100U);
		e_msk(d, 0x6194E8U, 1U, 0U);
		for (t = 0; t < 2000 && (e_rd(d, 0x6194E8U) & 2U); t++) usleep_range(100, 200);
	}
	e_wr(d, 0x610010U, (u32)(inst >> 8) | 9U);
	e_wr(d, 0x61002CU, 0x00000370U);
	e_wr(d, 0x610028U, 0x00000000U);
	/* nv50_disp_core_init */
	if ((e_rd(d, 0x610200U) & 0x009F0000U) == 0x00020000U) e_msk(d, 0x610200U, 0x00800000U, 0x00800000U);
	if ((e_rd(d, 0x610200U) & 0x003F0000U) == 0x00030000U) e_msk(d, 0x610200U, 0x00600000U, 0x00600000U);
	e_wr(d, 0x610204U, (u32)(pb >> 8) | 1U);
	e_wr(d, 0x610208U, 0x00010000U);
	e_wr(d, 0x61020CU, 0x00000000U);
	e_msk(d, 0x610200U, 0x10U, 0x10U);
	e_wr(d, 0x640000U, 0x00000000U);
	e_wr(d, 0x610200U, 0x01000013U);
	for (t = 0; t < 2000 && (e_rd(d, 0x610200U) & 0x80000000U); t++) usleep_range(100, 200);
	if (e_rd(d, 0x610200U) & 0x80000000U) {
		dev_warn(&d->pdev->dev, "fermi_bridge: EVO Core init timeout (0x%08x)\n", e_rd(d, 0x610200U));
		mutex_unlock(&d->disp_lock);
		return -EBUSY;
	}
	d->evo_put = 0;
	d->evo_ready = 1;
	mutex_unlock(&d->disp_lock);
	return 0;
}

static void evo_vpll_set(struct fermi_dev *d, u8 head, u32 khz)
{
	u32 reg = head ? 0x614940U : 0x614140U;
	u32 P = clamp_t(u32, 1000000U / max(khz, 12000U), 1U, 63U);
	u32 tmp = khz * P, N = tmp / 27000U, rem = tmp % 27000U, fN;

	if (rem < 13500U && N > 8U) { N--; rem = tmp - N * 27000U; }
	N = clamp_t(u32, N, 8U, 255U);
	fN = (((rem << 13) + 13500U) / 27000U - 4096U) & 0xFFFFU;
	e_msk(d, reg + 0x0CU, 0x00000100U, 0x00000100U);
	e_wr(d, reg + 0x04U, (P << 16) | (N << 8) | 1U);
	e_wr(d, reg + 0x10U, fN << 16);
	e_msk(d, 0x614200U + (u32)head * 0x800U, 0x00000003U, 0U);
}

static void evo_push_kick(struct fermi_dev *d, const u32 *words, u32 n,
			  u8 head, struct fermi_dp_port *p, const struct fermi_evo_mode *m, u8 off_sor)
{
	u64 pb = FERMI_DISP_VRAM_BASE + FERMI_DISP_PB_OFF;
	u32 t, intr0, intr1, saw_sv = 0;

	if (d->evo_put + n + 2U >= 1000U) {
		fermi_vram_wr32(d, pb + (u64)d->evo_put * 4ULL, 0x20000000U);
		d->evo_put = 0;
	}
	fermi_vram_copy_in(d, pb + (u64)d->evo_put * 4ULL, words, n * 4U);
	d->evo_put += n;
	fermi_vram_flush(d);
	e_wr(d, 0x640000U, d->evo_put << 2);
	for (t = 0; t < 2500; t++) {
		intr0 = e_rd(d, 0x610020U);
		if (intr0 & 0x001F0000U) {
			u32 a = e_rd(d, 0x610080U), v = e_rd(d, 0x610084U);
			dev_warn(&d->pdev->dev, "fermi_bridge: EVO err mthd=0x%04x type=%u data=0x%08x\n",
				 a & 0xFFCU, (a >> 12) & 7U, v);
			e_wr(d, 0x610020U, intr0 & 0x001F0000U);
			e_wr(d, 0x610080U, 0x90000000U);
		}
		intr1 = e_rd(d, 0x610024U) & 0x70U;
		if (intr1) {
			saw_sv |= intr1;
			e_wr(d, 0x610024U, intr1);
			if ((intr1 & 0x20U) && p && m) {
				evo_vpll_set(d, head, m->pclk_khz);
				if (p->sink_type == FERMI_SINK_DP) fermi_dp_train_link(d, p, m->pclk_khz);
				fermi_dp_setup_sor(d, p, m);
			}
			if (intr1 & 0x40U) {
				if (p) fermi_dp_sor_power(d, p->sor_idx, 1);
				else if (off_sor >= 1 && off_sor <= 3) fermi_dp_sor_power(d, off_sor, 0);
			}
			e_wr(d, 0x610030U, 0x80000000U);
			if (intr1 & 0x40U) break;
		} else if (!saw_sv && e_rd(d, 0x640004U) == (d->evo_put << 2) && t > 20) {
			break;
		}
		usleep_range(200, 400);
	}
}

int fermi_evo_modeset(struct fermi_dev *d, u8 head, struct fermi_dp_port *p,
		      const struct fermi_evo_mode *m, u32 pitch)
{
	u32 pb[48], n = 0, ho = (u32)head * 0x400U;
	u64 fb = FERMI_DISP_VRAM_BASE + (head ? FERMI_DISP_FB1_OFF : FERMI_DISP_FB0_OFF);
	u32 proto = (p->sink_type == FERMI_SINK_DP) ? 8U : 1U;

	if (!d || !d->evo_ready || head >= FERMI_HEADS || p->sor_idx < 1 || p->sor_idx > 3) return -EINVAL;
	mutex_lock(&d->disp_lock);
	d->head_pitch[head] = ALIGN(pitch, 256U);
	d->fb_shadow_h[head] = 0;
	pb[n++] = (2U << 18) | (0x0804U + ho);
	pb[n++] = (m->pclk_khz & 0x3FFFFFU) | (2U << 22);
	pb[n++] = 0U;
	pb[n++] = (8U << 18) | (0x0810U + ho);
	pb[n++] = 0U;
	pb[n++] = (m->vtotal << 16) | m->htotal;
	pb[n++] = (m->vsync_end << 16) | m->hsync_end;
	pb[n++] = (m->vblank_end << 16) | m->hblank_end;
	pb[n++] = (m->vblank_start << 16) | m->hblank_start;
	pb[n++] = 0x00000001U; /* progressive YSTART=1, YEND=0 */
	pb[n++] = m->blankus & 0xFFFU;
	pb[n++] = 0U;
	pb[n++] = (1U << 18) | (0x0860U + ho); pb[n++] = (u32)(fb >> 8);
	pb[n++] = (4U << 18) | (0x0868U + ho);
	pb[n++] = (m->vactive << 16) | m->hactive;
	pb[n++] = 0x00100000U | (d->head_pitch[head] & 0x3FF00U);
	pb[n++] = 0x0000CF00U;
	pb[n++] = EVO_DMA_HANDLE;
	pb[n++] = (1U << 18) | (0x08C0U + ho); pb[n++] = 0U;
	pb[n++] = (1U << 18) | (0x08C8U + ho); pb[n++] = (m->vactive << 16) | m->hactive;
	pb[n++] = (2U << 18) | (0x08D8U + ho);
	pb[n++] = (m->vactive << 16) | m->hactive;
	pb[n++] = (m->vactive << 16) | m->hactive;
	pb[n++] = (1U << 18) | (0x0600U + (u32)p->sor_idx * 0x40U);
	pb[n++] = BIT(head) | (proto << 8) | ((u32)m->nhsync << 12) | ((u32)m->nvsync << 13) | (5U << 16);
	pb[n++] = (1U << 18) | 0x0080U; pb[n++] = 0U;
	evo_push_kick(d, pb, n, head, p, m, 0);
	mutex_unlock(&d->disp_lock);
	return 0;
}

void fermi_evo_disable_head(struct fermi_dev *d, u8 head, u8 sor_idx)
{
	u32 pb[8], n = 0;
	if (!d || !d->evo_ready || head >= FERMI_HEADS) return;
	mutex_lock(&d->disp_lock);
	if (sor_idx >= 1 && sor_idx <= 3) { pb[n++] = (1U << 18) | (0x0600U + (u32)sor_idx * 0x40U); pb[n++] = 0U; }
	pb[n++] = (1U << 18) | (0x0874U + (u32)head * 0x400U); pb[n++] = 0U;
	pb[n++] = (1U << 18) | 0x0080U; pb[n++] = 0U;
	evo_push_kick(d, pb, n, head, NULL, NULL, sor_idx);
	mutex_unlock(&d->disp_lock);
}

void fermi_evo_fini(struct fermi_dev *d)
{
	if (!d) return;
	fermi_vram_fini(d);
	if (!d->evo_ready) return;
	fermi_evo_disable_head(d, 0, 2);
	fermi_evo_disable_head(d, 1, 3);
	e_msk(d, 0x610200U, 0x13U, 0U);
	d->evo_ready = 0;
}
