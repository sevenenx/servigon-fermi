; =============================================================================
; libgl_core33_p5.inc - Cached Packed VAO VRAM Buffer, Core Draw & Lazy Flush
; =============================================================================

; static uint64_t _pack_vao(fglx_ctx_t *c, fgl_core_t *k, uint32_t nv, uint32_t *out_bytes)
plfunc _pack_vao
    push rbx
    push r12
    push r13
    push r14
    push r15
    sub rsp, 40                 ; [0]=out_bytes, [8]=b0, [12]=g, [16]=nv, [24]=pk, [32]=i
    mov rbx, rdi                ; c
    mov r12, rsi                ; k
    mov [rsp + 16], edx         ; nv
    mov [rsp + 0], rcx          ; out_bytes
    mov eax, [r12 + CR_BVAO]
    imul rax, rax, SZ_VAO
    lea r13, [r12 + CR_VAOS + rax] ; v
    mov r14d, [r13 + ATR_BUF]   ; b0
    mov [rsp + 8], r14d
    ; Fast path 1: direct 64B-stride VBO
    cmp dword [r13 + ATR_EN], 0
    je .chk_cache
    cmp dword [r13 + ATR_STRIDE], 64
    jne .chk_cache
    cmp qword [r13 + ATR_OFF], 0
    jne .chk_cache
    test r14d, r14d
    jz .chk_cache
    imul rax, r14, SZ_BUF
    mov rdx, [r12 + CR_BUFS + rax + BUF_VA]
    test rdx, rdx
    jz .chk_cache
    mov ecx, [r12 + CR_BUFS + rax + BUF_SIZE]
    mov rax, [rsp + 0]
    mov [rax], ecx
    mov rax, rdx
    jmp .ret
.chk_cache:
    ; Fast path 2 (v5.0): cached packed VAO VRAM buffer!
    xor eax, eax
    test r14d, r14d
    jz .set_g
    imul rcx, r14, SZ_BUF
    mov eax, [r12 + CR_BUFS + rcx + BUF_GEN]
    or eax, 1
.set_g:
    mov [rsp + 12], eax         ; g
    test eax, eax
    jz .repack
    cmp qword [r13 + VAO_PK_VA], 0
    je .repack
    mov edx, [rsp + 16]         ; nv
    cmp [r13 + VAO_PK_NV], edx
    jb .repack
    cmp [r13 + VAO_PK_VBO], r14d
    jne .repack
    cmp [r13 + VAO_PK_GEN], eax
    jne .repack
    mov ecx, [r13 + VAO_PK_BYTES]
    mov rdx, [rsp + 0]
    mov [rdx], ecx
    mov rax, [r13 + VAO_PK_VA]
    jmp .ret
.repack:
    mov edi, [rsp + 16]         ; nv
    mov esi, 64
    call PLT.calloc
    test rax, rax
    jz .ret
    mov [rsp + 24], rax         ; pk
    mov dword [rsp + 32], 0     ; i = 0
.li:
    mov eax, [rsp + 32]
    cmp eax, [rsp + 16]
    jae .upload
    mov rdx, rax
    shl rdx, 6
    add rdx, [rsp + 24]         ; &pk[i*16]
    mov ecx, 0x3F800000
    mov [rdx + 12], ecx         ; p.w = 1
    mov [rdx + 24], ecx         ; n.z = 1
    mov [rdx + 32], ecx         ; c.r..a = 1
    mov [rdx + 36], ecx
    mov [rdx + 40], ecx
    mov [rdx + 44], ecx
    xor r15d, r15d              ; a = 0..3
.la:
    mov rax, r15
    shl rax, 5
    lea r14, [r13 + rax]        ; &v->a[a]
    cmp dword [r14 + ATR_EN], 0
    je .na
    mov ecx, [r14 + ATR_BUF]
    test ecx, ecx
    jz .na
    imul rcx, rcx, SZ_BUF
    lea rcx, [r12 + CR_BUFS + rcx] ; buf
    mov rsi, [rcx + BUF_CPU]
    test rsi, rsi
    jz .na
    mov eax, [rsp + 32]         ; i
    movsxd rdx, dword [r14 + ATR_STRIDE]
    imul rax, rdx
    add rax, [r14 + ATR_OFF]    ; off
    movsxd rdx, dword [r14 + ATR_COMPS]
    shl rdx, 2                  ; comps * 4
    lea r8, [rax + rdx]
    cmp r8, [rcx + BUF_SIZE]
    ja .na
    add rsi, rax
    mov eax, [rsp + 32]
    shl rax, 6
    mov rdi, [rsp + 24]
    add rdi, rax
    mov rax, r15
    shl rax, 4
    add rdi, rax
    call PLT.memcpy
.na:
    inc r15d
    cmp r15d, 4
    jb .la
    inc dword [rsp + 32]
    jmp .li
.upload:
    mov rsi, [r13 + VAO_PK_VA]
    test rsi, rsi
    jz .alloc_pk
    mov rdi, [rbx + CTX_GPU]
    call PLT.fermi_free
.alloc_pk:
    mov r14d, [rsp + 16]        ; nv
    shl r14, 6                  ; bytes = nv * 64
    mov rdi, [rbx + CTX_GPU]
    mov rsi, r14
    mov edx, 256
    xor ecx, ecx
    call PLT.fermi_alloc
    mov [r13 + VAO_PK_VA], rax
    mov [r13 + VAO_PK_BYTES], r14d
    mov ecx, [rsp + 16]
    mov [r13 + VAO_PK_NV], ecx
    mov ecx, [rsp + 8]
    mov [r13 + VAO_PK_VBO], ecx
    mov ecx, [rsp + 12]
    mov [r13 + VAO_PK_GEN], ecx
    test rax, rax
    jz .free_pk
    mov rdi, [rbx + CTX_GPU]
    mov rsi, rax
    mov rdx, [rsp + 24]
    mov rcx, r14
    call PLT.fermi_write
.free_pk:
    mov rdi, [rsp + 24]
    call PLT.free
    mov rax, [rsp + 0]
    mov [rax], r14d
    mov rax, [r13 + VAO_PK_VA]
.ret:
    add rsp, 40
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    pret
pendfunc _pack_vao

include 'libgl_core33_p6.inc'
