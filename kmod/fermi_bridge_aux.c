// SPDX-License-Identifier: MIT
/* fermi_bridge_aux.c - GF108M (G94/NV50) HPD GPIO, DP-AUX & Hybrid-Pad I2C DDC EDID */
#include "fermi_bridge_priv.h"

static const u8  k_hpd_gpio[FERMI_DP_PORTS] = { 1, 19, 15 };
static const u32 k_i2c_reg[FERMI_DP_PORTS]  = { 0x00E764U, 0x00E780U, 0x00E79CU };

static inline u32 a_rd(struct fermi_dev *d, u32 r) { return readl(d->bar0 + r); }
static inline void a_wr(struct fermi_dev *d, u32 r, u32 v) { writel(v, d->bar0 + r); }
static inline void a_msk(struct fermi_dev *d, u32 r, u32 m, u32 v) { a_wr(d, r, (a_rd(d, r) & ~m) | (v & m)); }

static void dp_pad_mode(struct fermi_dev *d, u8 ch, int to_i2c)
{
	u32 b = (u32)ch * 0x50U;
	a_msk(d, 0x00E500U + b, 0x0000C003U, to_i2c ? 0x0000C001U : 0x00000002U);
	a_msk(d, 0x00E50CU + b, 0x00000001U, 0x00000000U);
}

void fermi_dp_init_port(struct fermi_dp_port *p, int idx)
{
	memset(p, 0, sizeof(*p));
	p->port_idx = (u8)idx;
	p->sor_idx  = (u8)(idx + 1); /* SOR1..3; NEVER SOR0 LVDS! */
	p->aux_ch   = (u8)idx;
	p->hpd_gpio = k_hpd_gpio[idx];
	p->i2c_reg  = k_i2c_reg[idx];
}

u32 fermi_dp_hpd_mask(struct fermi_dev *fdev)
{
	static const u32 gr[4] = { 0x00E104U, 0x00E108U, 0x00E280U, 0x00E284U };
	u32 mask = 0;
	int i;

	if (!fdev || !fdev->bar0)
		return 0;
	for (i = 0; i < (int)FERMI_DP_PORTS; i++) {
		u8 ln = k_hpd_gpio[i];
		u32 gv = a_rd(fdev, gr[ln >> 3]);
		u32 st = a_rd(fdev, 0x00E4E8U + (u32)i * 0x50U);
		if ((gv & (4U << ((ln & 7U) * 4U))) || (st & 0x10000000U))
			mask |= BIT(i);
	}
	return mask;
}

int fermi_dp_aux_xfer(struct fermi_dev *d, u8 ch, u8 type, u32 addr, u8 *buf, u8 len)
{
	u32 b = (u32)ch * 0x50U, ctrl, st = 0, x[4] = { 0 };
	int t, r, rc = -ETIMEDOUT;

	dp_pad_mode(d, ch, 0);
	a_msk(d, 0x00E4E4U + b, 0x00300000U, 0x00100000U);
	for (t = 0; t < 500 && (a_rd(d, 0x00E4E4U + b) & 0x03000000U) != 0x01000000U; t++)
		udelay(2);
	st = a_rd(d, 0x00E4E8U + b);
	a_wr(d, 0x00E4E8U + b, st); /* Clear sticky W1C status bits before xfer */
	if (!(st & 0x10000000U)) {
		a_msk(d, 0x00E4E4U + b, 0x00310000U, 0);
		return -ENXIO;
	}
	if (!(type & 1U) && buf && len) {
		memcpy(x, buf, len);
		for (t = 0; t < 4; t++) a_wr(d, 0x00E4C0U + b + (u32)t * 4U, x[t]);
	}
	ctrl = (a_rd(d, 0x00E4E4U + b) & ~0x0001F1FFU) | ((u32)type << 12) | (len ? (u32)(len - 1U) : 0x100U);
	a_wr(d, 0x00E4E0U + b, addr & 0xFFFFFU);
	for (r = 0; r < 16; r++) {
		a_wr(d, 0x00E4E4U + b, 0x80000000U | ctrl);
		a_wr(d, 0x00E4E4U + b, ctrl);
		if (r) udelay(400);
		a_wr(d, 0x00E4E4U + b, 0x00010000U | ctrl);
		for (t = 0; t < 1000 && (a_rd(d, 0x00E4E4U + b) & 0x00010000U); t++) udelay(2);
		st = a_rd(d, 0x00E4E8U + b);
		a_wr(d, 0x00E4E8U + b, st); /* W1C ack (matches auxg94.c nvkm_mask(...,0,0)) */
		if (!(st & 0x00000F00U) && !(st & 0x000F0000U)) { rc = 0; break; }
		if ((st & 0x000F0000U) != 0x00020000U && (st & 0x000F0000U) != 0x00080000U && !(st & 0x100U)) {
			rc = -EIO; break;
		}
	}
	if (rc == 0 && (type & 1U) && buf && len) {
		for (t = 0; t < 4; t++) x[t] = a_rd(d, 0x00E4D0U + b + (u32)t * 4U);
		memcpy(buf, x, len);
	}
	a_msk(d, 0x00E4E4U + b, 0x00310000U, 0);
	return rc;
}

