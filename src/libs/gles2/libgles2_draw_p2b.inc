; =============================================================================
; libgles2_draw_p2b.inc - fgl_submit_custom_draw Setup & Expansion (libGLESv2)
; =============================================================================

pfunc fgl_submit_custom_draw
    push rbx
    push r12
    push r13
    push r14
    push r15
    sub rsp, 88                 ; [rsp+0..31]=params, [rsp+32]=max_v, [rsp+36]=n_idx,
                                ; [rsp+40]=vbytes, [rsp+48]=ibytes, [rsp+56]=v_va, [rsp+64]=i_va, [rsp+72]=vpack
    test rdi, rdi
    jz .done
    test r8d, r8d
    jle .done
    cmp dword [rdi + CTX_N_CDRAWS], FGL_MAX_DRAWS
    jae .done
    mov eax, [rdi + CTX_CUR_PROG]
    test eax, eax
    jz .done
    cmp eax, FGL_MAX_PROGS
    jae .done
    mov rbx, rdi                ; c
    imul rax, rax, SZ_FGL_PROG
    lea r12, [rbx + CTX_PROGS + rax] ; pr
    cmp dword [r12 + PROG_LINKED], 0
    je .done
    mov [rsp], esi              ; mode
    mov [rsp + 4], edx          ; indexed
    mov [rsp + 8], ecx          ; first
    mov [rsp + 12], r8d         ; count
    mov [rsp + 16], r9d         ; idx_type
    mov r13, [rbp + 16]         ; indices (7th arg)
    cmp qword [rbx + CTX_SCRATCH_VBO_VA], 0
    jne .chk_ibo_va
    mov rdi, [rbx + CTX_GPU]
    mov esi, SCRATCH_VBO_CAP
    mov edx, 4096
    xor ecx, ecx
    call PLT.fermi_alloc
    mov [rbx + CTX_SCRATCH_VBO_VA], rax
.chk_ibo_va:
    cmp qword [rbx + CTX_SCRATCH_IBO_VA], 0
    jne .chk_va_ok
    mov rdi, [rbx + CTX_GPU]
    mov esi, SCRATCH_IBO_CAP
    mov edx, 4096
    xor ecx, ecx
    call PLT.fermi_alloc
    mov [rbx + CTX_SCRATCH_IBO_VA], rax
.chk_va_ok:
    cmp qword [rbx + CTX_SCRATCH_VBO_VA], 0
    je .done
    cmp qword [rbx + CTX_SCRATCH_IBO_VA], 0
    je .done
    xor eax, eax
    cmp dword [rsp + 4], 0
    je .set_ib
    mov rax, r13
    mov ecx, [rbx + CTX_BOUND_IBO]
    test ecx, ecx
    jz .chk_ib
    imul rcx, rcx, SZ_FGL_BUF
    mov rdx, [rbx + CTX_BUFS + rcx + BUF_CPU_DATA]
    test rdx, rdx
    jz .chk_ib
    add rax, rdx
.chk_ib:
    test rax, rax
    jz .done
.set_ib:
    mov [rsp + 24], rax         ; ib_ptr
    mov eax, [rsp + 12]
    imul rdi, rax, 12
    call PLT.malloc
    test rax, rax
    jz .done
    mov r14, rax                ; tri_idx
    mov rdi, rsp
    mov rsi, r14
    lea rdx, [rsp + 32]         ; &max_v
    call _expand_prims
    mov [rsp + 36], eax         ; n_idx
    test eax, eax
    jnz .pack
    mov rdi, r14
    call PLT.free
    jmp .done
.pack:
    mov r15d, [rsp + 32]
    inc r15d                    ; nv = max_v + 1
    mov rax, r15
    shl rax, 6                  ; vbytes = nv * 64
    mov [rsp + 40], rax
    mov ecx, [rsp + 36]
    shl rcx, 2                  ; ibytes = n_idx * 4
    mov [rsp + 48], rcx
    add rax, [rbx + CTX_SCRATCH_VBO_POS]
    cmp rax, SCRATCH_VBO_CAP
    ja .do_flush
    add rcx, [rbx + CTX_SCRATCH_IBO_POS]
    cmp rcx, SCRATCH_IBO_CAP
    jbe .alloc_vp
.do_flush:
    mov rdi, rbx
    call PLT.fgl_flush_frame
.alloc_vp:
    mov rdi, r15
    shl rdi, 4
    mov esi, 4
    call PLT.calloc
    test rax, rax
    jnz .do_pack
    mov rdi, r14
    call PLT.free
    jmp .done
.do_pack:
    mov [rsp + 72], rax         ; vpack
    mov rdi, rbx
    mov rsi, r12
    mov rdx, rax
    mov ecx, r15d
    call _pack_verts
    include 'libgles2_draw_p3.inc'
.done:
    add rsp, 88
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    pret
pendfunc fgl_submit_custom_draw
