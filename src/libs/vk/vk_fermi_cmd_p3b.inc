; =============================================================================
; vk_fermi_cmd_p3b.inc - Index Buffer & Draw Recorders
; =============================================================================

plfunc vk_cmd_bind_ib
    push rbx
    push r12
    push r13
    sub rsp, 8
    mov rbx, rsi                ; b
    mov r12, rdx                ; off
    mov r13d, ecx               ; it
    mov esi, VK_OP_BIND_IB
    call vk_rec_cmd
    test rax, rax
    jz .done
    mov rcx, [rbx + VKB_VA]
    add rcx, r12
    mov [rax + VKR_PTR0], rcx
    mov rcx, [rbx + VKB_SIZE]
    sub rcx, r12
    mov [rax + VKR_U0], ecx
    mov [rax + VKR_U1], r13d
.done:
    add rsp, 8
    pop r13
    pop r12
    pop rbx
    pret
pendfunc vk_cmd_bind_ib

plfunc vk_cmd_draw
    push rbx
    push r12
    push r13
    sub rsp, 8
    mov ebx, esi                ; vc
    mov r12d, edx               ; ic
    mov r13d, ecx               ; fv
    mov esi, VK_OP_DRAW
    call vk_rec_cmd
    test rax, rax
    jz .done
    mov [rax + VKR_U0], ebx
    mov [rax + VKR_U1], r13d
    mov ecx, 1
    test r12d, r12d
    cmovz r12d, ecx
    mov [rax + VKR_U2], r12d
.done:
    add rsp, 8
    pop r13
    pop r12
    pop rbx
    pret
pendfunc vk_cmd_draw

plfunc vk_cmd_draw_idx
    push rbx
    push r12
    push r13
    sub rsp, 8
    mov ebx, esi                ; ic
    mov r12d, edx               ; inst
    mov r13d, ecx               ; fi
    mov esi, VK_OP_DRAW_IDX
    call vk_rec_cmd
    test rax, rax
    jz .done
    mov [rax + VKR_U0], ebx
    mov [rax + VKR_U1], r13d
    mov ecx, 1
    test r12d, r12d
    cmovz r12d, ecx
    mov [rax + VKR_U2], r12d
.done:
    add rsp, 8
    pop r13
    pop r12
    pop rbx
    pret
pendfunc vk_cmd_draw_idx

plfunc vk_cmd_draw_idx_ind
    push rbx
    push r12
    push r13
    push r14
    mov rbx, rsi                ; b
    mov r12, rdx                ; off
    mov r13d, ecx               ; cnt
    mov r14d, r8d               ; st
    mov esi, VK_OP_DRAW_IDX_IND
    call vk_rec_cmd
    test rax, rax
    jz .done
    test rbx, rbx
    jz .done
    mov rcx, [rbx + VKB_VA]
    add rcx, r12
    mov [rax + VKR_PTR0], rcx
    mov [rax + VKR_PTR1], rbx
    mov [rax + VKR_U0], r13d
    mov ecx, 20
    test r14d, r14d
    cmovz r14d, ecx
    mov [rax + VKR_U1], r14d
    mov [rax + VKR_U2], r12d
.done:
    pop r14
    pop r13
    pop r12
    pop rbx
    pret
pendfunc vk_cmd_draw_idx_ind
