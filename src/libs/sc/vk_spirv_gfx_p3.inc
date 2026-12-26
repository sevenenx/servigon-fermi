; =============================================================================
; vk_spirv_gfx_p3.inc - fsc_compile_spirv_gfx (pass 1 & prologue)
; =============================================================================

; int fsc_compile_spirv_gfx(w=rdi, nw=rsi, stage=edx, vp_ref=rcx, out=r8)
pfunc fsc_compile_spirv_gfx
    push rbx
    push r12
    push r13
    push r14
    push r15
    sub rsp, 8
    mov r12, rdi
    mov r13, rsi
    mov r14d, edx
    mov r15, r8
    mov edi, 1
    mov esi, SZ_GF_FRM
    call PLT.calloc
    test rax, rax
    jz .e0
    mov rbx, rax
    mov [rbx + GF_W], r12
    mov [rbx + GF_NW], r13
    mov [rbx + GF_STAGE], r14d
    mov [rbx + GF_OUT], r15
    mov edi, SG_MAX_ID
    mov esi, SZ_SGID
    call PLT.calloc
    mov [rbx + GF_IDS], rax
    mov edi, SG_MAX_ID
    mov esi, SZ_SGST
    call PLT.calloc
    mov [rbx + GF_STYS], rax
    cmp qword [rbx + GF_IDS], 0
    je .e1
    test rax, rax
    jz .e1
    ; Init loc/bind/btin to -1 (768 dwords); calloc already zeroed the rest
    lea rdi, [rbx + GF_LOC]
    mov eax, -1
    mov ecx, 768
    rep stosd
    ; Pass 1
    mov r12, [rbx + GF_W]
    mov r13, [rbx + GF_NW]
    mov r14, 5
.p1_lp:
    cmp r14, r13
    jae .p1_end
    mov eax, [r12 + r14 * 4]
    mov r15d, eax
    shr r15d, 16                ; cnt
    and eax, 0xFFFF             ; op
    test r15d, r15d
    jz .e1
    lea rcx, [r14 + r15]
    cmp rcx, r13
    ja .e1
    cmp eax, 21
    je .p1_s
    cmp eax, 22
    jne .p1_23
.p1_s:
    cmp r15d, 3
    jb .p1_nx
    mov edx, [r12 + r14 * 4 + 4]
    cmp edx, SG_MAX_ID
    jae .p1_nx
    mov byte [rbx + GF_TYCOMP + rdx], 1
    jmp .p1_nx
.p1_23:
    cmp eax, 23
    jne .p1_24
    cmp r15d, 4
    jb .p1_nx
    mov edx, [r12 + r14 * 4 + 4]
    cmp edx, SG_MAX_ID
    jae .p1_nx
    mov edi, [r12 + r14 * 4 + 12]
    mov [rbx + GF_TYCOMP + rdx], dil
    jmp .p1_nx
.p1_24:
    cmp eax, 24
    jne .p1_25
    cmp r15d, 4
    jb .p1_nx
    mov edx, [r12 + r14 * 4 + 4]
    cmp edx, SG_MAX_ID
    jae .p1_nx
    mov byte [rbx + GF_TYCOMP + rdx], 16
    jmp .p1_nx
.p1_25:
    cmp eax, 25
    jne .p1_27
    cmp r15d, 5
    jb .p1_nx
    mov edx, [r12 + r14 * 4 + 4]
    cmp edx, SG_MAX_ID
    jae .p1_nx
    mov edi, [r12 + r14 * 4 + 12]
    mov [rbx + GF_TYDIM + rdx], dil
    mov edi, [r12 + r14 * 4 + 16]
    mov [rbx + GF_TYDEP + rdx], dil
    jmp .p1_nx
.p1_27:
    cmp eax, 27
    jne .p1_30
    cmp r15d, 3
    jb .p1_nx
    mov edx, [r12 + r14 * 4 + 4]
    mov edi, [r12 + r14 * 4 + 8]
    cmp edx, SG_MAX_ID
    jae .p1_nx
    cmp edi, SG_MAX_ID
    jae .p1_nx
    mov sil, [rbx + GF_TYDIM + rdi]
    mov [rbx + GF_TYDIM + rdx], sil
    mov sil, [rbx + GF_TYDEP + rdi]
    mov [rbx + GF_TYDEP + rdx], sil
    jmp .p1_nx
.p1_30:
    cmp eax, 30
    jne .p1_32
    cmp r15d, 2
    jb .p1_nx
    mov edx, [r12 + r14 * 4 + 4]
    cmp edx, SG_MAX_ID
    jae .p1_nx
    imul rdx, rdx, SZ_SGST
    add rdx, [rbx + GF_STYS]
    lea edi, [r15 - 2]
    cmp edi, SG_MAX_MEMB
    jbe .s30_ok
    mov edi, SG_MAX_MEMB
.s30_ok:
    mov [rdx + SGST_NM], dil
    xor esi, esi
.s30_lp:
    cmp esi, edi
    jae .p1_nx
    lea r8, [r14 + rsi + 2]
    mov r9d, [r12 + r8 * 4]
    mov [rdx + SGST_TY + rsi * 2], r9w
    inc esi
    jmp .s30_lp
.p1_32:
    cmp eax, 32
    jne .p1_71
    cmp r15d, 4
    jb .p1_nx
    mov edx, [r12 + r14 * 4 + 4]
    mov edi, [r12 + r14 * 4 + 12]
    cmp edx, SG_MAX_ID
    jae .p1_nx
    cmp edi, SG_MAX_ID
    jae .p1_nx
    mov [rbx + GF_PTRTGT + rdx * 2], di
    mov sil, [rbx + GF_TYCOMP + rdi]
    mov [rbx + GF_TYCOMP + rdx], sil
    mov sil, [rbx + GF_TYDIM + rdi]
    mov [rbx + GF_TYDIM + rdx], sil
    mov sil, [rbx + GF_TYDEP + rdi]
    mov [rbx + GF_TYDEP + rdx], sil
    jmp .p1_nx
.p1_71:
    cmp eax, 71
    jne .p1_72
    cmp r15d, 4
    jb .p1_nx
    mov edx, [r12 + r14 * 4 + 4]
    cmp edx, SG_MAX_ID
    jae .p1_nx
    mov edi, [r12 + r14 * 4 + 8]
    mov esi, [r12 + r14 * 4 + 12]
    cmp edi, 30
    jne .d33
    mov [rbx + GF_LOC + rdx * 4], esi
    jmp .p1_nx

include 'vk_spirv_gfx_p3_s2.inc'
