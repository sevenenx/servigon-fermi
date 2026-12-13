/* fermi_disp_evo.h - GF108M NV_PDISP EVO (0x857D/0x857C/0x857A) Display Engine */
#ifndef FERMI_DISP_EVO_H
#define FERMI_DISP_EVO_H

#include "fermi.h"
#include "fermi_disp_dcb.h"
#include <stdint.h>

typedef struct {
    uint32_t hactive, vactive;
    uint32_t hsync_end, hblank_start, hblank_end, htotal;
    uint32_t vsync_end, vblank_start, vblank_end, vtotal;
    uint32_t pclk_khz;
    uint8_t  nhsync, nvsync;
} fevo_mode_t;

typedef struct {
    uint32_t evo_class;
    uint32_t core_pb_dwords;
    uint32_t base_pb_dwords;
    uint64_t fb_va[2];
    uint32_t fb_pitch;
    uint32_t curs_ch_before, curs_ch_active, curs_ch_after;
    uint32_t curs_pos_written;
    uint32_t head0_rg_ctrl, head0_rg_size;
    uint32_t head0_vline, head0_hline;
    uint32_t vblank_intr_mask;
    uint32_t flips_ok;
    int      sink_connected;
    fevo_mode_t mode;
} fevo_report_t;

void fevo_mode_720p(fevo_mode_t *m);
void fevo_mode_1080p(fevo_mode_t *m);
void fevo_mode_from_edid(const fedid_info_t *e, fevo_mode_t *m);
int  fevo_vpll_calc(uint32_t khz, uint32_t *m_out, uint32_t *n_out,
                    uint32_t *fn_out, uint32_t *p_out);
uint32_t fevo_build_core_pb(uint32_t *pb, const fevo_mode_t *m, uint64_t fb_va,
                            uint32_t pitch, uint32_t sor_idx);
uint32_t fevo_build_base_flip_pb(uint32_t *pb, uint64_t fb_va, uint32_t w,
                                 uint32_t h, uint32_t pitch);
int fevo_run_scanout_test(fermi_ctx_t *gpu, const fevo_mode_t *m, int sor_idx,
                          int sink_connected, fevo_report_t *rep);

#endif
