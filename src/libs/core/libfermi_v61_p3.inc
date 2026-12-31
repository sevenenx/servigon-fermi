; =============================================================================
; libfermi_v61_p3.inc - Batched Multi-Launch Ring-0 Compute Engine (v6.1)
; Packs up to 24 back-to-back 0x90C0 launches into ONE Ring-0 PB + ONE fence!
; =============================================================================

; int fermi_launch_batch(ctx, const fermi_launch_desc_t *ops, uint32_t count, uint64_t *gpu_ns)
pfunc fermi_launch_batch
    push rbx
    push r12
    push r13
    push r14
    push r15
    sub rsp, 40                 ; 5 pushes(40B)+40=80 (16B aligned!): [0]=tot_ns, [8]=out*, [16]=chunk_ns, [24]=cnt, [28]=idx
    test rdi, rdi
    jz .einval
    test rsi, rsi
    jz .einval
    test edx, edx
    jz .ok0
    mov rbx, rdi                ; ctx
    mov r12, rsi                ; ops
    mov [rsp + 24], edx         ; count
    mov [rsp + 8], rcx          ; total_gpu_ns_out
    mov qword [rsp + 0], 0
    mov dword [rsp + 28], 0
.batch_outer:
    mov eax, [rsp + 28]
    cmp eax, [rsp + 24]
    jae .done
    lea r13, [rbx + OFF_FC_PB]  ; pb_cur inside ctx->pb (14400B = 3600 dwords)
    xor r14d, r14d              ; dwords in current batch
    xor r15d, r15d              ; ops in current chunk (cap 24 for watchdog safety)
.pack_op:
    mov eax, [rsp + 28]
    cmp eax, [rsp + 24]
    jae .flush_chunk
    cmp r15d, 24
    jae .flush_chunk
    shl rax, 6                  ; sizeof(fermi_launch_desc_t) == 64
    lea r8, [r12 + rax]         ; op*
    mov ecx, [r8 + 36]          ; cb0_bytes
    test cl, 3
    jnz .einval
    cmp ecx, 256
    ja .einval
    shr ecx, 2                  ; cb_words
    lea edx, [r14d + ecx + 48]
    cmp edx, 3500
    ja .flush_chunk
    mov rdi, r13
    mov dword [rdi + 0], 0x200408E0  ; CB_SIZE/ADDR/POS
    mov dword [rdi + 4], 256
    mov dword [rdi + 8], 0
    mov dword [rdi + 12], 0x20140000
    mov dword [rdi + 16], 0
    add rdi, 20
    test ecx, ecx
    jz .b_bind
    mov rsi, [r8 + 40]          ; op->cb0
    test rsi, rsi
    jz .b_bind
    mov eax, ecx
    shl eax, 16
    or eax, 0x600008E4
    mov [rdi], eax
    add rdi, 4
    rep movsd
.b_bind:
    mov dword [rdi + 0], 0x200105A5  ; CB_BIND=1
    mov dword [rdi + 4], 1
    mov dword [rdi + 8], 0x20020582  ; CODE_ADDR=0x20100000
    mov dword [rdi + 12], 0
    mov dword [rdi + 16], 0x20100000
    mov dword [rdi + 20], 0x200105A6 ; FLUSH_ALL=0x1111
    mov dword [rdi + 24], 0x1111
    mov dword [rdi + 28], 0x20030081 ; LOCAL=0
    mov dword [rdi + 32], 0
    mov dword [rdi + 36], 0
    mov dword [rdi + 40], 0
    mov dword [rdi + 44], 0x20030093 ; SHARED/THREADS/BARRIER
    mov eax, [r8 + 32]
    mov [rdi + 48], eax
    xor ecx, ecx
    test eax, eax
    setnz cl
    mov eax, [r8 + 16]
    imul eax, [r8 + 20]
    imul eax, [r8 + 24]
    mov [rdi + 52], eax
    mov [rdi + 56], ecx
    mov dword [rdi + 60], 0x200100B0 ; GPR
    mov eax, [r8 + 28]
    mov [rdi + 64], eax
    mov dword [rdi + 68], 0x200101E0 ; GRIDID=1
    mov dword [rdi + 72], 1
    mov dword [rdi + 76], 0x200100DB ; UNK036C=0
    mov dword [rdi + 80], 0
    mov dword [rdi + 84], 0x200300EB ; BLOCKDIM + CODE_OFF
    mov eax, [r8 + 20]
    shl eax, 16
    or eax, [r8 + 16]
    mov [rdi + 88], eax
    mov eax, [r8 + 24]
    mov [rdi + 92], eax
    mov eax, [r8 + 0]
    mov [rdi + 96], eax
    mov dword [rdi + 100], 0x2002008E ; GRIDDIM
    mov eax, [r8 + 8]
    shl eax, 16
    or eax, [r8 + 4]
    mov [rdi + 104], eax
    mov eax, [r8 + 12]
    mov [rdi + 108], eax
    mov dword [rdi + 112], 0x200100A7 ; COMPUTE_BEGIN
    mov dword [rdi + 116], 0
    mov dword [rdi + 120], 0x20010282 ; UNK0A08
    mov dword [rdi + 124], 0
    mov dword [rdi + 128], 0x200100DA ; LAUNCH=0x1000
    mov dword [rdi + 132], 0x1000
    mov dword [rdi + 136], 0x20010281 ; COMPUTE_END
    mov dword [rdi + 140], 0
    mov dword [rdi + 144], 0x200100D8 ; UNK0360=1
    mov dword [rdi + 148], 1
    mov dword [rdi + 152], 0x20010087 ; MEM_BARRIER=0x1011
    mov dword [rdi + 156], 0x1011
    add rdi, 160
    mov r13, rdi
    lea rcx, [rbx + OFF_FC_PB]
    sub rdi, rcx
    shr edi, 2
    mov r14d, edi
    inc r15d
    inc dword [rsp + 28]
    jmp .pack_op
.flush_chunk:
    test r14d, r14d
    jz .done
    mov qword [rsp + 16], 0
    mov rdi, rbx
    lea rsi, [rbx + OFF_FC_PB]
    mov edx, r14d
    lea rcx, [rsp + 16]
    call PLT.fermi_push_raw
    test eax, eax
    jnz .ret
    mov rcx, [rsp + 16]
    add [rsp + 0], rcx
    jmp .batch_outer
.done:
    mov rcx, [rsp + 8]
    test rcx, rcx
    jz .ok0
    mov rax, [rsp + 0]
    mov [rcx], rax
.ok0:
    xor eax, eax
    jmp .ret
.einval:
    mov eax, -EINVAL
.ret:
    add rsp, 40
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    pret
pendfunc fermi_launch_batch
