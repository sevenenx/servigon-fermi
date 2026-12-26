; =============================================================================
; fermi_glsl_expr_p2.inc - ex_load_unif_arr
; =============================================================================

; void ex_load_unif_arr(out=rdi, c=rsi, v=rdx, is_c=ecx, ci=r8d, idx=r9)
plfunc ex_load_unif_arr
    push rbx
    push r12
    push r13
    push r14
    push r15
    ; Frame 56B (odd pushes -> 56%16==8):
    ; [rsp]=idx, [rsp+8]=estr, [rsp+12]=n, [rsp+16]=kv, [rsp+20]=tmp,
    ; [rsp+24]=dim, [rsp+28]=k, [rsp+32]=off, [rsp+36]=row, [rsp+40]=col
    sub rsp, 56
    mov rbx, rdi                ; out
    mov r12, rsi                ; c
    mov r13, rdx                ; v
    mov r14d, ecx               ; is_c
    mov r15d, r8d               ; ci
    mov [rsp], r9               ; idx
    xor esi, esi
    mov edx, SZ_VAL
    call PLT.memset
    movzx eax, byte [r13 + VAR_TYPE]
    mov [rbx + VAL_TYPE], al
    mov ecx, 64
    cmp eax, FSC_TY_MAT4
    je .es_ok
    mov ecx, 48
    cmp eax, FSC_TY_MAT3
    je .es_ok
    mov ecx, 32
    cmp eax, FSC_TY_MAT2
    je .es_ok
    mov ecx, 16
.es_ok:
    mov [rsp + 8], ecx          ; estr
    test r14d, r14d
    jz .dyn
    ; Constant index
    imul r15d, ecx
    movzx eax, word [r13 + VAR_SLOT]
    add r15d, eax
    and r15d, 0xFFFF            ; off (uint16_t)
    cmp byte [r13 + VAR_TYPE], FSC_TY_MAT2
    jb .c_vec
    mov [rbx + VAL_CBOFF], r15w
    mov al, [r13 + VAR_BANK]
    mov [rbx + VAL_BANK], al
    mov byte [rbx + VAL_ISMAT], 1
    jmp .done
.c_vec:
    xor r14d, r14d
.cv_lp:
    movzx eax, byte [r13 + VAR_TYPE]
    cmp r14d, eax
    jge .done
    mov rdi, r12
    call PLT.fsc_alloc_r
    mov [rbx + VAL_R + r14], al
    mov rdi, r12
    mov rsi, OP_LDC32_BANK
    mov edx, eax
    movzx ecx, byte [r13 + VAR_BANK]
    lea r8d, [r15 + r14 * 4]
    call se_ldc
    inc r14d
    jmp .cv_lp
.dyn:
    movzx eax, byte [r13 + VAR_ARRLEN]
    cmp eax, 8
    jbe .n_ok
    mov eax, 8
.n_ok:
    mov [rsp + 12], eax         ; n
    mov rdi, r12
    call PLT.fsc_alloc_r
    mov [rsp + 16], eax         ; kv
    mov rdi, r12
    call PLT.fsc_alloc_r
    mov [rsp + 20], eax         ; tmp
    cmp byte [r13 + VAR_TYPE], FSC_TY_MAT2
    jb .dyn_vec
    mov eax, 4
    cmp byte [r13 + VAR_TYPE], FSC_TY_MAT4
    je .dim_ok
    mov eax, 3
    cmp byte [r13 + VAR_TYPE], FSC_TY_MAT3
    je .dim_ok
    mov eax, 2
.dim_ok:
    mov [rsp + 24], eax         ; dim
    mov byte [rbx + VAL_ISMAT], 2
    imul r14d, eax, 1
    imul r14d, eax              ; dim*dim
    xor r15d, r15d
.ma_lp:
    cmp r15d, r14d
    jge .mk_init
    mov rdi, r12
    call PLT.fsc_alloc_r
    mov [rbx + VAL_MATR + r15], al
    inc r15d
    jmp .ma_lp
.mk_init:
    mov dword [rsp + 28], 0     ; k = 0
.mk_lp:
    mov eax, [rsp + 28]
    cmp eax, [rsp + 12]
    jge .done
    imul eax, [rsp + 8]
    movzx edx, word [r13 + VAR_SLOT]
    add eax, edx
    and eax, 0xFFFF
    mov [rsp + 32], eax         ; off
    mov eax, [rsp + 28]
    test eax, eax
    jz .m_row0
    cvtsi2ss xmm0, eax
    movd edx, xmm0
    mov rdi, r12
    mov esi, [rsp + 16]
    call se_mov32i
    mov rdi, r12
    mov rsi, OP_FSETP
    mov edx, 2
    xor ecx, ecx
    mov rax, [rsp]
    movzx r8d, byte [rax + VAL_R]
    mov r9d, [rsp + 16]
    call se_setp
.m_row0:
    mov dword [rsp + 36], 0     ; row = 0
.mr_lp:
    mov eax, [rsp + 36]
    cmp eax, [rsp + 24]
    jge .mk_nx
    mov dword [rsp + 40], 0     ; col = 0
.mc_lp:
    mov ecx, [rsp + 40]
    cmp ecx, [rsp + 24]
    jge .mr_nx
    mov eax, [rsp + 36]
    imul eax, [rsp + 24]
    add eax, ecx
    movzx r14d, byte [rbx + VAL_MATR + rax] ; d
    mov edx, r14d
    cmp dword [rsp + 28], 0
    cmovne edx, [rsp + 20]      ; k==0 ? d : tmp
    mov eax, [rsp + 36]
    shl eax, 4
    lea r8d, [rax + rcx * 4]
    add r8d, [rsp + 32]
    mov rdi, r12
    mov rsi, OP_LDC32_BANK
    movzx ecx, byte [r13 + VAR_BANK]
    call se_ldc
    cmp dword [rsp + 28], 0
    je .mc_nx
    mov rdi, r12
    mov rsi, OP_SELP
    mov edx, r14d
    mov ecx, [rsp + 20]
    mov r8d, r14d
    xor r9d, r9d
    call se_dabc
.mc_nx:
    inc dword [rsp + 40]
    jmp .mc_lp
.mr_nx:
    inc dword [rsp + 36]
    jmp .mr_lp
.mk_nx:
    inc dword [rsp + 28]
    jmp .mk_lp
.dyn_vec:
    xor r15d, r15d

include 'fermi_glsl_expr_p2_s2.inc'
