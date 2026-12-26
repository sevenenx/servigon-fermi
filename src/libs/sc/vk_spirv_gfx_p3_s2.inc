; vk_spirv_gfx_p3_s2.inc (continuation of vk_spirv_gfx_p3.inc)
.d33:
    cmp edi, 33
    jne .d34
    mov [rbx + GF_BIND + rdx * 4], esi
    jmp .p1_nx
.d34:
    cmp edi, 34
    jne .d11
    mov byte [rbx + GF_DSET + rdx], 1
    jmp .p1_nx
.d11:
    cmp edi, 11
    jne .p1_nx
    mov [rbx + GF_BTIN + rdx * 4], esi
    jmp .p1_nx
.p1_72:
    cmp eax, 72
    jne .p1_43
    cmp r15d, 5
    jb .p1_nx
    mov edx, [r12 + r14 * 4 + 4]
    mov edi, [r12 + r14 * 4 + 8]
    cmp edx, SG_MAX_ID
    jae .p1_nx
    cmp edi, SG_MAX_MEMB
    jae .p1_nx
    cmp dword [r12 + r14 * 4 + 12], 35
    jne .p1_nx
    imul rdx, rdx, SZ_SGST
    add rdx, [rbx + GF_STYS]
    mov esi, [r12 + r14 * 4 + 16]
    mov [rdx + SGST_OFF + rdi * 2], si
    jmp .p1_nx
.p1_43:
    cmp eax, 43
    je .do43
    cmp eax, 50
    jne .p1_59
.do43:
    cmp r15d, 4
    jb .p1_nx
    mov edx, [r12 + r14 * 4 + 8]
    cmp edx, SG_MAX_ID
    jae .p1_nx
    imul rdx, rdx, SZ_SGID
    add rdx, [rbx + GF_IDS]
    mov byte [rdx + SGID_KIND], 5
    mov byte [rdx + SGID_NCOMP], 1
    mov edi, [r12 + r14 * 4 + 12]
    mov [rdx + SGID_CVAL], edi
    jmp .p1_nx
.p1_59:
    cmp eax, 59
    jne .p1_61
    cmp r15d, 4
    jb .p1_nx
    mov r8d, [r12 + r14 * 4 + 8] ; id
    cmp r8d, SG_MAX_ID
    jae .p1_nx
    mov r9d, [r12 + r14 * 4 + 12] ; sc
    mov edx, [r12 + r14 * 4 + 4] ; pty
    cmp edx, SG_MAX_ID
    jb .p59_p
    xor edx, edx
.p59_p:
    movzx edi, word [rbx + GF_PTRTGT + rdx * 2] ; tgt
    movzx esi, byte [rbx + GF_TYCOMP + rdx] ; nc
    test esi, esi
    jnz .p59_nc
    mov esi, 4
.p59_nc:
    imul r10, r8, SZ_SGID
    add r10, [rbx + GF_IDS]     ; &ids[id]
    mov [r10 + SGID_NCOMP], sil
    mov [r10 + SGID_TYID], di
    cmp r9d, 1
    jne .sc3
    mov byte [r10 + SGID_KIND], 1
    mov eax, [rbx + GF_LOC + r8 * 4]
    test eax, eax
    jns .sc1_s
    xor eax, eax
.sc1_s:
    mov [r10 + SGID_SLOT], ax
    mov edx, [rbx + GF_BTIN + r8 * 4]
    cmp edx, 15
    jne .sc1_42
    mov byte [r10 + SGID_BTIN], 15
    mov dword [rbx + GF_USEFC], 1
    jmp .p1_nx
.sc1_42:
    cmp edx, 42
    jne .sc1_mi
    mov byte [r10 + SGID_BTIN], 42
    mov byte [r10 + SGID_NCOMP], 1
    jmp .p1_nx
.sc1_mi:
    inc eax
    cmp eax, [rbx + GF_MAXIN]
    jbe .p1_nx
    mov [rbx + GF_MAXIN], eax
    jmp .p1_nx
.sc3:
    cmp r9d, 3
    jne .sc2
    mov byte [r10 + SGID_KIND], 2
    mov edx, [rbx + GF_BTIN + r8 * 4]
    test edx, edx
    jnz .sc3_loc
    mov word [r10 + SGID_SLOT], 0xFFFF
    jmp .p1_nx
.sc3_loc:
    mov eax, [rbx + GF_LOC + r8 * 4]
    test eax, eax
    jns .sc3_s
    xor eax, eax
.sc3_s:
    mov [r10 + SGID_SLOT], ax
    inc eax
    cmp eax, [rbx + GF_MAXOUT]
    jbe .p1_nx
    mov [rbx + GF_MAXOUT], eax
    jmp .p1_nx
.sc2:
    cmp r9d, 2
    jne .sc9
    cmp byte [rbx + GF_DSET + r8], 0
    jne .sc_ubo
    cmp edi, SG_MAX_ID
    jae .sc_leg
    imul r11, rdi, SZ_SGST
    add r11, [rbx + GF_STYS]
    cmp byte [r11 + SGST_NM], 0
    jz .sc_leg
.sc_ubo:
    mov byte [r10 + SGID_KIND], 8
    mov eax, [rbx + GF_BIND + r8 * 4]
    test eax, eax
    js .ub_z
    and eax, 3
    jmp .ub_st
.ub_z:
    xor eax, eax
.ub_st:
    inc eax
    mov [r10 + SGID_BANK], al
    mov word [r10 + SGID_SLOT], 0
    jmp .p1_nx
.sc9:
    cmp r9d, 9
    jne .sc0
.sc_leg:
    mov al, 4
    cmp sil, 16
    jne .sl_k
    mov al, 3
.sl_k:
    mov [r10 + SGID_KIND], al
    mov byte [r10 + SGID_BANK], 0
    mov eax, [rbx + GF_BIND + r8 * 4]
    test eax, eax
    js .sl_z
    shl eax, 4
    jmp .sl_s
.sl_z:
    xor eax, eax
.sl_s:
    mov [r10 + SGID_SLOT], ax
    jmp .p1_nx
.sc0:
    test r9d, r9d
    jnz .p1_nx
    mov byte [r10 + SGID_KIND], 7
    mov eax, [rbx + GF_BIND + r8 * 4]
    test eax, eax
    jns .s0_s
    xor eax, eax
.s0_s:
    mov [r10 + SGID_SLOT], ax
    mov al, [rbx + GF_TYDIM + rdx]
    test al, al
    jnz .s0_d
    mov al, 1

include 'vk_spirv_gfx_p3_s3.inc'
