/* fermi_disp_dcb.c - Real NVIDIA VBIOS DCB 4.0 & EDID 1.3/1.4 Decoder */
#include "fermi_disp_dcb.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static uint16_t _rd16(const uint8_t *p) { return (uint16_t)(p[0] | ((uint16_t)p[1] << 8)); }
static uint32_t _rd32(const uint8_t *p) {
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

const char *fdcb_out_type_name(uint8_t t) {
    switch (t) {
    case 0: return "ANALOG"; case 1: return "TV"; case 2: return "TMDS";
    case 3: return "LVDS";   case 6: return "DP"; case 14: return "EOL";
    default: return "OTHER";
    }
}

const char *fdcb_conn_type_name(uint8_t t) {
    switch (t) {
    case 0x00: return "VGA";    case 0x30: return "DVI-I"; case 0x31: return "DVI-D";
    case 0x40: return "LVDS";   case 0x46: return "DP/mDP"; case 0x47: return "eDP";
    case 0x61: return "HDMI-A"; default: return "UNKNOWN";
    }
}

int fdcb_parse_vbios(const char *vbios_path, fdcb_info_t *out) {
    if (!vbios_path || !out) return -1;
    memset(out, 0, sizeof(*out));
    FILE *fp = fopen(vbios_path, "rb");
    if (!fp) return -2;
    fseek(fp, 0, SEEK_END);
    long sz = ftell(fp);
    fseek(fp, 0, SEEK_SET);
    if (sz < 0x100 || sz > 262144) { fclose(fp); return -3; }
    uint8_t *rom = (uint8_t *)malloc((size_t)sz);
    if (!rom) { fclose(fp); return -4; }
    size_t got = fread(rom, 1, (size_t)sz, fp);
    fclose(fp);
    if (got < 0x100 || rom[0] != 0x55 || rom[1] != 0xAA) { free(rom); return -5; }

    uint16_t dcb = _rd16(rom + 0x36);
    if (dcb + 28U > got) { free(rom); return -6; }
    out->dcb_ver = rom[dcb];
    uint8_t hlen = rom[dcb + 1], nent = rom[dcb + 2], rlen = rom[dcb + 3];
    uint16_t i2c_off = _rd16(rom + dcb + 4);
    uint16_t gpio_off = (hlen >= 12) ? _rd16(rom + dcb + 10) : 0;
    uint16_t conn_off = (hlen >= 22) ? _rd16(rom + dcb + 20) : 0;

    uint8_t func_line[256];
    memset(func_line, 0xFF, sizeof(func_line));
    if (gpio_off && gpio_off + 8U <= got) {
        uint8_t gh = rom[gpio_off + 1], gn = rom[gpio_off + 2], gr = rom[gpio_off + 3];
        for (uint8_t i = 0; i < gn; i++) {
            size_t o = (size_t)gpio_off + gh + (size_t)i * gr;
            if (o + 4 > got) break;
            uint32_t v = _rd32(rom + o);
            uint8_t fn = (uint8_t)((v >> 8) & 0xFFU);
            if (fn != 0xFFU) func_line[fn] = (uint8_t)(v & 0x1FU);
        }
    }

    for (uint8_t i = 0; i < nent && out->n_outs < FDCB_MAX_OUTS; i++) {
        size_t o = (size_t)dcb + hlen + (size_t)i * rlen;
        if (o + 8 > got) break;
        uint32_t c0 = _rd32(rom + o), c1 = _rd32(rom + o + 4);
        uint8_t ty = (uint8_t)(c0 & 0xFU);
        if (ty == 0xF || ty == 0xE || (c0 == 0 && c1 == 0)) continue;
        fdcb_out_t *d = &out->outs[out->n_outs++];
        d->idx = i; d->type = ty; d->i2c_idx = (uint8_t)((c0 >> 4) & 0xFU);
        d->heads = (uint8_t)((c0 >> 8) & 0xFU); d->conn_idx = (uint8_t)((c0 >> 12) & 0xFU);
        d->loc = (uint8_t)((c0 >> 20) & 3U); d->ors = (uint8_t)((c0 >> 24) & 0xFU);
        d->raw0 = c0; d->raw1 = c1;
    }

    static const uint8_t hpd_fn[7] = { 0x07, 0x08, 0x51, 0x52, 0x5E, 0x5F, 0x60 };
    if (conn_off && conn_off + 8U <= got) {
        uint8_t ch = rom[conn_off + 1], cn = rom[conn_off + 2], cr = rom[conn_off + 3];
        for (uint8_t i = 0; i < cn && out->n_conns < FDCB_MAX_CONNS; i++) {
            size_t o = (size_t)conn_off + ch + (size_t)i * cr;
            if (o + cr > got) break;
            uint32_t v = (cr >= 4) ? _rd32(rom + o) : _rd16(rom + o);
            if ((v & 0xFFU) == 0xFFU) continue;
            fdcb_conn_t *c = &out->conns[out->n_conns++];
            c->idx = i; c->type = (uint8_t)(v & 0xFFU);
            c->loc = (uint8_t)((v >> 8) & 0xFU);
            uint8_t h = (uint8_t)(((v >> 12) & 0x3U) | (((v >> 16) & 0x3U) << 2) | (((v >> 24) & 0x7U) << 4));
            c->hpd = h; c->hpd_gpio = 0xFFU;
            for (int b = 0; b < 7; b++) {
                if (h & (1U << b)) { c->hpd_gpio = func_line[hpd_fn[b]]; break; }
            }
            c->raw = v;
        }
    }

    if (i2c_off && i2c_off + 8U <= got) {
        uint8_t ih = rom[i2c_off + 1], in = rom[i2c_off + 2], ir = rom[i2c_off + 3];
        for (uint8_t i = 0; i < in && out->n_i2c < FDCB_MAX_I2C; i++) {
            size_t o = (size_t)i2c_off + ih + (size_t)i * ir;
            if (o + 4 > got) break;
            uint32_t v = _rd32(rom + o);
            if ((v >> 24) == 0xFFU) continue;
            fdcb_i2c_t *e = &out->i2cs[out->n_i2c++];
            e->idx = i; e->access = (uint8_t)((v >> 24) & 0xFFU);
            e->rd_port = (uint8_t)(v & 0xFFU); e->wr_port = (uint8_t)((v >> 8) & 0xFFU);
            e->raw = v;
        }
    }
    free(rom);
    return 0;
}

int fedid_decode(const uint8_t raw[128], fedid_info_t *out) {
    static const uint8_t hdr[8] = { 0x00, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0x00 };
    if (!raw || !out) return -1;
    memset(out, 0, sizeof(*out));
    if (memcmp(raw, hdr, 8) != 0) return -2;
    uint8_t sum = 0;
    for (int i = 0; i < 128; i++) sum = (uint8_t)(sum + raw[i]);
    if (sum != 0) return -3;
    uint16_t m = (uint16_t)(((uint16_t)raw[8] << 8) | raw[9]);
    out->mfg[0] = (char)('@' + ((m >> 10) & 31));
    out->mfg[1] = (char)('@' + ((m >> 5) & 31));
    out->mfg[2] = (char)('@' + (m & 31));
    out->mfg[3] = '\0';
    out->prod_code = _rd16(raw + 10);
    /* Preferred Detailed Timing Descriptor (bytes 54..71) */
    const uint8_t *dtd = raw + 54;
    out->pclk_khz = (uint32_t)_rd16(dtd) * 10U;
    out->hactive = dtd[2] | (((uint32_t)(dtd[4] & 0xF0U)) << 4);
    uint32_t hblank = dtd[3] | (((uint32_t)(dtd[4] & 0x0FU)) << 8);
    out->vactive = dtd[5] | (((uint32_t)(dtd[7] & 0xF0U)) << 4);
    uint32_t vblank = dtd[6] | (((uint32_t)(dtd[7] & 0x0FU)) << 8);
    out->hsync_off = dtd[8] | (((uint32_t)(dtd[11] & 0xC0U)) << 2);
    out->hsync_w = dtd[9] | (((uint32_t)(dtd[11] & 0x30U)) << 4);
    out->vsync_off = ((dtd[10] >> 4) & 0xFU) | (((uint32_t)(dtd[11] & 0x0CU)) << 2);
    out->vsync_w = (dtd[10] & 0xFU) | (((uint32_t)(dtd[11] & 0x03U)) << 4);
    out->nhsync = (uint8_t)(((dtd[17] & 0x18U) == 0x18U && !(dtd[17] & 0x02U)) ? 1 : 0);
    out->nvsync = (uint8_t)(((dtd[17] & 0x18U) == 0x18U && !(dtd[17] & 0x04U)) ? 1 : 0);
    out->htotal = out->hactive + hblank;
    out->vtotal = out->vactive + vblank;
    for (int off = 72; off <= 108; off += 18) {
        const uint8_t *b = raw + off;
        if (b[0] || b[1] || b[2]) continue;
        char *dst = (b[3] == 0xFCU) ? out->model : ((b[3] == 0xFFU) ? out->serial : NULL);
        if (!dst) continue;
        int n = 0;
        for (int k = 5; k < 18 && b[k] != 0x0A && b[k] != 0x00; k++) dst[n++] = (char)b[k];
        while (n > 0 && dst[n - 1] == ' ') n--;
        dst[n] = '\0';
    }
    if (out->htotal && out->vtotal && out->pclk_khz)
        out->refresh_hz = (out->pclk_khz * 1000U + (out->htotal * out->vtotal) / 2U) / (out->htotal * out->vtotal);
    out->valid = 1;
    return 0;
}
