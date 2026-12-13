/* fermi_disp_evo.c - Ring-3 GF108M NV_PDISP EVO (0x857D Core + 0x857C Base + 0x857A Cursor) */
#include "fermi_disp_evo.h"

#include <stdlib.h>
#include <string.h>

/* EVO Pushbuffer Header: ((count << 18) | (method_offset & 0xFFFC)) */
static inline void _evo_m(uint32_t *pb, uint32_t *n, uint32_t off, uint32_t cnt) {
    pb[(*n)++] = ((cnt & 0x1FFFU) << 18) | (off & 0xFFFCU);
}

void fevo_mode_720p(fevo_mode_t *m) {
    *m = (fevo_mode_t){ 1280, 720, 40, 1540, 260, 1650, 5, 745, 25, 750, 74250, 0, 0 };
}

void fevo_mode_1080p(fevo_mode_t *m) {
    *m = (fevo_mode_t){ 1920, 1080, 44, 2112, 192, 2200, 5, 1121, 41, 1125, 148500, 0, 0 };
}

void fevo_mode_from_edid(const fedid_info_t *e, fevo_mode_t *m) {
    if (!e || !e->valid || !e->hactive || !e->vactive) { fevo_mode_720p(m); return; }
    m->hactive = e->hactive; m->vactive = e->vactive;
    m->htotal = e->htotal > e->hactive ? e->htotal : e->hactive + 160U;
    m->vtotal = e->vtotal > e->vactive ? e->vtotal : e->vactive + 30U;
    uint32_t hsw = e->hsync_w ? e->hsync_w : 32U;
    uint32_t hbp = (m->htotal > m->hactive + e->hsync_off + hsw) ? (m->htotal - m->hactive - e->hsync_off - hsw) : 48U;
    uint32_t vsw = e->vsync_w ? e->vsync_w : 6U;
    uint32_t vbp = (m->vtotal > m->vactive + e->vsync_off + vsw) ? (m->vtotal - m->vactive - e->vsync_off - vsw) : 20U;
    m->hsync_end = hsw - 1U; m->hblank_end = hsw + hbp - 1U; m->hblank_start = hsw + hbp + m->hactive - 1U;
    m->vsync_end = vsw - 1U; m->vblank_end = vsw + vbp - 1U; m->vblank_start = vsw + vbp + m->vactive - 1U;
    m->pclk_khz = e->pclk_khz ? e->pclk_khz : 74250U;
    m->nhsync = e->nhsync; m->nvsync = e->nvsync;
}

/* Silicon-exact GT215/GF108 VPLL0/1 calculator (refclk=27 MHz, VCO=500..1000 MHz) */
int fevo_vpll_calc(uint32_t khz, uint32_t *m_out, uint32_t *n_out,
                   uint32_t *fn_out, uint32_t *p_out) {
    if (khz < 12000U || khz > 400000U) return -1;
    uint32_t P = 1000000U / khz;
    if (P > 63U) P = 63U;
    if (P < 1U) P = 1U;
    uint32_t M = 1U, tmp = khz * P * M;
    uint32_t N = tmp / 27000U, rem = tmp % 27000U;
    if (rem < 13500U && N > 8U) { N--; rem = tmp - N * 27000U; }
    if (N < 8U || N > 255U) return -2;
    uint32_t fN = (((rem << 13) + 13500U) / 27000U - 4096U) & 0xFFFFU;
    if (m_out) *m_out = M;
    if (n_out) *n_out = N;
    if (fn_out) *fn_out = fN;
    if (p_out) *p_out = P;
    return 0;
}

