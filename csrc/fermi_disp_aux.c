/* fermi_disp_aux.c - Ring-3 GF108M (G94/NV50) HPD GPIO, DP-AUX & Hybrid-Pad I2C DDC */
#include "fermi_disp_dp.h"

#include <string.h>
#include <unistd.h>

static const uint8_t  k_hpd_gpio[FDP_MAX_PORTS] = { 1U, 19U, 15U };
static const uint32_t k_i2c_reg[FDP_MAX_PORTS]  = { 0x00E764U, 0x00E780U, 0x00E79CU };

static inline uint32_t _rd(fermi_ctx_t *g, uint32_t r) { uint32_t v = 0; fermi_disp_rd32(g, r, &v); return v; }
static inline void _wr(fermi_ctx_t *g, uint32_t r, uint32_t v) { fermi_disp_wr32(g, r, v); }
static inline void _msk(fermi_ctx_t *g, uint32_t r, uint32_t m, uint32_t v) { _wr(g, r, (_rd(g, r) & ~m) | (v & m)); }

static void _pad_mode(fermi_ctx_t *g, uint32_t ch, int to_i2c) {
    uint32_t b = ch * 0x50U;
    _msk(g, 0x00E500U + b, 0x0000C003U, to_i2c ? 0x0000C001U : 0x00000002U);
    _msk(g, 0x00E50CU + b, 0x00000001U, 0x00000000U);
}

int fdp_read_hpd(fermi_ctx_t *gpu, int port_idx, int *gpio_hi, uint32_t *aux_stat) {
    if (!gpu || port_idx < 0 || port_idx >= FDP_MAX_PORTS) return -1;
    static const uint32_t greg[4] = { 0x00E104U, 0x00E108U, 0x00E280U, 0x00E284U };
    uint8_t line = k_hpd_gpio[port_idx];
    uint32_t gv = _rd(gpu, greg[line >> 3]);
    int hi = (gv & (4U << ((line & 7U) * 4U))) ? 1 : 0;
    uint32_t st = _rd(gpu, 0x00E4E8U + (uint32_t)port_idx * 0x50U);
    if (gpio_hi) *gpio_hi = hi;
    if (aux_stat) *aux_stat = st;
    return hi || ((st & 0x10000000U) != 0);
}

int fdp_aux_xfer(fermi_ctx_t *gpu, uint32_t ch, uint8_t type, uint32_t addr,
                 uint8_t *buf, uint8_t len, uint32_t *stat_out) {
    if (!gpu || ch > 3U || len > 16U) return -1;
    uint32_t b = ch * 0x50U, ctrl = 0, st = 0;
    _pad_mode(gpu, ch, 0);
    _msk(gpu, 0x00E4E4U + b, 0x00300000U, 0x00100000U);
    for (int t = 0; t < 200 && (_rd(gpu, 0x00E4E4U + b) & 0x03000000U) != 0x01000000U; t++) usleep(5);
    st = _rd(gpu, 0x00E4E8U + b);
    _wr(gpu, 0x00E4E8U + b, st); /* Clear sticky W1C error bits */
    if (!(st & 0x10000000U)) {
        if (stat_out) *stat_out = st;
        _msk(gpu, 0x00E4E4U + b, 0x00310000U, 0);
        return -2;
    }
    if (!(type & 1U) && buf && len) {
        uint32_t x[4] = { 0 };
        memcpy(x, buf, len);
        for (uint32_t i = 0; i < 4; i++) _wr(gpu, 0x00E4C0U + b + i * 4U, x[i]);
    }
    ctrl = (_rd(gpu, 0x00E4E4U + b) & ~0x0001F1FFU) | ((uint32_t)type << 12) | (len ? (uint32_t)(len - 1U) : 0x100U);
    _wr(gpu, 0x00E4E0U + b, addr & 0xFFFFFU);
    int rc = -3;
    for (int r = 0; r < 16; r++) {
        _wr(gpu, 0x00E4E4U + b, 0x80000000U | ctrl);
        _wr(gpu, 0x00E4E4U + b, ctrl);
        if (r) usleep(400);
        _wr(gpu, 0x00E4E4U + b, 0x00010000U | ctrl);
        for (int t = 0; t < 400 && (_rd(gpu, 0x00E4E4U + b) & 0x00010000U); t++) usleep(5);
        st = _rd(gpu, 0x00E4E8U + b);
        _wr(gpu, 0x00E4E8U + b, st); /* W1C ack */
        if ((st & 0x00000F00U) == 0 && (st & 0x000F0000U) == 0) { rc = 0; break; }
        if ((st & 0x000F0000U) != 0x00020000U && (st & 0x000F0000U) != 0x00080000U && !(st & 0x100U)) { rc = -4; break; }
    }
    if (rc == 0 && (type & 1U) && buf && len) {
        uint32_t x[4];
        for (uint32_t i = 0; i < 4; i++) x[i] = _rd(gpu, 0x00E4D0U + b + i * 4U);
        memcpy(buf, x, len);
    }
    if (stat_out) *stat_out = st;
    _msk(gpu, 0x00E4E4U + b, 0x00310000U, 0);
    return rc;
}

