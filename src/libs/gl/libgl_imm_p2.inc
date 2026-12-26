; =============================================================================
; libgl_imm_p2.inc - _flush_prim_to_tris & Immediate Vertex Attributes
; =============================================================================

plfunc _flush_prim_to_tris
    push rbx
    push r12
    push r13
    push r14
    push r15
    sub rsp, 8
    mov rbx, rdi
    mov r12d, [rbx + CTX_PRIM_START]
    mov r13d, [rbx + CTX_REC_N]
    sub r13d, r12d              ; cnt = rec_n - start
    cmp r13d, 3
    jb .reset_only
    cmp dword [rbx + CTX_BEGIN_MODE], GL_TRIANGLES
    jne .need_tri
    mov eax, r13d
    xor edx, edx
    mov ecx, 3
    div ecx
    imul eax, eax, 3
    add eax, r12d
    mov [rbx + CTX_REC_N], eax
    jmp .done
.reset_only:
    mov [rbx + CTX_REC_N], r12d
    jmp .done
.need_tri:
    mov rdi, r13
    shl rdi, 6
    call PLT.malloc
    test rax, rax
    jz .reset_only
    mov r14, rax                ; src
    mov rdi, r14
    mov rax, r12
    shl rax, 6
    mov rsi, [rbx + CTX_REC_V]
    add rsi, rax
    mov rdx, r13
    shl rdx, 6
    call PLT.memcpy
    mov [rbx + CTX_REC_N], r12d
    mov eax, [rbx + CTX_BEGIN_MODE]
    cmp eax, GL_QUADS
    je .m_quads
    cmp eax, GL_QUAD_STRIP
    je .m_qstrip
    cmp eax, GL_TRIANGLE_STRIP
    je .m_tstrip
    cmp eax, GL_TRIANGLE_FAN
    je .m_tfan
    cmp eax, GL_POLYGON
    je .m_tfan
    jmp .free_src
.m_quads:
    xor r15d, r15d
.lq: lea eax, [r15d + 3]
    cmp eax, r13d
    jae .free_src
    mov rax, r15
    shl rax, 6
    lea r12, [r14 + rax]
    mov rdi, rbx
    mov rsi, r12
    call _push_v
    mov rdi, rbx
    lea rsi, [r12 + 64]
    call _push_v
    mov rdi, rbx
    lea rsi, [r12 + 128]
    call _push_v
    mov rdi, rbx
    mov rsi, r12
    call _push_v
    mov rdi, rbx
    lea rsi, [r12 + 128]
    call _push_v
    mov rdi, rbx
    lea rsi, [r12 + 192]
    call _push_v
    add r15d, 4
    jmp .lq
.m_qstrip:
    xor r15d, r15d
.lqs: lea eax, [r15d + 3]
    cmp eax, r13d
    jae .free_src
    mov rax, r15
    shl rax, 6
    lea r12, [r14 + rax]
    mov rdi, rbx
    mov rsi, r12
    call _push_v
    mov rdi, rbx
    lea rsi, [r12 + 64]
    call _push_v
    mov rdi, rbx
    lea rsi, [r12 + 192]
    call _push_v
    mov rdi, rbx
    mov rsi, r12
    call _push_v
    mov rdi, rbx
    lea rsi, [r12 + 192]
    call _push_v
    mov rdi, rbx
    lea rsi, [r12 + 128]
    call _push_v
    add r15d, 2
    jmp .lqs
.m_tstrip:
    xor r15d, r15d
.lts: lea eax, [r15d + 2]
    cmp eax, r13d
    jae .free_src
    mov rax, r15
    shl rax, 6
    lea r12, [r14 + rax]
    test r15d, 1
    jnz .lts_odd
    mov rdi, rbx
    mov rsi, r12
    call _push_v
    mov rdi, rbx
    lea rsi, [r12 + 64]
    call _push_v
    jmp .lts_2
.lts_odd:
    mov rdi, rbx
    lea rsi, [r12 + 64]
    call _push_v
    mov rdi, rbx
    mov rsi, r12
    call _push_v
.lts_2:
    mov rdi, rbx
    lea rsi, [r12 + 128]
    call _push_v
    inc r15d
    jmp .lts
.m_tfan:
    mov r15d, 1
.ltf: lea eax, [r15d + 1]
    cmp eax, r13d
    jae .free_src
    mov rdi, rbx
    mov rsi, r14
    call _push_v
    mov rax, r15
    shl rax, 6
    lea r12, [r14 + rax]
    mov rdi, rbx
    mov rsi, r12
    call _push_v
    mov rdi, rbx
    lea rsi, [r12 + 64]
    call _push_v
    inc r15d
    jmp .ltf
.free_src:
    mov rdi, r14
    call PLT.free
.done:
    add rsp, 8
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    pret
pendfunc _flush_prim_to_tris
