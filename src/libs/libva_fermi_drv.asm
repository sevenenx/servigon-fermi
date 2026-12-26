; =============================================================================
; libva_fermi_drv.asm - 100% Pure FASM2 VA-API 1.20 Core & DMA-BUF Exporter
; =============================================================================
format ELF64
include 'pic_abi.inc'
include 'libva_fermi_defs.inc'

extrn fopen
extrn fseek
extrn ftell
extrn fread
extrn fclose
extrn malloc
extrn calloc
extrn free
extrn snprintf
extrn getenv
extrn dup
extrn cos
extrn fermi_open
extrn fermi_close
extrn fermi_boost
extrn fermi_alloc
extrn fermi_free
extrn fermi_write
extrn fermi_dma_copy
extrn fermi_load_code
extrn fermi_sync
extrn fermi_gtt_alloc
extrn fermi_gtt_free
extrn fva_mk_buf
extrn fva_rm_buf
extrn fva_map_buf
extrn fva_unmap_buf
extrn fva_beg_pic
extrn fva_ren_pic
extrn fva_end_pic
extrn fva_q_img_fmt
extrn fva_mk_img
extrn fva_der_img
extrn fva_put_img
extrn fva_get_img
extrn fva_materialize_deint

section '.rodata' align 8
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
plobj k_krgb2nv
    db 'xrgb_to_nv12_sm21.bin', 0
pendobj k_krgb2nv
plobj k_kidct
    db 'idct8x8_sm21.bin', 0
pendobj k_kidct
plobj k_kdeint
    db 'deinterlace_sm21.bin', 0
pendobj k_kdeint
plobj k_vendor
    db 'Fermi-Servigon GF108M Open sm_21 VA-API v5.0 (100% FASM2, 0 blobs)', 0
pendobj k_vendor
align 8
plobj k_c0
    dq 0x3FD6A09E667F3BCD       ; 0.3535533905932738 (1/sqrt(8))
pendobj k_c0
plobj k_half
    dq 0x3FE0000000000000       ; 0.5
pendobj k_half
plobj k_pi_16
    dq 0x3FC921FB54442D18       ; pi / 16.0
pendobj k_pi_16

section '.text' executable align 16

; static int va_load_k(gpu, dir, fn, *off)
plfunc va_load_k
    push rbx
    push r12
    push r13
    push r14
    push r15
    sub rsp, 520                ; [rsp]=path[512]
    mov rbx, rdi
    mov r12, rcx                ; off*
    mov r8, rdx                 ; fn
    mov rcx, rsi                ; dir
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
    mov r13, rax                ; FILE*
    mov rdi, r13
    xor esi, esi
    mov edx, 2                  ; SEEK_END
    call PLT.fseek
    mov rdi, r13
    call PLT.ftell
    mov r14, rax                ; sz
    mov rdi, r13
    xor esi, esi
    xor edx, edx                ; SEEK_SET
    call PLT.fseek
    test r14, r14
    jle .cl_err
    mov rdi, r14
    call PLT.malloc
    test rax, rax
    jz .cl_err
    mov r15, rax                ; buf
    mov rdi, r15
    mov esi, 1
    mov rdx, r14
    mov rcx, r13
    call PLT.fread
    cmp rax, r14
    jne .fr_err
    mov rdi, rbx
    mov rsi, r15
    mov rdx, r14
    mov rcx, r12
    call PLT.fermi_load_code
    mov ebx, eax
    jmp .clean
.fr_err:
    mov ebx, -1
.clean:
    mov rdi, r15
    call PLT.free
    mov rdi, r13
    call PLT.fclose
    mov eax, ebx
    jmp .ret
.cl_err:
    mov rdi, r13
    call PLT.fclose
.err:
    mov eax, -1
.ret:
    add rsp, 520
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    pret
pendfunc va_load_k

plfunc va_qProfiles
    mov dword [rsi], VAProfileNone
    mov dword [rsi + 4], VAProfileMPEG2Main
    mov dword [rsi + 8], VAProfileH264Main
    mov dword [rsi + 12], VAProfileH264High
    mov dword [rsi + 16], VAProfileVP8
    mov dword [rdx], 5
    xor eax, eax
    pret
pendfunc va_qProfiles


include 'libva_fermi_drv_s2.inc'