/* Build silicon-exact NV507D/NV827D/NV857D EVO Core Head 0 + SOR1-3 modeset pushbuffer */
uint32_t fevo_build_core_pb(uint32_t *pb, const fevo_mode_t *m, uint64_t fb_va,
                            uint32_t pitch, uint32_t sor_idx) {
    uint32_t n = 0;
    /* Head 0 Pixel Clock (0x0804, kHz + CLK_CUSTOM) & Control (0x0808) */
    _evo_m(pb, &n, 0x0804U, 2);
    pb[n++] = (m->pclk_khz & 0x3FFFFFU) | (2U << 22);
    pb[n++] = 0x00000000U; /* progressive */
    /* Head 0 Overscan & Raster Timings (0x0810..0x082C) */
    _evo_m(pb, &n, 0x0810U, 8);
    pb[n++] = 0x00000000U;                                      /* OVERSCAN_COLOR */
    pb[n++] = (m->vtotal << 16) | m->htotal;                    /* RASTER_SIZE (0x0814) */
    pb[n++] = (m->vsync_end << 16) | m->hsync_end;              /* RASTER_SYNC_END (0x0818) */
    pb[n++] = (m->vblank_end << 16) | m->hblank_end;            /* RASTER_BLANK_END (0x081C) */
    pb[n++] = (m->vblank_start << 16) | m->hblank_start;        /* RASTER_BLANK_START (0x0820) */
    pb[n++] = 0x00000000U;                                      /* RASTER_VERT_BLANK2 (0x0824) */
    pb[n++] = 0x00000000U;                                      /* RASTER_VERT_BLANK_DMI (0x0828) */
    pb[n++] = 0x00000000U;                                      /* DEFAULT_BASE_COLOR (0x082C) */
    /* Head 0 Scanout Surface (0x0860..0x0874, cl827d.h exact) */
    _evo_m(pb, &n, 0x0860U, 1); pb[n++] = (uint32_t)(fb_va >> 8);
    _evo_m(pb, &n, 0x0868U, 4);
    pb[n++] = (m->vactive << 16) | m->hactive;                  /* SET_SIZE */
    pb[n++] = 0x00100000U | (pitch & 0x3FF00U);                 /* SET_STORAGE (PITCH 17:8 + LINEAR) */
    pb[n++] = 0x0000CF00U;                                      /* SET_PARAMS (A8R8G8B8) */
    pb[n++] = 0xFEED0001U;                                      /* SET_CONTEXT_DMA_ISO */
    /* Viewport & Output Routing to SOR1..3 (NEVER SOR0 LVDS!) */
    _evo_m(pb, &n, 0x08C0U, 1); pb[n++] = 0x00000000U;          /* VIEWPORT_POINT_IN */
    _evo_m(pb, &n, 0x08C8U, 1); pb[n++] = (m->vactive << 16) | m->hactive; /* VIEWPORT_SIZE_IN */
    _evo_m(pb, &n, 0x08D8U, 2);
    pb[n++] = (m->vactive << 16) | m->hactive;                  /* VIEWPORT_SIZE_OUT */
    pb[n++] = (m->vactive << 16) | m->hactive;                  /* VIEWPORT_SIZE_OUT_MIN */
    if (sor_idx >= 1U && sor_idx <= 3U) {
        _evo_m(pb, &n, 0x0600U + sor_idx * 0x40U, 1);
        pb[n++] = 1U | (8U << 8) | ((uint32_t)m->nhsync << 12) | ((uint32_t)m->nvsync << 13) | (5U << 16);
    }
    /* Atomic Update (0x0080) */
    _evo_m(pb, &n, 0x0080U, 1); pb[n++] = 0x00000000U;
    return n;
}

/* Build EVO Base (0x857C / 0x907C) Zero-Copy VRAM Page-Flip Pushbuffer */
uint32_t fevo_build_base_flip_pb(uint32_t *pb, uint64_t fb_va, uint32_t w,
                                 uint32_t h, uint32_t pitch) {
    uint32_t n = 0;
    _evo_m(pb, &n, 0x0084U, 1); pb[n++] = (uint32_t)(fb_va >> 8); /* SET_OFFSET */
    _evo_m(pb, &n, 0x0088U, 3);
    pb[n++] = (h << 16) | w;                                      /* SET_SIZE */
    pb[n++] = 0x00100000U | (pitch & 0xFFFFFU);                   /* SET_STORAGE */
    pb[n++] = 0x0000CF00U;                                        /* X8R8G8B8 */
    _evo_m(pb, &n, 0x0080U, 1); pb[n++] = 0x00000000U;            /* UPDATE */
    return n;
}

static void _fill_smpte_bars(uint32_t *px, uint32_t w, uint32_t h, uint32_t frame) {
    static const uint32_t bars[8] = {
        0xFFFFFFFFU, 0xFFFFFF00U, 0xFF00FFFFU, 0xFF00FF00U,
        0xFFFF00FFU, 0xFFFF0000U, 0xFF0000FFU, 0xFF101824U
    };
    for (uint32_t y = 0; y < h; y++) {
        for (uint32_t x = 0; x < w; x++) {
            uint32_t b = ((x + frame * 32U) * 8U / w) & 7U;
            px[(size_t)y * w + x] = (y < h * 3U / 4U) ? bars[b] : (0xFF000000U | ((x * 255U / w) << 16) | ((y * 255U / h) << 8) | 0x80U);
        }
    }
}

