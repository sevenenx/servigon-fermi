; =============================================================================
; fermi_devinit_exec.inc - 22-Opcode GF108M VBIOS BIT Interpreter (Core Loop)
; =============================================================================

; di_exec_script(rdi=di_ctx, esi=start_off) -> eax (0=ok, -1=unknown op)
di_exec_script:
    push rbx
    push r12
    push r13
    push r14
    push r15
    mov rbx, rdi                             ; DiCtx
    mov r12, qword [rbx + DI_ROM]            ; rom base
    mov r13d, esi                            ; pc (offset in rom)
.lp:
    test r13d, r13d
    jz .ok
    movzx eax, byte [r12 + r13]
    cmp eax, 0x71                            ; DONE
    je .ok
    cmp eax, 0x7A                            ; ZM_REG
    je .op_7a
    cmp eax, 0x6E                            ; NV_REG
    je .op_6e
    cmp eax, 0x8F                            ; RAM_RESTRICT_ZM_REG_GROUP
    je .op_8f
    cmp eax, 0x74                            ; TIME
    je .op_74
    cmp eax, 0x72                            ; RESUME
    je .op_72
    cmp eax, 0x58                            ; ZM_REG_SEQUENCE
    je .op_58
    cmp eax, 0x5B                            ; SUB_DIRECT
    je .op_5b
    cmp eax, 0x75                            ; CONDITION
    je .op_75
    cmp eax, 0x56                            ; CONDITION_TIME
    je .op_56
    cmp eax, 0x90                            ; COPY_ZM_REG
    je .op_90
    cmp eax, 0x97                            ; ZM_MASK_ADD
    je .op_97
    cmp eax, 0x53                            ; ZM_CR
    je .op_53
    cmp eax, 0x5F                            ; COPY_NV_REG
    je .op_5f
    cmp eax, 0x6F                            ; MACRO
    je .op_6f
    cmp eax, 0x38                            ; NOT
    je .op_38
    cmp eax, 0x33                            ; REPEAT
    je .op_33
    cmp eax, 0x36                            ; END_REPEAT
    je .op_36
    cmp eax, 0x69                            ; IO
    je .op_69
    cmp eax, 0x8C                            ; RESET_BEGUN
    je .op_8c
    cmp eax, 0x8E                            ; GPIO
    je .op_8e
    cmp eax, 0x91                            ; ZM_REG_GROUP
    je .op_91
    mov eax, -1
    jmp .ret

.op_7a:
    mov esi, dword [r12 + r13 + 1]
    mov edx, dword [r12 + r13 + 5]
    add r13d, 9
    cmp esi, 0x000200
    jne .w7a
    or edx, 1
.w7a:
    mov rdi, rbx
    call di_wr32
    jmp .lp

.op_6e:
    mov esi, dword [r12 + r13 + 1]
    mov edx, dword [r12 + r13 + 5]
    mov ecx, dword [r12 + r13 + 9]
    add r13d, 13
    not edx
    mov rdi, rbx
    call di_mask32
    jmp .lp

.op_74:
    movzx esi, word [r12 + r13 + 1]
    add r13d, 3
    mov rdi, rbx
    call di_is_exec
    test eax, eax
    jz .lp
    mov rdi, rbx
    call di_sleep_us
    jmp .lp

.op_72:
    inc r13d
    and dword [rbx + DI_EXEC], 0xFD
    jmp .lp

.op_5b:
    movzx esi, word [r12 + r13 + 1]
    add r13d, 3
    mov rdi, rbx
    call di_is_exec
    test eax, eax
    jz .lp
    mov rdi, rbx
    call di_exec_script
    test eax, eax
    js .ret
    jmp .lp

.op_75:
    movzx esi, byte [r12 + r13 + 1]
    add r13d, 2
    mov rdi, rbx
    call di_cond_met
    test eax, eax
    jnz .lp
    or dword [rbx + DI_EXEC], 2
    jmp .lp

.op_90:
    mov esi, dword [r12 + r13 + 1]
    mov r14d, dword [r12 + r13 + 5]
    add r13d, 9
    mov rdi, rbx
    call di_rd32
    mov rdi, rbx
    mov esi, r14d
    mov edx, eax
    call di_wr32
    jmp .lp

.op_53:
    movzx esi, byte [r12 + r13 + 1]
    movzx edx, byte [r12 + r13 + 2]
    add r13d, 3
    mov rdi, rbx
    call di_is_exec
    test eax, eax
    jz .lp
    mov rdi, rbx
    call di_wrvgac
    jmp .lp

.op_6f:
    movzx eax, byte [r12 + r13 + 1]
    add r13d, 2
    shl eax, 3
    add eax, dword [rbx + DI_MACRO_TBL]
    mov esi, dword [r12 + rax + 0]
    mov edx, dword [r12 + rax + 4]
    mov rdi, rbx
    call di_wr32
    jmp .lp

.op_38:
    inc r13d
    xor dword [rbx + DI_EXEC], 2
    jmp .lp

.op_69:
    movzx esi, word [r12 + r13 + 1]
    movzx edx, byte [r12 + r13 + 3]
    movzx ecx, byte [r12 + r13 + 4]
    add r13d, 5
    mov rdi, rbx
    call di_op_io_nv50
    jmp .lp

.op_8c:
    inc r13d
    jmp .lp

.op_8e:
    inc r13d
    mov rdi, rbx
    call di_gpio_reset
    jmp .lp

include 'fermi_devinit_exec2.inc'

.ok:
    xor eax, eax
.ret:
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    ret