; =============================================================================
; libgl_prog33_p2.inc - glShaderSource, glCompileShader & glGetShaderiv
; =============================================================================

pfunc glShaderSource
    push rbx
    push r12
    push r13
    push r14
    push r15
    sub rsp, 24                 ; [0]=sh_ptr, [8]=tot, [16]=pos
    mov r12d, edi               ; id
    mov r13d, esi               ; cnt
    mov r14, rdx                ; str
    mov r15, rcx                ; len
    call PLT.fglx_cur
    mov rdi, rax
    call PLT.fgl_core_get
    test rax, rax
    jz .done
    test r12d, r12d
    jz .done
    cmp r12d, FGL_MAX_SH
    jae .done
    test r14, r14
    jz .done
    imul rcx, r12, SZ_SH
    lea rcx, [rax + CR_SH + rcx]
    cmp dword [rcx + SH_USED], 0
    je .done
    mov [rsp + 0], rcx
    xor rbx, rbx                ; tot = 0
    xor r12d, r12d              ; i = 0
.ltot:
    cmp r12d, r13d
    jge .alloc
    test r15, r15
    jz .use_sl
    mov eax, [r15 + r12*4]
    test eax, eax
    js .use_sl
    cdqe
    add rbx, rax
    jmp .ntot
.use_sl:
    mov rdi, [r14 + r12*8]
    call PLT.strlen
    add rbx, rax
.ntot:
    inc r12d
    jmp .ltot
.alloc:
    mov [rsp + 8], rbx
    mov rax, [rsp + 0]
    mov rdi, [rax + SH_SRC]
    call PLT.free
    lea rdi, [rbx + 1]
    call PLT.malloc
    mov rcx, [rsp + 0]
    mov [rcx + SH_SRC], rax
    test rax, rax
    jz .done
    xor rbx, rbx                ; pos = 0
    xor r12d, r12d              ; i = 0
.lcp:
    cmp r12d, r13d
    jge .term
    test r15, r15
    jz .cp_sl
    mov eax, [r15 + r12*4]
    test eax, eax
    js .cp_sl
    cdqe
    jmp .do_cp
.cp_sl:
    mov rdi, [r14 + r12*8]
    call PLT.strlen
.do_cp:
    mov [rsp + 16], rax         ; n
    mov rcx, [rsp + 0]
    mov rdi, [rcx + SH_SRC]
    add rdi, rbx
    mov rsi, [r14 + r12*8]
    mov rdx, rax
    call PLT.memcpy
    add rbx, [rsp + 16]
    inc r12d
    jmp .lcp
.term:
    mov rcx, [rsp + 0]
    mov rax, [rcx + SH_SRC]
    mov byte [rax + rbx], 0
.done:
    add rsp, 24
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    pret
pendfunc glShaderSource

pfunc glCompileShader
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
    cmp ebx, FGL_MAX_SH
    jae .r
    imul rcx, rbx, SZ_SH
    lea rcx, [rax + CR_SH + rcx]
    cmp dword [rcx + SH_USED], 0
    je .r
    cmp qword [rcx + SH_SRC], 0
    je .r
    mov dword [rcx + SH_COMP], 1
.r: add rsp, 8
    pop rbx
    pret
pendfunc glCompileShader

pfunc glGetShaderiv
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
    cmp r12d, GL_COMPILE_STATUS
    jne .st
    test rax, rax
    jz .st
    cmp ebx, FGL_MAX_SH
    jae .st
    imul rdx, rbx, SZ_SH
    cmp dword [rax + CR_SH + rdx + SH_COMP], 0
    setne cl
.st:
    mov [r13], ecx
.r: add rsp, 8
    pop r13
    pop r12
    pop rbx
    pret
pendfunc glGetShaderiv

include 'libgl_prog33_p2b.inc'
