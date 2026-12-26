; =============================================================================
; libgles2_prog_p3.inc - _add_unifs Uniform Table Merger (libGLESv2)
; =============================================================================

; static void _add_unifs(fgl_prog_t *pr, const fsc_prog_t *sp, int is_fp)
plfunc _add_unifs
    push rbx
    push r12
    push r13
    push r14
    push r15
    sub rsp, 24                 ; [rsp]=is_fp, [rsp+8]=su
    mov rbx, rdi                ; pr
    mov r12, rsi                ; sp
    mov [rsp], edx              ; is_fp
    xor r13d, r13d              ; i = 0
.iloop:
    cmp r13d, [r12 + FSC_N_UNIFS]
    jae .done
    imul rax, r13, SZ_FSC_VAR
    lea rcx, [r12 + FSC_UNIFS + rax]
    mov [rsp + 8], rcx          ; su
    xor r14d, r14d              ; j = 0
    mov r15d, -1                ; idx = -1
.jloop:
    cmp r14d, [rbx + PROG_N_UNIFS]
    jae .jdone
    imul rax, r14, SZ_FGL_UNIF
    lea rdi, [rbx + PROG_UNIFS + rax + UNIF_NAME]
    mov rsi, [rsp + 8]
    call PLT.strcmp
    test eax, eax
    jnz .jnext
    mov r15d, r14d
    jmp .jdone
.jnext:
    inc r14d
    jmp .jloop
.jdone:
    test r15d, r15d
    jns .set_off
    mov eax, [rbx + PROG_N_UNIFS]
    cmp eax, 32
    jae .inext
    mov r15d, eax
    inc eax
    mov [rbx + PROG_N_UNIFS], eax
    imul rax, r15, SZ_FGL_UNIF
    lea rdi, [rbx + PROG_UNIFS + rax + UNIF_NAME]
    mov rsi, [rsp + 8]
    mov edx, 31
    call PLT.strncpy
    imul rax, r15, SZ_FGL_UNIF
    lea rcx, [rbx + PROG_UNIFS + rax]
    mov word [rcx + UNIF_VP_OFF], -1
    mov word [rcx + UNIF_FP_OFF], -1
    mov rdx, [rsp + 8]
    mov al, [rdx + FSCV_TYPE]
    mov [rcx + UNIF_TYPE], al
.set_off:
    imul rax, r15, SZ_FGL_UNIF
    lea rcx, [rbx + PROG_UNIFS + rax]
    mov rdx, [rsp + 8]
    mov ax, [rdx + FSCV_SLOT]
    cmp dword [rsp], 0
    je .is_vp
    mov [rcx + UNIF_FP_OFF], ax
    jmp .inext
.is_vp:
    mov [rcx + UNIF_VP_OFF], ax
.inext:
    inc r13d
    jmp .iloop
.done:
    add rsp, 24
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    pret
pendfunc _add_unifs

include 'libgles2_prog_p3b.inc'
