.fp0:
    test rbx, rbx
    jz .ft
    mov rsi, [r12 + OFF_PM_PKVA]
    test rsi, rsi
    jz .fp1
    mov rdi, rbx
    call PLT.fermi_free
.fp1:
    mov rsi, [r12 + OFF_PM_PKVA + 8]
    test rsi, rsi
    jz .ft
    mov rdi, rbx
    call PLT.fermi_free
.ft:
    mov rdi, [r12 + OFF_PM_TMP]
    call PLT.free
    mov rdi, r12
    xor eax, eax
    mov ecx, SZ_FPRIME / 8
    rep stosq
    mov dword [r12 + OFF_PM_GTT + GTT_FD], -1
    mov dword [r12 + OFF_PM_GTT + SZ_FERMI_GTT + GTT_FD], -1
.r: pop r12
    pop rbx
    pret
pendfunc fermi_prime_fini

; static int launch_pack(ctx, pm, src_va, dst_va, async)
plfunc launch_pack
    sub rsp, 112                ; [rsp+0..56]=launch stack args, [rsp+64..95]=cb(32B)
    cmp dword [rsi + OFF_PM_TGTT], 0
    je .p565
    mov r9d, [rsi + OFF_PM_RTW]
    mov eax, [rsi + OFF_PM_H]
    imul rax, r9
    shl rax, 2                  ; size = rt_w * h * 4
    mov r10, rdx                ; src_va
    mov r11, rcx                ; dst_va
    mov rsi, r10
    mov rdx, r11
    mov rcx, rax
    xor r9d, r9d                ; gpu_ns = NULL
    call PLT.fermi_dma_copy
    add rsp, 112
    pret
.p565:
    mov [rsp + 64], rdx         ; src_va
    mov [rsp + 72], rcx         ; dst_va
    mov qword [rsp + 80], 0
    mov qword [rsp + 88], 0
    mov [rsp + 48], r8          ; async
    mov qword [rsp + 56], 0     ; gpu_ns = NULL
    lea rax, [rsp + 64]
    mov [rsp + 32], rax         ; cb
    mov qword [rsp + 40], 24    ; cb_sz
    mov qword [rsp + 16], 24    ; gpr
    mov qword [rsp + 24], 0     ; shared
    mov qword [rsp + 8], 1      ; bz
    cmp dword [rsi + OFF_PM_S2X], 0
    je .p1x1
    mov eax, [rsi + OFF_PM_RTW]
    mov [rsp + 80], eax         ; sw
    mov edx, eax
    shr edx, 2                  ; dw2 = rt_w / 4
    mov [rsp + 84], edx
    shr edx, 5                  ; gx = dw2 / 32
    mov ecx, [rsi + OFF_PM_H]
    shr ecx, 4                  ; gy = (h/2) / 8
    mov qword [rsp], 8          ; by = 8
    mov r8d, 1                  ; gz
    mov r9d, 32                 ; bx
    mov esi, [rsi + OFF_PM_C2]
    call PLT.fermi_launch
    add rsp, 112
    pret
.p1x1:
    mov eax, [rsi + OFF_PM_RTW]
    imul eax, [rsi + OFF_PM_H]
    shr eax, 1                  ; n_pairs
    mov [rsp + 80], eax
    lea edx, [rax + 255]
    shr edx, 8                  ; gx = (n_pairs + 255) / 256
    mov ecx, 1                  ; gy
    mov r8d, 1                  ; gz
    mov r9d, 256                ; bx
    mov qword [rsp], 1          ; by
    mov esi, [rsi + OFF_PM_C1]
    call PLT.fermi_launch
    add rsp, 112
    pret
pendfunc launch_pack

; int fermi_prime_present_tiled_xrgb(ctx, pm, bl_va, tile_mode, dst_xrgb)
pfunc fermi_prime_present_tiled_xrgb
    push rbx
    push r12
    push r13
    push r14
    push r15
    sub rsp, 24                 ; [rsp]=arg7(tile_mode)
    test rdi, rdi
    jz .e1
    test rsi, rsi
    jz .e1
    cmp dword [rsi + OFF_PM_RDY], 0
    je .e1
    test r8, r8
    jz .e1
    cmp dword [rsi + OFF_PM_TGTT], 0
    je .e1
    mov rbx, rdi                ; ctx
    mov r12, rsi                ; pm
    mov r13, r8                 ; dst_xrgb
    mov r14d, [r12 + OFF_PM_CUR] ; cur
    mov r15d, r14d
    xor r15d, 1                 ; prev
    mov [rsp], rcx              ; 7th arg = tile_mode
    mov eax, r14d
    shl rax, 5                  ; cur * 32 (SZ_FERMI_GTT)
    mov rsi, rdx                ; bl_va
    mov rdx, [r12 + OFF_PM_GTT + rax + GTT_VA]
    mov ecx, [r12 + OFF_PM_RTW]
    mov r8d, [r12 + OFF_PM_H]
    mov r9d, 4
    call PLT.fermi_adv_detile_rt
    test eax, eax
    jnz .e2
    cmp dword [r12 + OFF_PM_PND], 0
    jne .piped
    mov rdi, rbx
    xor esi, esi
    xor edx, edx
    call PLT.fermi_sync
    test eax, eax
    jnz .e2
    mov eax, r14d
    shl rax, 5
    mov rdi, r13
    mov rsi, [r12 + OFF_PM_GTT + rax + GTT_CPU]
    mov edx, [r12 + OFF_PM_RTW]
    mov ecx, [r12 + OFF_PM_W]
    mov r8d, [r12 + OFF_PM_H]
    call copy_swiz_rows
    xor dword [r12 + OFF_PM_CUR], 1
    mov dword [r12 + OFF_PM_PND], 1
    xor eax, eax
    jmp .ret
.piped:
    mov rdi, rbx
    call PLT.fermi_flush_tx
    mov eax, r15d
    shl rax, 5
    mov rdi, r13
    mov rsi, [r12 + OFF_PM_GTT + rax + GTT_CPU]
    mov edx, [r12 + OFF_PM_RTW]
    mov ecx, [r12 + OFF_PM_W]
    mov r8d, [r12 + OFF_PM_H]
    call copy_swiz_rows
    mov rdi, rbx
    xor esi, esi
    xor edx, edx
    call PLT.fermi_sync
    xor dword [r12 + OFF_PM_CUR], 1
    xor eax, eax
    jmp .ret
.e2: mov eax, -2
    jmp .ret
.e1: mov eax, -1
.ret:
    add rsp, 24
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    pret
pendfunc fermi_prime_present_tiled_xrgb

; int fermi_prime_present_xrgb(ctx, pm, src_fb_va, dst_xrgb)
