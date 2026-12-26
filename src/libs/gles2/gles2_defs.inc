; =============================================================================
; gles2_defs.inc - Shared LP64 ABI Offsets & GLES2/GLSL Constants (Part 1)
; =============================================================================

FGL_MAX_OBJS    = 64
FGL_MAX_SHDRS   = 32
FGL_MAX_PROGS   = 16
FGL_MAX_FBOS    = 16
FGL_MAX_DRAWS   = 64
SCRATCH_VBO_CAP = 0x400000
SCRATCH_IBO_CAP = 0x100000

; OpenGL ES 2.0 / 3.0 Enum Constants
GL_FALSE                    = 0
GL_TRUE                     = 1
GL_NO_ERROR                 = 0
GL_TRIANGLES                = 0x0004
GL_TRIANGLE_STRIP           = 0x0005
GL_TRIANGLE_FAN             = 0x0006
GL_DEPTH_BUFFER_BIT         = 0x0100
GL_CULL_FACE                = 0x0B44
GL_DEPTH_TEST               = 0x0B71
GL_BLEND                    = 0x0BE2
GL_UNSIGNED_BYTE            = 0x1401
GL_UNSIGNED_SHORT           = 0x1403
GL_UNSIGNED_INT             = 0x1405
GL_VENDOR                   = 0x1F00
GL_RENDERER                 = 0x1F01
GL_VERSION                  = 0x1F02
GL_EXTENSIONS               = 0x1F03
GL_COLOR_BUFFER_BIT         = 0x4000
GL_ARRAY_BUFFER             = 0x8892
GL_ELEMENT_ARRAY_BUFFER     = 0x8893
GL_VERTEX_SHADER            = 0x8B31
GL_COMPILE_STATUS           = 0x8B81
GL_LINK_STATUS              = 0x8B82
GL_SHADING_LANGUAGE_VERSION = 0x8B8C
GL_FRAMEBUFFER_COMPLETE     = 0x8CD5

; fermi_sc.h Constants
FSC_STAGE_VP   = 0
FSC_STAGE_FP   = 4
FSC_TY_SAMP2D  = 20

; fermi_mesh_t (32B)
MESH_V_VA     = 0x00
MESH_V_BYTES  = 0x08
MESH_I_VA     = 0x10
MESH_I_BYTES  = 0x18
MESH_I_COUNT  = 0x1C
SZ_FERMI_MESH = 32

; fermi_3d_obj_t (192B = 0xC0)
OBJ_MESH        = 0x00
OBJ_MVP         = 0x20
OBJ_MODEL       = 0x60
OBJ_AMBIENT     = 0xA0
OBJ_DIFFUSE     = 0xA4
OBJ_SPECULAR    = 0xA8
OBJ_TEX_WEIGHT  = 0xAC
OBJ_ALPHA       = 0xB0
OBJ_TEX_SLOT    = 0xB4
OBJ_FLAGS       = 0xB8
SZ_FERMI_3D_OBJ = 192

; fermi_3d_state_t (56B = 0x38)
ST3D_W         = 0x00
ST3D_H         = 0x04
ST3D_PITCH     = 0x08
ST3D_FB_VA     = 0x10
ST3D_RT_BL_VA  = 0x18
ST3D_ZETA_VA   = 0x20
SZ_FERMI_3D_ST = 56

; fermi_3d_draw_t (96B = 0x60)
DRW_MESH        = 0x00
DRW_VP_OFF      = 0x20
DRW_VP_GPR      = 0x24
DRW_FP_OFF      = 0x28
DRW_FP_GPR      = 0x2C
DRW_VP_CB0      = 0x30
DRW_VP_CB0_W    = 0x38
DRW_FP_CB0      = 0x40
DRW_FP_CB0_W    = 0x48
DRW_TEX_SLOT    = 0x4C
DRW_FLAGS       = 0x50
DRW_V_STRIDE    = 0x54
SZ_FERMI_3D_DRW = 96

; fsc_var_t (42B = 0x2A) & fsc_prog_t (18888B = 0x49C8)
FSCV_NAME  = 0x00
FSCV_KIND  = 0x20
FSCV_TYPE  = 0x21
FSCV_SLOT  = 0x24
SZ_FSC_VAR = 42

FSC_BIN     = 0x0000
FSC_BYTES   = 0x4050
FSC_STAGE   = 0x4058
FSC_GPR     = 0x405C
FSC_N_ATTRS = 0x406C
FSC_N_UNIFS = 0x4070
FSC_N_VARYS = 0x4074
FSC_ATTRS   = 0x407C
FSC_UNIFS   = 0x41CC
FSC_VARYS   = 0x470C
SZ_FSC_PROG = 18888

include 'gles2/gles2_ctx_defs.inc'
