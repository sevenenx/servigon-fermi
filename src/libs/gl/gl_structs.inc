; =============================================================================
; gl_structs.inc - Exact LP64 x86-64 Struct Offsets & Sizes for libGL.so.1
; Verified against GCC offsetof() probe on Linux x86-64 LP64.
; =============================================================================

; X11 structs
SZ_XWA            = 0x88
XWA_WIDTH         = 0x08
XWA_HEIGHT        = 0x0C
SZ_XVISINFO       = 0x40
XVIS_ID           = 0x08
XVIS_SCR          = 0x10
XIMG_DATA         = 0x10
XSHM_SHMID        = 0x08
XSHM_ADDR         = 0x10
XSHM_RO           = 0x18

; fermi_sc.h: fsc_var_t (42B) & fsc_prog_t (0x49C8)
SZ_FSC_VAR        = 0x2A
FV_NAME           = 0x00
FV_KIND           = 0x20
FV_TYPE           = 0x21
FV_BANK           = 0x22
FV_SLOT           = 0x24
SZ_FSC_PROG       = 0x49C8
FP_BIN            = 0x00
FP_BYTES          = 0x4050
FP_GPR            = 0x405C
FP_LX             = 0x4060
FP_LY             = 0x4064
FP_LZ             = 0x4068
FP_NUNIFS         = 0x4070
FP_UNIFS          = 0x41CC
FP_CB0B           = 0x49AC
FP_SHB            = 0x49B4

; fermi.h / fermi_adv.h structs
ST3D_FB_VA        = 0x10
PM_READY          = 0x74
PM_TURBO_GTT      = 0x78
SZ_ADV_TEX        = 0x20
AT_TIC            = 0x00
AT_TM             = 0x14
AT_BLVA           = 0x18

; fermi_3d_draw_t (0x60)
SZ_3DDRAW         = 0x60
D3_VVA            = 0x00
D3_VBY            = 0x08
D3_IVA            = 0x10
D3_IBY            = 0x18
D3_ICNT           = 0x1C
D3_VPO            = 0x20
D3_VPG            = 0x24
D3_FPO            = 0x28
D3_FPG            = 0x2C
D3_VPCB           = 0x30
D3_VPW            = 0x38
D3_FPCB           = 0x40
D3_FPW            = 0x48
D3_TEX            = 0x4C
D3_FLG            = 0x50
D3_VSTR           = 0x54
D3_FVTX           = 0x58
D3_VCNT           = 0x5C

; fermi_adv_pass_t (0x88)
SZ_ADVP           = 0x88
AP_W              = 0x00
AP_H              = 0x04
AP_NRT            = 0x08
AP_RTVA           = 0x10
AP_RTFMT          = 0x30
AP_MSAA           = 0x44
AP_Z24            = 0x48
AP_STEN           = 0x4C
AP_SFNC           = 0x50
AP_SREF           = 0x54
AP_SMSK           = 0x58
AP_SWMK           = 0x5C
AP_SFL            = 0x60
AP_SZF            = 0x64
AP_SZP            = 0x68
AP_CLR            = 0x6C
AP_CMK            = 0x7C
AP_CST            = 0x80

; fermi_adv_draw_t (0x128)
SZ_ADVD           = 0x128
AD_TU             = 0x60
AD_HTU            = 0x80
AD_VUBO           = 0x88
AD_VUSZ           = 0xA8
AD_FUBO           = 0xB8
AD_FUSZ           = 0xD8
AD_DFNC           = 0xE8
AD_PRIM           = 0x104
AD_INST           = 0x108

; fglx_vtx_t (64B), fglx_list_t (40B), fglx_ctx_t (0x6118)
SZ_VTX            = 0x40
SZ_LIST           = 0x28
LS_VA             = 0x00
LS_VBY            = 0x08
LS_VCNT           = 0x0C
LS_MAT            = 0x10
LS_HMAT           = 0x20
LS_VALID          = 0x24

SZ_FGLX_CTX       = 0x6118
CTX_GPU           = 0x00
CTX_ST3D          = 0x08
CTX_ST3D_RDY      = 0x40
CTX_WIN_W         = 0x44
CTX_WIN_H         = 0x48
CTX_RT_W          = 0x4C
CTX_SDIR          = 0x50
CTX_DPY           = 0x150
CTX_WIN           = 0x158
CTX_XGC           = 0x160
CTX_XIMG          = 0x168
CTX_XSHM          = 0x170
CTX_USE_XSHM      = 0x190
CTX_RAW_BUF       = 0x198
CTX_PRIME         = 0x1A0
CTX_FFP_VPO       = 0x228
CTX_FFP_VPG       = 0x22C
CTX_FFP_FPO       = 0x230
CTX_FFP_FPG       = 0x234
CTX_MAT_MODE      = 0x238
CTX_MV            = 0x23C
CTX_PROJ          = 0xA3C
CTX_MV_TOP        = 0xE3C
CTX_PROJ_TOP      = 0xE40
CTX_CLEAR_COL     = 0xE44
CTX_CLEAR_MASK    = 0xE54
CTX_FLAGS         = 0xE58
CTX_LIT_ON        = 0xE5C
CTX_LIGHT0        = 0xE60
CTX_MAT_COL       = 0xE70
CTX_CUR_COL       = 0xE80
CTX_CUR_NRM       = 0xE90
CTX_CUR_UV        = 0xE9C
CTX_IN_BEGIN      = 0xEA4
CTX_BEGIN_MODE    = 0xEA8
CTX_REC_V         = 0xEB0
CTX_REC_N         = 0xEB8
CTX_REC_CAP       = 0xEBC
CTX_PRIM_START    = 0xEC0
CTX_CUR_LIST      = 0xEC4
CTX_LIST_EXEC     = 0xEC8
CTX_LIST_MAT      = 0xECC
CTX_LIST_HMAT     = 0xEDC
CTX_LISTS         = 0xEE0
CTX_NEXT_LIST     = 0x18E0
CTX_DRAWS         = 0x18E8
CTX_CB_VP         = 0x30E8
CTX_CB_FP         = 0x50E8
CTX_N_DRAWS       = 0x60E8
CTX_IMM_VA        = 0x60F0
CTX_IMM_POS       = 0x60F8
CTX_DEF_TEX       = 0x6100
CTX_DIRTY         = 0x6104
CTX_RT_DIRTY      = 0x6108
CTX_CORE          = 0x6110

include 'gl_core_structs.inc'
