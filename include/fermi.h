/* fermi.h - Native C/C++/Rust ABI for Ring-3 Fermi-Servigon GF108M Driver */
#ifndef FERMI_H
#define FERMI_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define FERMI_VA_BAR1_HEAP   0x28000000ULL
#define FERMI_BAR1_BYTES     0x0F000000ULL  /* 240 MiB BAR1-WC */
#define FERMI_VA_UPPER_HEAP  0x38000000ULL
#define FERMI_UPPER_BYTES    0x0C000000ULL  /* 192 MiB Upper GPU-Direct */
#define FERMI_VA_TILED_RT    0x48000000ULL  /*  32 MiB Block-Linear kind=0xFE */
#define FERMI_VA_TILED_Z     0x50000000ULL  /*  16 MiB Z32_FLOAT kind=0x7B */
#define FERMI_TOTAL_VRAM     0x1E000000ULL  /* 480 MiB distinct mapped DDR3 */
#define FERMI_VA_GTT_BASE    0x60000000ULL  /* 512 MiB Ring-0 PCIe Host GTT */
#define FERMI_GTT_BYTES      0x20000000ULL

typedef struct fermi_ctx fermi_ctx_t;

typedef struct { uint32_t therm_c, mhz, boost; uint64_t heap_va, heap_bytes, total_vram_bytes; } fermi_info_t;
typedef struct { uint32_t therm_c, mhz, dmas; uint64_t launches, gpu_ns; } fermi_stats_t;
typedef struct {
    uint32_t therm_c, mhz, active_clients, pm_auto, boost_active;
    uint64_t used_vram_bytes, total_vram_bytes;
} fermi_mem_info_t;
typedef struct { uint64_t v_va; uint32_t v_bytes; uint64_t i_va; uint32_t i_bytes, i_count; } fermi_mesh_t;

typedef struct {
    fermi_mesh_t mesh;
    float mvp[16];
    float model[16];
    float ambient, diffuse, specular, tex_weight, alpha;
    uint32_t tex_slot;
    uint32_t flags; /* bit0=cull, bit1=blend, bit2=depth_test, bit3=depth_write */
} fermi_3d_obj_t;

typedef struct {
    uint32_t width, height, pitch;
    uint64_t fb_va, rt_bl_va, zeta_va;
    uint32_t vp_off, fp_off;
    uint32_t next_tic;
} fermi_3d_state_t;

typedef struct {
    fermi_mesh_t    mesh;
    uint32_t        vp_off, vp_gpr;
    uint32_t        fp_off, fp_gpr;
    const uint32_t *vp_cb0;
    uint32_t        vp_cb0_words;
    const uint32_t *fp_cb0;
    uint32_t        fp_cb0_words;
    uint32_t        tex_slot;
    uint32_t        flags; /* bit0=cull, bit1=blend, bit2=depth_test, bit3=depth_write */
    uint32_t        v_stride;
    uint32_t        first_vtx, vtx_count;
} fermi_3d_draw_t;

/* Connection, telemetry & PowerMizer (0=idle, 1=turbo 1575MHz, 2=auto) */
fermi_ctx_t *fermi_open(const char *sock_path);
void         fermi_close(fermi_ctx_t *ctx);
int          fermi_info(fermi_ctx_t *ctx, fermi_info_t *out);
int          fermi_stats(fermi_ctx_t *ctx, fermi_stats_t *out);
int          fermi_mem_info(fermi_ctx_t *ctx, fermi_mem_info_t *out);
int          fermi_boost(fermi_ctx_t *ctx, uint32_t mode);
int          fermi_shutdown(fermi_ctx_t *ctx);

#define FERMI_ABI_V51        0x0510U

typedef struct {
    uint32_t pid;
    uint32_t abi_version;
    uint64_t reset_count;
} fermi_daemon_id_t;

int          fermi_daemon_info(fermi_ctx_t *ctx, fermi_daemon_id_t *out);
int          fermi_reset_chan(fermi_ctx_t *ctx, uint64_t *resets_out);
int          fermi_watchdog_test(fermi_ctx_t *ctx, uint64_t *resets_out);
void         fermi_3d_set_dirty_rect(fermi_ctx_t *ctx, uint32_t x, uint32_t y, uint32_t w, uint32_t h);
void         fermi_3d_swap_rt(fermi_3d_state_t *st);
int          fermi_adv_detile_rect(fermi_ctx_t *ctx, uint64_t bl_va, uint64_t dst_lin_va,
                                   uint32_t rt_w, uint32_t rt_h, uint32_t tm,
                                   uint32_t x, uint32_t y, uint32_t rw, uint32_t rh);

/* Unified 480 MiB VRAM allocator & DMA */
uint64_t fermi_alloc(fermi_ctx_t *ctx, size_t size, size_t align, int prefer_upper);
int      fermi_free(fermi_ctx_t *ctx, uint64_t gpu_va);
int      fermi_write(fermi_ctx_t *ctx, uint64_t gpu_va, const void *src, size_t size);
int      fermi_read(fermi_ctx_t *ctx, uint64_t gpu_va, void *dst, size_t size);
int      fermi_dma_copy(fermi_ctx_t *ctx, uint64_t src_va, uint64_t dst_va,
                        size_t size, int async_flag, uint64_t *gpu_ns);

/* sm_21 Compute execution */
int fermi_load_code(fermi_ctx_t *ctx, const void *sass, size_t bytes, uint32_t *code_off);
int fermi_load_kernel_file(fermi_ctx_t *ctx, const char *path, uint32_t *code_off);
int fermi_launch(fermi_ctx_t *ctx, uint32_t code_off,
                 uint32_t gx, uint32_t gy, uint32_t gz,
                 uint32_t bx, uint32_t by, uint32_t bz,
                 uint32_t gpr, uint32_t shared,
                 const void *cb0, size_t cb0_bytes,
                 int async_flag, uint64_t *gpu_ns);
