; =============================================================================
; fermi_3d_tbl.inc - Static GF108 0x9197 Magic & Default State Table (Mesa MIT)
; =============================================================================
align 4
fermi_3d_init_tbl:
    dd NV9197_COND_MODE,           1
    dd NV9197_ZETA_COMP_EN,        0
    dd NV9197_RT_CONTROL,          1
    dd NV9197_CSAA_EN,             0
    dd NV9197_MS_EN,               0
    dd NV9197_MS_MODE,             0
    dd NV9197_MS_CTRL,             0
    dd NV9197_LINE_WIDTH_SEPARATE, 1
    dd NV9197_PRIM_RESTART_DRAW,   1
    dd NV9197_BLEND_SEP_ALPHA,     1
    dd NV9197_BLEND_EN_COMMON,     0
    dd NV9197_SHADE_MODEL,         0x1D01    ; SMOOTH
    dd NV9197_TEX_MISC,            0
    dd NV9197_CALL_LIMIT_LOG,      8
    dd NV9197_ZCULL_STATCTRS_EN,   1
    dd NV9197_CACHE_SPLIT,         3         ; 48K_SHARED_16K_L1
    dd NV9197_LOCAL_BASE,          0xFF000000
    ; Mesa nvc0_magic_3d_init() hardware defaults for GF100/GF108
    dd 0x10CC, 0xFF,   0x10E0, 0xFF,   0x10E4, 0xFF
    dd 0x10EC, 0xFF,   0x10F0, 0xFF,   0x074C, 0x3F
    dd 0x16A8, 0x00030003,             0x1794, 0x00020002
    dd 0x12AC, 0,      0x0218, 0x10,   0x10FC, 0x10
    dd 0x1290, 0x10,   0x12D8, 0x10,   0x12DC, 0x10
    dd 0x1140, 0x10,   0x1610, 0x0E
    dd NV9197_VTX_ID_GEN_MODE,     0x1000
    dd 0x030C, 0,      0x0300, 3,      0x02D0, 0x3FFFFF
    dd 0x0FDC, 1,      0x19C0, 1,      0x075C, 3
    ; Clean default viewport, clipping, rasterizer, depth/stencil/cull off
    dd NV9197_SCREEN_Y_CONTROL,    0
    dd NV9197_WIN_OFFSET_X,        0
    dd 0x0DFC,                     0         ; WINDOW_OFFSET_Y
    dd NV9197_ZCULL_REGION,        0x3F      ; deactivate ZCULL
    dd NV9197_CLIP_RECTS_EN,       0
    dd NV9197_CLIPID_EN,           0
    dd NV9197_CLEAR_FLAGS,         0
    dd NV9197_VP_TRANSFORM_EN,     1
    dd NV9197_DEPTH_RANGE_NEAR,    0         ; 0.0f
    dd 0x0C0C,                     0x3F800000 ; DEPTH_RANGE_FAR = 1.0f
    dd NV9197_VIEW_VOL_CLIP,       2
    dd NV9197_SCISSOR_EN,          0
    dd NV9197_RASTERIZE_ENABLE,    1
    dd NV9197_RT_SEP_FRAG_DATA,    1
    dd NV9197_ZETA_EN,             0
    dd NV9197_DEPTH_TEST_EN,       0
    dd NV9197_STENCIL_EN,          0
    dd NV9197_CULL_FACE_EN,        0
    dd NV9197_COLOR_MASK_COMMON,   1
    dd NV9197_COLOR_MASK0,         0x1111    ; R|G|B|A write enable
    dd NV9197_POLY_MODE_FRONT,     0x1B02    ; FILL
    dd NV9197_POLY_MODE_BACK,      0x1B02    ; FILL
    ; Disable unused programmable stages (VP_A=0, TCP=2, TEP=3, GP=4)
    dd 0x2000, 0x00,   0x2080, 0x20,   0x20C0, 0x30,   0x2100, 0x40
    dd 0xFFFFFFFF, 0
