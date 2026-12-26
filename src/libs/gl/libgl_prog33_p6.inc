; =============================================================================
; libgl_prog33_p6.inc - glUniformMatrix3fv & UBO/SSBO Buffer Base/Range
; =============================================================================

pfunc glUniformMatrix3fv
    sub rsp, 64                 ; [0..47]=rm[12]
    test rcx, rcx
    jz .r
    test esi, esi
    jle .r
    pxor xmm0, xmm0
    movups [rsp], xmm0
    movups [rsp + 16], xmm0
    movups [rsp + 32], xmm0
    test dl, dl
    jnz .tr
    ; col-major -> row-major padded to vec4
    mov eax, [rcx + 0]
    mov [rsp + 0], eax
    mov eax, [rcx + 12]
    mov [rsp + 4], eax
    mov eax, [rcx + 24]
    mov [rsp + 8], eax
    mov eax, [rcx + 4]
    mov [rsp + 16], eax
    mov eax, [rcx + 16]
    mov [rsp + 20], eax
    mov eax, [rcx + 28]
    mov [rsp + 24], eax
    mov eax, [rcx + 8]
    mov [rsp + 32], eax
    mov eax, [rcx + 20]
    mov [rsp + 36], eax
    mov eax, [rcx + 32]
    mov [rsp + 40], eax
    jmp .go
.tr:
    mov eax, [rcx + 0]
    mov [rsp + 0], eax
    mov eax, [rcx + 4]
    mov [rsp + 4], eax
    mov eax, [rcx + 8]
    mov [rsp + 8], eax
    mov eax, [rcx + 12]
    mov [rsp + 16], eax
    mov eax, [rcx + 16]
    mov [rsp + 20], eax
    mov eax, [rcx + 20]
    mov [rsp + 24], eax
    mov eax, [rcx + 24]
    mov [rsp + 32], eax
    mov eax, [rcx + 28]
    mov [rsp + 36], eax
    mov eax, [rcx + 32]
    mov [rsp + 40], eax
.go:
    mov rsi, rsp
    mov edx, 12
    call _set_u
.r: add rsp, 64
    pret
pendfunc glUniformMatrix3fv

pfunc glGetUniformBlockIndex
    xor eax, eax
    pret
pendfunc glGetUniformBlockIndex

pfunc glUniformBlockBinding
    pret
pendfunc glUniformBlockBinding

pfunc glBindBufferBase
    push rbx
    push r12
    push r13
    sub rsp, 8
    mov ebx, edi                ; target
    mov r12d, esi               ; index
    mov r13d, edx               ; buf
    call PLT.fglx_cur
    mov rdi, rax
    call PLT.fgl_core_get
    test rax, rax
    jz .r
    cmp r13d, FGL_MAX_BUFS
    jae .r
    imul rcx, r13, SZ_BUF
    mov rdx, [rax + CR_BUFS + rcx + BUF_VA]
    mov r8d, [rax + CR_BUFS + rcx + BUF_SIZE]
    cmp ebx, GL_SHADER_STORAGE_BUFFER
    jne .chk_ubo
    cmp r12d, 8
    jae .r
    mov [rax + CR_SSBOVA + r12*8], rdx
    mov [rax + CR_SSBOSZ + r12*4], r8d
    jmp .r
.chk_ubo:
    cmp ebx, GL_UNIFORM_BUFFER
    jne .r
    dec r12d
    cmp r12d, 4
    jae .r
    mov [rax + CR_UBOVA + r12*8], rdx
    mov [rax + CR_UBOSZ + r12*4], r8d
.r: add rsp, 8
    pop r13
    pop r12
    pop rbx
    pret
pendfunc glBindBufferBase

pfunc glBindBufferRange
    push rbx
    push r12
    push r13
    push r14
    push r15
    sub rsp, 8
    mov ebx, edi                ; target
    mov r12d, esi               ; index
    mov r13d, edx               ; buf
    mov r14, rcx                ; off
    mov r15, r8                 ; sz
    call PLT.fglx_cur
    mov rdi, rax
    call PLT.fgl_core_get
    test rax, rax
    jz .r
    cmp ebx, GL_UNIFORM_BUFFER
    jne .r
    dec r12d
    cmp r12d, 4
    jae .r
    cmp r13d, FGL_MAX_BUFS
    jae .r
    imul rcx, r13, SZ_BUF
    mov rdx, [rax + CR_BUFS + rcx + BUF_VA]
    add rdx, r14
    mov [rax + CR_UBOVA + r12*8], rdx
    mov [rax + CR_UBOSZ + r12*4], r15d
.r: add rsp, 8
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    pret
pendfunc glBindBufferRange
