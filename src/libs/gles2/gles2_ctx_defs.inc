; =============================================================================
; gles2_ctx_defs.inc - Shared LP64 ABI Offsets for fgl_* Context Structs
; =============================================================================

; fgl_buf_t (24B), fgl_tex_t (16B), fgl_fbo_t (80B)
BUF_GPU_VA   = 0x00
BUF_SIZE     = 0x08
BUF_CPU_DATA = 0x10
SZ_FGL_BUF   = 24

TEX_SLOT   = 0x00
TEX_W      = 0x04
TEX_H      = 0x08
TEX_VALID  = 0x0C
SZ_FGL_TEX = 16

FBO_TEX_ID = 0x00
FBO_W      = 0x04
FBO_H      = 0x08
FBO_ST3D   = 0x10
FBO_READY  = 0x48
FBO_DIRTY  = 0x4C
SZ_FGL_FBO = 80

; fgl_shader_t (32B), fgl_unif_t (38B), fgl_prog_t (2040B), fgl_attrib_t (32B)
SHDR_TYPE     = 0x00
SHDR_SRC      = 0x08
SHDR_PROG     = 0x10
SHDR_COMPILED = 0x18
SZ_FGL_SHDR   = 32

UNIF_NAME   = 0x00
UNIF_VP_OFF = 0x20
UNIF_FP_OFF = 0x22
UNIF_TYPE   = 0x24
SZ_FGL_UNIF = 38

PROG_VS_ID      = 0x000
PROG_FS_ID      = 0x004
PROG_VP_OFF     = 0x008
PROG_VP_GPR     = 0x00C
PROG_FP_OFF     = 0x010
PROG_FP_GPR     = 0x014
PROG_LINKED     = 0x018
PROG_USE_CUSTOM = 0x01C
PROG_VP         = 0x020
PROG_FP         = 0x028
PROG_UNIFS      = 0x030
PROG_N_UNIFS    = 0x4F0
PROG_VP_CB0     = 0x4F4
PROG_FP_CB0     = 0x5F4
PROG_ATTR_BIND  = 0x6F4
SZ_FGL_PROG     = 2040

ATTR_ENABLED = 0x00
ATTR_SIZE    = 0x04
ATTR_TYPE    = 0x08
ATTR_STRIDE  = 0x0C
ATTR_OFFSET  = 0x10
ATTR_VBO     = 0x18
SZ_FGL_ATTR  = 32

; fgl_ctx_t (83456B = 0x14600)
CTX_GPU             = 0x00000
CTX_ST3D            = 0x00008
CTX_WIDTH           = 0x00040
CTX_HEIGHT          = 0x00044
CTX_SHADER_DIR      = 0x00048
CTX_CLEAR_COL       = 0x00148
CTX_CLEAR_MASK      = 0x00158
CTX_FLAGS           = 0x0015C
CTX_BUFS            = 0x00160
CTX_TEXS            = 0x00760
CTX_FBOS            = 0x00B60
CTX_SHDRS           = 0x01060
CTX_PROGS           = 0x01460
CTX_ATTRIBS         = 0x093E0
CTX_HAS_ATTRIB_API  = 0x094E0
CTX_BOUND_VBO       = 0x094E4
CTX_BOUND_IBO       = 0x094E8
CTX_BOUND_TEX       = 0x094EC
CTX_BOUND_FBO       = 0x094F0
CTX_CUR_PROG        = 0x094F4
CTX_NEXT_BUF        = 0x094F8
CTX_NEXT_TEX        = 0x094FC
CTX_NEXT_FBO        = 0x09500
CTX_NEXT_SHDR       = 0x09504
CTX_NEXT_PROG       = 0x09508
CTX_U_MVP           = 0x0950C
CTX_U_MODEL         = 0x0954C
CTX_U_LIGHT         = 0x0958C
CTX_U_CAM           = 0x09598
CTX_U_AMBIENT       = 0x095A4
CTX_U_DIFFUSE       = 0x095A8
CTX_U_SPECULAR      = 0x095AC
CTX_U_TEX_WEIGHT    = 0x095B0
CTX_U_ALPHA         = 0x095B4
CTX_QUEUE           = 0x095B8
CTX_N_QUEUE         = 0x0ADB8
CTX_CDRAWS          = 0x0ADC0
CTX_CCB_VP          = 0x0C5C0
CTX_CCB_FP          = 0x105C0
CTX_N_CDRAWS        = 0x145C0
CTX_SCRATCH_VBO_VA  = 0x145C8
CTX_SCRATCH_IBO_VA  = 0x145D0
CTX_SCRATCH_VBO_POS = 0x145D8
CTX_SCRATCH_IBO_POS = 0x145E0
CTX_DEFAULT_TEX     = 0x145E8
CTX_READ_CACHE      = 0x145F0
CTX_DIRTY           = 0x145F8
SZ_FGL_CTX          = 83456
