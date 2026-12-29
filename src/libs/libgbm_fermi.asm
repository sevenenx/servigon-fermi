; =============================================================================
; libgbm_fermi.asm - 100% Pure FASM2 Drop-in libgbm.so.1 (40b PCIe GTT DMA-BUF)
; =============================================================================
format ELF64
include 'pic_abi.inc'

FGBM_DEV_MAGIC    = 0x47424D46
FGBM_SURF_MAGIC   = 0x47424D53
FGBM_BO_MAGIC     = 0x47424D42

GBM_FMT_XRGB      = 0x34325258
GBM_FMT_ARGB      = 0x34325241
GBM_FMT_XBGR      = 0x34324258
GBM_FMT_ABGR      = 0x34324241
GBM_FMT_RGB565    = 0x36314752
GBM_FMT_BGR565    = 0x36314742
GBM_FMT_NV12      = 0x3231564E
GBM_FMT_R8        = 0x20203852
GBM_FMT_XBGR16F   = 0x48344258
GBM_FMT_ABGR16F   = 0x48344241
GBM_BO_IMP_FD     = 0x5503
GBM_BO_IMP_FD_MOD = 0x5504

IOC_CREATE_DUMB   = 0xC02064B2
IOC_MAP_DUMB      = 0xC01064B3
IOC_DESTROY_DUMB  = 0xC00464B4
IOC_GEM_CLOSE     = 0x40086409

SZ_GBM_DEV  = 0x10
SZ_GBM_BO   = 0x88
SZ_GBM_SURF = 0x40
OFF_GB_DEV  = 0x08
OFF_GB_W    = 0x10
OFF_GB_H    = 0x14
OFF_GB_STR  = 0x18
OFF_GB_FMT  = 0x1C
OFF_GB_FLG  = 0x20
OFF_GB_GEM  = 0x24
OFF_GB_FD   = 0x28
OFF_GB_SZ   = 0x30
OFF_GB_MOD  = 0x38
OFF_GB_CPU  = 0x40
OFF_GB_GTT  = 0x48
OFF_GB_HGTT = 0x68
OFF_GB_DUMB = 0x6C
OFF_GB_IMP  = 0x70
OFF_GB_UD   = 0x78
OFF_GB_DFN  = 0x80
OFF_GS_BOS  = 0x20
OFF_GS_FR   = 0x30
OFF_GS_BK   = 0x34
OFF_GS_LCK  = 0x38

extrn calloc
extrn free
extrn getenv
extrn memcpy
extrn mmap
extrn munmap
extrn dup
extrn close
extrn fermi_open
extrn fermi_close
extrn fermi_gtt_alloc
extrn fermi_gtt_free
extrn drmIoctl
extrn drmPrimeFDToHandle
extrn drmPrimeHandleToFD

section '.rodata' align 8
plobj k_env_sock
    db 'FERMI_SOCK', 0
pendobj k_env_sock
plobj k_def_sock
    db '/tmp/fermi_drv.sock', 0
pendobj k_def_sock
plobj k_backend
    db 'fermi', 0
pendobj k_backend

section '.text' executable align 16

plfunc gbm_bpp
    mov eax, 16
    cmp edi, GBM_FMT_RGB565
    je .r
    cmp edi, GBM_FMT_BGR565
    je .r
    mov eax, 8
    cmp edi, GBM_FMT_R8
    je .r
    mov eax, 64
    cmp edi, GBM_FMT_XBGR16F
    je .r
    cmp edi, GBM_FMT_ABGR16F
    je .r
    mov eax, 32
.r:
    pret
pendfunc gbm_bpp

plfunc gbm_norm_fmt
    mov eax, GBM_FMT_XRGB
    test edi, edi
    jz .r
    mov eax, GBM_FMT_ARGB
    cmp edi, 1
    je .r
    mov eax, edi
.r:
    pret
pendfunc gbm_norm_fmt

pfunc gbm_create_device
    push rbx
    push r12
    test edi, edi
    js .null
    mov r12d, edi
    mov edi, 1
    mov esi, SZ_GBM_DEV
    call PLT.calloc
    test rax, rax
    jz .null
    mov rbx, rax
    mov dword [rbx], FGBM_DEV_MAGIC
    mov [rbx + 4], r12d
    lea rdi, [k_env_sock]
    call PLT.getenv
    test rax, rax
    jnz .have_s
    lea rax, [k_def_sock]
.have_s:
    mov rdi, rax
    call PLT.fermi_open
    mov [rbx + 8], rax
    mov rax, rbx
    jmp .ret
.null:
    xor eax, eax
.ret:
    pop r12
    pop rbx
    pret
pendfunc gbm_create_device

pfunc gbm_device_destroy
    push rbx
    sub rsp, 8
    test rdi, rdi
    jz .done
    mov rbx, rdi
    mov rdi, [rbx + 8]
    test rdi, rdi
    jz .f
    call PLT.fermi_close
.f:
    mov rdi, rbx
    call PLT.free
.done:
    add rsp, 8
    pop rbx
    pret
pendfunc gbm_device_destroy

pfunc gbm_device_get_fd
    mov eax, -1
    test rdi, rdi
    jz .r
    mov eax, [rdi + 4]
.r:
    pret
pendfunc gbm_device_get_fd

pfunc gbm_device_get_backend_name
    lea rax, [k_backend]
    pret
pendfunc gbm_device_get_backend_name


include 'libgbm_fermi_s2.inc'
