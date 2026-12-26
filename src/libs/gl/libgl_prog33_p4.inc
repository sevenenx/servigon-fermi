; =============================================================================
; libgl_prog33_p4.inc - Program Queries, glGetUniformLocation & _set_u
; =============================================================================

pfunc glGetProgramiv
    push rbx
    push r12
    push r13
    sub rsp, 8
    mov ebx, edi
    mov r12d, esi
    mov r13, rdx
    call PLT.fglx_cur
    mov rdi, rax
    call PLT.fgl_core_get
    test r13, r13
    jz .r
    xor ecx, ecx
    cmp r12d, GL_LINK_STATUS
    jne .st
    test rax, rax
    jz .st
    cmp ebx, FGL_MAX_PROGS
    jae .st
    imul rdx, rbx, SZ_PROG
    cmp dword [rax + CR_PROGS + rdx + PR_LINKED], 0
    setne cl
.st:
    mov [r13], ecx
.r: add rsp, 8
    pop r13
    pop r12
    pop rbx
    pret
pendfunc glGetProgramiv

pfunc glGetProgramInfoLog
    test rdx, rdx
    jz .l
    mov dword [rdx], 0
.l: test rcx, rcx
    jz .r
    test esi, esi
    jle .r
    mov byte [rcx], 0
.r: pret
pendfunc glGetProgramInfoLog

pfunc glUseProgram
    push rbx
    sub rsp, 8
    mov ebx, edi
    call PLT.fglx_cur
    mov rdi, rax
    call PLT.fgl_core_get
    test rax, rax
    jz .r
    mov [rax + CR_CPROG], ebx
.r: add rsp, 8
    pop rbx
    pret
pendfunc glUseProgram

pfunc glDeleteProgram
    push rbx
    sub rsp, 8
    mov ebx, edi
    call PLT.fglx_cur
    mov rdi, rax
    call PLT.fgl_core_get
    test rax, rax
    jz .r
    test ebx, ebx
    jz .r
    cmp ebx, FGL_MAX_PROGS
    jae .r
    imul rcx, rbx, SZ_PROG
    lea rdi, [rax + CR_PROGS + rcx]
    xor esi, esi
    mov edx, SZ_PROG
    call PLT.memset
.r: add rsp, 8
    pop rbx
    pret
pendfunc glDeleteProgram

pfunc glGetUniformLocation
    push rbx
    push r12
    push r13
    push r14
    push r15
    sub rsp, 24                 ; [0]=vp_w, [4]=fp_w, [8]=name
    mov ebx, edi                ; pid
    mov [rsp + 8], rsi          ; name
    call PLT.fglx_cur
    mov rdi, rax
    call PLT.fgl_core_get
    test rax, rax
    jz .nf
    cmp qword [rsp + 8], 0
    je .nf
    test ebx, ebx
    jz .nf
    cmp ebx, FGL_MAX_PROGS
    jae .nf
    imul rcx, rbx, SZ_PROG
    lea r12, [rax + CR_PROGS + rcx] ; pr
    cmp dword [r12 + PR_LINKED], 0
    je .nf
    mov dword [rsp + 0], 0      ; vp_w
    mov dword [rsp + 4], 0      ; fp_w
    xor r13d, r13d              ; i = 0
    mov r14d, [r12 + PR_VP + FP_NUNIFS]
.lvp:
    cmp r13d, r14d
    jae .fp_scan
    imul rax, r13, SZ_FSC_VAR
    lea r15, [r12 + PR_VP + FP_UNIFS + rax]
    mov rdi, r15
    mov rsi, [rsp + 8]
    call PLT.strcmp
    test eax, eax
    jnz .nvp
    cmp byte [r15 + FV_BANK], 0
    jne .nvp
    movzx eax, word [r15 + FV_SLOT]
    shr eax, 2
    inc eax
    mov [rsp + 0], eax
.nvp:
    inc r13d
    jmp .lvp
.fp_scan:
    xor r13d, r13d
    mov r14d, [r12 + PR_FP + FP_NUNIFS]
.lfp:
    cmp r13d, r14d
    jae .fin
    imul rax, r13, SZ_FSC_VAR
    lea r15, [r12 + PR_FP + FP_UNIFS + rax]
    mov rdi, r15
    mov rsi, [rsp + 8]
    call PLT.strcmp
    test eax, eax
    jnz .nfp
    cmp byte [r15 + FV_KIND], FSC_VK_SAMP
    jne .fp_cb
    movzx eax, word [r15 + FV_SLOT]
    add eax, 0x10000
    jmp .ret
.fp_cb:
    cmp byte [r15 + FV_BANK], 0
    jne .nfp
    movzx eax, word [r15 + FV_SLOT]
    shr eax, 2
    inc eax
    mov [rsp + 4], eax
.nfp:
    inc r13d
    jmp .lfp
.fin:
    mov eax, [rsp + 0]
    mov ecx, [rsp + 4]
    mov edx, eax
    or edx, ecx
    jz .nf
    shl ecx, 8
    or eax, ecx
    jmp .ret
.nf:
    mov eax, -1
.ret:
    add rsp, 24
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    pret
pendfunc glGetUniformLocation

include 'libgl_prog33_p5.inc'
