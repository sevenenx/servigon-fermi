; =============================================================================
; vk_spirv_sm21_p3.inc - vk_compile_spirv_to_sm21 (pass 1, prologue & pass 2a)
; =============================================================================

; int vk_compile_spirv_to_sm21(w, nw, out, max_ins, out_n, out_stage, lx, ly, lz, out_gpr)
pfunc vk_compile_spirv_to_sm21
    push rbx
    push r12
    push r13
    push r14
    push r15
    sub rsp, 56
    cmp rsi, 5
    jb .e0
    cmp dword [rdi], 0x07230203
    jne .e0
    mov [rsp], rdi
    mov [rsp + 8], rsi
    mov [rsp + 16], rdx
    mov [rsp + 24], rcx
    mov [rsp + 32], r8
    mov [rsp + 40], r9
    mov edi, 1
    mov esi, SZ_SPV_FRM
    call PLT.calloc
    test rax, rax
    jz .e0
    mov rbx, rax                ; heap frame base
    mov rax, [rsp]
    mov [rbx + ST_W], rax
    mov rax, [rsp + 8]
    mov [rbx + ST_NW], rax
    mov rax, [rsp + 16]
    mov [rbx + ST_OUT], rax
    mov rax, [rsp + 24]
    mov [rbx + ST_MAXINS], rax
    mov rax, [rsp + 32]
    mov [rbx + ST_OUTN], rax
    mov rax, [rsp + 40]
    mov [rbx + ST_OUTSTG], rax
    mov rax, [rbp + 16]
    mov [rbx + ST_LX], rax
    mov dword [rax], 64
    mov rax, [rbp + 24]
    mov [rbx + ST_LY], rax
    mov dword [rax], 1
    mov rax, [rbp + 32]
    mov [rbx + ST_LZ], rax
    mov dword [rax], 1
    mov rax, [rbp + 40]
    mov [rbx + ST_OUTGPR], rax
    mov dword [rbx + ST_STAGE], 5
    mov rdi, [rbx + ST_W]
    mov rsi, [rbx + ST_NW]
    lea rdx, [rbx + ST_V5]
    call spv_prescan
    lea rdi, [rbx + ST_VBIND]
    mov eax, -1
    mov ecx, 768                ; var_bind + lbl_pos + loop_merge = 768 dwords
    rep stosd
    ; Pass 1: metadata, constants, variables, loop merges
    mov r12, [rbx + ST_W]
    mov r13, [rbx + ST_NW]
    mov r14, 5                  ; pc = 5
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
    cmp eax, 15
    jne .p1_16
    cmp r15d, 3
    jb .p1_nx
    mov edx, [r12 + r14 * 4 + 4]
    mov [rbx + ST_STAGE], edx
    mov edx, [r12 + r14 * 4 + 8]
    mov [rbx + ST_EFN], edx
    jmp .p1_nx
.p1_16:
    cmp eax, 16
    jne .p1_71
    cmp r15d, 6
    jb .p1_nx
    cmp dword [r12 + r14 * 4 + 8], 17
    jne .p1_nx
    mov rdx, [rbx + ST_LX]
    mov edi, [r12 + r14 * 4 + 12]
    mov [rdx], edi
    mov rdx, [rbx + ST_LY]
    mov edi, [r12 + r14 * 4 + 16]
    mov [rdx], edi
    mov rdx, [rbx + ST_LZ]
    mov edi, [r12 + r14 * 4 + 20]
    mov [rdx], edi
    jmp .p1_nx
.p1_71:
    cmp eax, 71
    jne .p1_59
    cmp r15d, 4
    jb .p1_nx
    cmp dword [r12 + r14 * 4 + 8], 33
    jne .p1_nx
    mov edx, [r12 + r14 * 4 + 4]
    cmp edx, MAX_SPV_ID
    jae .p1_nx
    mov edi, [r12 + r14 * 4 + 12]
    mov [rbx + ST_VBIND + rdx * 4], edi
    jmp .p1_nx
.p1_59:
    cmp eax, 59
    jne .p1_43
    cmp r15d, 4
    jb .p1_nx
    mov edx, [r12 + r14 * 4 + 8] ; id
    cmp edx, MAX_SPV_ID
    jae .p1_nx
    mov edi, [r12 + r14 * 4 + 12] ; sc
    cmp edi, 9
    jne .p1_59b
    mov dword [rbx + ST_IDS + rdx * 8], 2
    mov dword [rbx + ST_IDS + rdx * 8 + 4], 0
    jmp .p1_nx
.p1_59b:
    mov esi, [rbx + ST_VBIND + rdx * 4]
    test esi, esi
    js .p1_nx
    mov dword [rbx + ST_IDS + rdx * 8], 1
    mov [rbx + ST_IDS + rdx * 8 + 4], esi
    jmp .p1_nx
.p1_43:
    cmp eax, 43
    je .p1_c32
    cmp eax, 50
    jne .p1_41
.p1_c32:
    cmp r15d, 4
    jb .p1_nx
    mov edx, [r12 + r14 * 4 + 8]
    cmp edx, MAX_SPV_ID
    jae .p1_nx
    mov edi, [r12 + r14 * 4 + 12]
    mov dword [rbx + ST_IDS + rdx * 8], 3
    mov [rbx + ST_IDS + rdx * 8 + 4], edi
    jmp .p1_nx
.p1_41:
    cmp eax, 41
    je .p1_b1
    cmp eax, 48
    je .p1_b1
    cmp eax, 42
    je .p1_b0
    cmp eax, 49
    jne .p1_248
.p1_b0:
    xor edi, edi
    jmp .p1_bs
.p1_b1:
    mov edi, 1
.p1_bs:
    cmp r15d, 3
    jb .p1_nx
    mov edx, [r12 + r14 * 4 + 8]
    cmp edx, MAX_SPV_ID
    jae .p1_nx
    mov dword [rbx + ST_IDS + rdx * 8], 3
    mov [rbx + ST_IDS + rdx * 8 + 4], edi
    jmp .p1_nx
.p1_248:
    cmp eax, 248
    jne .p1_246
    cmp r15d, 2
    jb .p1_nx
    mov edx, [r12 + r14 * 4 + 4]
    cmp edx, MAX_SPV_ID
    jae .p1_nx
    mov [rbx + ST_CURLBL], edx
    jmp .p1_nx

include 'vk_spirv_sm21_p3_s2.inc'
