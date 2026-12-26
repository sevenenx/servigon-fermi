pfunc gbm_device_is_format_supported
    mov edi, esi
    call gbm_norm_fmt
    cmp eax, GBM_FMT_XRGB
    je .yes
    cmp eax, GBM_FMT_ARGB
    je .yes
    cmp eax, GBM_FMT_XBGR
    je .yes
    cmp eax, GBM_FMT_ABGR
    je .yes
    cmp eax, GBM_FMT_RGB565
    je .yes
    cmp eax, GBM_FMT_NV12
    je .yes
    cmp eax, GBM_FMT_R8
    je .yes
    xor eax, eax
    pret
.yes:
    mov eax, 1
    pret
pendfunc gbm_device_is_format_supported

pfunc gbm_device_get_format_modifier_plane_count
    mov edi, esi
    call gbm_norm_fmt
    cmp eax, GBM_FMT_NV12
    mov eax, 1
    mov ecx, 2
    cmove eax, ecx
    pret
pendfunc gbm_device_get_format_modifier_plane_count

include 'libgbm_fermi_p2.inc'
include 'libgbm_fermi_p3.inc'
pic_noexec_stack
