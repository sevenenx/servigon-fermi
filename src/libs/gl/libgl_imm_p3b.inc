; =============================================================================
; libgl_imm_p3b.inc - glBegin & glEnd (Dynamic VRAM Arena Upload)
; =============================================================================

pfunc glBegin
    push rbx
    sub rsp, 8
    mov ebx, edi
    call PLT.fglx_cur
    test rax, rax
    jz .r
    mov dword [rax + CTX_IN_BEGIN], 1
    mov [rax + CTX_BEGIN_MODE], ebx
    cmp dword [rax + CTX_CUR_LIST], 0
    jne .st
    mov dword [rax + CTX_REC_N], 0
.st:
    mov ecx, [rax + CTX_REC_N]
    mov [rax + CTX_PRIM_START], ecx
.r: add rsp, 8
    pop rbx
    pret
pendfunc glBegin

pfunc glEnd
    push rbx
    push r12
    push r13
    sub rsp, 8
    call PLT.fglx_cur
    test rax, rax
    jz .r
    cmp dword [rax + CTX_IN_BEGIN], 0
    je .r
    mov rbx, rax
    mov dword [rbx + CTX_IN_BEGIN], 0
    mov rdi, rbx
    call _flush_prim_to_tris
    cmp dword [rbx + CTX_CUR_LIST], 0
    jne .r
    mov r12d, [rbx + CTX_REC_N]
    test r12d, r12d
    jz .r
    mov r13, r12
    shl r13, 6                  ; vb = rec_n * 64
    cmp qword [rbx + CTX_IMM_VA], 0
    jne .have_va
    mov rdi, [rbx + CTX_GPU]
    mov esi, FGLX_IMM_CAP
    mov edx, 4096
    xor ecx, ecx
    call PLT.fermi_alloc
    mov [rbx + CTX_IMM_VA], rax
.have_va:
    mov rax, [rbx + CTX_IMM_VA]
    test rax, rax
    jz .clr
    mov rcx, [rbx + CTX_IMM_POS]
    lea rdx, [rcx + r13]
    cmp rdx, FGLX_IMM_CAP
    ja .clr
    add rax, rcx                ; va
    mov r12, rax
    mov rdi, [rbx + CTX_GPU]
    mov rsi, r12
    mov rdx, [rbx + CTX_REC_V]
    mov rcx, r13
    call PLT.fermi_write
    mov rax, [rbx + CTX_IMM_POS]
    add rax, r13
    add rax, 255
    and rax, -256
    mov [rbx + CTX_IMM_POS], rax
    mov rdi, rbx
    mov rsi, r12
    mov edx, r13d
    mov ecx, [rbx + CTX_REC_N]
    xor r8d, r8d
    call fglx_queue_vbo
.clr:
    mov dword [rbx + CTX_REC_N], 0
.r: add rsp, 8
    pop r13
    pop r12
    pop rbx
    pret
pendfunc glEnd