int fermi_sync(fermi_ctx_t *ctx, uint64_t *gpu_ns, uint32_t *batch_ops);

/* 0x9197 Hardware 3D Engine */
int fermi_push_raw(fermi_ctx_t *ctx, const uint32_t *dwords, uint32_t count, uint64_t *gpu_ns);
int fermi_push_raw_async(fermi_ctx_t *ctx, const uint32_t *dwords, uint32_t count);
int fermi_3d_init(fermi_ctx_t *ctx, fermi_3d_state_t *st, uint32_t w, uint32_t h,
                  const char *shader_dir);
int fermi_3d_upload_tex(fermi_ctx_t *ctx, fermi_3d_state_t *st, uint32_t w, uint32_t h,
                        const void *rgba, int linear_filter, uint32_t *slot_out);
int fermi_3d_render(fermi_ctx_t *ctx, const fermi_3d_state_t *st,
                    const fermi_3d_obj_t *objs, uint32_t count,
                    const float light3[3], const float cam3[3],
                    const float clear4[4], int detile, uint64_t *gpu_ns);
int fermi_3d_render_custom(fermi_ctx_t *ctx, const fermi_3d_state_t *st,
                           const fermi_3d_draw_t *draws, uint32_t count,
                           const float clear4[4], int clear_mask, int detile,
                           uint64_t *gpu_ns);
int fermi_3d_read_rgba(fermi_ctx_t *ctx, const fermi_3d_state_t *st, void *dst_rgba);

/* NV_PDISP EVO Display & PMGR I2C / DP-AUX (strictly allowlisted via fermi-daemon!) */
int fermi_disp_rd32(fermi_ctx_t *ctx, uint32_t reg, uint32_t *val_out);
int fermi_disp_wr32(fermi_ctx_t *ctx, uint32_t reg, uint32_t val);
int fermi_disp_dp_aux(fermi_ctx_t *ctx, uint32_t ch, uint32_t cmd, uint32_t addr,
                      uint8_t *buf, uint32_t len, uint32_t *stat_out);
int fermi_disp_aux_edid(fermi_ctx_t *ctx, uint32_t ch, uint8_t edid[128]);

/* Ring-0 Bridge (/dev/fermi0) 512 MiB PCIe GTT, DMA-BUF & MSI Telemetry */
typedef struct {
    uint32_t bridge_active;
    uint32_t msi_armed;
    uint32_t msi_wake_us;
    uint64_t gtt_used_bytes;
    uint64_t gtt_total_bytes;
    uint64_t irq_count;
} fermi_bridge_stat_t;

typedef struct {
    uint64_t gpu_va;
    uint64_t size;
    uint32_t handle;
    int      dmabuf_fd;
    void    *cpu_ptr;
} fermi_gtt_buf_t;

int  fermi_bridge_stat(fermi_ctx_t *ctx, fermi_bridge_stat_t *out);
int  fermi_gtt_alloc(fermi_ctx_t *ctx, size_t bytes, fermi_gtt_buf_t *out);
int  fermi_gtt_free(fermi_ctx_t *ctx, fermi_gtt_buf_t *buf);

/* Double-Buffered Async PRIME Presenter (v3.0 Lossless XRGB8888 GTT + v2.1 RGB565 fallback) */
typedef struct {
    uint64_t        pack_va[2];
    fermi_gtt_buf_t gtt[2];
    uint32_t        code_1x1, code_2x2, code_xrgb;
    uint32_t        rt_w, w, h;
    int             scale2x, cur, pending, ready, turbo_gtt;
    uint16_t       *tmp565;
} fermi_prime_t;

int  fermi_prime_init(fermi_ctx_t *ctx, fermi_prime_t *pm, uint32_t rt_w, uint32_t w,
                      uint32_t h, int scale2x, const char *shader_dir);
void fermi_prime_fini(fermi_ctx_t *ctx, fermi_prime_t *pm);
int  fermi_prime_present_xrgb(fermi_ctx_t *ctx, fermi_prime_t *pm, uint64_t src_fb_va,
                              uint32_t *dst_xrgb);
int  fermi_prime_present_tiled_xrgb(fermi_ctx_t *ctx, fermi_prime_t *pm, uint64_t bl_va,
                                    uint32_t tile_mode, uint32_t *dst_xrgb);
int  fermi_prime_present_dmabuf(fermi_ctx_t *ctx, fermi_prime_t *pm, uint64_t bl_va,
                                uint32_t tile_mode, int *dmabuf_fd_out, uint32_t *stride_out);
int  fermi_prime_submit_async(fermi_ctx_t *ctx, fermi_prime_t *pm, uint64_t src_fb_va);
int  fermi_prime_read_prev_xrgb(fermi_ctx_t *ctx, fermi_prime_t *pm, uint32_t *dst_xrgb);

/* v6.0 Full Ring-0 Engine Direct API (/dev/fermi0 & /dev/dri/renderD*, zero daemon) */
int  fermi_v60_is_ring0(fermi_ctx_t *ctx);
int  fermi_v60_userptr_dma(fermi_ctx_t *ctx, void *user_ptr, uint64_t vram_va,
                           size_t size, uint32_t dir, uint64_t *gpu_ns_out);
int  fermi_v60_pm_ctl(fermi_ctx_t *ctx, uint32_t cmd, uint32_t *mhz_out,
                      uint32_t *therm_out);

#include "fermi_v61.h"

#ifdef __cplusplus
}
#endif
#endif
