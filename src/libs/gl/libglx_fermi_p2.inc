; =============================================================================
; libglx_fermi_p2.inc - _init_target (Part 1: 3D Engine & FFP Shader JIT)
; =============================================================================

; static int _init_target(fglx_ctx_t *c, Display *dpy, Window win)
plfunc _init_target
    push rbx
    push r12
    push r13
    push r14
    push r15
    sub rsp, 216                ; [0..31]=args, [32..167]=wa, [176]=rt_w, [184]=vp, [192]=fp
    mov rbx, rdi
    mov r12, rsi
    mov r13, rdx
    mov r14d, 300               ; w
    mov r15d, 300               ; h
    test r12, r12
    jz .calc_rtw
    test r13, r13
    jz .calc_rtw
    mov rdi, r12
    mov rsi, r13
    lea rdx, [rsp + 32]
    call PLT.XGetWindowAttributes
    test eax, eax
    jz .calc_rtw
    mov ecx, [rsp + 32 + XWA_WIDTH]
    mov edx, [rsp + 32 + XWA_HEIGHT]
    test ecx, ecx
    jle .calc_rtw
    test edx, edx
    jle .calc_rtw
    mov r14d, ecx
    mov r15d, edx
.calc_rtw:
    lea eax, [r14d + 15]
    and eax, -16
    mov [rsp + 176], eax        ; rt_w
    cmp dword [rbx + CTX_ST3D_RDY], 0
    je .reinit3d
    cmp [rbx + CTX_WIN_W], r14d
    jne .reinit3d
    cmp [rbx + CTX_WIN_H], r15d
    je .chk_ffp
.reinit3d:
    mov rdi, [rbx + CTX_GPU]
    lea rsi, [rbx + CTX_ST3D]
    mov edx, [rsp + 176]
    mov ecx, r15d
    lea r8, [rbx + CTX_SDIR]
    call PLT.fermi_3d_init
    test eax, eax
    jnz .fail
    mov rdi, [rbx + CTX_GPU]
    lea rsi, [rbx + CTX_ST3D]
    mov edx, 32
    mov ecx, 32
    lea r8, [k_glx_white32]
    mov r9d, 1
    lea rax, [rbx + CTX_DEF_TEX]
    mov [rsp], rax
    call PLT.fermi_3d_upload_tex
    mov eax, [rsp + 176]
    mov [rbx + CTX_WIN_W], r14d
    mov [rbx + CTX_WIN_H], r15d
    mov [rbx + CTX_RT_W], eax
    mov dword [rbx + CTX_ST3D_RDY], 1
    mov rdi, [rbx + CTX_RAW_BUF]
    call PLT.free
    mov eax, [rsp + 176]
    imul rax, r15
    shl rax, 2
    mov rdi, rax
    call PLT.malloc
    mov [rbx + CTX_RAW_BUF], rax
    mov rdi, [rbx + CTX_GPU]
    lea rsi, [rbx + CTX_PRIME]
    call PLT.fermi_prime_fini
    mov rdi, [rbx + CTX_GPU]
    lea rsi, [rbx + CTX_PRIME]
    mov edx, [rsp + 176]
    mov ecx, r14d
    mov r8d, r15d
    xor r9d, r9d
    lea rax, [rbx + CTX_SDIR]
    mov [rsp], rax
    call PLT.fermi_prime_init
.chk_ffp:
    cmp dword [rbx + CTX_FFP_VPO], 0
    jne .chk_xshm
    mov edi, 1
    mov esi, SZ_FSC_PROG
    call PLT.calloc
    mov [rsp + 184], rax        ; vp
    mov edi, 1
    mov esi, SZ_FSC_PROG
    call PLT.calloc
    mov [rsp + 192], rax        ; fp
    mov rcx, [rsp + 184]
    test rcx, rcx
    jz .ffp_err
    test rax, rax
    jz .ffp_err
    lea rdi, [k_ffp_vs]
    mov esi, FSC_STAGE_VP
    xor edx, edx
    call PLT.fsc_compile_glsl
    test eax, eax
    jnz .ffp_err
    lea rdi, [k_ffp_fs]
    mov esi, FSC_STAGE_FP
    mov rdx, [rsp + 184]
    mov rcx, [rsp + 192]
    call PLT.fsc_compile_glsl
    test eax, eax
    jnz .ffp_err
    mov rax, [rsp + 184]
    mov rdi, [rbx + CTX_GPU]
    mov rsi, rax
    mov rdx, [rax + FP_BYTES]
    lea rcx, [rbx + CTX_FFP_VPO]
    call PLT.fermi_load_code
    mov rax, [rsp + 192]
    mov rdi, [rbx + CTX_GPU]
    mov rsi, rax
    mov rdx, [rax + FP_BYTES]
    lea rcx, [rbx + CTX_FFP_FPO]
    call PLT.fermi_load_code
    mov rax, [rsp + 184]
    mov edx, [rax + FP_GPR]
    mov [rbx + CTX_FFP_VPG], edx
    mov rax, [rsp + 192]
    mov edx, [rax + FP_GPR]
    mov [rbx + CTX_FFP_FPG], edx
    mov rdi, [rsp + 184]
    call PLT.free
    mov rdi, [rsp + 192]
    call PLT.free
    jmp .chk_xshm
.ffp_err:
    mov rdi, [rsp + 184]
    call PLT.free
    mov rdi, [rsp + 192]
    call PLT.free
.fail:
    mov eax, -1
    jmp .out

include 'libglx_fermi_p2b.inc'
