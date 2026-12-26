; =============================================================================
; fermi_glsl_v5_lang_p3.inc - fsc_v5_call_fn
; =============================================================================

; int fsc_v5_call_fn(c=rdi, name=rsi, args=rdx, arg_names=rcx, na=r8d, res=r9)
pfunc fsc_v5_call_fn
    push rbx
    push r12
    push r13
    push r14
    push r15
    ; Frame 296B (odd 5 pushes -> 296%16==8):
    ; [rsp+0..63]    = sid[64]
    ; [rsp+64..127]  = prev_patches[8] (64B)
    ; [rsp+128..155] = prev_ret (28B)
    ; [rsp+160..207] = pvars[6] (48B)
    ; [rsp+208] = sp, [rsp+216] = args, [rsp+224] = arg_names, [rsp+232] = res
    ; [rsp+240] = ssy_idx, [rsp+248] = end_idx
    ; [rsp+256] = stok, [rsp+260] = snum, [rsp+264] = sv, [rsp+268] = prev_in_fn
    ; [rsp+272] = prev_nret, [rsp+276] = na
    sub rsp, 296
    mov rbx, rdi                ; c
    mov r12, rsi                ; name
    mov [rsp + 216], rdx        ; args
    mov [rsp + 224], rcx        ; arg_names
    mov [rsp + 276], r8d        ; na
    mov [rsp + 232], r9         ; res
    xor r13d, r13d
.flp:
    cmp r13d, [rbx + CTX_NFNS]
    jae .ret0
    imul rax, r13, SZ_FN
    lea rdi, [rbx + CTX_FNS + rax]
    mov rsi, r12
    call PLT.strcmp
    test eax, eax
    jz .found
    inc r13d
    jmp .flp
.found:
    imul rax, r13, SZ_FN
    lea r12, [rbx + CTX_FNS + rax] ; fn
    ; Save lexer & fn context
    mov rax, [rbx + CTX_P]
    mov [rsp + 208], rax
    mov eax, [rbx + CTX_TOK]
    mov [rsp + 256], eax
    mov eax, [rbx + CTX_NUM]
    mov [rsp + 260], eax
    mov eax, [rbx + CTX_NVARS]
    mov [rsp + 264], eax
    mov eax, [rbx + CTX_INFN]
    mov [rsp + 268], eax
    mov eax, [rbx + CTX_NFNRET]
    mov [rsp + 272], eax
    mov rdi, rsp
    lea rsi, [rbx + CTX_ID]
    mov edx, 64
    call PLT.memcpy
    lea rdi, [rsp + 128]
    lea rsi, [rbx + CTX_FNRET]
    mov edx, SZ_VAL
    call PLT.memcpy
    lea rdi, [rsp + 64]
    lea rsi, [rbx + CTX_FNPATCH]
    mov edx, 64
    call PLT.memcpy
    ; Init fn_ret
    lea rdi, [rbx + CTX_FNRET]
    xor esi, esi
    mov edx, SZ_VAL
    call PLT.memset
    mov al, [r12 + FN_RETTYPE]
    mov [rbx + CTX_FNRET + VAL_TYPE], al
    xor r13d, r13d
.r_al:
    movzx eax, byte [r12 + FN_RETTYPE]
    cmp r13d, eax
    jge .set_if
    mov rdi, rbx
    call PLT.fsc_alloc_r
    mov [rbx + CTX_FNRET + VAL_R + r13], al
    inc r13d
    jmp .r_al
.set_if:
    mov dword [rbx + CTX_INFN], 1
    mov dword [rbx + CTX_NFNRET], 0
    lea rdi, [rsp + 160]
    xor esi, esi
    mov edx, 48
    call PLT.memset
    xor r13d, r13d              ; i = 0
.par_lp:
    movzx eax, byte [r12 + FN_NPARAMS]
    cmp r13d, eax
    jge .run_body
    cmp r13d, [rsp + 276]
    jge .run_body
    mov eax, [rbx + CTX_NVARS]
    cmp eax, FSC_MAX_VARS
    jae .e53
    imul r14, rax, SZ_VAR
    inc eax
    mov [rbx + CTX_NVARS], eax
    lea r14, [rbx + CTX_VARS + r14] ; v
    mov rdi, r14
    xor esi, esi
    mov edx, SZ_VAR
    call PLT.memset
    imul rax, r13, 24
    mov rdi, r14
    lea rsi, [r12 + FN_PNAME + rax]
    mov edx, 31
    call lg_cpy
    mov byte [r14 + VAR_KIND], FSC_VK_LOCAL
    mov al, [r12 + FN_PTYPE + r13]
    mov [r14 + VAR_TYPE], al
    xor r15d, r15d
.pk_lp:
    movzx eax, byte [r14 + VAR_TYPE]
    cmp r15d, eax
    jge .p_st
    mov rdi, rbx
    call PLT.fsc_alloc_r
    mov [r14 + VAR_REGS + r15], al
    cmp byte [r12 + FN_PQUAL + r13], 1
    je .pk_nx
    imul rdx, r13, SZ_VAL
    add rdx, [rsp + 216]
    xor ecx, ecx
    cmp byte [rdx + VAL_TYPE], 1
    cmovne ecx, r15d
    mov rdi, rbx
    mov rsi, OP_MOV
    movzx ecx, byte [rdx + VAL_R + rcx]
    mov edx, eax
    call se_ds26
.pk_nx:
    inc r15d
    jmp .pk_lp
.p_st:
    mov [rsp + 160 + r13 * 8], r14
    inc r13d
    jmp .par_lp
.e53:
    mov dword [rbx + CTX_ERR], -53
.run_body:
    mov rax, [rbx + CTX_NINSNS]
    mov [rsp + 240], rax        ; ssy_idx
    mov rdi, rbx
    mov rsi, OP_SSY
    call PLT.fsc_emit
    mov rax, [r12 + FN_BODYP]
    mov [rbx + CTX_P], rax
    mov rdi, rbx
    call PLT.fsc_lex_next
    mov rdi, rbx
    call PLT.fsc_parse_stmt
    mov rax, [rbx + CTX_NINSNS]
    mov [rsp + 248], rax        ; end_idx
    mov rdi, rbx
    mov rsi, OP_NOP_S
    call PLT.fsc_emit
    xor r13d, r13d
.pt_lp:
    cmp r13d, [rbx + CTX_NFNRET]
    jge .pt_ssy
    lea rdi, [rbx + CTX_INSNS]
    mov rsi, [rbx + CTX_FNPATCH + r13 * 8]
    mov rdx, [rsp + 248]
    call se_patch_rel
    inc r13d
    jmp .pt_lp
.pt_ssy:
    lea rdi, [rbx + CTX_INSNS]
    mov rsi, [rsp + 240]
    mov rdx, [rsp + 248]
    inc rdx
    call se_patch_rel
    ; Copy back out/inout params
    xor r13d, r13d

include 'fermi_glsl_v5_lang_p3_s2.inc'
