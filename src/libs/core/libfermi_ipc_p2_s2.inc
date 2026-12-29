pfunc fermi_open
    push rbx
    push r12
    push r13
    sub rsp, 248                ; [0]=sockaddr_un(110B), [120]=xdg_path(120B)
    mov rbx, rdi
    xor r13d, r13d              ; tried_fallback = 0
    ; v6.0 Direct Full Ring-0 priority (/dev/fermi0 or /dev/dri/renderD*)
    ; Skips Ring-0 only when an explicit Unix socket path or FERMI_SOCK is set!
    test rbx, rbx
    jnz .try_r0_arg
    lea rdi, [k_env_sock]
    call PLT.getenv
    test rax, rax
    jz .try_r0_auto
    cmp byte [rax], 0
    je .try_r0_auto
    mov rbx, rax
    jmp .try_r0_arg
.try_r0_auto:
    xor edi, edi
    call PLT.fermi_r0_try_open
    test rax, rax
    jnz .ret
    jmp .try_xdg
.try_r0_arg:
    mov rdi, rbx
    call PLT.fermi_r0_try_open
    test rax, rax
    jnz .ret
    jmp .mk
.try_xdg:
    lea rdi, [k_env_xdg]
    call PLT.getenv
    test rax, rax
    jz .use_def
    cmp byte [rax], 0
    je .use_def
    lea rdi, [rsp + 120]
    mov esi, 107
    lea rdx, [k_fmt_xdg]
    mov rcx, rax
    xor eax, eax
    call PLT.snprintf
    lea rbx, [rsp + 120]
    mov r13d, 1                 ; allow fallback to /tmp/fermi_drv.sock
    jmp .mk
.use_def:
    lea rbx, [k_def_sock]
.mk:
    mov edi, 1                  ; AF_UNIX
    mov esi, 1                  ; SOCK_STREAM
    xor edx, edx
    call PLT.socket
    test eax, eax
    js .null
    mov r12d, eax               ; fd
    mov rdi, rsp
    xor eax, eax
    mov ecx, 14
    rep stosq
    mov word [rsp], 1           ; AF_UNIX
    lea rdi, [rsp + 2]
    mov rsi, rbx
    mov edx, 107
    call PLT.strncpy
    mov edi, r12d
    mov rsi, rsp
    mov edx, 110
    call PLT.connect
    test eax, eax
    jns .conn_ok
    mov edi, r12d
    call PLT.close
    test r13d, r13d
    jz .r0_fallback
    xor r13d, r13d
    lea rbx, [k_def_sock]
    jmp .mk
.r0_fallback:
    ; Zero-daemon v6.0: if no mock/legacy daemon socket listens, auto-open Ring-0!
    xor edi, edi
    call PLT.fermi_r0_try_open
    jmp .ret
.conn_ok:
    mov edi, 1
    mov esi, SZ_FCTX
    call PLT.calloc
    test rax, rax
    jz .cl_null
    mov [rax + OFF_FC_FD], r12d
    mov rbx, rax
    mov rdi, rbx
    call PLT.fermi_shm_attach
    mov rax, rbx
    jmp .ret
.cl_null:
    mov edi, r12d
    call PLT.close
.null:
    xor eax, eax
.ret:
    add rsp, 248
    pop r13
    pop r12
    pop rbx
    pret
pendfunc fermi_open

pfunc fermi_close
    push rbx
    sub rsp, 8
    test rdi, rdi
    jz .r
    mov rbx, rdi
    cmp qword [rbx + OFF_FC_TXLEN], 0
    jne .ds
    cmp dword [rbx + OFF_FC_ASYNC], 0
    je .fs
.ds:
    mov rdi, rbx
    xor esi, esi
    xor edx, edx
    call fermi_sync
.fs:
    cmp dword [rbx + OFF_FC_GTT_OK], 1
    jne .fs_bar1
    mov dword [rbx + OFF_FC_GTT_OK], 0
    mov rdi, rbx
    lea rsi, [rbx + OFF_FC_GTT_ST]
    call PLT.fermi_gtt_free
.fs_bar1:
    mov rsi, [rbx + OFF_FC_STAGE]
    test rsi, rsi
    jz .det_shm
    mov rdi, rbx
    call PLT.fermi_free
.det_shm:
    mov rdi, rbx
    call PLT.fermi_shm_detach
.cf:
    mov edi, [rbx + OFF_FC_FD]
    test edi, edi
    js .fr
    call PLT.close
.fr:
    mov rdi, rbx
    call PLT.free
.r: add rsp, 8
    pop rbx
    pret
pendfunc fermi_close
