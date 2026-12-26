; =============================================================================
; libgl_core33_p4b.inc - Stencil & Blend State Entry Points
; =============================================================================

pfunc glStencilFunc
    push rbx
    push r12
    push r13
    sub rsp, 8
    mov ebx, edi
    mov r12d, esi
    mov r13d, edx
    call PLT.fglx_cur
    mov rdi, rax
    call fgl_core_get
    test rax, rax
    jz .r
    mov [rax + CR_SFNC], ebx
    mov [rax + CR_SREF], r12d
    mov [rax + CR_SMSK], r13d
.r: add rsp, 8
    pop r13
    pop r12
    pop rbx
    pret
pendfunc glStencilFunc

pfunc glStencilOp
    push rbx
    push r12
    push r13
    sub rsp, 8
    mov ebx, edi
    mov r12d, esi
    mov r13d, edx
    call PLT.fglx_cur
    mov rdi, rax
    call fgl_core_get
    test rax, rax
    jz .r
    mov [rax + CR_SFL], ebx
    mov [rax + CR_SZF], r12d
    mov [rax + CR_SZP], r13d
.r: add rsp, 8
    pop r13
    pop r12
    pop rbx
    pret
pendfunc glStencilOp

pfunc glStencilMask
    push rbx
    sub rsp, 8
    mov ebx, edi
    call PLT.fglx_cur
    mov rdi, rax
    call fgl_core_get
    test rax, rax
    jz .r
    mov [rax + CR_SWMK], ebx
.r: add rsp, 8
    pop rbx
    pret
pendfunc glStencilMask

pfunc glClearStencil
    push rbx
    sub rsp, 8
    mov ebx, edi
    and ebx, 0xFF
    call PLT.fglx_cur
    mov rdi, rax
    call fgl_core_get
    test rax, rax
    jz .r
    mov [rax + CR_CST], ebx
.r: add rsp, 8
    pop rbx
    pret
pendfunc glClearStencil

pfunc glBlendEquation
    push rbx
    sub rsp, 8
    mov ebx, edi
    call PLT.fglx_cur
    mov rdi, rax
    call fgl_core_get
    test rax, rax
    jz .r
    mov [rax + CR_BEQR], ebx
    mov [rax + CR_BEQA], ebx
.r: add rsp, 8
    pop rbx
    pret
pendfunc glBlendEquation

pfunc glBlendEquationSeparate
    push rbx
    push r12
    mov ebx, edi
    mov r12d, esi
    call PLT.fglx_cur
    mov rdi, rax
    call fgl_core_get
    test rax, rax
    jz .r
    mov [rax + CR_BEQR], ebx
    mov [rax + CR_BEQA], r12d
.r: pop r12
    pop rbx
    pret
pendfunc glBlendEquationSeparate

pfunc glBlendFuncSeparate
    push rbx
    push r12
    push r13
    push r14
    mov ebx, edi
    mov r12d, esi
    mov r13d, edx
    mov r14d, ecx
    call PLT.fglx_cur
    mov rdi, rax
    call fgl_core_get
    test rax, rax
    jz .r
    mov [rax + CR_BSRCR], ebx
    mov [rax + CR_BDSTR], r12d
    mov [rax + CR_BSRCA], r13d
    mov [rax + CR_BDSTA], r14d
.r: pop r14
    pop r13
    pop r12
    pop rbx
    pret
pendfunc glBlendFuncSeparate
