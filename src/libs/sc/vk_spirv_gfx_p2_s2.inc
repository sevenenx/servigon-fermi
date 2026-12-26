; vk_spirv_gfx_p2_s2.inc (continuation of vk_spirv_gfx_p2.inc)
; void sg_do_ext(frame=rdi, rid=esi, ext=edx, aid=ecx, bid=r8d)
plfunc sg_do_ext
    push rbx
    push r12
    push r13
    push r14
    push r15
    sub rsp, 24                 ; [rsp]=ext, [rsp+4]=bid, [rsp+8]=nc, [rsp+12]=sq, [rsp+16]=eps, [rsp+20]=rs
    mov rbx, rdi
    mov [rsp], edx              ; ext
    mov [rsp + 4], r8d          ; bid
    imul r12, rsi, SZ_SGID
    add r12, [rbx + GF_IDS]     ; &ids[rid]
    imul r13, rcx, SZ_SGID
    add r13, [rbx + GF_IDS]     ; &ids[aid]
    mov rdi, rbx
    mov esi, ecx
    call sg_ensure_val_f
    movzx eax, byte [r13 + SGID_NCOMP]
    test eax, eax
    jnz .nc_ok
    mov eax, 1
.nc_ok:
    mov [rsp + 8], eax          ; nc
    mov byte [r12 + SGID_KIND], 6
    mov [r12 + SGID_NCOMP], al
    mov eax, [rsp]
    cmp eax, 69
    jne .c8
    ; Normalize
    mov rdi, rbx
    call sg_reg_f
    mov [rsp + 12], eax         ; sq
    mov rdi, rbx
    call sg_reg_f
    mov [rsp + 16], eax         ; eps
    mov rdi, rbx
    call sg_reg_f
    mov [rsp + 20], eax         ; rs
    mov edi, [rsp + 16]
    mov esi, F32_EPS
    call sp_mov32i
    mov rdi, rbx
    mov rsi, rax
    call sg_emit_f
    mov rdi, OP_FMUL
    mov esi, [rsp + 12]
    movzx edx, byte [r13 + SGID_R]
    mov ecx, edx
    call sp_dab
    mov rdi, rbx
    mov rsi, rax
    call sg_emit_f
    mov r15d, 1
.nm_d:
    cmp r15d, [rsp + 8]
    jge .nm_rs
    mov rdi, OP_FFMA
    mov esi, [rsp + 12]
    movzx edx, byte [r13 + SGID_R + r15]
    mov ecx, edx
    mov r8d, [rsp + 12]
    call sp_dabc
    mov rdi, rbx
    mov rsi, rax
    call sg_emit_f
    inc r15d
    jmp .nm_d
.nm_rs:
    mov rdi, OP_FADD
    mov esi, [rsp + 20]
    mov edx, [rsp + 12]
    mov ecx, [rsp + 16]
    call sp_dab
    mov rdi, rbx
    mov rsi, rax
    call sg_emit_f
    mov rdi, OP_MUFU
    mov esi, [rsp + 20]
    mov edx, esi
    mov ecx, 5
    call sp_dab
    mov rdi, rbx
    mov rsi, rax
    call sg_emit_f
    xor r15d, r15d
.nm_m:
    cmp r15d, [rsp + 8]
    jge .done
    mov rdi, rbx
    call sg_reg_f
    mov [r12 + SGID_R + r15], al
    mov rdi, OP_FMUL
    mov esi, eax
    movzx edx, byte [r13 + SGID_R + r15]
    mov ecx, [rsp + 20]
    call sp_dab
    mov rdi, rbx
    mov rsi, rax
    call sg_emit_f
    inc r15d
    jmp .nm_m
.c8:
    cmp eax, 8
    jne .c37
    xor r15d, r15d
.fl_lp:
    cmp r15d, [rsp + 8]
    jge .done
    mov rdi, rbx
    call sg_reg_f
    mov [r12 + SGID_R + r15], al
    mov rdi, OP_FLOOR
    mov esi, eax
    movzx edx, byte [r13 + SGID_R + r15]
    call sp_ds26
    mov rdi, rbx
    mov rsi, rax
    call sg_emit_f
    inc r15d
    jmp .fl_lp
.c37:
    cmp eax, 37
    je .do_mm
    cmp eax, 40
    jne .done
.do_mm:
    mov esi, [rsp + 4]
    cmp esi, SG_MAX_ID
    jae .done
    mov rdi, rbx
    call sg_ensure_val_f
    mov eax, [rsp + 4]
    imul r14, rax, SZ_SGID
    add r14, [rbx + GF_IDS]     ; &ids[bid]
    xor r15d, r15d
.mm_lp:
    cmp r15d, [rsp + 8]
    jge .done
    mov rdi, rbx
    call sg_reg_f
    mov [r12 + SGID_R + r15], al
    xor ecx, ecx
    cmp byte [r14 + SGID_NCOMP], 1
    cmovne ecx, r15d
    movzx ecx, byte [r14 + SGID_R + rcx]
    mov rdi, OP_FMIN
    mov rdx, OP_FMAX
    cmp dword [rsp], 40
    cmove rdi, rdx
    mov esi, eax
    movzx edx, byte [r13 + SGID_R + r15]
    call sp_dab
    mov rdi, rbx
    mov rsi, rax
    call sg_emit_f
    inc r15d
    jmp .mm_lp
.done:
    add rsp, 24
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    pret
pendfunc sg_do_ext
