; =============================================================================
; libgles2_draw_p2.inc - Canonical 64B Vertex Attribute Packing (libGLESv2)
; =============================================================================

; static void _pack_verts(fgl_ctx_t *c, fgl_prog_t *pr, float *vpack, uint32_t nv)
plfunc _pack_verts
    push rbx
    push r12
    push r13
    push r14
    push r15
    sub rsp, 24                 ; [rsp]=slot, [rsp+4]=nv, [rsp+8]=vpack
    mov rbx, rdi                ; c
    mov r12, rsi                ; pr
    mov [rsp + 8], rdx          ; vpack
    mov [rsp + 4], ecx          ; nv
    xor eax, eax
    mov r8d, 0x3F800000
    mov r9, rdx
.wloop:
    cmp eax, ecx
    jae .slots
    mov [r9 + 12], r8d
    mov [r9 + 44], r8d
    add r9, 64
    inc eax
    jmp .wloop
.slots:
    mov dword [rsp], 0          ; slot = 0
.sloop:
    mov esi, [rsp]
    cmp esi, 4
    jae .done
    mov rdi, r12
    call _src_idx_for_slot
    test eax, eax
    js .snext
    cmp eax, 8
    jge .snext
    shl rax, 5
    lea r13, [rbx + CTX_ATTRIBS + rax] ; at
    cmp dword [r13 + ATTR_ENABLED], 0
    je .snext
    mov r14, [r13 + ATTR_OFFSET] ; src
    mov eax, [r13 + ATTR_VBO]
    test eax, eax
    jz .chk_src
    cmp eax, FGL_MAX_OBJS
    jae .chk_src
    imul rax, rax, SZ_FGL_BUF
    mov rcx, [rbx + CTX_BUFS + rax + BUF_CPU_DATA]
    test rcx, rcx
    jz .chk_src
    add r14, rcx
.chk_src:
    test r14, r14
    jz .snext
    movsxd r15, dword [r13 + ATTR_STRIDE]
    test r15, r15
    jnz .got_st
    movsxd r15, dword [r13 + ATTR_SIZE]
    shl r15, 2
.got_st:
    mov r8d, [r13 + ATTR_SIZE]  ; nc
    cmp r8d, 4
    jle .got_nc
    mov r8d, 4
.got_nc:
    mov r9d, [rsp]
    shl r9d, 4                  ; slot * 16 bytes
    mov rdi, [rsp + 8]
    add rdi, r9                 ; dst base
    mov r10d, [rsp + 4]         ; nv
    xor ecx, ecx                ; v = 0
.vloop:
    cmp ecx, r10d
    jae .snext
    xor edx, edx                ; k = 0
.kloop:
    cmp edx, r8d
    jge .vnext
    mov eax, [r14 + rdx*4]
    mov [rdi + rdx*4], eax
    inc edx
    jmp .kloop
.vnext:
    add r14, r15
    add rdi, 64
    inc ecx
    jmp .vloop
.snext:
    inc dword [rsp]
    jmp .sloop
.done:
    add rsp, 24
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    pret
pendfunc _pack_verts
