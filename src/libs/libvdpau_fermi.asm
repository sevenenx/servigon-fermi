; =============================================================================
; libvdpau_fermi.asm - 100% Pure FASM2 Blob-Free VDPAU Backend on GF108M (sm_21)
; =============================================================================
format ELF64
include 'pic_abi.inc'

VDP_OK        = 0
VDP_BAD_H     = 3
VDP_BAD_FID   = 12
VDP_RES       = 22
VDP_ERR       = 25
FVDP_MAX      = 32

; fvdp_surf_t (80 bytes)
FS_USED   = 0
FS_ISGTT  = 4
FS_W      = 8
FS_H      = 12
FS_STRIDE = 16
FS_SIZE   = 24
FS_VA     = 32
FS_CPU    = 40
FS_GTT    = 48
SZ_FSURF  = 80

; fvdp_dev_t
FD_GPU     = 0
FD_KNV2RGB = 8
FD_KDEINT  = 12
FD_VSURF   = 16
FD_OSURF   = FD_VSURF + (FVDP_MAX * SZ_FSURF)
SZ_FDEV    = FD_OSURF + (FVDP_MAX * SZ_FSURF)

extrn fopen
extrn fseek
extrn ftell
extrn fread
extrn fclose
extrn malloc
extrn calloc
extrn free
extrn memcpy
extrn snprintf
extrn getenv
extrn fermi_open
extrn fermi_close
extrn fermi_boost
extrn fermi_alloc
extrn fermi_free
extrn fermi_write
extrn fermi_read
extrn fermi_load_code
extrn fermi_launch
extrn fermi_sync
extrn fermi_gtt_alloc
extrn fermi_gtt_free

section '.bss' writeable align 8
plobj g_vdp
    rq 1
pendobj g_vdp

section '.rodata' align 8
plobj k_ok
    db 'OK', 0
pendobj k_ok
plobj k_err
    db 'ERROR', 0
pendobj k_err
plobj k_info
    db 'Fermi-Servigon GF108M Open sm_21 VDPAU v5.0 (100% FASM2, 0 blobs)', 0
pendobj k_info
plobj k_env_sock
    db 'FERMI_SOCK', 0
pendobj k_env_sock
plobj k_def_sock
    db '/tmp/fermi_drv.sock', 0
pendobj k_def_sock
plobj k_env_sdir
    db 'FERMI_SHADER_DIR', 0
pendobj k_env_sdir
plobj k_def_sdir
    db FERMI_DEFAULT_DIST_DIR, 0
pendobj k_def_sdir
plobj k_fmt_path
    db '%s/%s', 0
pendobj k_fmt_path
plobj k_rb
    db 'rb', 0
pendobj k_rb
plobj k_knv2rgb
    db 'nv12_to_xrgb8888_sm21.bin', 0
pendobj k_knv2rgb
plobj k_kdeint
    db 'deinterlace_sm21.bin', 0
pendobj k_kdeint

section '.text' executable align 16

plfunc vdp_load_k
    push rbx
    push r12
    push r13
    push r14
    push r15
    sub rsp, 520
    mov rbx, rdi
    mov r12, rcx
    mov r8, rdx
    mov rcx, rsi
    mov rdi, rsp
    mov esi, 512
    lea rdx, [k_fmt_path]
    xor eax, eax
    call PLT.snprintf
    mov rdi, rsp
    lea rsi, [k_rb]
    call PLT.fopen
    test rax, rax
    jz .err
    mov r13, rax
    mov rdi, r13
    xor esi, esi
    mov edx, 2
    call PLT.fseek
    mov rdi, r13
    call PLT.ftell
    mov r14, rax
    mov rdi, r13
    xor esi, esi
    xor edx, edx
    call PLT.fseek
    test r14, r14
    jle .cl_e
    mov rdi, r14
    call PLT.malloc
    test rax, rax
    jz .cl_e
    mov r15, rax
    mov rdi, r15
    mov esi, 1
    mov rdx, r14
    mov rcx, r13
    call PLT.fread
    cmp rax, r14
    jne .fe
    mov rdi, rbx
    mov rsi, r15
    mov rdx, r14
    mov rcx, r12
    call PLT.fermi_load_code
    mov ebx, eax
    jmp .cl
.fe: mov ebx, -1
.cl: mov rdi, r15
    call PLT.free
    mov rdi, r13
    call PLT.fclose
    mov eax, ebx
    jmp .ret
.cl_e:
    mov rdi, r13
    call PLT.fclose
.err: mov eax, -1
.ret:
    add rsp, 520
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    pret
pendfunc vdp_load_k

; static VdpStatus alloc_s(tbl, w, h, is_rgb, *out)

include 'libvdpau_fermi_s2.inc'