static void i2c_set(struct fermi_dev *d, u32 r, u32 *st, u32 bit, int v)
{
	*st = v ? (*st | bit) : (*st & ~bit);
	a_wr(d, r, *st); (void)a_rd(d, r); udelay(10);
}

static int i2c_wr(struct fermi_dev *d, u32 r, u32 *st, u8 b)
{
	int i, ack;
	for (i = 7; i >= 0; i--) { i2c_set(d, r, st, 2U, (b >> i) & 1); i2c_set(d, r, st, 1U, 1); i2c_set(d, r, st, 1U, 0); }
	i2c_set(d, r, st, 2U, 1); i2c_set(d, r, st, 1U, 1);
	ack = ((a_rd(d, r) & 2U) == 0);
	i2c_set(d, r, st, 1U, 0);
	return ack;
}

static int dp_i2c_edid(struct fermi_dev *d, u8 ch, u32 reg, u8 edid[128])
{
	u32 st = 0x7U;
	int ok, i, bit, w;

	dp_pad_mode(d, ch, 1);
	usleep_range(2000, 3000);
	a_wr(d, reg, st); udelay(500);
	if ((a_rd(d, reg) & 3U) != 3U) { dp_pad_mode(d, ch, 0); return -ENXIO; }
	i2c_set(d, reg, &st, 2U, 0); i2c_set(d, reg, &st, 1U, 0);
	ok = i2c_wr(d, reg, &st, 0xA0U) && i2c_wr(d, reg, &st, 0x00U);
	if (ok) {
		i2c_set(d, reg, &st, 2U, 1); i2c_set(d, reg, &st, 1U, 1);
		i2c_set(d, reg, &st, 2U, 0); i2c_set(d, reg, &st, 1U, 0);
		ok = i2c_wr(d, reg, &st, 0xA1U);
	}
	if (ok) {
		for (i = 0; i < 128; i++) {
			u8 v = 0; i2c_set(d, reg, &st, 2U, 1);
			for (bit = 0; bit < 8; bit++) {
				i2c_set(d, reg, &st, 1U, 1);
				for (w = 0; w < 50 && !(a_rd(d, reg) & 1U); w++) udelay(10);
				v = (u8)((v << 1) | ((a_rd(d, reg) >> 1) & 1U));
				i2c_set(d, reg, &st, 1U, 0);
			}
			edid[i] = v;
			i2c_set(d, reg, &st, 2U, (i < 127) ? 0 : 1);
			i2c_set(d, reg, &st, 1U, 1); i2c_set(d, reg, &st, 1U, 0);
		}
	}
	i2c_set(d, reg, &st, 2U, 0); i2c_set(d, reg, &st, 1U, 1); i2c_set(d, reg, &st, 2U, 1);
	dp_pad_mode(d, ch, 0);
	return ok ? 0 : -EIO;
}

static int edid_ok(const u8 e[128])
{
	static const u8 h[8] = { 0x00, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0x00 };
	u8 sum = 0; int i;
	if (memcmp(e, h, 8) != 0) return 0;
	for (i = 0; i < 128; i++) sum += e[i];
	return sum == 0;
}

int fermi_dp_probe_port(struct fermi_dev *fdev, struct fermi_dp_port *p)
{
	u8 z = 0; int b, ok;

	p->sink_type = FERMI_SINK_NONE; p->edid_valid = 0;
	if (!fdev || !fdev->bar0) return 0;
	mutex_lock(&fdev->disp_lock);
	if (fermi_dp_aux_xfer(fdev, p->aux_ch, 9, 0x00000U, p->dpcd, 16) == 0 && p->dpcd[0] >= 0x10U) {
		p->sink_type = FERMI_SINK_DP;
		if (fermi_dp_aux_xfer(fdev, p->aux_ch, 4, 0x50U, &z, 1) == 0) {
			for (b = 0, ok = 1; b < 8 && ok; b++)
				ok = (fermi_dp_aux_xfer(fdev, p->aux_ch, (b < 7) ? 5 : 1, 0x50U, p->edid + b * 16, 16) == 0);
			if (ok && edid_ok(p->edid)) p->edid_valid = 1;
		}
	} else if (dp_i2c_edid(fdev, p->aux_ch, p->i2c_reg, p->edid) == 0 && edid_ok(p->edid)) {
		p->sink_type = FERMI_SINK_TMDS; p->edid_valid = 1;
	}
	mutex_unlock(&fdev->disp_lock);
	return p->sink_type != FERMI_SINK_NONE;
}
