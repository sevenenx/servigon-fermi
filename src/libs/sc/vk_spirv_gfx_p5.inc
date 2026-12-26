; =============================================================================
; vk_spirv_gfx_p5.inc - SPIR-V Graphics composite, ALU, matmul, tex, ext, SPH
; =============================================================================

.g79:
    cmp eax, 79
    jne .g80
    cmp r15d, 6
    jb .p2_nx
    mov ecx, [r12 + r14 * 4 + 8]
    cmp ecx, SG_MAX_ID
    jae .p2_nx
    imul r8, rcx, SZ_SGID
    add r8, [rbx + GF_IDS]
    mov ecx, [r12 + r14 * 4 + 12]
    imul r9, rcx, SZ_SGID
    add r9, [rbx + GF_IDS]
    mov ecx, [r12 + r14 * 4 + 16]
    imul r10, rcx, SZ_SGID
    add r10, [rbx + GF_IDS]
    mov byte [r8 + SGID_KIND], 6
    xor edx, edx                ; k = 0
    mov ecx, 5                  ; a = 5
.s79_lp:
    cmp ecx, r15d
    jae .s79_dn
    cmp edx, 4
    jae .s79_dn
    lea rax, [r14 + rcx]
    mov eax, [r12 + rax * 4]    ; idx
    movzx esi, byte [r9 + SGID_NCOMP]
    cmp eax, esi
    jae .s79_v2
    mov al, [r9 + SGID_R + rax]
    jmp .s79_st
.s79_v2:
    sub eax, esi
    and eax, 3
    mov al, [r10 + SGID_R + rax]
.s79_st:
    mov [r8 + SGID_R + rdx], al
    inc edx
    inc ecx
    jmp .s79_lp
.s79_dn:
    mov [r8 + SGID_NCOMP], dl
    jmp .p2_nx
.g80:
    cmp eax, 80
    jne .g81
    cmp r15d, 4
    jb .p2_nx
    mov ecx, [r12 + r14 * 4 + 8]
    cmp ecx, SG_MAX_ID
    jae .p2_nx
    mov [rbx + GF_T0], ecx      ; rid
    mov dword [rbx + GF_T1], 0  ; k = 0
    mov dword [rbx + GF_T2], 3  ; a = 3
.s80_lp:
    mov ecx, [rbx + GF_T2]
    cmp ecx, r15d
    jae .s80_dn
    cmp dword [rbx + GF_T1], 4
    jae .s80_dn
    lea rax, [r14 + rcx]
    mov esi, [r12 + rax * 4]
    mov [rbx + GF_T3], esi
    mov rdi, rbx
    call sg_ensure_val_f
    mov eax, [rbx + GF_T0]
    imul r8, rax, SZ_SGID
    add r8, [rbx + GF_IDS]
    mov byte [r8 + SGID_KIND], 6
    mov eax, [rbx + GF_T3]
    imul r9, rax, SZ_SGID
    add r9, [rbx + GF_IDS]
    movzx edx, byte [r9 + SGID_NCOMP]
    xor ecx, ecx                ; j = 0
.s80_j:
    cmp ecx, edx
    jae .s80_an
    mov eax, [rbx + GF_T1]
    cmp eax, 4
    jae .s80_dn
    mov sil, [r9 + SGID_R + rcx]
    mov [r8 + SGID_R + rax], sil
    inc eax
    mov [rbx + GF_T1], eax
    inc ecx
    jmp .s80_j
.s80_an:
    inc dword [rbx + GF_T2]
    jmp .s80_lp
.s80_dn:
    mov eax, [rbx + GF_T0]
    imul r8, rax, SZ_SGID
    add r8, [rbx + GF_IDS]
    mov byte [r8 + SGID_KIND], 6
    mov al, [rbx + GF_T1]
    mov [r8 + SGID_NCOMP], al
    jmp .p2_nx
.g81:
    cmp eax, 81
    jne .g82
    cmp r15d, 5
    jb .p2_nx
    mov ecx, [r12 + r14 * 4 + 8]
    cmp ecx, SG_MAX_ID
    jae .p2_nx
    imul r8, rcx, SZ_SGID
    add r8, [rbx + GF_IDS]
    mov ecx, [r12 + r14 * 4 + 12]
    imul r9, rcx, SZ_SGID
    add r9, [rbx + GF_IDS]
    mov edx, [r12 + r14 * 4 + 16]
    and edx, 3
    mov byte [r8 + SGID_KIND], 6
    mov byte [r8 + SGID_NCOMP], 1
    mov al, [r9 + SGID_R + rdx]
    mov [r8 + SGID_R], al
    jmp .p2_nx
.g82:
    cmp eax, 82
    jne .g124
    cmp r15d, 6
    jb .p2_nx
    mov ecx, [r12 + r14 * 4 + 8]
    cmp ecx, SG_MAX_ID
    jae .p2_nx
    mov rdi, rbx
    mov esi, [r12 + r14 * 4 + 12]
    call sg_ensure_val_f
    mov ecx, [r12 + r14 * 4 + 8]
    imul r8, rcx, SZ_SGID
    add r8, [rbx + GF_IDS]
    mov ecx, [r12 + r14 * 4 + 16]
    imul r9, rcx, SZ_SGID
    add r9, [rbx + GF_IDS]
    mov rax, [r9]
    mov [r8], rax
    mov rax, [r9 + 8]
    mov [r8 + 8], rax
    mov eax, [r9 + 16]
    mov [r8 + 16], eax
    mov ecx, [r12 + r14 * 4 + 12]
    imul r10, rcx, SZ_SGID
    add r10, [rbx + GF_IDS]
    mov edx, [r12 + r14 * 4 + 20]
    and edx, 3
    mov al, [r10 + SGID_R]
    mov [r8 + SGID_R + rdx], al
    jmp .p2_nx
.g124:
    cmp eax, 124
    jne .g_un
    cmp r15d, 4
    jb .p2_nx
    mov ecx, [r12 + r14 * 4 + 8]
    cmp ecx, SG_MAX_ID
    jae .p2_nx
    mov rdi, rbx
    mov esi, [r12 + r14 * 4 + 12]
    call sg_ensure_val_f
    mov ecx, [r12 + r14 * 4 + 8]
    imul r8, rcx, SZ_SGID
    add r8, [rbx + GF_IDS]
    mov ecx, [r12 + r14 * 4 + 12]
    imul r9, rcx, SZ_SGID
    add r9, [rbx + GF_IDS]
    mov rax, [r9]
    mov [r8], rax
    mov rax, [r9 + 8]
    mov [r8 + 8], rax
    mov eax, [r9 + 16]
    mov [r8 + 16], eax
    jmp .p2_nx
.g_un:
    cmp eax, 110
    je .do_gun
    cmp eax, 111
    je .do_gun
    cmp eax, 127
    jne .g145

include 'vk_spirv_gfx_p5_s2.inc'
