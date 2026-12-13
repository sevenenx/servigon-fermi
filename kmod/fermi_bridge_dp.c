// SPDX-License-Identifier: MIT
/* fermi_bridge_dp.c - GF108M Physical DP Link Training (TPS1/TPS2), ActiveSym & SOR Power */
#include "fermi_bridge_priv.h"

static const u8 k_dp_lanes[4] = { 2, 1, 0, 3 }; /* GT215/GF108 SOR lane order */
static const struct { u8 vs, pe, dc, pd, pu; } k_dpcfg[10] = {
	{0, 0, 0x16, 0x00, 0x00}, {0, 1, 0x1a, 0x0a, 0x00}, {0, 2, 0x21, 0x16, 0x02}, {0, 3, 0x2c, 0x2e, 0x06},
	{1, 0, 0x21, 0x00, 0x00}, {1, 1, 0x28, 0x0f, 0x02}, {1, 2, 0x30, 0x1f, 0x06},
	{2, 0, 0x2d, 0x00, 0x01}, {2, 1, 0x36, 0x17, 0x06}, {3, 0, 0x43, 0x00, 0x06},
};

static inline u32 d_rd(struct fermi_dev *d, u32 r) { return readl(d->bar0 + r); }
static inline void d_wr(struct fermi_dev *d, u32 r, u32 v) { writel(v, d->bar0 + r); }
static inline void d_msk(struct fermi_dev *d, u32 r, u32 m, u32 v) { d_wr(d, r, (d_rd(d, r) & ~m) | (v & m)); }

