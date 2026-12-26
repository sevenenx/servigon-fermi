; =============================================================================
; vk_fermi_cmd_p3.inc - Command Recording Functions (Part 2)
; =============================================================================

plfunc vk_cmd_dispatch_ind
    push rbx
    push r12
    mov rbx, rsi                ; b
    mov r12, rdx                ; off
    mov esi, VK_OP_DISPATCH_IND
    call vk_rec_cmd
    test rax, rax
    jz .done
    test rbx, rbx
    jz .done
    mov rcx, [rbx + VKB_VA]
    add rcx, r12
    mov [rax + VKR_PTR0], rcx
.done:
    pop r12
    pop rbx
    pret
pendfunc vk_cmd_dispatch_ind

plfunc vk_cmd_reset_qp
    push rbx
    push r12
    push r13
    sub rsp, 8
    mov rbx, rsi                ; qp
    mov r12d, edx               ; f
    mov r13d, ecx               ; n
    mov esi, VK_OP_RESET_QP
    call vk_rec_cmd
    test rax, rax
    jz .done
    mov [rax + VKR_PTR0], rbx
    mov [rax + VKR_U0], r12d
    mov [rax + VKR_U1], r13d
.done:
    add rsp, 8
    pop r13
    pop r12
    pop rbx
    pret
pendfunc vk_cmd_reset_qp

plfunc vk_cmd_write_ts
    push rbx
    push r12
    mov rbx, rdx                ; qp
    mov r12d, ecx               ; q
    mov esi, VK_OP_WRITE_TS
    call vk_rec_cmd
    test rax, rax
    jz .done
    mov [rax + VKR_PTR0], rbx
    mov [rax + VKR_U0], r12d
.done:
    pop r12
    pop rbx
    pret
pendfunc vk_cmd_write_ts

plfunc vk_cmd_begin_rp
    push rbx
    sub rsp, 8
    mov rbx, rsi                ; rp
    mov esi, VK_OP_BEGIN_RP
    call vk_rec_cmd
    test rax, rax
    jz .done
    mov rcx, [rbx + 0x18]       ; rp->framebuffer
    mov [rax + VKR_PTR0], rcx
    lea rdx, [k_def_clr]
    cmp dword [rbx + 0x30], 0   ; clearValueCount
    je .cp
    mov rcx, [rbx + 0x38]       ; pClearValues
    test rcx, rcx
    cmovnz rdx, rcx
.cp:
    mov rcx, [rdx]
    mov [rax + VKR_DATA], rcx
    mov rcx, [rdx + 8]
    mov [rax + VKR_DATA + 8], rcx
.done:
    add rsp, 8
    pop rbx
    pret
pendfunc vk_cmd_begin_rp

plfunc vk_cmd_end_rp
    mov esi, VK_OP_END_RP
    call vk_rec_cmd
    pret
pendfunc vk_cmd_end_rp

plfunc vk_cmd_bind_vb
    push rbx
    push r12
    push r13
    sub rsp, 8
    mov ebx, edx                ; n
    mov r12, rcx                ; bs
    mov r13, r8                 ; os
    mov esi, VK_OP_BIND_VB
    call vk_rec_cmd
    test rax, rax
    jz .done
    test ebx, ebx
    jz .done
    mov rcx, [r12]              ; bs[0]
    mov rdx, [r13]              ; os[0]
    mov r8, [rcx + VKB_VA]
    add r8, rdx
    mov [rax + VKR_PTR0], r8
    mov r8, [rcx + VKB_SIZE]
    sub r8, rdx
    mov [rax + VKR_U0], r8d
.done:
    add rsp, 8
    pop r13
    pop r12
    pop rbx
    pret
pendfunc vk_cmd_bind_vb

include 'vk_fermi_cmd_p3b.inc'
