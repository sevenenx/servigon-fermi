; =============================================================================
; fermi_pgraph_ctx.inc - GF108 ICMD Bundle & Method Table Runners
; =============================================================================

; pgraph_run_icmd(rdi=hal, rsi=list_ptr, edx=live_poll)
pgraph_run_icmd:
    push rbx
    push r12
    push r13
    push r14
    push r15
    push rbp
    mov rbx, rdi
    mov r12d, dword [rsi]
    lea r13, [rsi + 4]
    mov ebp, edx                             ; live_poll
    mov esi, 0x00400208
    mov edx, 0x80000000
    call hal_mmio_wr32
.ent:
    test r12d, r12d
    jz .done
    mov rdi, rbx
    mov esi, 0x00400204
    mov edx, dword [r13 + 8]
    call hal_mmio_wr32
    mov r14d, dword [r13 + 0]                ; addr
    movzx r15d, word [r13 + 4]               ; cnt
.rep:
    test r15d, r15d
    jz .next
    mov rdi, rbx
    mov esi, 0x00400200
    mov edx, r14d
    call hal_mmio_wr32
    cmp r14d, 0x0001E100
    jne .wait_icmd
    mov rdi, rbx
    mov esi, ebp
    call pgraph_wait_idle
.wait_icmd:
    test ebp, ebp
    jz .step
    mov ecx, 200000
.wlp:
    push rcx
    mov rdi, rbx
    mov esi, 0x00400200
    call hal_mmio_rd32
    pop rcx
    test eax, 0x80000000
    jz .step
    pause
    dec ecx
    jnz .wlp
.step:
    movzx eax, word [r13 + 6]
    add r14d, eax
    dec r15d
    jmp .rep
.next:
    add r13, 12
    dec r12d
    jmp .ent
.done:
    pop rbp
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    ret

; pgraph_run_mthd(rdi=hal, rsi=sec5_ptr)
pgraph_run_mthd:
    push rbx
    push r12
    push r13
    push r14
    push r15
    push rbp
    mov rbx, rdi
    mov ebp, dword [rsi]                     ; n_groups
    lea r13, [rsi + 4]
.grp:
    test ebp, ebp
    jz .done
    mov eax, dword [r13 + 0]                 ; class id
    or eax, 0x80000000
    push rax                                 ; ctrl
    mov r12d, dword [r13 + 4]                ; n_entries
    add r13, 8
.ent:
    test r12d, r12d
    jz .next_grp
    mov rdi, rbx
    mov esi, 0x0040448C
    mov edx, dword [r13 + 8]
    call hal_mmio_wr32
    mov r14d, dword [r13 + 0]
    movzx r15d, word [r13 + 4]
.rep:
    test r15d, r15d
    jz .next_ent
    mov edx, r14d
    shl edx, 14
    or edx, dword [rsp]                      ; ctrl | (addr << 14)
    mov rdi, rbx
    mov esi, 0x00404488
    call hal_mmio_wr32
    movzx eax, word [r13 + 6]
    add r14d, eax
    dec r15d
    jmp .rep
.next_ent:
    add r13, 12
    dec r12d
    jmp .ent
.next_grp:
    pop rax
    dec ebp
    jmp .grp
.done:
    pop rbp
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    ret
