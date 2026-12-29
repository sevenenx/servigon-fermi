; libfermi_prime_p2.inc - fermi_prime_init/fini/present_tiled/present/async

pfunc fermi_prime_init
    push rbx
    push r12
    push r13
    push r14
    push r15
    sub rsp, 568                ; [rsp]=path(512B), [rsp+512]=bs(40B)
    test rdi, rdi
    jz .e1
    test rsi, rsi
    jz .e1
    mov rbx, rdi                ; ctx
    mov r12, rsi                ; pm
    mov r13d, edx               ; rt_w
    mov r14d, ecx               ; w
    mov r15d, r8d               ; h
    mov [rsp + 560], r9         ; scale2x
    call init_lut565
    mov rdi, r12
    xor eax, eax
    mov ecx, SZ_FPRIME / 8
    rep stosq
    mov dword [r12 + OFF_PM_GTT + GTT_FD], -1
    mov dword [r12 + OFF_PM_GTT + SZ_FERMI_GTT + GTT_FD], -1
    mov [r12 + OFF_PM_RTW], r13d
    mov [r12 + OFF_PM_W], r14d
    mov [r12 + OFF_PM_H], r15d
    mov r9, [rsp + 560]
    mov [r12 + OFF_PM_S2X], r9d
    mov r14, [rbp + 16]         ; shader_dir
    test r14, r14
    jnz .chk_br
    lea r14, [k_def_sdir]
.chk_br:
    mov rdi, rbx
    lea rsi, [rsp + 512]
    call PLT.fermi_bridge_stat
    test eax, eax
    jnz .fb_565
    cmp dword [rsp + 512 + BR_ACTIVE], 0
    je .fb_565
    mov eax, r13d
    imul eax, r15d
    test eax, 3
    jnz .fb_565
    shl rax, 2                  ; gsz = rt_w * h * 4
    mov [rsp + 552], rax
    mov rdi, rbx
    mov rsi, rax
    lea rdx, [r12 + OFF_PM_GTT]
    call PLT.fermi_gtt_alloc
    mov rsi, [rsp + 552]
    test eax, eax
    jnz .gtt_fail
    mov rdi, rbx
    lea rdx, [r12 + OFF_PM_GTT + SZ_FERMI_GTT]
    call PLT.fermi_gtt_alloc
    test eax, eax
    jnz .gtt_fail
    mov dword [r12 + OFF_PM_TGTT], 1
    mov dword [r12 + OFF_PM_S2X], 0
    mov dword [r12 + OFF_PM_RDY], 1
    xor eax, eax
    jmp .ret
.gtt_fail:
    mov rdi, rbx
    lea rsi, [r12 + OFF_PM_GTT]
    call PLT.fermi_gtt_free
    mov rdi, rbx
    lea rsi, [r12 + OFF_PM_GTT + SZ_FERMI_GTT]
    call PLT.fermi_gtt_free
.fb_565:
    mov rdi, rsp
    mov esi, 512
    lea rdx, [k_fmt_1x1]
    mov rcx, r14
    xor eax, eax
    call PLT.snprintf
    mov rdi, rbx
    mov rsi, rsp
    lea rdx, [r12 + OFF_PM_C1]
    call PLT.fermi_load_kernel_file
    test eax, eax
    jnz .e2
    cmp dword [r12 + OFF_PM_S2X], 0
    je .sz1
    mov rdi, rsp
    mov esi, 512
    lea rdx, [k_fmt_2x2]
    mov rcx, r14
    xor eax, eax
    call PLT.snprintf
    mov rdi, rbx
    mov rsi, rsp
    lea rdx, [r12 + OFF_PM_C2]
    call PLT.fermi_load_kernel_file
    test eax, eax
    jnz .e3
    mov eax, r13d
    shr eax, 1
    mov ecx, r15d
    shr ecx, 1
    imul rax, rcx
    shl rax, 1
    jmp .al565
.sz1:
    mov eax, r13d
    imul rax, r15
    shl rax, 1
.al565:
    mov r14, rax                ; bsz
    mov rdi, rbx
    mov rsi, r14
    mov edx, 4096
    xor ecx, ecx
    call PLT.fermi_alloc
    mov [r12 + OFF_PM_PKVA], rax
    mov rdi, rbx
    mov rsi, r14
    mov edx, 4096
    xor ecx, ecx
    call PLT.fermi_alloc
    mov [r12 + OFF_PM_PKVA + 8], rax
    mov rdi, r14
    call PLT.malloc
    mov [r12 + OFF_PM_TMP], rax
    cmp qword [r12 + OFF_PM_PKVA], 0
    je .e4
    cmp qword [r12 + OFF_PM_PKVA + 8], 0
    je .e4
    test rax, rax
    jz .e4
    mov dword [r12 + OFF_PM_RDY], 1
    xor eax, eax
    jmp .ret
.e4:
    mov rdi, rbx
    mov rsi, r12
    call fermi_prime_fini
    mov eax, -4
    jmp .ret
.e3: mov eax, -3
    jmp .ret
.e2: mov eax, -2
    jmp .ret
.e1: mov eax, -1
.ret:
    add rsp, 568
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    pret
pendfunc fermi_prime_init

pfunc fermi_prime_fini
    push rbx
    push r12
    test rsi, rsi
    jz .r
    mov rbx, rdi
    mov r12, rsi
    cmp qword [r12 + OFF_PM_GTT + GTT_CPU], 0
    jne .fg0
    cmp qword [r12 + OFF_PM_GTT + GTT_VA], 0
    je .c1
.fg0:
    mov rdi, rbx
    lea rsi, [r12 + OFF_PM_GTT]
    call PLT.fermi_gtt_free
.c1:
    cmp qword [r12 + OFF_PM_GTT + SZ_FERMI_GTT + GTT_CPU], 0
    jne .fg1
    cmp qword [r12 + OFF_PM_GTT + SZ_FERMI_GTT + GTT_VA], 0
    je .fp0
.fg1:
    mov rdi, rbx
    lea rsi, [r12 + OFF_PM_GTT + SZ_FERMI_GTT]
    call PLT.fermi_gtt_free

include 'libfermi_prime_p2_s2.inc'
include 'libfermi_prime_p2_s3.inc'
include 'libfermi_prime_p2_s4.inc'
