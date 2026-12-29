; =============================================================================
; vk_fermi_game_p4.inc - Fill Adv Draw Descriptor (16-arg System V ABI)
; =============================================================================

pfunc vk_fermi_fill_adv_draw
    push rbx
    push r12
    mov r12, rdi                ; dev
    mov rbx, rsi                ; ad
    mov r11, rcx                ; ds
    mov rdi, rbx
    xor eax, eax
    mov ecx, SZ_FAD / 8
    rep stosq
    mov eax, [rdx + VKP_VP_OFF]
    mov [rbx + F3D_VPOFF], eax
    mov eax, [rdx + VKP_VP_GPR]
    mov [rbx + F3D_VPGPR], eax
    mov eax, [rdx + VKP_FP_OFF]
    mov [rbx + F3D_FPOFF], eax
    mov eax, [rdx + VKP_FP_GPR]
    mov [rbx + F3D_FPGPR], eax
    mov [rbx + F3D_VPCB0], r8
    mov dword [rbx + F3D_VPW], 48
    mov [rbx + F3D_FPCB0], r8
    mov dword [rbx + F3D_FPW], 48
    mov eax, [rdx + VKP_VSTRIDE]
    mov [rbx + F3D_VSTR], eax
    mov eax, [r12 + VKD_DEF_TEX]
    mov [rbx + F3D_TEX], eax
    mov eax, [rbp + 80]         ; dflags
    mov [rbx + F3D_FLAGS], eax
    mov eax, [rbp + 88]         ; dcmp
    mov [rbx + FAD_DFUNC], eax
    mov eax, [rbp + 56]         ; inst
    mov r10d, 1
    test eax, eax
    cmovz eax, r10d
    mov [rbx + FAD_INST], eax
    mov eax, [rbp + 48]         ; fidx
    mov [rbx + FAD_FIDX], eax
    cmp dword [rdx + VKP_HAS_VFMT], 0
    je .mesh
    mov rax, [rdx + VKP_VFMT]
    mov [rbx + FAD_VFMT], rax
    mov rax, [rdx + VKP_VFMT + 8]
    mov [rbx + FAD_VFMT + 8], rax
    mov dword [rbx + FAD_HASVFMT], 1
.mesh:
    mov [rbx + 0], r9           ; vb
    mov eax, [rbp + 16]         ; vsz
    mov [rbx + 8], eax
    mov eax, [rbp + 40]         ; icnt
    test eax, eax
    jz .non_idx
    mov r10, [rbp + 24]         ; ib
    mov [rbx + 16], r10
    mov r10d, [rbp + 32]        ; isz
    mov [rbx + 24], r10d
    mov [rbx + 28], eax
    jmp .tex_init
.non_idx:
    mov eax, [rbp + 64]         ; fvtx
    mov [rbx + F3D_FVTX], eax
    mov eax, [rbp + 72]         ; vcnt
    mov [rbx + F3D_VCNT], eax
.tex_init:
    mov rax, -1
    mov [rbx + FAD_TEXU + 0], rax
    mov [rbx + FAD_TEXU + 8], rax
    mov [rbx + FAD_TEXU + 16], rax
    mov [rbx + FAD_TEXU + 24], rax
    test r11, r11               ; ds
    jz .done
    xor edx, edx
.ubo_lp:
    mov rax, [r11 + VKDS_UBO_VA + rdx*8]
    test rax, rax
    jz .ubo_nx
    mov r10d, [r11 + VKDS_UBO_SZ + rdx*4]
    test r10d, r10d
    jz .ubo_nx
    mov [rbx + FAD_VPUBOVA + rdx*8], rax
    mov [rbx + FAD_FPUBOVA + rdx*8], rax
    mov [rbx + FAD_VPUBOSZ + rdx*4], r10d
    mov [rbx + FAD_FPUBOSZ + rdx*4], r10d
.ubo_nx:
    inc edx
    cmp edx, 4
    jb .ubo_lp
    cmp dword [r11 + VKDS_HAS_IMG], 0
    je .done
    mov dword [rbx + FAD_HASTEX], 1
    xor edx, edx
.img_lp:
    mov rax, [r11 + VKDS_IV + rdx*8]
    test rax, rax
    jz .img_nx
    mov rax, [rax + VKIV_IMG]
    test rax, rax
    jz .img_nx
    cmp dword [rax + VKIM_HAS_TIC], 0
    je .img_nx
    mov r10d, [rax + VKIM_TIC]
    mov [rbx + FAD_TEXU + rdx*4], r10d
.img_nx:
    inc edx
    cmp edx, 8
    jb .img_lp
.done:
    xor eax, eax
    pop r12
    pop rbx
    pret
pendfunc vk_fermi_fill_adv_draw

include 'vk_fermi_game_p4b.inc'
include 'vk_fermi_game_p5.inc'
