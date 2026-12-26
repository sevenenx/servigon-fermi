; fermi_glsl_cfg_s2.inc (continuation of fermi_glsl_cfg.asm)
    jmp .done
.no_else:
    mov r14, [rbx + CTX_NINSNS] ; end_idx
    mov rdi, rbx
    mov rsi, OP_NOP_S
    call PLT.fsc_emit
    lea rdi, [rbx + CTX_INSNS]
    mov rsi, r13
    mov rdx, r14
    call se_patch_rel
    lea rdi, [rbx + CTX_INSNS]
    mov rsi, r12
    lea rdx, [r14 + 1]
    call se_patch_rel
    jmp .done
.e40:
    mov dword [rbx + CTX_ERR], -40
    jmp .done
.e41:
    mov dword [rbx + CTX_ERR], -41
.done:
    pop r14
    pop r13
    pop r12
    pop rbx
    pret
pendfunc cfg_parse_if

include 'fermi_glsl_cfg_p2.inc'
include 'fermi_glsl_cfg_p3.inc'
pic_noexec_stack
