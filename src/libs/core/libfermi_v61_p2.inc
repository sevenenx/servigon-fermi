; =============================================================================
; libfermi_v61_p2.inc - Builtin Kernel Loader, Async Launch & Batched Compute
; =============================================================================

; int fermi_load_builtin_kernel(ctx, const char *name, uint32_t *code_off)
pfunc fermi_load_builtin_kernel
    push rbx
    push r12
    push r13
    push r14
    push r15
    sub rsp, 568                ; 5 pushes(40B)+568=608 (16B aligned!): [0]=path(512B), [512]=Dl_info(32B)
    test rdi, rdi
    jz .einval
    test rsi, rsi
    jz .einval
    test rdx, rdx
    jz .einval
    mov rbx, rdi                ; ctx
    mov r12, rsi                ; name
    mov r13, rdx                ; code_off*
    mov rdi, r12
    lea rsi, [k_dotdot]
    call PLT.strstr
    test rax, rax
    jnz .einval
    ; Suffix = "" if name already contains ".bin", else ".bin"
    mov rdi, r12
    lea rsi, [k_bin_ext]
    call PLT.strstr
    lea r14, [k_bin_ext]
    lea r15, [k_empty]
    test rax, rax
    cmovnz r14, r15             ; r14 = suffix
    ; 1. Try $FERMI_SHADER_DIR/<name><suf>
    lea rdi, [k_env_sdir]
    call PLT.getenv
    test rax, rax
    jz .try_dladdr
    mov rcx, rax
    mov rdi, rsp
    mov esi, 512
    lea rdx, [k_fmt_p2]
    mov r8, r12
    mov r9, r14
    xor eax, eax
    call PLT.snprintf
    mov rdi, rsp
    mov esi, 4                  ; R_OK
    call PLT.access
    test eax, eax
    jz .load_it
.try_dladdr:
    ; 2. Try <dir_of_libfermi.so>/<name><suf> via dladdr(&fermi_abi_version)
    lea rdi, [fermi_abi_version]
    lea rsi, [rsp + 512]
    call PLT.dladdr
    test eax, eax
    jz .try_home
    mov r15, [rsp + 512]        ; dli_fname
    test r15, r15
    jz .try_home
    mov rdi, r15
    mov esi, '/'
    call PLT.strrchr
    test rax, rax
    jz .try_home
    sub rax, r15                ; dir_len
    mov ecx, eax
    sub rsp, 16                 ; 7th arg (r14=suf) on stack, keep 16B aligned!
    mov [rsp], r14
    lea rdi, [rsp + 16]
    mov esi, 512
    lea rdx, [k_fmt_dir]
    mov r8, r15
    mov r9, r12
    xor eax, eax
    call PLT.snprintf
    add rsp, 16
    mov rdi, rsp
    mov esi, 4
    call PLT.access
    test eax, eax
    jz .load_it
.try_home:
    ; 3. Try $HOME/.local/share/servigon-fermi/current/dist/<name><suf>
    lea rdi, [k_env_home]
    call PLT.getenv
    test rax, rax
    jz .enoent
    mov rcx, rax
    mov rdi, rsp
    mov esi, 512
    lea rdx, [k_fmt_cur]
    mov r8, r12
    mov r9, r14
    xor eax, eax
    call PLT.snprintf
    mov rdi, rsp
    mov esi, 4
    call PLT.access
    test eax, eax
    jnz .enoent
.load_it:
    mov rdi, rbx
    mov rsi, rsp
    mov rdx, r13
    call PLT.fermi_load_kernel_file
    jmp .ret
.enoent:
    mov eax, -2                 ; -ENOENT
    jmp .ret
.einval:
    mov eax, -EINVAL
.ret:
    add rsp, 568
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    pret
pendfunc fermi_load_builtin_kernel

; int fermi_launch_async(ctx, off, gx, gy, gz, bx, by, bz, gpr, sh, cb0, cb_sz)
pfunc fermi_launch_async
    sub rsp, 64                 ; 0 pushes + 64 = 16B aligned! pass 8 stack args to fermi_launch
    mov rax, [rbp + 16]
    mov [rsp + 0], rax          ; by
    mov rax, [rbp + 24]
    mov [rsp + 8], rax          ; bz
    mov rax, [rbp + 32]
    mov [rsp + 16], rax         ; gpr
    mov rax, [rbp + 40]
    mov [rsp + 24], rax         ; shared
    mov rax, [rbp + 48]
    mov [rsp + 32], rax         ; cb0
    mov rax, [rbp + 56]
    mov [rsp + 40], rax         ; cb0_bytes
    mov qword [rsp + 48], 1     ; async_flag = 1
    mov qword [rsp + 56], 0     ; gpu_ns = NULL
    call PLT.fermi_launch
    add rsp, 64
    pret
pendfunc fermi_launch_async
