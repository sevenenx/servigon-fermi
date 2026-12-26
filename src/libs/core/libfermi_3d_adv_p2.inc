; libfermi_3d_adv_p2.inc - emit_adv_draw (7-CB0 ring), fermi_adv_render, detile, resolve

; static uint32_t *emit_cb(uint32_t *r15_in, uint64_t va, const uint32_t *w, uint32_t nw, uint32_t bind_m)
plfunc emit_cb
    mov rax, rdi
    test rdx, rdx
    jz .r
    test ecx, ecx
    jz .r
    cmp ecx, 64
    mov r9d, 64
    cmova ecx, r9d
    mov dword [rax], (1 shl 29) or (4 shl 16) or (SUBCH_3D shl 13) or (0x2380 shr 2)
    mov dword [rax + 4], 256
    mov r9, rsi
    shr r9, 32
    mov [rax + 8], r9d
    mov [rax + 12], esi
    mov dword [rax + 16], 0
    mov r9d, ecx
    shl r9d, 16
    or r9d, (3 shl 29) or (SUBCH_3D shl 13) or (0x2390 shr 2)
    mov [rax + 20], r9d
    lea rdi, [rax + 24]
    mov rsi, rdx
    rep movsd
    shr r8d, 2
    or r8d, (1 shl 29) or (1 shl 16) or (SUBCH_3D shl 13)
    mov [rdi], r8d
    mov dword [rdi + 4], 1
    lea rax, [rdi + 8]
.r: pret
pendfunc emit_cb

; static uint32_t *emit_adv_draw(uint32_t *pb_cur, const fermi_adv_draw_t *ad, uint32_t didx)
plfunc emit_adv_draw
    push rbx
    push r12
    push r13
    push r14
    push r15
    mov r15, rdi
    mov rbx, rsi                ; ad
    mov eax, edx
    xor edx, edx
    mov ecx, 7
    div ecx                     ; edx = slot = didx % 7
    mov r12d, edx
    test r12d, r12d
    jnz .sh
    test eax, eax
    jz .sh
    pb_m1 0x0110, 0
.sh:
    pb_inc SUBCH_3D, 0x2040, 2
    pb_w 0x11
    mov eax, [rbx + OFF_D_VPO]
    pb_w eax
    mov eax, [rbx + OFF_D_VPG]
    test eax, eax
    mov ecx, 32
    cmovz eax, ecx
    pb_m1 0x204C, eax
    pb_inc SUBCH_3D, 0x2140, 2
    pb_w 0x51
    mov eax, [rbx + OFF_D_FPO]
    pb_w eax
    mov eax, [rbx + OFF_D_FPG]
    test eax, eax
    cmovz eax, ecx
    pb_m1 0x214C, eax
    shl r12d, 9                 ; slot * 512
    mov rdi, r15
    lea rsi, [r12 + VA_CB0_VP]
    mov rdx, [rbx + OFF_D_VPCB]
    mov ecx, [rbx + OFF_D_VPW]
    mov r8d, 0x2410
    call emit_cb
    mov rdi, rax
    lea rsi, [r12 + VA_CB0_FP]
    mov rdx, [rbx + OFF_D_FPCB]
    mov ecx, [rbx + OFF_D_FPW]
    mov r8d, 0x2490
    call emit_cb
    mov r15, rax
    xor r13d, r13d              ; b = 0..3
.ubo_l:
    mov rax, [rbx + OFF_AD_VUBO + r13*8]
    test rax, rax
    jz .f_ubo
    mov ecx, [rbx + OFF_AD_VUSZ + r13*4]
    test ecx, ecx
    jz .f_ubo
    add ecx, 255
    and ecx, -256
    pb_inc SUBCH_3D, 0x2380, 3
    pb_w ecx
    mov rdx, rax
    shr rdx, 32
    pb_w edx
    pb_w eax
    lea edx, [r13 + 1]
    shl edx, 4
    or edx, 1
    pb_m1 0x2410, edx
.f_ubo:
    mov rax, [rbx + OFF_AD_FUBO + r13*8]
    test rax, rax
    jz .ubo_n
    mov ecx, [rbx + OFF_AD_FUSZ + r13*4]
    test ecx, ecx
    jz .ubo_n
    add ecx, 255
    and ecx, -256
    pb_inc SUBCH_3D, 0x2380, 3
    pb_w ecx
    mov rdx, rax
    shr rdx, 32
    pb_w edx
    pb_w eax
    lea edx, [r13 + 1]
    shl edx, 4
    or edx, 1
    pb_m1 0x2490, edx
.ubo_n:
    inc r13d
    cmp r13d, 4
    jb .ubo_l
    cmp dword [rbx + OFF_AD_HTU], 0
    je .one_tex
    xor r13d, r13d
.tu_l:
    mov eax, [rbx + OFF_AD_TU + r13*4]
    cmp eax, 0xFFFFFFFF
    je .tu_n
    mov ecx, eax
    shl ecx, 9
    lea edx, [r13*2 + 1]
    or ecx, edx
    pb_m1 0x2484, ecx
    shl eax, 12
    mov edx, r13d
    shl edx, 4
    or eax, edx
    or eax, 1
    pb_m1 0x2480, eax
.tu_n:
    inc r13d
    cmp r13d, 8
    jb .tu_l
    jmp .state
.one_tex:
    mov eax, [rbx + OFF_D_TEX]
    mov ecx, eax
    shl ecx, 9
    or ecx, 1
    pb_m1 0x2484, ecx
    shl eax, 12
    or eax, 1
    pb_m1 0x2480, eax

include 'libfermi_3d_adv_p2_s2.inc'
include 'libfermi_3d_adv_p2_s3.inc'
include 'libfermi_3d_adv_p2_s4.inc'
