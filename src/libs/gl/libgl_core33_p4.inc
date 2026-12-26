; =============================================================================
; libgl_core33_p4.inc - Vertex Attrib Array, Pointer & Divisor
; =============================================================================

pfunc glEnableVertexAttribArray
    push rbx
    sub rsp, 8
    mov ebx, edi
    call PLT.fglx_cur
    mov rdi, rax
    call fgl_core_get
    test rax, rax
    jz .r
    cmp ebx, 4
    jae .r
    mov ecx, [rax + CR_BVAO]
    imul rcx, rcx, SZ_VAO
    lea rcx, [rax + CR_VAOS + rcx]
    mov dword [rcx + VAO_PK_GEN], 0
    shl rbx, 5                  ; idx * 32 (SZ_ATTR)
    mov dword [rcx + rbx + ATR_EN], 1
.r: add rsp, 8
    pop rbx
    pret
pendfunc glEnableVertexAttribArray

pfunc glDisableVertexAttribArray
    push rbx
    sub rsp, 8
    mov ebx, edi
    call PLT.fglx_cur
    mov rdi, rax
    call fgl_core_get
    test rax, rax
    jz .r
    cmp ebx, 4
    jae .r
    mov ecx, [rax + CR_BVAO]
    imul rcx, rcx, SZ_VAO
    lea rcx, [rax + CR_VAOS + rcx]
    mov dword [rcx + VAO_PK_GEN], 0
    shl rbx, 5
    mov dword [rcx + rbx + ATR_EN], 0
.r: add rsp, 8
    pop rbx
    pret
pendfunc glDisableVertexAttribArray

pfunc glVertexAttribPointer
    push rbx
    push r12
    push r13
    push r14
    mov ebx, edi                ; idx
    mov r12d, esi               ; sz
    mov r13d, r8d               ; stride
    mov r14, r9                 ; ptr
    call PLT.fglx_cur
    mov rdi, rax
    call fgl_core_get
    test rax, rax
    jz .r
    cmp ebx, 4
    jae .r
    mov ecx, [rax + CR_BVAO]
    imul rcx, rcx, SZ_VAO
    lea rcx, [rax + CR_VAOS + rcx]
    mov dword [rcx + VAO_PK_GEN], 0
    shl rbx, 5
    add rcx, rbx
    mov edx, [rax + CR_BVBO]
    mov [rcx + ATR_BUF], edx
    mov edx, r12d
    cmp edx, 4
    jle .cp_ok
    mov edx, 4
.cp_ok:
    mov [rcx + ATR_COMPS], edx
    test r13d, r13d
    jnz .st_ok
    lea r13d, [r12d*4]
.st_ok:
    mov [rcx + ATR_STRIDE], r13d
    mov [rcx + ATR_OFF], r14
.r: pop r14
    pop r13
    pop r12
    pop rbx
    pret
pendfunc glVertexAttribPointer

pfunc glVertexAttribDivisor
    push rbx
    push r12
    mov ebx, edi
    mov r12d, esi
    call PLT.fglx_cur
    mov rdi, rax
    call fgl_core_get
    test rax, rax
    jz .r
    cmp ebx, 4
    jae .r
    mov ecx, [rax + CR_BVAO]
    imul rcx, rcx, SZ_VAO
    lea rcx, [rax + CR_VAOS + rcx]
    shl rbx, 5
    mov [rcx + rbx + ATR_DIV], r12d
.r: pop r12
    pop rbx
    pret
pendfunc glVertexAttribDivisor

include 'libgl_core33_p4b.inc'
