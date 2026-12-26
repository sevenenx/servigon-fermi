; =============================================================================
; vk_fermi_game.asm - Game-Ready Vulkan 1.1+ / DXVK Layer (Shadow/MSAA4/DXT/UBO)
; =============================================================================
format ELF64
include 'pic_abi.inc'
include 'vk_defs.inc'

extrn malloc
extrn calloc
extrn free
extrn strcmp
extrn fermi_3d_init
extrn fermi_3d_upload_tex
extrn fermi_read
extrn fermi_dma_copy
extrn fermi_adv_tile_mode
extrn fermi_bl_alloc
extrn fermi_tex_upload_cube
extrn fermi_tex_upload_dxt
extrn fermi_tex_upload_mips
extrn fermi_tex_create_rt_view
extrn fermi_adv_render
extrn fermi_adv_detile_rt
extrn fermi_adv_resolve_msaa4

section '.rodata' align 8
plobj k_vk_white32
    db 4096 dup 0xFF
pendobj k_vk_white32
plobj ks_tcp
    db 'vkTrimCommandPool', 0
pendobj ks_tcp
plobj ks_tcpk
    db 'vkTrimCommandPoolKHR', 0
pendobj ks_tcpk
plobj ks_gdsls
    db 'vkGetDescriptorSetLayoutSupport', 0
pendobj ks_gdsls
plobj ks_gdslsk
    db 'vkGetDescriptorSetLayoutSupportKHR', 0
pendobj ks_gdslsk
plobj ks_csff
    db 'vkCmdSetFrontFaceEXT', 0
pendobj ks_csff
plobj ks_cspt
    db 'vkCmdSetPrimitiveTopologyEXT', 0
pendobj ks_cspt
plobj ks_csvwc
    db 'vkCmdSetViewportWithCountEXT', 0
pendobj ks_csvwc
plobj ks_csswc
    db 'vkCmdSetScissorWithCountEXT', 0
pendobj ks_csswc

section '.data.rel.ro' writeable align 8
plobj g_game_tbl
    dq ks_tcp, vk_trim_cp
    dq ks_tcpk, vk_trim_cp
    dq ks_gdsls, vk_get_dsl
    dq ks_gdslsk, vk_get_dsl
    dq ks_csff, vk_noop2
    dq ks_cspt, vk_noop2
    dq ks_csvwc, vk_noop3
    dq ks_csswc, vk_noop3
    dq 0, 0
pendobj g_game_tbl

section '.text' executable align 16

plfunc vk_vtx_fmt
    mov eax, 0x38200000
    cmp edi, 106
    jne .c103
    mov eax, 0x38400000
    jmp .done
.c103:
    cmp edi, 103
    jne .c100
    mov eax, 0x38800000
    jmp .done
.c100:
    cmp edi, 100
    jne .c37
    mov eax, 0x3A400000
    jmp .done
.c37:
    cmp edi, 37
    jne .done
    mov eax, 0x11400000
.done:
    and esi, 0x3FFF
    shl esi, 7
    or eax, esi
    pret
pendfunc vk_vtx_fmt

pfunc vk_fermi_ensure_3d
    push rbx
    push r12
    push r13
    sub rsp, 24                 ; [rsp+0]=arg7 (8B + align)
    mov rbx, rdi                ; dev
    mov r12d, 512
    test esi, esi
    jz .hrw
    lea r12d, [rsi + 15]
    and r12d, -16               ; rw
.hrw:
    mov r13d, 512
    test edx, edx
    cmovnz r13d, edx            ; rh
    cmp dword [rbx + VKD_ST3D_READY], 0
    je .init
    cmp [rbx + VKD_ST3D_W], r12d
    jne .upd
    cmp [rbx + VKD_ST3D_H], r13d
    je .ok
.upd:
    mov [rbx + VKD_ST3D_W], r12d
    mov [rbx + VKD_ST3D_H], r13d
    lea eax, [r12 * 4]
    mov [rbx + VKD_ST3D_PITCH], eax
    jmp .ok
.init:
    mov rdi, [rbx + VKD_GPU]
    lea rsi, [rbx + VKD_ST3D]
    mov edx, r12d
    mov ecx, r13d
    lea r8, [rbx + VKD_SDIR]
    call PLT.fermi_3d_init
    test eax, eax
    jnz .err
    lea rax, [rbx + VKD_DEF_TEX]
    mov [rsp], rax
    mov rdi, [rbx + VKD_GPU]
    lea rsi, [rbx + VKD_ST3D]
    mov edx, 32
    mov ecx, 32
    lea r8, [k_vk_white32]
    mov r9d, 1
    call PLT.fermi_3d_upload_tex
    mov dword [rbx + VKD_ST3D_READY], 1
.ok:
    xor eax, eax
    jmp .ret
.err:
    mov eax, -1
.ret:
    add rsp, 24
    pop r13
    pop r12
    pop rbx
    pret
pendfunc vk_fermi_ensure_3d

include 'vk_fermi_game_p2.inc'
include 'vk_fermi_game_p3.inc'
include 'vk_fermi_game_p4.inc'
pic_noexec_stack