int fermi_dp_train_link(struct fermi_dev *d, struct fermi_dp_port *p, u32 pclk_khz)
{
	u32 soff = (u32)p->sor_idx * 0x800U, lmask = 0;
	u8 max_bw = p->dpcd[1] >= 0x0AU ? 0x0AU : 0x06U;
	u8 max_ln = clamp_t(u8, p->dpcd[2] & 0x1FU, 1, 4);
	u8 bw = ((u64)pclk_khz * 3ULL > (u64)max_ln * 162000ULL) ? max_bw : 0x06U;
	u8 nr = max_ln, ef = (p->dpcd[2] & 0x80U) ? 1 : 0, d0 = 1, p0 = 0;
	u8 cfg[2] = { bw, (u8)(nr | (ef ? 0x80U : 0U)) }, ls[6] = { 0 }, lset[4] = { 0 };
	int phase, tries, i, k, cr = 0, eq = 0;

	if (p->sink_type != FERMI_SINK_DP || p->sor_idx < 1 || p->sor_idx > 3)
		return 0;
	fermi_dp_aux_xfer(d, p->aux_ch, 8, 0x00600U, &d0, 1);
	/* ThinkPad T530 VBIOS SOR1..3 DP PHY init (0x5dd9) */
	d_msk(d, 0x00E800U, 0x100U, 0x100U); d_msk(d, 0x00E820U, 0x100U, 0x100U);
	d_msk(d, 0x61C10CU + soff, 0x4001U, 0x4001U);
	d_msk(d, 0x61C128U + soff, 0x80000000U, 0x80000000U);
	d_msk(d, 0x614300U + soff, 0x030C0000U, 0x03000000U | (bw > 0x06U ? 0x40000U : 0U));
	d_wr(d, 0x61C00CU + soff, 0x01000300U);
	d_wr(d, 0x61C010U + soff, 0x0020152FU);
	d_wr(d, 0x61C014U + soff, 0x00020000U);
	d_msk(d, 0x61C010U + soff, 0x1E00U, 0x1000U); udelay(100);
	d_msk(d, 0x61C010U + soff, 0x1000U, 0);
	d_msk(d, 0x614300U + soff, 0x00030000U, 0x00010000U); udelay(50);
	for (i = 0; i < nr; i++) lmask |= BIT(k_dp_lanes[i]);
	d_msk(d, 0x61C130U + soff, 0x004000FFU, 0x00400000U | lmask);
	d_msk(d, 0x61C034U + soff, 0x80110000U, 0x80000000U); udelay(100);
	d_msk(d, 0x61C10CU + soff, 0x001F4001U, (((1U << nr) - 1U) << 16) | (ef ? 0x4000U : 0U) | 1U);
	fermi_dp_aux_xfer(d, p->aux_ch, 8, 0x00100U, cfg, 2);
	/* TPS1 Clock Recovery -> TPS2 Channel Equalization */
	for (phase = 1; phase <= 2; phase++) {
		u8 pat = (phase == 1) ? 0x21U : 0x22U;
		d_msk(d, 0x61C10CU + soff, 0x0F001000U, (u32)phase << 24);
		fermi_dp_aux_xfer(d, p->aux_ch, 8, 0x00102U, &pat, 1);
		for (tries = 0; tries < 5; tries++) {
			for (i = 0; i < nr; i++) {
				u8 adj = (tries == 0 && phase == 1) ? 0 : ((ls[4 + (i >> 1)] >> ((i & 1) * 4)) & 0xFU);
				u8 pe = (adj >> 2) & 3U, vs = min_t(u8, adj & 3U, 3U - pe);
				u8 dc = 0x16, pd = 0, pu = 0; u32 sh = (u32)k_dp_lanes[i] * 8U;
				for (k = 0; k < 10; k++)
					if (k_dpcfg[k].vs == vs && k_dpcfg[k].pe == pe) { dc = k_dpcfg[k].dc; pd = k_dpcfg[k].pd; pu = k_dpcfg[k].pu; break; }
				d_msk(d, 0x61C118U + soff, 0xFFU << sh, (u32)dc << sh);
				d_msk(d, 0x61C120U + soff, 0xFFU << sh, (u32)pd << sh);
				if (i == 0 || ((d_rd(d, 0x61C130U + soff) >> 8) & 0xFFU) < pu)
					d_msk(d, 0x61C130U + soff, 0xFF00U, (u32)pu << 8);
				lset[i] = vs | (pe << 3) | (vs >= 3U - pe ? 4U : 0U) | (pe >= 3U ? 0x20U : 0U);
			}
			fermi_dp_aux_xfer(d, p->aux_ch, 8, 0x00103U, lset, nr);
			udelay(phase == 1 ? 200 : 500);
			if (fermi_dp_aux_xfer(d, p->aux_ch, 9, 0x00202U, ls, 6) != 0) break;
			for (i = 0, k = 1; i < nr; i++)
				if ((((ls[i >> 1] >> ((i & 1) * 4)) & 7U) & (phase == 1 ? 1U : 7U)) != (phase == 1 ? 1U : 7U)) k = 0;
			if (phase == 2 && !(ls[2] & 1U)) k = 0;
			if (k) { if (phase == 1) cr = 1; else eq = 1; break; }
		}
		if (phase == 1 && !cr) break;
	}
	d_msk(d, 0x61C10CU + soff, 0x0F001000U, 0x00001000U);
	fermi_dp_aux_xfer(d, p->aux_ch, 8, 0x00102U, &p0, 1);
	p->lanes = nr; p->bw = bw; p->ef = ef; p->trained = (cr && eq);
	dev_info(&d->pdev->dev, "fermi_bridge: DP-%u SOR%u link train %s (%ux %s)\n",
		 p->port_idx + 1, p->sor_idx, p->trained ? "OK" : "FAIL", nr, bw > 0x06 ? "2.7G" : "1.62G");
	return p->trained ? 0 : -EIO;
}

