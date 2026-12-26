; =============================================================================
; vk_fermi_cmd.asm - Vulkan 1.1+ Command Recording, Execution & Device Dispatch
; =============================================================================
format ELF64
include 'pic_abi.inc'
include 'vk_defs.inc'

extrn calloc
extrn free
extrn memcpy
extrn strcmp
extrn fermi_read
extrn fermi_launch
extrn fermi_dma_copy
extrn fermi_sync
extrn fermi_3d_render
extrn fermi_3d_render_custom
extrn fermi_adv_detile_rt
extrn vk_fermi_AllocMem
extrn vk_fermi_FreeMem
extrn vk_fermi_MapMem
extrn vk_fermi_UnmapMem
extrn vk_fermi_CreateBuf
extrn vk_fermi_DestroyBuf
extrn vk_fermi_GetBufReq
extrn vk_fermi_BindBuf
extrn vk_fermi_CreateImg
extrn vk_fermi_DestroyImg
extrn vk_fermi_GetImgReq
extrn vk_fermi_BindImg
extrn vk_fermi_CreateImgView
extrn vk_fermi_DestroyImgView
extrn vk_fermi_CreateShader
extrn vk_fermi_DestroyShader
extrn vk_fermi_CreateStubObj
extrn vk_fermi_DestroyStubObj
extrn vk_fermi_CreateFB
extrn vk_fermi_AllocDS
extrn vk_fermi_UpdateDS
extrn vk_fermi_CreateCompPipe
extrn vk_fermi_CreateGfxPipe
extrn vk_fermi_WaitFences
extrn vk_fermi_ResetFences
extrn vk_fermi_ensure_3d
extrn vk_fermi_CreateSampler
extrn vk_fermi_CreateRP
extrn vk_fermi_upload_buf_img
extrn vk_fermi_exec_resolve
extrn vk_fermi_exec_blit
extrn vk_fermi_exec_adv_rp
extrn vk_fermi_fill_adv_draw
extrn vk_fermi_exec_write_ts
extrn vk_fermi_exec_reset_qp
extrn vk_fermi_lookup_game_dev
extrn vk_fermi_lookup_dxvk_dev
extrn vk_fermi_lookup_wsi_dev

EC_ARGS     = 0x0000
EC_PIPE     = 0x0060
EC_DS       = 0x0068
EC_FB       = 0x0070
EC_VB_VA    = 0x0078
EC_IB_VA    = 0x0080
EC_VB_SZ    = 0x0088
EC_IB_SZ    = 0x008C
EC_NOBJS    = 0x0090
EC_NADV     = 0x0094
EC_DFLAGS   = 0x0098
EC_DCMP     = 0x009C
EC_USE_ADV  = 0x00A0
EC_G0       = 0x00A4
EC_CLR4     = 0x00B0
EC_ICMD     = 0x00C0
EC_HM       = 0x00D8
EC_CB0      = 0x00E0
EC_PCONST   = 0x0140
EC_HEAP     = 0x0200
EC_FRAME_SZ = 0x0208
EH_CUST_CB  = 0x0000
EH_OBJS     = 0x0C00
EH_LEG      = 0x0C00
EH_ADRAWS   = 0x1800
SZ_EC_HEAP  = 0x2A88

section '.rodata' align 8
plobj k_def_clr
    dd 0.03, 0.05, 0.11, 1.0
pendobj k_def_clr
plobj k_def_lt
    dd 0.45, 0.72, 0.53
pendobj k_def_lt
plobj k_def_cm
    dd 0.0, 1.3, 3.6
pendobj k_def_cm
plobj k_obj_mat
    dd 0.18, 0.82, 0.85, 0.0, 1.0
pendobj k_obj_mat

include 'vk_fermi_cmd_tbl.inc'
include 'vk_fermi_cmd_p2.inc'
include 'vk_fermi_cmd_p3.inc'
include 'vk_fermi_cmd_p4.inc'
include 'vk_fermi_cmd_p5.inc'
pic_noexec_stack
