; =============================================================================
; fermi_devinit_exec2.inc - Complex BIT Opcodes (8F, 58, 56, 97, 5F, 33/36, 91)
; Included inside di_exec_script (rbx=DiCtx, r12=rom, r13d=pc)
; =============================================================================

.op_8f:
    mov r14d, dword [r12 + r13 + 1]          ; addr
    movzx r15d, byte [r12 + r13 + 5]         ; incr
    movzx eax, byte [r12 + r13 + 6]          ; num
    add r13d, 7
    push rax
    mov rdi, rbx
    call di_ramcfg_index
    mov r8d, eax                             ; idx
    pop rax
.g_row:
    test eax, eax
    jz .lp
    xor r9d, r9d
.g_col:
    cmp r9d, dword [rbx + DI_RAMCFG_CNT]
    jae .g_row_nxt
    cmp r9d, r8d
    jne .g_skip
    push rax
    push r8
    push r9
    mov rdi, rbx
    mov esi, r14d
    mov edx, dword [r12 + r13]
    call di_wr32
    pop r9
    pop r8
    pop rax
.g_skip:
    add r13d, 4
    inc r9d
    jmp .g_col
.g_row_nxt:
    add r14d, r15d
    dec eax
    jmp .g_row

.op_58:
    mov r14d, dword [r12 + r13 + 1]          ; base
    movzx r15d, byte [r12 + r13 + 5]         ; cnt
    add r13d, 6
.s58:
    test r15d, r15d
    jz .lp
    mov rdi, rbx
    mov esi, r14d
    mov edx, dword [r12 + r13]
    call di_wr32
    add r13d, 4
    add r14d, 4
    dec r15d
    jmp .s58

.op_56:
    movzx r14d, byte [r12 + r13 + 1]         ; cond
    movzx r15d, byte [r12 + r13 + 2]         ; retry
    add r13d, 3
    mov rdi, rbx
    call di_is_exec
    test eax, eax
    jz .lp
    imul r15d, r15d, 50
    cmp r15d, 100
    jbe .w56
    mov r15d, 100
.w56:
    test r15d, r15d
    jz .f56
    mov rdi, rbx
    mov esi, r14d
    call di_cond_met
    test eax, eax
    jnz .lp
    mov rdi, rbx
    mov esi, 20000
    call di_sleep_us
    dec r15d
    jmp .w56
.f56:
    or dword [rbx + DI_EXEC], 2
    jmp .lp

.op_97:
    mov r14d, dword [r12 + r13 + 1]          ; addr
    mov r15d, dword [r12 + r13 + 5]          ; keep mask
    mov eax, dword [r12 + r13 + 9]           ; add
    add r13d, 13
    push rax
    mov rdi, rbx
    mov esi, r14d
    call di_rd32
    pop rcx
    lea edx, [eax + ecx]
    and eax, r15d
    not r15d
    and edx, r15d
    or edx, eax
    mov rdi, rbx
    mov esi, r14d
    call di_wr32
    jmp .lp

.op_5f:
    mov esi, dword [r12 + r13 + 1]           ; sreg
    movzx r14d, byte [r12 + r13 + 5]         ; shift
    mov rdi, rbx
    call di_rd32
    mov ecx, r14d
    cmp cl, 0x80
    jae .shl5f
    shr eax, cl
    jmp .sh_done
.shl5f:
    neg cl
    shl eax, cl
.sh_done:
    and eax, dword [r12 + r13 + 6]           ; smask
    xor eax, dword [r12 + r13 + 10]          ; sxor
    mov esi, dword [r12 + r13 + 14]          ; dreg
    mov edx, dword [r12 + r13 + 18]          ; dmask
    add r13d, 22
    not edx
    mov ecx, eax
    mov rdi, rbx
    call di_mask32
    jmp .lp

.op_33:
    movzx r14d, byte [r12 + r13 + 1]         ; count
    add r13d, 2
    mov eax, dword [rbx + DI_REPEAT]
    push rax
    mov dword [rbx + DI_REPEAT], r13d
    mov dword [rbx + DI_REPEND], r13d
.rep_lp:
    test r14d, r14d
    jz .rep_done
    mov rdi, rbx
    mov esi, dword [rbx + DI_REPEAT]
    call di_exec_script
    dec r14d
    jmp .rep_lp
.rep_done:
    mov r13d, dword [rbx + DI_REPEND]
    pop rax
    mov dword [rbx + DI_REPEAT], eax
    jmp .lp

.op_36:
    inc r13d
    cmp dword [rbx + DI_REPEAT], 0
    je .lp
    mov dword [rbx + DI_REPEND], r13d
    jmp .ok

.op_91:
    mov r14d, dword [r12 + r13 + 1]
    movzx r15d, byte [r12 + r13 + 5]
    add r13d, 6
.s91:
    test r15d, r15d
    jz .lp
    mov rdi, rbx
    mov esi, r14d
    mov edx, dword [r12 + r13]
    call di_wr32
    add r13d, 4
    dec r15d
    jmp .s91