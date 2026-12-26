; =============================================================================
; vk_spirv_sm21_p2.inc - spv_cmp_code, spv_emit_phi, spv_ensure_reg & pass 1
; =============================================================================

; uint32_t spv_cmp_code(op=edi, int *is_int=rsi)
plfunc spv_cmp_code
    mov dword [rsi], 0
    mov eax, 1
    cmp edi, 184
    je .r
    mov eax, 2
    cmp edi, 180
    je .r
    mov eax, 3
    cmp edi, 188
    je .r
    mov eax, 4
    cmp edi, 186
    je .r
    mov eax, 5
    cmp edi, 182
    je .r
    mov eax, 6
    cmp edi, 190
    je .r
    mov dword [rsi], 1
    mov eax, 1
    cmp edi, 176
    je .r
    cmp edi, 177
    je .r
    mov eax, 2
    cmp edi, 170
    je .r
    mov eax, 3
    cmp edi, 178
    je .r
    cmp edi, 179
    je .r
    mov eax, 4
    cmp edi, 172
    je .r
    cmp edi, 173
    je .r
    mov eax, 5
    cmp edi, 171
    je .r
    mov eax, 6
    cmp edi, 174
    je .r
    cmp edi, 175
    je .r
    xor eax, eax
.r:
    pret
pendfunc spv_cmp_code

; void spv_emit_phi(frame_rsp=rdi)
plfunc spv_emit_phi
    push rbx
    push r12
    push r13
    push r14
    push r15
    sub rsp, 8
    mov rbx, rdi                ; caller frame base
    xor r12d, r12d              ; i = 0
.ilp:
    cmp r12d, [rbx + ST_V5 + TBL_NPHI]
    jge .done
    imul r13, r12, SZ_PHI
    lea r13, [rbx + ST_V5 + TBL_PHIS + r13] ; p
    xor r14d, r14d              ; k = 0
.klp:
    cmp r14d, [r13 + PHI_NP]
    jae .inx
    mov eax, [rbx + ST_CURLBL]
    cmp [r13 + PHI_BLK + r14 * 4], eax
    jne .knx
    mov r15d, [r13 + PHI_VAL + r14 * 4]
    cmp r15d, MAX_SPV_ID
    jae .knx
    mov rcx, [rbx + ST_N]
    cmp rcx, [rbx + ST_MAXINS]
    jae .knx
    mov eax, [rbx + ST_IDS + r15 * 8] ; kind
    mov edx, [rbx + ST_IDS + r15 * 8 + 4] ; val
    cmp eax, 3
    jne .c4
    mov edi, [r13 + PHI_REG]
    mov esi, edx
    call sp_mov32i
    jmp .em
.c4:
    cmp eax, 4
    jne .knx
    mov rdi, OP_MOV
    mov esi, [r13 + PHI_REG]
    call sp_ds26
.em:
    mov rcx, [rbx + ST_N]
    mov rdx, [rbx + ST_OUT]
    mov [rdx + rcx * 8], rax
    inc rcx
    mov [rbx + ST_N], rcx
.knx:
    inc r14d
    jmp .klp
.inx:
    inc r12d
    jmp .ilp
.done:
    add rsp, 8
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    pret
pendfunc spv_emit_phi

; int spv_ensure_reg(frame=rdi, id=esi, uint32_t *ro=rdx) -> 0 ok, -1 err
plfunc spv_ensure_reg
    push rbx
    push r12
    push r13
    sub rsp, 8
    mov rbx, rdi
    mov r12d, esi
    mov r13, rdx
    cmp r12d, MAX_SPV_ID
    jae .err
    mov eax, [rbx + ST_IDS + r12 * 8]
    cmp eax, 3
    jne .chk4
    mov rcx, [rbx + ST_N]
    cmp rcx, [rbx + ST_MAXINS]
    jae .err
    mov edi, [rbx + ST_NEXTR]
    inc dword [rbx + ST_NEXTR]
    mov esi, [rbx + ST_IDS + r12 * 8 + 4]
    mov dword [rbx + ST_IDS + r12 * 8], 4
    mov [rbx + ST_IDS + r12 * 8 + 4], edi
    call sp_mov32i
    mov rcx, [rbx + ST_N]
    mov rdx, [rbx + ST_OUT]
    mov [rdx + rcx * 8], rax
    inc rcx
    mov [rbx + ST_N], rcx
    mov eax, 4
.chk4:
    cmp eax, 4
    jne .err
    mov eax, [rbx + ST_IDS + r12 * 8 + 4]
    mov [r13], eax
    xor eax, eax
    jmp .ret
.err:
    mov eax, -1
.ret:
    add rsp, 8
    pop r13
    pop r12
    pop rbx
    pret
pendfunc spv_ensure_reg

; int spv_emit1(frame=rdi, ins=rsi) -> 0 ok, -1 err
plfunc spv_emit1
    mov rcx, [rdi + ST_N]
    cmp rcx, [rdi + ST_MAXINS]
    jae .err
    mov rdx, [rdi + ST_OUT]
    mov [rdx + rcx * 8], rsi
    inc rcx
    mov [rdi + ST_N], rcx
    xor eax, eax
    pret
.err:
    mov eax, -1
    pret
pendfunc spv_emit1


include 'vk_spirv_sm21_p2_s2.inc'
