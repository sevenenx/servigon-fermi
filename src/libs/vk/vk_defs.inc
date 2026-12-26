; =============================================================================
; vk_defs.inc - Exact LP64 Vulkan 1.1+ ABI & Internal Struct Offsets (Part 1)
; Verified via GCC offsetof() against include/vk_fermi_*.h & csrc/vk_fermi_internal.h
; =============================================================================

VK_ICD_LOADER_MAGIC            = 0x01CDC0DE
VK_API_VER_1_1                 = 0x00401000
VK_DRV_VER_4_0                 = 0x01000000

VK_SUCCESS                     = 0
VK_NOT_READY                   = 1
VK_INCOMPLETE                  = 5
VK_ERROR_OUT_OF_HOST_MEMORY    = -1
VK_ERROR_OUT_OF_DEVICE_MEMORY  = -2
VK_ERROR_INITIALIZATION_FAILED = -3
VK_ERROR_DEVICE_LOST           = -4
VK_ERROR_FEATURE_NOT_PRESENT   = -8

VK_ICD_WSI_PLATFORM_WAYLAND    = 1
VK_ICD_WSI_PLATFORM_XCB        = 3
VK_ICD_WSI_PLATFORM_XLIB       = 4

VK_MAX_CMDS                    = 256
VK_MAX_BINDS                   = 8

FERMI_GTT_BYTES                = 0x20000000
FERMI_VA_TILED_RT              = 0x48000000
FERMI_RT_FMT_RGBA8             = 0xD5
FERMI_RT_FMT_R32F              = 0xE5
FERMI_TEX_DXT1                 = 0x24
FERMI_TEX_DXT5                 = 0x26
FSC_STAGE_VP                   = 0
FSC_STAGE_FP                   = 4

; Command opcodes
VK_OP_BIND_PIPE                = 1
VK_OP_BIND_DS                  = 2
VK_OP_PUSH_CONST               = 3
VK_OP_DISPATCH                 = 4
VK_OP_BEGIN_RP                 = 5
VK_OP_BIND_VB                  = 6
VK_OP_BIND_IB                  = 7
VK_OP_DRAW                     = 8
VK_OP_DRAW_IDX                 = 9
VK_OP_END_RP                   = 10
VK_OP_COPY_IMG_BUF             = 11
VK_OP_COPY_BUF                 = 12
VK_OP_COPY_BUF_IMG             = 13
VK_OP_DRAW_IDX_IND             = 14
VK_OP_RESOLVE_IMG              = 15
VK_OP_BLIT_IMG                 = 16
VK_OP_SET_CULL                 = 17
VK_OP_SET_DEPTH_TEST           = 18
VK_OP_SET_DEPTH_WRITE          = 19
VK_OP_SET_DEPTH_OP             = 20
VK_OP_DISPATCH_IND             = 21
VK_OP_WRITE_TS                 = 22
VK_OP_RESET_QP                 = 23

; Internal handle structs
VKI_MAGIC      = 0x00
VKI_PHYS       = 0x08
SZ_VK_INST     = 0x10

VKPD_MAGIC     = 0x00
VKPD_INST      = 0x08
SZ_VK_PD       = 0x10

VKQ_MAGIC      = 0x00
VKQ_DEV        = 0x08
SZ_VK_Q        = 0x10

VKD_MAGIC      = 0x00
VKD_GPU        = 0x08
VKD_QUEUE      = 0x10
VKD_ST3D       = 0x18
VKD_ST3D_W     = 0x18
VKD_ST3D_H     = 0x1C
VKD_ST3D_PITCH = 0x20
VKD_ST3D_FBVA  = 0x28
VKD_ST3D_READY = 0x50
VKD_GPU_DIRTY  = 0x54
VKD_DEF_TEX    = 0x58
VKD_SDIR       = 0x5C
SZ_VK_DEV      = 0x160

VKM_VA         = 0x00
VKM_SIZE       = 0x08
VKM_MAPPED     = 0x10
VKM_DEV        = 0x18
VKM_IS_GTT     = 0x20
VKM_GTT        = 0x28
VKM_DIRTY_IMG  = 0x48
SZ_VK_MEM      = 0x50

VKB_SIZE       = 0x00
VKB_VA         = 0x08
VKB_MEM        = 0x10
VKB_MEM_OFF    = 0x18
SZ_VK_BUF      = 0x20

VKS_MAG        = 0x00
VKS_MIN        = 0x04
VKS_MIP        = 0x08
VKS_ADDR_U     = 0x0C
VKS_ADDR_V     = 0x10
VKS_CMP_EN     = 0x14
VKS_CMP_OP     = 0x18
SZ_VK_SAMP     = 0x1C

VKIM_W         = 0x00
VKIM_H         = 0x04
VKIM_FMT       = 0x08
VKIM_MIPS      = 0x0C
VKIM_LAYERS    = 0x10
VKIM_SAMPLES   = 0x14
VKIM_FLAGS     = 0x18
VKIM_USAGE     = 0x1C
VKIM_VA        = 0x20
VKIM_BL_VA     = 0x28
VKIM_MEM       = 0x30
VKIM_TILE      = 0x38
VKIM_TIC       = 0x3C
VKIM_HAS_TIC   = 0x40
VKIM_IS_R32F   = 0x44
VKIM_IS_CUBE   = 0x48
VKIM_BL_DIRTY  = 0x4C
SZ_VK_IMG      = 0x50

VKIV_IMG       = 0x00
VKIV_TYPE      = 0x08
VKIV_FMT       = 0x0C
SZ_VK_IV       = 0x10

VKRP_SHADOW    = 0x00
VKRP_MSAA4     = 0x04
SZ_VK_RP       = 0x08

VKFB_W         = 0x00
VKFB_H         = 0x04
VKFB_COLOR     = 0x08
VKFB_DEPTH     = 0x10
VKFB_SHADOW    = 0x18
VKFB_MSAA4     = 0x1C
SZ_VK_FB       = 0x20

VKF_SIG        = 0x00

VKSM_STAGE     = 0x00
VKSM_LX        = 0x04
VKSM_LY        = 0x08
VKSM_LZ        = 0x0C
VKSM_OFF       = 0x10
VKSM_GPR       = 0x14
VKSM_COMP      = 0x18
SZ_VK_SM       = 0x1C

VKDS_BUF_VA    = 0x00
VKDS_BUF_SZ    = 0x40
VKDS_UBO_VA    = 0x80
VKDS_UBO_SZ    = 0xA0
VKDS_IV        = 0xB0
VKDS_SAMP      = 0xF0
VKDS_HAS_UBO   = 0x130
VKDS_HAS_IMG   = 0x134
SZ_VK_DS       = 0x138

include 'vk_defs_p2.inc'
