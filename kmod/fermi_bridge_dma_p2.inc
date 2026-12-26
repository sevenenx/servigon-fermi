.bad_40:
    mov rdi, r12
    mov rsi, rax
    mov edx, 4096
    mov ecx, K_DMA_BIDIR
    xor r8d, r8d
    call PLT.dma_unmap_page_attrs
.bad_map:
    mov rdi, r15
    xor esi, esi
    call PLT.__free_pages
    mov eax, -EIO
    jmp .ret
.enomem:
    mov eax, -ENOMEM
    jmp .ret
.ok:
    xor eax, eax
.ret:
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    kret
kendfunc fermi_alloc_pages

; void fermi_dma_release_all(struct fermi_file_ctx *ctx)
kfunc fermi_dma_release_all
    push rbx
    push r12
    mov rbx, rdi
    lea rdi, [rbx + FCTX_LOCK]
    call PLT.mutex_lock
    xor r12d, r12d
.loop:
    mov rdi, [rbx + FCTX_BUFS + r12*8]
    test rdi, rdi
    jz .next
    mov qword [rbx + FCTX_BUFS + r12*8], 0
    call fermi_buf_put
.next:
    inc r12d
    cmp r12d, FERMI_BRIDGE_MAX_BUFS
    jb .loop
    lea rdi, [rbx + FCTX_LOCK]
    call PLT.mutex_unlock
    pop r12
    pop rbx
    kret
kendfunc fermi_dma_release_all

kmod_noexec_stack
