/* fermi_disp_dp.h - Real GF108M (G94/GT215) DP-AUX, Hybrid I2C DDC, HPD & DP Link Training */
#ifndef FERMI_DISP_DP_H
#define FERMI_DISP_DP_H

#include "fermi.h"
#include "fermi_disp_dcb.h"
#include <stdint.h>

#define FDP_MAX_PORTS 3 /* DP-1 (SOR1/AUX0/GPIO1), DP-2 (SOR2/AUX1/GPIO19), DP-3 (SOR3/AUX2/GPIO15) */

typedef enum {
    FDP_SINK_NONE = 0,
    FDP_SINK_DP   = 1,
    FDP_SINK_TMDS = 2,
} fdp_sink_type_t;

typedef struct {
    int             port_idx;   /* 0=DP-1, 1=DP-2, 2=DP-3 */
    uint32_t        sor_idx;    /* 1, 2, 3 (NEVER SOR0 LVDS!) */
    uint32_t        aux_ch;     /* 0, 1, 2 */
    uint32_t        i2c_reg;    /* 0x00E764, 0x00E780, 0x00E79C */
    uint8_t         hpd_gpio;   /* 1, 19, 15 */
    int             hpd_high;
    uint32_t        aux_stat;
    fdp_sink_type_t sink_type;
    uint8_t         dpcd[16];
    uint8_t         edid_raw[128];
    fedid_info_t    edid;
    uint8_t         trained_lanes;
    uint8_t         trained_bw; /* 0x06 = 1.62G RBR, 0x0A = 2.70G HBR */
    int             trained_ok;
} fdp_port_state_t;

int  fdp_read_hpd(fermi_ctx_t *gpu, int port_idx, int *gpio_hi, uint32_t *aux_stat);
int  fdp_aux_xfer(fermi_ctx_t *gpu, uint32_t ch, uint8_t type, uint32_t addr,
                  uint8_t *buf, uint8_t len, uint32_t *stat_out);
int  fdp_i2c_read_edid(fermi_ctx_t *gpu, uint32_t ch, uint32_t i2c_reg, uint8_t edid[128]);
int  fdp_probe_port(fermi_ctx_t *gpu, int port_idx, fdp_port_state_t *out);
int  fdp_train_link(fermi_ctx_t *gpu, fdp_port_state_t *st, uint32_t pclk_khz);
void fdp_program_activesym(fermi_ctx_t *gpu, uint32_t sor_idx, uint8_t lanes, uint8_t bw,
                           int ef, uint32_t pclk_khz, uint32_t hblank, uint32_t vblank);

#endif