static void _i2c_set(fermi_ctx_t *g, uint32_t r, uint32_t *st, uint32_t bit, int v) {
    *st = v ? (*st | bit) : (*st & ~bit);
    _wr(g, r, *st); (void)_rd(g, r); usleep(10);
}

static int _i2c_wr(fermi_ctx_t *g, uint32_t r, uint32_t *st, uint8_t b) {
    for (int i = 7; i >= 0; i--) { _i2c_set(g, r, st, 2U, (b >> i) & 1); _i2c_set(g, r, st, 1U, 1); _i2c_set(g, r, st, 1U, 0); }
    _i2c_set(g, r, st, 2U, 1); _i2c_set(g, r, st, 1U, 1);
    int ack = ((_rd(g, r) & 2U) == 0);
    _i2c_set(g, r, st, 1U, 0);
    return ack;
}

int fdp_i2c_read_edid(fermi_ctx_t *gpu, uint32_t ch, uint32_t i2c_reg, uint8_t edid[128]) {
    _pad_mode(gpu, ch, 1);
    usleep(3000);
    uint32_t st = 0x7U;
    _wr(gpu, i2c_reg, st); usleep(1000);
    if ((_rd(gpu, i2c_reg) & 3U) != 3U) { _pad_mode(gpu, ch, 0); return -1; }
    _i2c_set(gpu, i2c_reg, &st, 2U, 0); _i2c_set(gpu, i2c_reg, &st, 1U, 0);
    int ok = _i2c_wr(gpu, i2c_reg, &st, 0xA0U) && _i2c_wr(gpu, i2c_reg, &st, 0x00U);
    if (ok) {
        _i2c_set(gpu, i2c_reg, &st, 2U, 1); _i2c_set(gpu, i2c_reg, &st, 1U, 1);
        _i2c_set(gpu, i2c_reg, &st, 2U, 0); _i2c_set(gpu, i2c_reg, &st, 1U, 0);
        ok = _i2c_wr(gpu, i2c_reg, &st, 0xA1U);
    }
    if (ok) {
        for (int idx = 0; idx < 128; idx++) {
            uint8_t v = 0; _i2c_set(gpu, i2c_reg, &st, 2U, 1);
            for (int bit = 0; bit < 8; bit++) {
                _i2c_set(gpu, i2c_reg, &st, 1U, 1);
                for (int w = 0; w < 50 && !(_rd(gpu, i2c_reg) & 1U); w++) usleep(10);
                v = (uint8_t)((v << 1) | ((_rd(gpu, i2c_reg) >> 1) & 1U));
                _i2c_set(gpu, i2c_reg, &st, 1U, 0);
            }
            edid[idx] = v;
            _i2c_set(gpu, i2c_reg, &st, 2U, (idx < 127) ? 0 : 1);
            _i2c_set(gpu, i2c_reg, &st, 1U, 1); _i2c_set(gpu, i2c_reg, &st, 1U, 0);
        }
    }
    _i2c_set(gpu, i2c_reg, &st, 2U, 0); _i2c_set(gpu, i2c_reg, &st, 1U, 1); _i2c_set(gpu, i2c_reg, &st, 2U, 1);
    _pad_mode(gpu, ch, 0);
    return ok ? 0 : -2;
}

int fdp_probe_port(fermi_ctx_t *gpu, int port_idx, fdp_port_state_t *out) {
    if (!gpu || !out || port_idx < 0 || port_idx >= FDP_MAX_PORTS) return -1;
    memset(out, 0, sizeof(*out));
    out->port_idx = port_idx; out->sor_idx = (uint32_t)(port_idx + 1);
    out->aux_ch = (uint32_t)port_idx; out->i2c_reg = k_i2c_reg[port_idx];
    out->hpd_gpio = k_hpd_gpio[port_idx];
    out->hpd_high = fdp_read_hpd(gpu, port_idx, NULL, &out->aux_stat);
    if (fdp_aux_xfer(gpu, out->aux_ch, 9U, 0x00000U, out->dpcd, 16U, &out->aux_stat) == 0 && out->dpcd[0] >= 0x10U) {
        out->sink_type = FDP_SINK_DP;
        uint8_t z = 0; uint32_t st = 0;
        if (fdp_aux_xfer(gpu, out->aux_ch, 4U, 0x50U, &z, 1U, &st) == 0) {
            int ok = 1;
            for (uint32_t b = 0; b < 8 && ok; b++)
                ok = (fdp_aux_xfer(gpu, out->aux_ch, (b < 7) ? 5U : 1U, 0x50U, out->edid_raw + b * 16U, 16U, &st) == 0);
            if (ok) fedid_decode(out->edid_raw, &out->edid);
        }
        return 0;
    }
    if (fdp_i2c_read_edid(gpu, out->aux_ch, out->i2c_reg, out->edid_raw) == 0 &&
        fedid_decode(out->edid_raw, &out->edid) == 0)
        out->sink_type = FDP_SINK_TMDS;
    return 0;
}
