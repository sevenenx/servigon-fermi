; =============================================================================
; libfermi_ring0_p5.inc - Direct Ring-0 Class 0x90C0 Compute Launcher (v6.0)
; =============================================================================

; static int r0_op_launch(rbx=ctx, r12d=op, r13=args, r14=cb0_ptr, r15=rep)
plfunc r0_op_launch
    sub rsp, 528                ; [rsp]=pb(512B, <=128 dwords)
    mov rdi, rsp
    mov dword [rdi + 0], 0x200408E0  ; CB_SIZE, CB_ADDR_H/L, CB_POS
    mov dword [rdi + 4], 256
    mov dword [rdi + 8], 0
    mov dword [rdi + 12], 0x20140000 ; FD_VA_CB0
    mov dword [rdi + 16], 0
    add rdi, 20
    mov ecx, [r13 + 36]         ; cb_words (0..64)
    test ecx, ecx
    jz .cb_bind
    test r14, r14
    jz .cb_bind
    cmp ecx, 64
    ja .ei
    mov eax, ecx
    shl eax, 16
    or eax, 0x600008E4          ; NONINC(subch=0, NV90C0_CB_DATA, cb_words)
    mov [rdi], eax
    add rdi, 4
    mov rsi, r14
    rep movsd
.cb_bind:
    mov dword [rdi + 0], 0x200105A5  ; CB_BIND = 1
    mov dword [rdi + 4], 1
    mov dword [rdi + 8], 0x20020582  ; CODE_ADDR = 0x20100000
    mov dword [rdi + 12], 0
    mov dword [rdi + 16], 0x20100000
    mov dword [rdi + 20], 0x200105A6 ; FLUSH_ALL = 0x1111
    mov dword [rdi + 24], 0x1111
    mov dword [rdi + 28], 0x20030081 ; LOCAL_POS/NEG/CSTACK = 0
    mov dword [rdi + 32], 0
    mov dword [rdi + 36], 0
    mov dword [rdi + 40], 0
    mov dword [rdi + 44], 0x20030093 ; SHARED_SIZE, THREADS, BARRIER
    mov eax, [r13 + 32]
    mov [rdi + 48], eax
    xor ecx, ecx
    test eax, eax
    setnz cl
    mov eax, [r13 + 16]
    imul eax, [r13 + 20]
    imul eax, [r13 + 24]
    mov [rdi + 52], eax
    mov [rdi + 56], ecx
    mov dword [rdi + 60], 0x200100B0 ; CP_GPR_ALLOC
    mov eax, [r13 + 28]
    mov [rdi + 64], eax
    mov dword [rdi + 68], 0x200101E0 ; GRIDID = 1
    mov dword [rdi + 72], 1
    mov dword [rdi + 76], 0x200100DB ; UNK036C = 0
    mov dword [rdi + 80], 0
    mov dword [rdi + 84], 0x200300EB ; BLOCKDIM_YX, BLOCKDIM_Z, CP_START_ID
    mov eax, [r13 + 20]
    shl eax, 16
    or eax, [r13 + 16]
    mov [rdi + 88], eax
    mov eax, [r13 + 24]
    mov [rdi + 92], eax
    mov eax, [r13 + 0]          ; code_off
    mov [rdi + 96], eax
    mov dword [rdi + 100], 0x2002008E ; GRIDDIM_YX, GRIDDIM_Z
    mov eax, [r13 + 8]
    shl eax, 16
    or eax, [r13 + 4]
    mov [rdi + 104], eax
    mov eax, [r13 + 12]
    mov [rdi + 108], eax
    mov dword [rdi + 112], 0x200100A7 ; COMPUTE_BEGIN = 0
    mov dword [rdi + 116], 0
    mov dword [rdi + 120], 0x20010282 ; UNK0A08 = 0
    mov dword [rdi + 124], 0
    mov dword [rdi + 128], 0x200100DA ; LAUNCH = 0x1000
    mov dword [rdi + 132], 0x1000
    mov dword [rdi + 136], 0x20010281 ; COMPUTE_END = 0
    mov dword [rdi + 140], 0
    mov dword [rdi + 144], 0x200100D8 ; UNK0360 = 1
    mov dword [rdi + 148], 1
    mov dword [rdi + 152], 0x20010087 ; MEM_BARRIER = 0x1011
    mov dword [rdi + 156], 0x1011
    add rdi, 160
    sub rdi, rsp
    shr edi, 2
    mov edx, edi
    xor ecx, ecx
    cmp r12d, FIPC_OP_LAUNCH_ASYNC
    jne .go
    test r15, r15
    jnz .go
    mov ecx, 1
.go:
    mov rsi, rsp
    mov r8, r15
    call r0_submit_pb
    jmp .ret
.ei:
    mov eax, -EINVAL
.ret:
    add rsp, 528
    pret
pendfunc r0_op_launch
