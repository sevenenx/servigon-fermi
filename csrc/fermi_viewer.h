/* fermi_viewer.h - Wayland wl_shm & X11 XShm Live Presenter Interface */
#ifndef FERMI_VIEWER_H
#define FERMI_VIEWER_H

#include <stdint.h>
#include <stddef.h>

typedef struct fv_win fv_win_t;

fv_win_t *fv_wl_open(uint32_t w, uint32_t h, const char *title);
void      fv_wl_present_xrgb(fv_win_t *win, const uint32_t *xrgb, const char *title);
int       fv_wl_poll_closed(fv_win_t *win);
void      fv_wl_close(fv_win_t *win);

fv_win_t *fv_x11_open(uint32_t w, uint32_t h, const char *title);
void      fv_x11_present_xrgb(fv_win_t *win, const uint32_t *xrgb, const char *title);
int       fv_x11_poll_closed(fv_win_t *win);
void      fv_x11_close(fv_win_t *win);

static inline void fv_build_lut565(uint32_t lut[65536]) {
    for (uint32_t c = 0; c < 65536U; c++) {
        uint32_t r = ((c >> 11) & 0x1FU) * 255U / 31U;
        uint32_t g = ((c >> 5) & 0x3FU) * 255U / 63U;
        uint32_t b = (c & 0x1FU) * 255U / 31U;
        lut[c] = 0xFF000000U | (r << 16) | (g << 8) | b;
    }
}

static inline void fv_unpack_rgb565_2x2(uint32_t *dst_xrgb, const uint16_t *src565,
                                        uint32_t w, uint32_t h, const uint32_t lut[65536]) {
    uint32_t hw = w / 2U, hh = h / 2U;
    for (uint32_t y = 0; y < hh; y++) {
        const uint16_t *srow = src565 + (size_t)y * hw;
        uint32_t *d0 = dst_xrgb + (size_t)(2U * y) * w;
        uint32_t *d1 = d0 + w;
        for (uint32_t x = 0; x < hw; x++) {
            uint32_t px = lut[srow[x]];
            d0[2U * x] = px;
            d0[2U * x + 1U] = px;
            d1[2U * x] = px;
            d1[2U * x + 1U] = px;
        }
    }
}

static inline void fv_rgba_to_xrgb(uint32_t *dst_xrgb, const uint8_t *src_rgba, size_t npx) {
    for (size_t i = 0; i < npx; i++) {
        const uint8_t *p = src_rgba + i * 4U;
        dst_xrgb[i] = 0xFF000000U | ((uint32_t)p[0] << 16) | ((uint32_t)p[1] << 8) | (uint32_t)p[2];
    }
}

#endif
