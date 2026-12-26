; =============================================================================
; libgl_prog33_p5.inc - glUniform*, UniformBlock & glBindBufferBase/Range
; =============================================================================

; static void _set_u(GLint loc, const float *v, int n)
plfunc _set_u
    push rbx
    push r12
    push r13
    push r14
    mov ebx, edi                ; loc
    mov r12, rsi                ; v
    mov r13d, edx               ; n
    call PLT.fglx_cur
    mov rdi, rax
    call PLT.fgl_core_get
    test rax, rax
    jz .r
    test ebx, ebx
    js .r
    test ebx, 0x10000
    jnz .r
    mov ecx, [rax + CR_CPROG]
    test ecx, ecx
    jz .r
    cmp ecx, FGL_MAX_PROGS
    jae .r
    imul rcx, rcx, SZ_PROG
    lea r14, [rax + CR_PROGS + rcx] ; pr
    mov eax, ebx
    and eax, 0xFF
    dec eax                     ; vw
    js .do_fp
    lea ecx, [eax + r13d]
    cmp ecx, 64
    jg .do_fp
    shl rax, 2
    lea rdi, [r14 + PR_VP_CB0 + rax]
    mov rsi, r12
    mov edx, r13d
    shl rdx, 2
    call PLT.memcpy
.do_fp:
    mov eax, ebx
    shr eax, 8
    and eax, 0xFF
    dec eax                     ; fw
    js .r
    lea ecx, [eax + r13d]
    cmp ecx, 64
    jg .r
    shl rax, 2
    lea rdi, [r14 + PR_FP_CB0 + rax]
    mov rsi, r12
    mov edx, r13d
    shl rdx, 2
    call PLT.memcpy
.r: pop r14
    pop r13
    pop r12
    pop rbx
    pret
pendfunc _set_u

pfunc glUniform1i
    sub rsp, 16
    cvtsi2ss xmm0, esi
    movss [rsp], xmm0
    mov rsi, rsp
    mov edx, 1
    call _set_u
    add rsp, 16
    pret
pendfunc glUniform1i

pfunc glUniform1f
    sub rsp, 16
    movss [rsp], xmm0
    mov rsi, rsp
    mov edx, 1
    call _set_u
    add rsp, 16
    pret
pendfunc glUniform1f

pfunc glUniform2f
    sub rsp, 16
    movss [rsp], xmm0
    movss [rsp + 4], xmm1
    mov rsi, rsp
    mov edx, 2
    call _set_u
    add rsp, 16
    pret
pendfunc glUniform2f

pfunc glUniform3f
    sub rsp, 16
    movss [rsp], xmm0
    movss [rsp + 4], xmm1
    movss [rsp + 8], xmm2
    mov rsi, rsp
    mov edx, 3
    call _set_u
    add rsp, 16
    pret
pendfunc glUniform3f

pfunc glUniform4f
    sub rsp, 16
    movss [rsp], xmm0
    movss [rsp + 4], xmm1
    movss [rsp + 8], xmm2
    movss [rsp + 12], xmm3
    mov rsi, rsp
    mov edx, 4
    call _set_u
    add rsp, 16
    pret
pendfunc glUniform4f

pfunc glUniform3fv
    test rdx, rdx
    jz .r
    test esi, esi
    jle .r
    mov rsi, rdx
    mov edx, 3
    call _set_u
.r: pret
pendfunc glUniform3fv

pfunc glUniform4fv
    test rdx, rdx
    jz .r
    test esi, esi
    jle .r
    mov rsi, rdx
    mov edx, 4
    call _set_u
.r: pret
pendfunc glUniform4fv

pfunc glUniformMatrix4fv
    sub rsp, 64
    test rcx, rcx
    jz .r
    test esi, esi
    jle .r
    movups xmm0, [rcx]
    movups xmm1, [rcx + 16]
    movups xmm2, [rcx + 32]
    movups xmm3, [rcx + 48]
    test dl, dl
    jnz .st
    movaps xmm4, xmm0
    unpcklps xmm4, xmm1
    movaps xmm5, xmm2
    unpcklps xmm5, xmm3
    movaps xmm6, xmm0
    unpckhps xmm6, xmm1
    movaps xmm7, xmm2
    unpckhps xmm7, xmm3
    movaps xmm0, xmm4
    movlhps xmm0, xmm5
    movaps xmm1, xmm5
    movhlps xmm1, xmm4
    movaps xmm2, xmm6
    movlhps xmm2, xmm7
    movaps xmm3, xmm7
    movhlps xmm3, xmm6
.st:
    movups [rsp], xmm0
    movups [rsp + 16], xmm1
    movups [rsp + 32], xmm2
    movups [rsp + 48], xmm3
    mov rsi, rsp
    mov edx, 16
    call _set_u
.r: add rsp, 64
    pret
pendfunc glUniformMatrix4fv

include 'libgl_prog33_p6.inc'
