; =============================================================================
; vk_fermi_cmd_p5.inc - Command Buffer Executor (Part 1a: Setup..Dispatch)
; =============================================================================

plfunc vk_exec_cb
    push rbx
    push r12
    push r13
    push r14
    push r15
    sub rsp, EC_FRAME_SZ
    mov rbx, rdi                ; dev
    mov r12, rsi                ; cb
    lea rdi, [rsp + EC_PIPE]
    xor eax, eax
    mov ecx, 53                 ; zero 0x0060..0x0207 (424B incl. EC_HEAP)
    rep stosq
    mov edi, 1
    mov esi, SZ_EC_HEAP
    call PLT.calloc
    test rax, rax
    jz .err
    mov [rsp + EC_HEAP], rax
    mov dword [rsp + EC_DFLAGS], 13
    mov dword [rsp + EC_DCMP], 0x201
    mov dword [rsp + EC_CLR4 + 12], 0x3F800000
    xor r14d, r14d              ; i = 0
.lp:
    cmp r14d, [r12 + VKCB_NCMDS]
    jae .ok
    imul rax, r14, SZ_VKR
    lea r13, [r12 + VKCB_CMDS + rax] ; c = &cb->cmds[i]
    mov eax, [r13 + VKR_OP]
    cmp eax, VK_OP_BIND_PIPE
    jne .c_ds
    mov rcx, [r13 + VKR_PTR0]
    mov [rsp + EC_PIPE], rcx
    test rcx, rcx
    jz .nx
    cmp dword [rcx + VKP_IS_COMP], 0
    jne .nx
    mov edx, [rcx + VKP_FLAGS]
    mov [rsp + EC_DFLAGS], edx
    mov edx, [rcx + VKP_DFUNC]
    mov [rsp + EC_DCMP], edx
    jmp .nx
.c_ds:
    cmp eax, VK_OP_BIND_DS
    jne .c_pc
    mov rcx, [r13 + VKR_PTR0]
    mov [rsp + EC_DS], rcx
    jmp .nx
.c_pc:
    cmp eax, VK_OP_PUSH_CONST
    jne .c_cull
    mov ecx, [r13 + VKR_U0]
    lea rdi, [rsp + EC_PCONST + rcx]
    lea rsi, [r13 + VKR_DATA]
    mov edx, [r13 + VKR_U1]
    call PLT.memcpy
    jmp .nx
.c_cull:
    cmp eax, VK_OP_SET_CULL
    jne .c_dt
    cmp dword [r13 + VKR_U0], 0
    je .cull0
    or dword [rsp + EC_DFLAGS], 1
    jmp .sadv
.cull0:
    and dword [rsp + EC_DFLAGS], -2
.sadv:
    mov dword [rsp + EC_USE_ADV], 1
    jmp .nx
.c_dt:
    cmp eax, VK_OP_SET_DEPTH_TEST
    jne .c_dw
    cmp dword [r13 + VKR_U0], 0
    je .dt0
    or dword [rsp + EC_DFLAGS], 4
    jmp .sadv
.dt0:
    and dword [rsp + EC_DFLAGS], -5
    jmp .sadv
.c_dw:
    cmp eax, VK_OP_SET_DEPTH_WRITE
    jne .c_do
    cmp dword [r13 + VKR_U0], 0
    je .dw0
    or dword [rsp + EC_DFLAGS], 8
    jmp .sadv
.dw0:
    and dword [rsp + EC_DFLAGS], -9
    jmp .sadv
.c_do:
    cmp eax, VK_OP_SET_DEPTH_OP
    jne .c_disp
    mov ecx, [r13 + VKR_U0]
    and ecx, 7
    add ecx, 0x200
    mov [rsp + EC_DCMP], ecx
    jmp .sadv
.c_disp:
    cmp eax, VK_OP_DISPATCH
    je .do_disp
    cmp eax, VK_OP_DISPATCH_IND
    jne .c_rqp
.do_disp:
    mov r15, [rsp + EC_PIPE]
    test r15, r15
    jz .nx
    cmp dword [r15 + VKP_IS_COMP], 0
    je .nx
    cmp qword [rsp + EC_DS], 0
    je .nx
    mov ecx, [r13 + VKR_U0]
    mov [rsp + EC_G0], ecx
    mov ecx, [r13 + VKR_U1]
    mov [rsp + EC_G0 + 4], ecx
    mov ecx, [r13 + VKR_U2]
    mov [rsp + EC_G0 + 8], ecx
    cmp eax, VK_OP_DISPATCH_IND
    jne .disp_cb
    mov rdi, [rbx + VKD_GPU]
    mov rsi, [r13 + VKR_PTR0]
    lea rdx, [rsp + EC_G0]
    mov ecx, 12
    call PLT.fermi_read
.disp_cb:
    lea rdi, [rsp + EC_CB0]
    xor eax, eax
    mov ecx, 12                 ; 96B
    rep stosq
    mov rsi, [rsp + EC_DS]      ; ds->buf_va[0..3]
    lea rdi, [rsp + EC_CB0]
    mov ecx, 4
    rep movsq
    mov eax, [rsp + EC_G0]
    imul eax, [r15 + VKP_LX]
    mov [rsp + EC_CB0 + 0x20], eax
    lea rdi, [rsp + EC_CB0 + 0x24]
    lea rsi, [rsp + EC_PCONST]
    mov ecx, 7
    rep movsd
    mov eax, [r15 + VKP_LY]
    mov [rsp + 0], rax
    mov eax, [r15 + VKP_LZ]
    mov [rsp + 8], rax
    mov eax, [r15 + VKP_GPR]
    mov [rsp + 16], rax
    mov qword [rsp + 24], 256
    lea rax, [rsp + EC_CB0]
    mov [rsp + 32], rax
    mov qword [rsp + 40], 64
    mov qword [rsp + 48], 1
    mov qword [rsp + 56], 0
    mov rdi, [rbx + VKD_GPU]
    mov esi, [r15 + VKP_CODE_OFF]
    mov edx, [rsp + EC_G0]
    mov ecx, [rsp + EC_G0 + 4]
    mov r10d, 1
    test ecx, ecx
    cmovz ecx, r10d
    mov r8d, [rsp + EC_G0 + 8]
    test r8d, r8d
    cmovz r8d, r10d
    mov r9d, [r15 + VKP_LX]
    call PLT.fermi_launch
    test eax, eax
    jnz .err
    mov dword [rbx + VKD_GPU_DIRTY], 1
    jmp .nx

include 'vk_fermi_cmd_p5b.inc'