void fermi_dp_setup_sor(struct fermi_dev *d, struct fermi_dp_port *p, const struct fermi_evo_mode *m)
{
	u32 soff = (u32)p->sor_idx * 0x800U;
	if (p->sor_idx < 1 || p->sor_idx > 3) return;
	if (p->sink_type == FERMI_SINK_DP && p->lanes && p->bw && m->pclk_khz) {
		u32 lkbps = (u32)p->bw * 27000U, btu = 64, bvi = 0, bvf = 0, bva = 0, bdiff = 6400000U, tu;
		u64 rate = div_u64((u64)m->pclk_khz * 3ULL, p->lanes);
		u64 ratio = div_u64(rate * 100000ULL, lkbps);
		u32 wm, hbl, vbl, hs, vs;
		for (tu = 64; tu >= 32; tu--) {
			u32 tv = (u32)(ratio * tu), vi = tv / 100000U, calc = vi * 100000U, diff = tv - calc, vf = 0, va = 0;
			if (diff >= 50000U) {
				vf = 100000U / (100000U - diff);
				if (vf <= 15U) { va = 1; calc += 100000U - (100000U / vf); }
				else { va = 0; vf = 1; calc += 100000U; }
			} else if (diff) {
				vf = min_t(u32, 100000U / diff, 15U);
				calc += 100000U / vf;
			} else if (vi) {
				va = 0; vf = 1; vi--;
			}
			if (calc >= tv && (calc - tv) < bdiff) { bdiff = calc - tv; btu = tu; bvi = vi; bvf = vf; bva = va; }
		}
		wm = clamp_t(u32, (u32)div_u64(div_u64((100000ULL - ratio) * btu * ratio, 100000ULL), 100000ULL) + 6U, 6U, 63U);
		hbl = m->htotal > m->hactive ? (m->htotal - m->hactive) : 80U;
		vbl = m->vactive > 25U ? (m->vactive - 25U) : 1U;
		hs = (u32)div_u64((u64)(hbl > 7 ? hbl - 7 : 1) * lkbps, m->pclk_khz);
		hs = hs > (3U * p->ef + 12U / p->lanes) ? (hs - 3U * p->ef - 12U / p->lanes) : 1U;
		vs = (u32)div_u64((u64)vbl * lkbps, m->pclk_khz);
		vs = vs > (36U / p->lanes + 4U) ? (vs - 36U / p->lanes - 4U) : 1U;
		d_msk(d, 0x61C10CU + soff, 0x000001FCU, btu << 2);
		d_msk(d, 0x61C128U + soff, 0x010F7F3FU, (bva << 24) | (bvf << 16) | (bvi << 8) | wm);
		d_msk(d, 0x61C1E8U + soff, 0xFFFFU, hs & 0xFFFFU);
		d_msk(d, 0x61C1ECU + soff, 0xFFFFFFU, vs & 0xFFFFFFU);
	} else if (p->sink_type == FERMI_SINK_TMDS) {
		/* Single-link TMDS (DVI-D / HDMI DP++ on dock) */
		d_msk(d, 0x614300U + soff, 0x03030000U, 0x00000000U);
		d_wr(d, 0x61C00CU + soff, 0x01000300U);
		d_wr(d, 0x61C014U + soff, 0x00020000U);
	}
	d_msk(d, 0x614300U + soff, 0x00000707U, 0x00000000U); /* nv50_sor_clock single-link */
}

void fermi_dp_sor_power(struct fermi_dev *d, u8 sor_idx, int on)
{
	u32 soff = (u32)sor_idx * 0x800U; int t;
	if (!d || !d->bar0 || sor_idx < 1 || sor_idx > 3) return;
	for (t = 0; t < 200 && (d_rd(d, 0x61C004U + soff) & 0x80000000U); t++) udelay(50);
	d_msk(d, 0x61C004U + soff, 0x80000001U, 0x80000000U | (on ? 1U : 0U));
	for (t = 0; t < 200 && (d_rd(d, 0x61C004U + soff) & 0x80000000U); t++) udelay(50);
	for (t = 0; t < 200 && (d_rd(d, 0x61C030U + soff) & 0x10000000U); t++) udelay(50);
}
