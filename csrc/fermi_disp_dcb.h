/* fermi_disp_dcb.h - VBIOS DCB 4.0 Connector/I2C/AUX & EDID 1.x Parser */
#ifndef FERMI_DISP_DCB_H
#define FERMI_DISP_DCB_H

#include <stdint.h>

#define FDCB_MAX_OUTS  16
#define FDCB_MAX_CONNS 16
#define FDCB_MAX_I2C   16

typedef struct {
    uint8_t  idx, type, i2c_idx, heads, conn_idx, loc, ors;
    uint32_t raw0, raw1;
} fdcb_out_t;

typedef struct {
    uint8_t  idx, type, loc, hpd, hpd_gpio;
    uint32_t raw;
} fdcb_conn_t;

typedef struct {
    uint8_t  idx, access, rd_port, wr_port;
    uint32_t raw;
} fdcb_i2c_t;

typedef struct {
    uint8_t     dcb_ver;
    uint32_t    n_outs, n_conns, n_i2c;
    fdcb_out_t  outs[FDCB_MAX_OUTS];
    fdcb_conn_t conns[FDCB_MAX_CONNS];
    fdcb_i2c_t  i2cs[FDCB_MAX_I2C];
} fdcb_info_t;

typedef struct {
    int      valid;
    char     mfg[4];
    char     model[16];
    char     serial[16];
    uint16_t prod_code;
    uint32_t pclk_khz;
    uint32_t hactive, vactive, htotal, vtotal;
    uint32_t hsync_off, hsync_w, vsync_off, vsync_w;
    uint8_t  nhsync, nvsync;
    uint32_t refresh_hz;
} fedid_info_t;

int         fdcb_parse_vbios(const char *vbios_path, fdcb_info_t *out);
const char *fdcb_out_type_name(uint8_t t);
const char *fdcb_conn_type_name(uint8_t t);
int         fedid_decode(const uint8_t raw[128], fedid_info_t *out);

#endif
