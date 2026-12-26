; =============================================================================
; libgl_core33_p2b.inc - glBufferData (VRAM Alloc & Generation Counter)
; =============================================================================

pfunc glBufferData
    push rbx
    push r12
    push r13
    push r14
    push r15
    sub rsp, 8
    mov r12d, edi               ; tgt
    mov r13, rsi                ; sz
    mov r14, rdx                ; data
    call PLT.fglx_cur
    mov rbx, rax                ; c
    mov rdi, rax
    call fgl_core_get
    test rax, rax
    jz .done
    test r13, r13
    jle .done
    mov rdi, rax
    mov esi, r12d
    call _c33_tgt_buf
    test eax, eax
    jz .done
    cmp eax, FGL_MAX_BUFS
    jae .done
    mov r15, [rbx + CTX_CORE]
    imul rax, rax, SZ_BUF
    lea r15, [r15 + CR_BUFS + rax] ; b
    cmp dword [r15 + BUF_IS_GTT], 0
    je .chk_va
    mov rdi, [rbx + CTX_GPU]
    lea rsi, [r15 + BUF_GTT]
    call PLT.fermi_gtt_free
    mov dword [r15 + BUF_IS_GTT], 0
    mov qword [r15 + BUF_CPU], 0
    mov qword [r15 + BUF_VA], 0
    jmp .alloc_b
.chk_va:
    mov rsi, [r15 + BUF_VA]
    test rsi, rsi
    jz .alloc_b
    mov rdi, [rbx + CTX_GPU]
    call PLT.fermi_free
.alloc_b:
    lea rsi, [r13 + 255]
    and rsi, -256
    mov rdi, [rbx + CTX_GPU]
    mov edx, 256
    xor ecx, ecx
    call PLT.fermi_alloc
    mov [r15 + BUF_VA], rax
    mov [r15 + BUF_SIZE], r13
    mov rdi, [r15 + BUF_CPU]
    call PLT.free
    mov edi, 1
    mov rsi, r13
    call PLT.calloc
    mov [r15 + BUF_CPU], rax
    inc dword [r15 + BUF_GEN]
    test r14, r14
    jz .done
    test rax, rax
    jz .done
    mov rdi, rax
    mov rsi, r14
    mov rdx, r13
    call PLT.memcpy
    mov rsi, [r15 + BUF_VA]
    test rsi, rsi
    jz .done
    mov rdi, [rbx + CTX_GPU]
    mov rdx, r14
    mov rcx, r13
    call PLT.fermi_write
.done:
    add rsp, 8
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    pret
pendfunc glBufferData