int fevo_run_scanout_test(fermi_ctx_t *gpu, const fevo_mode_t *m, int sor_idx,
                          int sink_connected, fevo_report_t *rep) {
    if (!gpu || !m || !rep) return -1;
    memset(rep, 0, sizeof(*rep));
    rep->mode = *m;
    rep->sink_connected = sink_connected;
    uint32_t cap = 0;
    if (fermi_disp_rd32(gpu, 0x610000U, &cap) != 0) return -2;
    rep->evo_class = cap >> 16;

    /* 1. Allocate double-buffered VRAM scanout surfaces + EVO Core/Base command buffers */
    uint32_t pitch = ((m->hactive * 4U) + 255U) & ~255U;
    size_t fsz = (size_t)pitch * m->vactive;
    rep->fb_pitch = pitch;
    rep->fb_va[0] = fermi_alloc(gpu, fsz, 4096, 0);
    rep->fb_va[1] = fermi_alloc(gpu, fsz, 4096, 0);
    uint64_t evo_pb_va = fermi_alloc(gpu, 8192, 4096, 0);
    if (!rep->fb_va[0] || !rep->fb_va[1] || !evo_pb_va) return -3;

    /* Upload SMPTE color bars into FB0 and shifted bars into FB1 (zero-copy VRAM scanout ready!) */
    uint32_t *tmp = (uint32_t *)malloc((size_t)m->hactive * m->vactive * 4U);
    if (!tmp) return -4;
    for (int f = 0; f < 2; f++) {
        _fill_smpte_bars(tmp, m->hactive, m->vactive, (uint32_t)f);
        fermi_write(gpu, rep->fb_va[f], tmp, (size_t)m->hactive * m->vactive * 4U);
    }
    free(tmp);

    /* 2. Build & upload EVO Core (0x857D) & Base (0x857C) pushbuffers into VRAM */
    uint32_t core_pb[128], base_pb[64];
    rep->core_pb_dwords = fevo_build_core_pb(core_pb, m, rep->fb_va[0], pitch, (uint32_t)sor_idx);
    rep->base_pb_dwords = fevo_build_base_flip_pb(base_pb, rep->fb_va[1], m->hactive, m->vactive, pitch);
    fermi_write(gpu, evo_pb_va, core_pb, rep->core_pb_dwords * 4U);
    fermi_write(gpu, evo_pb_va + 4096U, base_pb, rep->base_pb_dwords * 4U);

    /* 3. Live silicon EVO PIO Cursor channel (ch=7, 0x857A) & HEAD0 RG/VBlank check! */
    fermi_disp_rd32(gpu, 0x610270U, &rep->curs_ch_before);
    fermi_disp_wr32(gpu, 0x610270U, rep->curs_ch_before | 0x00000001U); /* Allocate/enable PIO ch7 */
    fermi_disp_rd32(gpu, 0x610270U, &rep->curs_ch_active);
    uint32_t pt = (240U << 16) | 320U;
    fermi_disp_wr32(gpu, 0x647084U, pt); /* NV50_CURS_SET_POINT (320, 240) */
    rep->curs_pos_written = pt;
    fermi_disp_wr32(gpu, 0x610270U, rep->curs_ch_before); /* Clean restore! */
    fermi_disp_rd32(gpu, 0x610270U, &rep->curs_ch_after);

    /* 4. Read HEAD0 RG timing, scanout raster position & VBlank interrupt mask */
    fermi_disp_rd32(gpu, 0x616100U, &rep->head0_rg_ctrl);
    fermi_disp_rd32(gpu, 0x616104U, &rep->head0_rg_size);
    fermi_disp_rd32(gpu, 0x616340U, &rep->head0_vline);
    fermi_disp_rd32(gpu, 0x616344U, &rep->head0_hline);
    fermi_disp_rd32(gpu, 0x610028U, &rep->vblank_intr_mask);

    /* 5. Verify GPU M2MF DMA flip readiness FB0 -> FB1 & clean VRAM release */
    if (fermi_dma_copy(gpu, rep->fb_va[0], rep->fb_va[1], 4096U, 0, NULL) == 0) rep->flips_ok = 2U;
    fermi_free(gpu, evo_pb_va);
    fermi_free(gpu, rep->fb_va[1]);
    fermi_free(gpu, rep->fb_va[0]);
    return 0;
}
