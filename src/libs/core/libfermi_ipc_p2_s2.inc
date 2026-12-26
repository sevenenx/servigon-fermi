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
    js .cl_null
    mov edi, 1
    mov esi, SZ_FCTX
    call PLT.calloc
    test rax, rax
    jz .cl_null
    mov [rax + OFF_FC_FD], r12d
    jmp .ret
.cl_null:
    mov edi, r12d
    call PLT.close
.null:
    xor eax, eax
.ret:
    add rsp, 120
    pop r12
    pop rbx
    pret
pendfunc fermi_open

pfunc fermi_close
    push rbx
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
    mov rsi, [rbx + OFF_FC_STAGE]
    test rsi, rsi
    jz .cf
    mov rdi, rbx
    call PLT.fermi_free
.cf:
    mov edi, [rbx + OFF_FC_FD]
    test edi, edi
    js .fr
    call PLT.close
.fr:
    mov rdi, rbx
    call PLT.free
.r: pop rbx
    pret
pendfunc fermi_close
