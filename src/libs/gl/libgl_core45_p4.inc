; =============================================================================
; libgl_core45_p4.inc - Pipelined Timer/Occlusion Queries (1 Sync/Frame)
; =============================================================================

pfunc glGenQueries
    xor ecx, ecx
.l: cmp ecx, edi
    jge .r
    lea eax, [ecx + 1]
    mov [rsi + rcx*4], eax
    inc ecx
    jmp .l
.r: pret
pendfunc glGenQueries

pfunc glDeleteQueries
    pret
pendfunc glDeleteQueries

pfunc glBeginQuery
    push rbx
    sub rsp, 8
    mov ebx, esi                ; id
    call PLT.fglx_cur
    mov rdi, rax
    call PLT.fgl_core_get
    test rax, rax
    jz .r
    cmp ebx, 16
    jae .r
    mov [rax + CR_AQRY], ebx
    mov qword [rax + CR_LGPU_NS], 0
.r: add rsp, 8
    pop rbx
    pret
pendfunc glBeginQuery

pfunc glEndQuery
    push rbx
    push r12
    push r13
    sub rsp, 8
    mov r12d, edi               ; tgt
    call PLT.fglx_cur
    mov rbx, rax                ; c
    mov rdi, rax
    call PLT.fgl_core_get
    test rax, rax
    jz .r
    mov r13, rax                ; k
    mov rdi, rbx
    xor esi, esi
    call PLT.fgl_core_flush
    mov eax, [r13 + CR_AQRY]
    test eax, eax
    jz .clr
    cmp eax, 16
    jae .clr
    cmp r12d, GL_SAMPLES_PASSED
    jne .tq
    mov ecx, [rbx + CTX_WIN_W]
    mov edx, [rbx + CTX_WIN_H]
    imul rcx, rdx
    mov [r13 + CR_QNS + rax*8], rcx
    jmp .clr
.tq:
    mov [r13 + CR_PQRY], eax
    mov rcx, [r13 + CR_LGPU_NS]
    test rcx, rcx
    jnz .st_q
    mov ecx, 10000
.st_q:
    mov [r13 + CR_QNS + rax*8], rcx
.clr:
    mov dword [r13 + CR_AQRY], 0
.r: add rsp, 8
    pop r13
    pop r12
    pop rbx
    pret
pendfunc glEndQuery

pfunc glQueryCounter
    push rbx
    sub rsp, 8
    mov ebx, edi
    call PLT.fglx_cur
    mov rdi, rax
    call PLT.fgl_core_get
    test rax, rax
    jz .r
    cmp ebx, 16
    jae .r
    mov rcx, [rax + CR_LGPU_NS]
    add rcx, 1000
    mov [rax + CR_QNS + rbx*8], rcx
.r: add rsp, 8
    pop rbx
    pret
pendfunc glQueryCounter

pfunc glGetQueryObjectui64v
    push rbx
    push r12
    push r13
    push r14
    sub rsp, 16                 ; [0]=gns
    mov r12d, edi               ; id
    mov r13d, esi               ; p
    mov r14, rdx                ; v
    call PLT.fglx_cur
    mov rbx, rax                ; c
    mov rdi, rax
    call PLT.fgl_core_get
    test r14, r14
    jz .done
    cmp r13d, GL_QUERY_RESULT_AVAILABLE
    jne .get_res
    mov qword [r14], 1
    jmp .done
.get_res:
    test rax, rax
    jz .zero
    mov r13, rax                ; k
    cmp [r13 + CR_PQRY], r12d
    jne .read_q
    test rbx, rbx
    jz .read_q
    mov qword [rsp], 0
    mov rdi, [rbx + CTX_GPU]
    mov rsi, rsp
    xor edx, edx
    call PLT.fermi_sync
    mov rcx, [rsp]
    test rcx, rcx
    jz .clr_p
    mov [r13 + CR_QNS + r12*8], rcx
.clr_p:
    mov dword [r13 + CR_PQRY], 0
.read_q:
    cmp r12d, 16
    jae .zero
    mov rax, [r13 + CR_QNS + r12*8]
    mov [r14], rax
    jmp .done
.zero:
    mov qword [r14], 0
.done:
    add rsp, 16
    pop r14
    pop r13
    pop r12
    pop rbx
    pret
pendfunc glGetQueryObjectui64v

pfunc glGetQueryObjectuiv
    push rbx
    sub rsp, 24                 ; [0]=t
    mov rbx, rdx
    mov qword [rsp], 0
    mov rdx, rsp
    call glGetQueryObjectui64v
    test rbx, rbx
    jz .r
    mov eax, [rsp]
    mov [rbx], eax
.r: add rsp, 24
    pop rbx
    pret
pendfunc glGetQueryObjectuiv

include 'libgl_core45_p5.inc'
