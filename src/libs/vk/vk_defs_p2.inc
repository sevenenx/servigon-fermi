; =============================================================================
; vk_defs_p2.inc - Exact LP64 Vulkan ABI, Pipeline, Cmd, Fermi 3D/Adv & WSI Defs
; =============================================================================

; VkPipeline_T
VKP_IS_COMP    = 0x00
VKP_HAS_CGFX   = 0x04
VKP_HAS_VFMT   = 0x08
VKP_MSAA4      = 0x0C
VKP_IS_ADV     = 0x10
VKP_CODE_OFF   = 0x14
VKP_GPR        = 0x18
VKP_VP_OFF     = 0x1C
VKP_VP_GPR     = 0x20
VKP_FP_OFF     = 0x24
VKP_FP_GPR     = 0x28
VKP_LX         = 0x2C
VKP_LY         = 0x30
VKP_LZ         = 0x34
VKP_VSTRIDE    = 0x38
VKP_VFMT       = 0x3C
VKP_FLAGS      = 0x4C
VKP_DFUNC      = 0x50
SZ_VK_PIPE     = 0x54

; vk_rec_cmd_t & VkCommandBuffer_T
VKR_OP         = 0x00
VKR_U0         = 0x04
VKR_U1         = 0x08
VKR_U2         = 0x0C
VKR_U3         = 0x10
VKR_PTR0       = 0x18
VKR_PTR1       = 0x20
VKR_DATA       = 0x28
SZ_VKR         = 0xE8

VKCB_MAGIC     = 0x00
VKCB_DEV       = 0x08
VKCB_CMDS      = 0x10
VKCB_NCMDS     = 0xE810
SZ_VK_CB       = 0xE818

; fsc_prog_t
FSC_BIN        = 0x0000
FSC_BYTES      = 0x4050
FSC_STAGE      = 0x4058
FSC_GPR        = 0x405C
FSC_LX         = 0x4060
FSC_LY         = 0x4064
FSC_LZ         = 0x4068
SZ_FSC         = 0x49C8

; Public Vulkan ABI struct offsets
VKPP_APIVER    = 0x0000
VKPP_DRVVER    = 0x0004
VKPP_VENDOR    = 0x0008
VKPP_DEVID     = 0x000C
VKPP_DEVTYPE   = 0x0010
VKPP_NAME      = 0x0014
VKPP_UUID      = 0x0114
VKPP_LIMITS    = 0x0124
SZ_VKPP        = 0x0330

VKMP_TCNT      = 0x0000
VKMP_TYPES     = 0x0004
VKMP_HCNT      = 0x0104
VKMP_HEAPS     = 0x0108
SZ_VKMP        = 0x0208

SZ_VKEXT       = 0x0104

; fermi_3d_obj_t, fermi_3d_draw_t, fermi_adv_tex_t, fermi_adv_pass_t, fermi_adv_draw_t
F3O_MESH       = 0x00
F3O_MVP        = 0x20
F3O_MODEL      = 0x60
F3O_AMB        = 0xA0
F3O_DIF        = 0xA4
F3O_SPEC       = 0xA8
F3O_TW         = 0xAC
F3O_ALPHA      = 0xB0
F3O_TEX        = 0xB4
F3O_FLAGS      = 0xB8
SZ_F3O         = 0xC0

F3D_MESH       = 0x00
F3D_VPOFF      = 0x20
F3D_VPGPR      = 0x24
F3D_FPOFF      = 0x28
F3D_FPGPR      = 0x2C
F3D_VPCB0      = 0x30
F3D_VPW        = 0x38
F3D_FPCB0      = 0x40
F3D_FPW        = 0x48
F3D_TEX        = 0x4C
F3D_FLAGS      = 0x50
F3D_VSTR       = 0x54
F3D_FVTX       = 0x58
F3D_VCNT       = 0x5C
SZ_F3D         = 0x60

FAT_TIC        = 0x00
FAT_TILE       = 0x14
FAT_BLVA       = 0x18
SZ_FAT         = 0x20

FAP_W          = 0x00
FAP_H          = 0x04
FAP_NRT        = 0x08
FAP_RTVA       = 0x10
FAP_RTFMT      = 0x30
FAP_TILE       = 0x40
FAP_MSAA4      = 0x44
FAP_CLR        = 0x6C
FAP_CMASK      = 0x7C
SZ_FAP         = 0x88

FAD_BASE       = 0x00
FAD_TEXU       = 0x60
FAD_HASTEX     = 0x80
FAD_VPUBOVA    = 0x88
FAD_VPUBOSZ    = 0xA8
FAD_FPUBOVA    = 0xB8
FAD_FPUBOSZ    = 0xD8
FAD_DFUNC      = 0xE8
FAD_INST       = 0x108
FAD_VFMT       = 0x10C
FAD_HASVFMT    = 0x11C
FAD_FIDX       = 0x120
SZ_FAD         = 0x128

FPM_TURBO      = 0x78
SZ_FPM         = 0x88

; DXVK internal structs
VKDUT_N        = 0x00
VKDUT_E        = 0x08
SZ_VKDUT       = 0x208
SZ_VKDUT_ENT   = 0x20

VKQP_TYPE      = 0x00
VKQP_CNT       = 0x04
VKQP_VAL       = 0x08
SZ_VKQP        = 0x208

VKPC_HDR       = 0x00
VKPC_ENT       = 0x20
SZ_VKPC        = 0x24

; WSI internal structs
VKSC_DEV       = 0x00
VKSC_PLAT      = 0x08
VKSC_DPY       = 0x10
VKSC_HDL       = 0x18
VKSC_W         = 0x20
VKSC_H         = 0x24
VKSC_CUR       = 0x28
VKSC_IMGS      = 0x30
VKSC_WL_SHM    = 0x40
VKSC_WL_BUFS   = 0x48
VKSC_WL_PX     = 0x58
VKSC_WL_MEM    = 0x68
VKSC_WL_SZ     = 0x70
VKSC_X_GC      = 0x78
VKSC_X_IMG     = 0x80
VKSC_X_SHM     = 0x88
VKSC_X_USESHM  = 0xA8
VKSC_PRIME     = 0xB0
SZ_VKSC        = 0x138
