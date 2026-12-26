; =============================================================================
; vk_spirv_gfx_p2.inc - sg_do_tex & sg_do_ext helpers
; =============================================================================

; void sg_do_tex(frame=rdi, rid=esi, sid=edx, cid=ecx, dref_id=r8d)
plfunc sg_do_tex
    push rbx
    push r12
    push r13
    push r14
    push r15
    sub rsp, 24                 ; [rsp]=unit, [rsp+4]=d4, [rsp+8]=uv/dr, [rsp+12]=dref_id
    mov rbx, rdi
    mov [rsp + 12], r8d         ; dref_id
    imul r12, rsi, SZ_SGID
    add r12, [rbx + GF_IDS]     ; &ids[rid]
    imul r13, rdx, SZ_SGID
    add r13, [rbx + GF_IDS]     ; &ids[sid]
    imul r14, rcx, SZ_SGID
    add r14, [rbx + GF_IDS]     ; &ids[cid]
    movzx eax, word [r13 + SGID_SLOT]
    and eax, 7
    mov [rsp], eax              ; unit
    mov eax, [rbx + GF_NEXTR]
    add eax, 3
    and eax, -4
    mov [rsp + 4], eax          ; d4
    add eax, 4
    mov [rbx + GF_NEXTR], eax
    cmp dword [rsp + 12], SG_MAX_ID
    jae .chk_cube
    ; Shadow depth compare
    mov rdi, rbx
    mov esi, [rsp + 12]
    call sg_ensure_val_f
    mov eax, [rbx + GF_NEXTR]
    inc eax
    and eax, -2
    mov r15d, eax               ; uv
    add eax, 2
    mov [rbx + GF_NEXTR], eax
    mov rdi, OP_MOV
    mov esi, r15d
    movzx edx, byte [r14 + SGID_R]
    call sp_ds26
    mov rdi, rbx
    mov rsi, rax
    call sg_emit_f
    mov rdi, OP_MOV
    lea esi, [r15 + 1]
    movzx edx, byte [r14 + SGID_R + 1]
    call sp_ds26
    mov rdi, rbx
    mov rsi, rax
    call sg_emit_f
    mov eax, [rsp + 12]
    imul rax, rax, SZ_SGID
    add rax, [rbx + GF_IDS]
    movzx ecx, byte [rax + SGID_R]
    mov rdi, OP_TEX2D_SHADOW
    mov esi, [rsp + 4]
    mov edx, r15d
    mov r8d, [rsp]
    call sp_tex
    mov rdi, rbx
    mov rsi, rax
    call sg_emit_f
    mov byte [r12 + SGID_KIND], 6
    mov byte [r12 + SGID_NCOMP], 1
    mov al, [rsp + 4]
    mov [r12 + SGID_R], al
    jmp .done
.chk_cube:
    cmp byte [r13 + SGID_DIM], 3
    jne .do_2d
    mov eax, [rbx + GF_NEXTR]
    add eax, 3
    and eax, -4
    mov r15d, eax               ; dr
    add eax, 4
    mov [rbx + GF_NEXTR], eax
    mov rdi, OP_MOV
    mov esi, r15d
    movzx edx, byte [r14 + SGID_R]
    call sp_ds26
    mov rdi, rbx
    mov rsi, rax
    call sg_emit_f
    mov rdi, OP_MOV
    lea esi, [r15 + 1]
    movzx edx, byte [r14 + SGID_R + 1]
    call sp_ds26
    mov rdi, rbx
    mov rsi, rax
    call sg_emit_f
    mov rdi, OP_MOV
    lea esi, [r15 + 2]
    movzx edx, byte [r14 + SGID_R + 2]
    call sp_ds26
    mov rdi, rbx
    mov rsi, rax
    call sg_emit_f
    lea edi, [r15 + 3]
    xor esi, esi
    call sp_mov32i
    mov rdi, rbx
    mov rsi, rax
    call sg_emit_f
    mov rdi, OP_TEXCUBE
    mov esi, [rsp + 4]
    mov edx, r15d
    xor ecx, ecx
    mov r8d, [rsp]
    call sp_tex
    jmp .fill4
.do_2d:
    mov eax, [rbx + GF_NEXTR]
    inc eax
    and eax, -2
    mov r15d, eax               ; uv
    add eax, 2
    mov [rbx + GF_NEXTR], eax
    mov rdi, OP_MOV
    mov esi, r15d
    movzx edx, byte [r14 + SGID_R]
    call sp_ds26
    mov rdi, rbx
    mov rsi, rax
    call sg_emit_f
    mov rdi, OP_MOV
    lea esi, [r15 + 1]
    movzx edx, byte [r14 + SGID_R + 1]
    call sp_ds26
    mov rdi, rbx
    mov rsi, rax
    call sg_emit_f
    mov rdi, OP_TEX2D
    mov esi, [rsp + 4]
    mov edx, r15d
    xor ecx, ecx
    mov r8d, [rsp]
    call sp_tex
.fill4:
    mov rdi, rbx
    mov rsi, rax
    call sg_emit_f
    mov byte [r12 + SGID_KIND], 6
    mov byte [r12 + SGID_NCOMP], 4
    mov eax, [rsp + 4]
    mov [r12 + SGID_R], al
    inc eax
    mov [r12 + SGID_R + 1], al
    inc eax
    mov [r12 + SGID_R + 2], al
    inc eax
    mov [r12 + SGID_R + 3], al
.done:
    add rsp, 24
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    pret
pendfunc sg_do_tex


include 'vk_spirv_gfx_p2_s2.inc'
