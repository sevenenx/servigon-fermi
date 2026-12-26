; =============================================================================
; vk_fermi_game_p3.inc - Buffer->Image Upload (Part 1: Cube & DXT1/DXT5)
; =============================================================================

pfunc vk_fermi_upload_buf_img
    push rbx
    push r12
    push r13
    push r14
    push r15
    sub rsp, 136                ; [0..23]=args, [24..55]=at, [56..103]=faces, [104]=src_va, [112]=sz, [120]=fmt
    test rdx, rdx
    jz .err
    mov rbx, rdi                ; dev
    mov [rsp + 104], rsi        ; src_va
    mov r12, rdx                ; im
    mov r13d, ecx               ; w
    mov r14d, r8d               ; h
    mov esi, r13d
    mov edx, r14d
    call vk_fermi_ensure_3d
    test eax, eax
    jnz .err
    xor eax, eax
    mov [rsp + 24], rax
    mov [rsp + 32], rax
    mov [rsp + 40], rax
    mov [rsp + 48], rax
    cmp dword [r12 + VKIM_IS_CUBE], 0
    je .chk_dxt
    mov eax, r13d
    imul rax, r14
    shl rax, 2                  ; fsz
    mov [rsp + 112], rax
    lea rdi, [rax + rax*2]
    shl rdi, 1                  ; fsz * 6
    call PLT.malloc
    test rax, rax
    jz .err
    mov r15, rax                ; buf
    mov rcx, [rsp + 112]
    lea rcx, [rcx + rcx*2]
    shl rcx, 1
    mov rdi, [rbx + VKD_GPU]
    mov rsi, [rsp + 104]
    mov rdx, r15
    call PLT.fermi_read
    mov rdx, [rsp + 112]
    mov rax, r15
    mov [rsp + 56], rax
    add rax, rdx
    mov [rsp + 64], rax
    add rax, rdx
    mov [rsp + 72], rax
    add rax, rdx
    mov [rsp + 80], rax
    add rax, rdx
    mov [rsp + 88], rax
    add rax, rdx
    mov [rsp + 96], rax
    mov rdi, [rbx + VKD_GPU]
    lea rsi, [rbx + VKD_ST3D]
    mov edx, r13d
    lea rcx, [rsp + 56]
    lea r8, [rsp + 24]
    call PLT.fermi_tex_upload_cube
    jmp .at_done
.chk_dxt:
    mov eax, [r12 + VKIM_FMT]
    cmp eax, 131
    je .is_dxt
    cmp eax, 132
    je .is_dxt
    cmp eax, 137
    je .is_dxt
    cmp eax, 139
    jne .chk_mips
.is_dxt:
    mov ecx, FERMI_TEX_DXT1
    mov edx, FERMI_TEX_DXT5
    cmp eax, 137
    cmovae ecx, edx
    mov [rsp + 120], ecx        ; fmt
    lea eax, [r13 + 3]
    shr eax, 2
    lea edx, [r14 + 3]
    shr edx, 2
    imul rax, rdx
    shl rax, 3                  ; * 8
    cmp dword [rsp + 120], FERMI_TEX_DXT5
    jne .bsz_ok
    shl rax, 1                  ; * 16
.bsz_ok:
    mov [rsp + 112], rax        ; bsz
    mov rdi, rax
    call PLT.malloc
    test rax, rax
    jz .err
    mov r15, rax                ; blk
    mov rdi, [rbx + VKD_GPU]
    mov rsi, [rsp + 104]
    mov rdx, r15
    mov rcx, [rsp + 112]
    call PLT.fermi_read
    mov rax, [rsp + 112]
    mov [rsp + 0], rax
    mov qword [rsp + 8], 1
    lea rax, [rsp + 24]
    mov [rsp + 16], rax
    mov rdi, [rbx + VKD_GPU]
    lea rsi, [rbx + VKD_ST3D]
    mov edx, r13d
    mov ecx, r14d
    mov r8d, [rsp + 120]
    mov r9, r15
    call PLT.fermi_tex_upload_dxt

include 'vk_fermi_game_p3b.inc'
