; =============================================================================
; libfermi_detile_rect.inc - 2D Partial 0x9039 M2MF Block-Linear -> Linear Detile
; =============================================================================

; int fermi_adv_detile_rect(ctx, bl_va, dst_lin_va, rt_w, rt_h, tm,
;                           [rbp+16]=x, [rbp+24]=y, [rbp+32]=rw, [rbp+40]=rh)
pfunc fermi_adv_detile_rect
    push rbx
    push r12
    push r13
    push r14
    push r15
    sub rsp, 200                ; [rsp]=pb[48](192B)
    mov rbx, rdi                ; ctx
    mov r12, rsi                ; bl_va
    mov r13, rdx                ; dst_lin_va
    mov r14d, ecx               ; rt_w
    shl r14d, 2                 ; full pitch = rt_w * 4
    mov [rsp + 192], r8d        ; rt_h
    mov eax, r9d                ; tm
    test eax, eax
    jnz .tm_ok
    mov edi, r8d
    call PLT.fermi_adv_tile_mode
.tm_ok:
    mov r15, rsp
    ; WFI on subch 1 (3D) before M2MF detile
    mov dword [r15], (1 shl 29) or (1 shl 16) or (SUBCH_3D shl 13) or (0x0110 shr 2)
    mov dword [r15 + 4], 0
    ; M2MF SRC block-linear surface descriptor (0x0204..0x0214)
    mov dword [r15 + 8], (1 shl 29) or (5 shl 16) or (SUBCH_M2MF shl 13) or (0x0204 shr 2)
    mov [r15 + 12], eax         ; tm
    lea ecx, [r14 + 63]
    and ecx, -64
    mov [r15 + 16], ecx         ; bl_pitch (64B aligned)
    mov ecx, [rsp + 192]
    mov [r15 + 20], ecx         ; rt_h
    mov dword [r15 + 24], 1
    mov dword [r15 + 28], 0
    ; DST linear pitch (0x0318)
    mov dword [r15 + 32], (1 shl 29) or (1 shl 16) or (SUBCH_M2MF shl 13) or (0x0318 shr 2)
    mov [r15 + 36], r14d
    ; SRC BL VA (0x030C)
    mov dword [r15 + 40], (1 shl 29) or (2 shl 16) or (SUBCH_M2MF shl 13) or (0x030C shr 2)
    mov rdx, r12
    shr rdx, 32
    mov [r15 + 44], edx
    mov [r15 + 48], r12d
    ; DST linear VA offset by y*pitch + x*4 (0x0238)
    mov eax, [rbp + 24]         ; y
    imul rax, r14               ; y * pitch
    mov ecx, [rbp + 16]         ; x
    shl rcx, 2                  ; x * 4
    add rax, rcx
    add rax, r13                ; dst_va + y*pitch + x*4
    mov dword [r15 + 52], (1 shl 29) or (2 shl 16) or (SUBCH_M2MF shl 13) or (0x0238 shr 2)
    mov rdx, rax
    shr rdx, 32
    mov [r15 + 56], edx
    mov [r15 + 60], eax
    ; SRC X_IN (bytes=x*4), Y_IN (y) at 0x0344
    mov dword [r15 + 64], (1 shl 29) or (2 shl 16) or (SUBCH_M2MF shl 13) or (0x0344 shr 2)
    mov eax, [rbp + 16]
    shl eax, 2
    mov [r15 + 68], eax         ; x * 4 bytes
    mov eax, [rbp + 24]
    mov [r15 + 72], eax         ; y
    ; LINE_LENGTH_IN (rw*4), LINE_COUNT (rh) at 0x031C
    mov dword [r15 + 76], (1 shl 29) or (2 shl 16) or (SUBCH_M2MF shl 13) or (0x031C shr 2)
    mov eax, [rbp + 32]         ; rw
    shl eax, 2
    mov [r15 + 80], eax
    mov eax, [rbp + 40]         ; rh
    mov [r15 + 84], eax
    ; EXEC (0x0300): SRC_BL -> DST_LIN
    mov dword [r15 + 88], (1 shl 29) or (1 shl 16) or (SUBCH_M2MF shl 13) or (0x0300 shr 2)
    mov dword [r15 + 92], 0x00100100
    mov rdi, rbx
    mov rsi, rsp
    mov edx, 24                 ; 96 bytes = 24 dwords
    call PLT.fermi_push_raw_async
    add rsp, 200
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    pret
pendfunc fermi_adv_detile_rect
