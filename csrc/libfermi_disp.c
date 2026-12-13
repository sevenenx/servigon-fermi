/* libfermi_disp.c - Ring-3 Display / PMGR / DP-AUX IPC Wrappers (0 direct MMIO!) */
#include "libfermi_internal.h"

#include <errno.h>
#include <string.h>

int fermi_disp_rd32(fermi_ctx_t *ctx, uint32_t reg, uint32_t *val_out) {
    if (!ctx || !val_out) return -EINVAL;
    uint32_t a[10] = { reg };
    fipc_rep_t rep;
    int rc = fermi_rpc(ctx, FIPC_OP_DISP_RD, a, NULL, 0, &rep);
    if (rc != 0) return rc;
    *val_out = rep.aux;
    return 0;
}

int fermi_disp_wr32(fermi_ctx_t *ctx, uint32_t reg, uint32_t val) {
    if (!ctx) return -EINVAL;
    uint32_t a[10] = { reg, val };
    fipc_rep_t rep;
    return fermi_rpc(ctx, FIPC_OP_DISP_WR, a, NULL, 0, &rep);
}

int fermi_disp_dp_aux(fermi_ctx_t *ctx, uint32_t ch, uint32_t cmd, uint32_t addr,
                      uint8_t *buf, uint32_t len, uint32_t *stat_out) {
    if (!ctx || ch > 3U || len == 0 || len > 16U) return -EINVAL;
    uint32_t a[10] = { ch, cmd, addr, len, 0, 0, 0, 0, 0, 0 };
    if (buf && !(cmd & 1U)) {
        uint8_t wbuf[16] = { 0 };
        memcpy(wbuf, buf, len);
        memcpy(&a[4], wbuf, 16);
    }
    fipc_rep_t rep;
    int rc = fermi_rpc(ctx, FIPC_OP_DISP_AUX, a, NULL, 0, &rep);
    if (rc != 0) return rc;
    if (stat_out) *stat_out = rep.aux;
    if (buf && (cmd & 1U)) {
        uint8_t raw[16];
        memcpy(raw, &rep.q0, 8);
        memcpy(raw + 8, &rep.q1, 8);
        memcpy(buf, raw, len);
    }
    return 0;
}

int fermi_disp_aux_edid(fermi_ctx_t *ctx, uint32_t ch, uint8_t edid[128]) {
    if (!ctx || !edid || ch > 3U) return -EINVAL;
    memset(edid, 0, 128);
    /* Write EDID start offset 0 to I2C slave 0x50 over DP-AUX (MOT=1, I2C_WR=4) */
    uint32_t st = 0;
    uint8_t z = 0;
    if (fermi_disp_dp_aux(ctx, ch, 4U, 0x50U, &z, 1U, &st) != 0) return -EIO;
    if ((st & 0x000F0F00U) != 0) return -ENODEV;
    /* Read 128 bytes in 8 chunks of 16 bytes (I2C_RD=1, MOT=4 -> 5 for first 7, 1 for last) */
    for (uint32_t blk = 0; blk < 8; blk++) {
        uint32_t cmd = (blk < 7) ? 5U : 1U;
        if (fermi_disp_dp_aux(ctx, ch, cmd, 0x50U, edid + blk * 16U, 16U, &st) != 0) return -EIO;
        if ((st & 0x000F0F00U) != 0) return -ENODEV;
    }
    /* Verify standard EDID 1.x header magic 00 FF FF FF FF FF FF 00 */
    static const uint8_t hdr[8] = { 0x00, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0x00 };
    if (memcmp(edid, hdr, 8) != 0) return -ENODATA;
    uint8_t sum = 0;
    for (int i = 0; i < 128; i++) sum = (uint8_t)(sum + edid[i]);
    return (sum == 0) ? 0 : -EBADMSG;
}
