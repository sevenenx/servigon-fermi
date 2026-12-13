/* fermi_adv.h - GF108M v2.1 Advanced 0x9197 Hardware API (MSAA4/Cube/Mips/Shadow/MRT/Z24S8/DXT) */
#ifndef FERMI_ADV_H
#define FERMI_ADV_H

#include "fermi.h"

#ifdef __cplusplus
extern "C" {
#endif

#define FERMI_VA_TILED_Z24S8 0x50800000ULL  /* 8 MiB Z24_S8_UNORM kind=0x11 */
#define FERMI_VA_TILED_POOL  0x49000000ULL  /* 16 MiB Block-Linear kind=0xFE Texture/RT pool */
#define FERMI_TILED_POOL_SZ  0x01000000ULL

#define FERMI_RT_FMT_RGBA8   0x000000D5U
#define FERMI_RT_FMT_R32F    0x000000E5U

#define FERMI_TEX_DXT1       0x24U
#define FERMI_TEX_DXT5       0x26U

typedef struct {
    uint32_t tic_slot;
    uint32_t w, h;
    uint32_t levels;
    uint32_t is_cube;
    uint32_t tile_mode;
    uint64_t bl_va;
} fermi_adv_tex_t;

typedef struct {
    uint32_t w, h;
    uint32_t n_rt;              /* 1..4 MRT Color RTs */
    uint64_t rt_va[4];          /* 0 -> auto FERMI_VA_TILED_RT + i*0x400000 */
    uint32_t rt_fmt[4];         /* 0 -> FERMI_RT_FMT_RGBA8 (0xD5) or R32F (0xE5) */
    uint32_t tile_mode;         /* 0 -> auto from height */
    uint32_t msaa4;             /* 1 -> hardware 4x MSAA (MULTISAMPLE_MODE_MS4, 2w x 2h) */
    uint32_t use_z24s8;         /* 1 -> Z24_S8_UNORM @ FERMI_VA_TILED_Z24S8 */
    uint32_t stencil_en;        /* 1 -> enable hardware stencil test */
    uint32_t stencil_func;      /* 0x200..0x207 (GL_NEVER..GL_ALWAYS) */
    uint32_t stencil_ref;       /* 0..255 */
    uint32_t stencil_mask;      /* compare mask (0xFF) */
    uint32_t stencil_wmask;     /* write mask (0xFF) */
    uint32_t stencil_fail;      /* 0x1E00 KEEP, 0x1E01 REPLACE, 0x1E02 INCR, 0 ZERO */
    uint32_t stencil_zfail;
    uint32_t stencil_zpass;
    float    clear_rgba[4];
    uint32_t clear_mask;        /* bit 0=Z, 1=S, 2..5=RGBA (0x3F = all, 0x3D = RGBA+Z) */
    uint32_t clear_stencil;
} fermi_adv_pass_t;

typedef struct {
    fermi_3d_draw_t base;       /* mesh, vp/fp_off, gpr, cb0, flags, v_stride */
    uint32_t tex_units[8];      /* TIC/TSC slot per sampler unit 0..7 (0xFFFFFFFF=none) */
    int      has_tex_units;     /* 1 -> use tex_units[0..7]; 0 -> use base.tex_slot at unit 0 */
    uint64_t vp_ubo_va[4];      /* UBO VRAM VAs for c[1..4] (256-byte aligned) */
    uint32_t vp_ubo_sz[4];
    uint64_t fp_ubo_va[4];
    uint32_t fp_ubo_sz[4];
    uint32_t depth_func;        /* 0 -> 0x201 (LESS) */
    uint32_t blend_eq_rgb, blend_src_rgb, blend_dst_rgb;
    uint32_t blend_eq_a, blend_src_a, blend_dst_a;
    uint32_t prim_type;         /* 0 -> 4 (TRIANGLES) */
    uint32_t instances;         /* 0 or 1 -> single; >1 -> hardware instanced draw */
    uint32_t vtx_fmt[4];        /* custom 0x1160..0x116C NV9197_VTX_ATTRIB_FMT when has_vtx_fmt=1 */
    int      has_vtx_fmt;
    uint32_t first_idx;         /* starting index for indexed draw */
} fermi_adv_draw_t;

/* Block-Linear Pool & Tile Dimension Helpers */
uint32_t fermi_adv_tile_mode(uint32_t rows);
uint64_t fermi_bl_alloc(size_t bytes);
void     fermi_bl_reset(void);

/* Hardware Block-Linear Textures: DXT1/DXT5, Mipmaps, Cubemaps, Zero-Copy RT/Shadow/MSAA Views */
int fermi_tex_upload_dxt(fermi_ctx_t *ctx, fermi_3d_state_t *st, uint32_t w, uint32_t h,
                         uint32_t dxt_fmt, const void *blocks, size_t block_bytes,
                         int linear_filter, fermi_adv_tex_t *out);
int fermi_tex_upload_mips(fermi_ctx_t *ctx, fermi_3d_state_t *st, uint32_t w, uint32_t h,
                          const void *rgba_l0, uint32_t max_levels, fermi_adv_tex_t *out);
int fermi_tex_upload_cube(fermi_ctx_t *ctx, fermi_3d_state_t *st, uint32_t size,
                          const void *faces[6], fermi_adv_tex_t *out);
int fermi_tex_create_rt_view(fermi_ctx_t *ctx, fermi_3d_state_t *st, uint64_t bl_va,
                             uint32_t w, uint32_t h, uint32_t tile_mode,
                             int is_r32f, int is_shadow_cmp, int linear_filter,
                             uint32_t *slot_out);

/* Advanced 0x9197 Render Pass, Hardware MSAA 4x Resolve & MRT Detile */
int fermi_adv_render(fermi_ctx_t *ctx, const fermi_3d_state_t *st,
                     const fermi_adv_pass_t *pass, const fermi_adv_draw_t *draws,
                     uint32_t count, uint64_t *gpu_ns);
int fermi_adv_detile_rt(fermi_ctx_t *ctx, uint64_t bl_va, uint64_t dst_linear_va,
                        uint32_t w, uint32_t h, uint32_t bpp, uint32_t tile_mode);
int fermi_adv_resolve_msaa4(fermi_ctx_t *ctx, fermi_3d_state_t *st,
                            uint64_t msaa_bl_va, uint64_t dst_bl_va,
                            uint32_t w, uint32_t h);

#ifdef __cplusplus
}
#endif

#endif
