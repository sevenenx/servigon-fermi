; =============================================================================
; libfermi_ring0_p4.inc - Direct Ring-0 CODE_ALLOC, 0x90C0 Launch & 0x9039 DMA
; Runs Vulkan, OpenGL 4.5, WebGL 2, CUDA, VA-API & VDPAU with ZERO fermi-daemon!
; =============================================================================

; static int r0_submit_pb(rbx=ctx, rsi=pb_ptr, edx=dwords, ecx=async, r8=rep_or_0)
plfunc r0_submit_pb
    push rbx
    push r12
    push r13
    sub rsp, 72                 ; [rsp]=fermi_submit_req(56B)
    mov r12, r8
    mov r13d, ecx               ; async flag (0 or 1)
    test r13d, r13d
    jz .do_sub
    cmp dword [rbx + OFF_FC_ASYNC], 5 ; auto-sync every 6th async op to keep 8-slot PB ring 100% hazard-free!
    jb .do_sub
    xor r13d, r13d
.do_sub:
    mov [rsp + 0], rsi
    mov [rsp + 8], edx
    mov [rsp + 12], r13d
    mov dword [rsp + 16], 2000
    mov dword [rsp + 20], 0
    mov qword [rsp + 24], 0
    mov qword [rsp + 32], 0
    mov qword [rsp + 40], 0
    mov qword [rsp + 48], 0
    mov rdi, rbx
    mov esi, R0_IOC_SUBMIT
    mov edx, R0_DRM_SUBMIT
    mov rcx, rsp
    call r0_ioctl_cmd
    test eax, eax
    jnz .ret
    mov rcx, [rsp + 24]
    mov [rbx + OFF_FC_R0FNC], rcx
    test r13d, r13d
    jz .clr_a
    inc dword [rbx + OFF_FC_ASYNC]
    jmp .rep
.clr_a:
    mov dword [rbx + OFF_FC_ASYNC], 0
.rep:
    test r12, r12
    jz .ret
    mov rcx, [rsp + 32]
    mov [r12 + REP_Q0], rcx
.ret:
    add rsp, 72
    pop r13
    pop r12
    pop rbx
    pret
pendfunc r0_submit_pb

; static int r0_op_code_alloc(rbx=ctx, r13=args, r14=payload, r15=rep)
plfunc r0_op_code_alloc
    push rbx
    push r12
    push r13
    sub rsp, 8
    mov ecx, [r13 + 0]          ; bytes
    test ecx, ecx
    jz .ei
    cmp ecx, 0x40000
    ja .ei
    mov r12d, ecx               ; save exact bytes
    lea eax, [ecx + 255]
    and eax, -256               ; 256B aligned slot in 256 KiB FD_VA_CODE arena
    mov edx, [g_r0_code_off]
    lea r8d, [edx + eax]
    cmp r8d, 0x40000
    jbe .fit
    xor edx, edx
    mov r8d, eax
.fit:
    mov [g_r0_code_off], r8d
    mov r13d, edx               ; assigned code_off
    mov rdi, rbx
    mov rsi, r14                ; user sass ptr
    lea edx, [0x20100000 + edx] ; FD_VA_CODE + code_off
    mov ecx, r12d               ; bytes
    xor r8d, r8d                ; dir = 0 (H2D)
    xor r9d, r9d
    call fermi_v60_userptr_dma
    test eax, eax
    jnz .ret
    test r15, r15
    jz .ret
    mov [r15 + REP_AUX], r13d
    jmp .ret
.ei:
    mov eax, -EINVAL
.ret:
    add rsp, 8
    pop r13
    pop r12
    pop rbx
    pret
pendfunc r0_op_code_alloc

; static int r0_op_dma_copy(rbx=ctx, r12d=op, r13=args, r15=rep)
plfunc r0_op_dma_copy
    sub rsp, 80                 ; [rsp]=pb(56B)
    mov eax, [r13 + 0]          ; src_lo
    mov edx, [r13 + 16]         ; src_hi
    mov ecx, [r13 + 4]          ; dst_lo
    mov r8d, [r13 + 20]         ; dst_hi
    mov r9d, [r13 + 8]          ; bytes
    mov r10d, [r13 + 12]        ; lines
    test r10d, r10d
    jnz .ln_ok
    mov r10d, 1
.ln_ok:
    cmp r10d, 1
    jne .emit
    cmp r9d, 65536
    jbe .emit
    test r9d, 65535
    jnz .l512
    mov r10d, r9d
    shr r10d, 16
    mov r9d, 65536
    jmp .emit
.l512:
    mov r10d, r9d
    shr r10d, 9
    mov r9d, 512
.emit:
    mov dword [rsp + 0], 0x2002408E  ; 0x9039 OFFSET_OUT_HIGH/LOW
    mov [rsp + 4], r8d
    mov [rsp + 8], ecx
    mov dword [rsp + 12], 0x200640C3 ; OFFSET_IN..LINE_COUNT
    mov [rsp + 16], edx
    mov [rsp + 20], eax
    mov [rsp + 24], r9d
    mov [rsp + 28], r9d
    mov [rsp + 32], r9d
    mov [rsp + 36], r10d
    mov dword [rsp + 40], 0x200140C0 ; 0x9039 EXEC
    mov dword [rsp + 44], 0x00000110 ; LINEAR_IN | LINEAR_OUT
    mov dword [rsp + 48], 0x20010087 ; 0x90C0 MEM_BARRIER
    mov dword [rsp + 52], 0x00001011
    xor ecx, ecx
    cmp r12d, FIPC_OP_DMA_ASYNC
    jne .go
    test r15, r15
    jnz .go
    mov ecx, 1
.go:
    mov rsi, rsp
    mov edx, 14
    mov r8, r15
    call r0_submit_pb
    add rsp, 80
    pret
pendfunc r0_op_dma_copy
