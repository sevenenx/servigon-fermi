; =============================================================================
; vk_fermi_cmd_p4.inc - Copy, Resolve & Blit Recorders
; =============================================================================

plfunc vk_cmd_copy_img_buf
    push rbx
    push r12
    push r13
    push r14
    mov rbx, rsi                ; im
    mov r12, rcx                ; b
    mov r13d, r8d               ; rc
    mov r14, r9                 ; rs
    mov esi, VK_OP_COPY_IMG_BUF
    call vk_rec_cmd
    test rax, rax
    jz .done
    test r13d, r13d
    jz .done
    mov [rax + VKR_PTR0], rbx
    mov rcx, [r12 + VKB_VA]
    add rcx, [r14 + 0]          ; rs[0].bufferOffset
    mov [rax + VKR_PTR1], rcx
    mov ecx, [r14 + 0x2C]       ; rs[0].imageExtent.width
    mov [rax + VKR_U0], ecx
    mov ecx, [r14 + 0x30]       ; rs[0].imageExtent.height
    mov [rax + VKR_U1], ecx
.done:
    pop r14
    pop r13
    pop r12
    pop rbx
    pret
pendfunc vk_cmd_copy_img_buf

plfunc vk_cmd_copy_buf_img
    push rbx
    push r12
    push r13
    push r14
    mov rbx, rsi                ; b
    mov r12, rdx                ; im
    mov r13d, r8d               ; rc
    mov r14, r9                 ; rs
    mov esi, VK_OP_COPY_BUF_IMG
    call vk_rec_cmd
    test rax, rax
    jz .done
    test r13d, r13d
    jz .done
    mov rcx, [rbx + VKB_VA]
    add rcx, [r14 + 0]          ; rs[0].bufferOffset
    mov [rax + VKR_PTR0], rcx
    mov [rax + VKR_PTR1], r12
    mov ecx, [r14 + 0x2C]
    mov [rax + VKR_U0], ecx
    mov ecx, [r14 + 0x30]
    mov [rax + VKR_U1], ecx
.done:
    pop r14
    pop r13
    pop r12
    pop rbx
    pret
pendfunc vk_cmd_copy_buf_img

plfunc vk_cmd_copy_buf
    push rbx
    push r12
    push r13
    push r14
    mov rbx, rsi                ; s
    mov r12, rdx                ; d
    mov r13d, ecx               ; rc
    mov r14, r8                 ; rs
    mov esi, VK_OP_COPY_BUF
    call vk_rec_cmd
    test rax, rax
    jz .done
    test r13d, r13d
    jz .done
    mov rcx, [rbx + VKB_VA]
    add rcx, [r14 + 0]          ; srcOffset
    mov [rax + VKR_PTR0], rcx
    mov rcx, [r12 + VKB_VA]
    add rcx, [r14 + 8]          ; dstOffset
    mov [rax + VKR_PTR1], rcx
    mov ecx, [r14 + 16]         ; (uint32_t)size
    mov [rax + VKR_U0], ecx
.done:
    pop r14
    pop r13
    pop r12
    pop rbx
    pret
pendfunc vk_cmd_copy_buf

plfunc vk_cmd_resolve
    push rbx
    push r12
    push r13
    push r14
    mov rbx, rsi                ; s
    mov r12, rcx                ; d
    mov r13d, r9d               ; rc
    mov r14, [rbp + 16]         ; rs
    mov esi, VK_OP_RESOLVE_IMG
    call vk_rec_cmd
    test rax, rax
    jz .done
    test r13d, r13d
    jz .done
    mov [rax + VKR_PTR0], rbx
    mov [rax + VKR_PTR1], r12
    mov ecx, [r14 + 0x38]       ; extent.width
    mov [rax + VKR_U0], ecx
    mov ecx, [r14 + 0x3C]       ; extent.height
    mov [rax + VKR_U1], ecx
.done:
    pop r14
    pop r13
    pop r12
    pop rbx
    pret
pendfunc vk_cmd_resolve

plfunc vk_cmd_blit
    push rbx
    push r12
    push r13
    push r14
    mov rbx, rsi                ; s
    mov r12, rcx                ; d
    mov r13d, r9d               ; rc
    mov r14, [rbp + 16]         ; rs
    mov esi, VK_OP_BLIT_IMG
    call vk_rec_cmd
    test rax, rax
    jz .done
    test r13d, r13d
    jz .done
    mov [rax + VKR_PTR0], rbx
    mov [rax + VKR_PTR1], r12
    mov ecx, [r14 + 0x44]       ; dstOffsets[1].x
    mov [rax + VKR_U0], ecx
    mov ecx, [r14 + 0x48]       ; dstOffsets[1].y
    mov [rax + VKR_U1], ecx
.done:
    pop r14
    pop r13
    pop r12
    pop rbx
    pret
pendfunc vk_cmd_blit

include 'vk_fermi_cmd_p4b.inc'
