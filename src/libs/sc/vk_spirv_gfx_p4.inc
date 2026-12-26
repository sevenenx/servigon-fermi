; =============================================================================
; vk_spirv_gfx_p4.inc - fsc_compile_spirv_gfx (pass 2 & epilogue)
; =============================================================================

.p2_lp:
    cmp r14, r13
    jae .p2_end
    mov eax, [r12 + r14 * 4]
    mov r15d, eax
    shr r15d, 16                ; cnt
    and eax, 0xFFFF             ; op
    cmp eax, 65
    je .g65
    cmp eax, 66
    jne .g61
.g65:
    cmp r15d, 5
    jb .p2_nx
    mov ecx, [r12 + r14 * 4 + 8] ; rid
    mov edx, [r12 + r14 * 4 + 12] ; base
    cmp ecx, SG_MAX_ID
    jae .p2_nx
    cmp edx, SG_MAX_ID
    jae .p2_nx
    imul r8, rcx, SZ_SGID
    add r8, [rbx + GF_IDS]      ; &ids[rid]
    imul r9, rdx, SZ_SGID
    add r9, [rbx + GF_IDS]      ; &ids[base]
    ; Copy 20 bytes
    mov rax, [r9]
    mov [r8], rax
    mov rax, [r9 + 8]
    mov [r8 + 8], rax
    mov eax, [r9 + 16]
    mov [r8 + 16], eax
    mov edi, [r12 + r14 * 4 + 16] ; idx_id
    xor esi, esi                ; midx = 0
    cmp edi, SG_MAX_ID
    jae .g65_chk
    imul r10, rdi, SZ_SGID
    add r10, [rbx + GF_IDS]
    cmp byte [r10 + SGID_KIND], 5
    jne .g65_chk
    mov esi, [r10 + SGID_CVAL]
.g65_chk:
    cmp byte [r9 + SGID_KIND], 8
    jne .g65_leg
    movzx edi, word [r9 + SGID_TYID]
    cmp edi, SG_MAX_ID
    jae .g65_leg
    imul r10, rdi, SZ_SGST
    add r10, [rbx + GF_STYS]
    movzx eax, byte [r10 + SGST_NM]
    cmp esi, eax
    jae .g65_leg
    movzx eax, word [r10 + SGST_TY + rsi * 2] ; mty
    movzx edx, word [r9 + SGID_SLOT]
    movzx ecx, word [r10 + SGST_OFF + rsi * 2]
    add edx, ecx
    mov [r8 + SGID_SLOT], dx
    mov cl, 4
    cmp eax, SG_MAX_ID
    jae .g65_nc
    mov dl, [rbx + GF_TYCOMP + rax]
    test dl, dl
    jz .g65_nc
    mov cl, dl
.g65_nc:
    mov [r8 + SGID_NCOMP], cl
    mov al, 4
    cmp cl, 16
    jne .g65_k
    mov al, 3
.g65_k:
    mov [r8 + SGID_KIND], al
    jmp .p2_nx
.g65_leg:
    shl esi, 4
    movzx eax, word [r9 + SGID_SLOT]
    add eax, esi
    mov [r8 + SGID_SLOT], ax
    mov eax, [r12 + r14 * 4 + 4]
    cmp eax, SG_MAX_ID
    jae .g65_k2
    mov cl, [rbx + GF_TYCOMP + rax]
    test cl, cl
    jz .g65_k2
    mov [r8 + SGID_NCOMP], cl
.g65_k2:
    mov al, [r8 + SGID_KIND]
    mov cl, [r8 + SGID_NCOMP]
    cmp al, 3
    jne .g65_k3
    cmp cl, 4
    ja .g65_k3
    mov byte [r8 + SGID_KIND], 4
.g65_k3:
    cmp byte [r8 + SGID_KIND], 4
    jne .p2_nx
    cmp cl, 16
    jne .p2_nx
    mov byte [r8 + SGID_KIND], 3
    jmp .p2_nx
.g61:
    cmp eax, 61
    jne .g62
    cmp r15d, 4
    jb .p2_nx
    mov ecx, [r12 + r14 * 4 + 8] ; rid
    mov edx, [r12 + r14 * 4 + 12] ; pid
    cmp ecx, SG_MAX_ID
    jae .p2_nx
    cmp edx, SG_MAX_ID
    jae .p2_nx
    imul r8, rcx, SZ_SGID
    add r8, [rbx + GF_IDS]      ; rv
    imul r9, rdx, SZ_SGID
    add r9, [rbx + GF_IDS]      ; pv
    movzx eax, byte [r9 + SGID_KIND]
    cmp eax, 3
    je .g61_cp
    cmp eax, 7
    jne .g61_ld
.g61_cp:
    mov rax, [r9]
    mov [r8], rax
    mov rax, [r9 + 8]
    mov [r8 + 8], rax
    mov eax, [r9 + 16]
    mov [r8 + 16], eax
    jmp .p2_nx
.g61_ld:
    mov eax, [r12 + r14 * 4 + 4]
    movzx ecx, byte [r9 + SGID_NCOMP]
    cmp eax, SG_MAX_ID
    jae .g61_nc
    movzx edx, byte [rbx + GF_TYCOMP + rax]
    test edx, edx
    cmovnz ecx, edx
.g61_nc:
    test ecx, ecx
    jz .g61_n4
    cmp ecx, 4
    jbe .g61_go
.g61_n4:
    mov ecx, 4
.g61_go:
    mov byte [r8 + SGID_KIND], 6
    mov [r8 + SGID_NCOMP], cl
    mov [rbx + GF_T0], ecx      ; nc
    mov dword [rbx + GF_T1], 0  ; i = 0
    push r8
    push r9
.g61_lp:
    mov eax, [rbx + GF_T1]
    cmp eax, [rbx + GF_T0]
    jae .g61_dn
    mov rdi, rbx
    call sg_reg_f
    mov r8, [rsp + 8]
    mov r9, [rsp]
    mov ecx, [rbx + GF_T1]
    mov [r8 + SGID_R + rcx], al
    mov esi, eax                ; d
    movzx edx, byte [r9 + SGID_KIND]
    cmp edx, 1
    jne .g61_u
    movzx edx, byte [r9 + SGID_BTIN]
    cmp edx, 42
    jne .g61_fc
    mov rdi, OP_ALD32
    mov edx, 0x2F8
    xor ecx, ecx
    call sp_attr
    jmp .g61_em
.g61_fc:
    cmp edx, 15
    jne .g61_io
    mov rdi, OP_IPA_PASS
    lea edx, [0x70 + rcx * 4]
    xor ecx, ecx
    call sp_attr
    jmp .g61_em

include 'vk_spirv_gfx_p4_s2.inc'
