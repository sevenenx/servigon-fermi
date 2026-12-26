; fermi_disp_evo_p2.inc - fevo_build_core_pb, fevo_build_base_flip_pb, _fill_smpte_bars

; uint32_t fevo_build_core_pb(pb, m, fb_va, pitch, sor_idx)
pfunc fevo_build_core_pb
    ; rdi=pb, rsi=m, rdx=fb_va, ecx=pitch, r8d=sor_idx
    xor eax, eax                ; n = 0
    mov dword [rdi + 0], 0x00080804         ; (2<<18)|0x0804
    mov r9d, [rsi + EM_PCLK_KHZ]
    and r9d, 0x3FFFFF
    or r9d, 0x00800000
    mov [rdi + 4], r9d
    mov dword [rdi + 8], 0
    mov dword [rdi + 12], 0x00200810        ; (8<<18)|0x0810
    mov dword [rdi + 16], 0
    mov r9d, [rsi + EM_VTOTAL]
    shl r9d, 16
    or r9d, [rsi + EM_HTOTAL]
    mov [rdi + 20], r9d
    mov r9d, [rsi + EM_VSYNC_END]
    shl r9d, 16
    or r9d, [rsi + EM_HSYNC_END]
    mov [rdi + 24], r9d
    mov r9d, [rsi + EM_VBLANK_END]
    shl r9d, 16
    or r9d, [rsi + EM_HBLANK_END]
    mov [rdi + 28], r9d
    mov r9d, [rsi + EM_VBLANK_START]
    shl r9d, 16
    or r9d, [rsi + EM_HBLANK_START]
    mov [rdi + 32], r9d
    mov dword [rdi + 36], 0
    mov dword [rdi + 40], 0
    mov dword [rdi + 44], 0
    mov dword [rdi + 48], 0x00040860        ; (1<<18)|0x0860
    mov r9, rdx
    shr r9, 8
    mov [rdi + 52], r9d
    mov dword [rdi + 56], 0x00100868        ; (4<<18)|0x0868
    mov r10d, [rsi + EM_VACTIVE]
    shl r10d, 16
    or r10d, [rsi + EM_HACTIVE]
    mov [rdi + 60], r10d
    mov r9d, ecx
    and r9d, 0x3FF00
    or r9d, 0x00100000
    mov [rdi + 64], r9d
    mov dword [rdi + 68], 0x0000CF00
    mov dword [rdi + 72], 0xFEED0001
    mov dword [rdi + 76], 0x000408C0        ; (1<<18)|0x08C0
    mov dword [rdi + 80], 0
    mov dword [rdi + 84], 0x000408C8        ; (1<<18)|0x08C8
    mov [rdi + 88], r10d
    mov dword [rdi + 92], 0x000808D8        ; (2<<18)|0x08D8
    mov [rdi + 96], r10d
    mov [rdi + 100], r10d
    mov eax, 26                             ; n = 26
    cmp r8d, 1
    jb .do_upd
    cmp r8d, 3
    ja .do_upd
    shl r8d, 6                              ; sor_idx * 0x40
    add r8d, 0x00040600                     ; (1<<18) | (0x0600 + sor_idx*0x40)
    mov [rdi + rax*4], r8d
    inc eax
    movzx r9d, byte [rsi + EM_NHSYNC]
    shl r9d, 12
    movzx r10d, byte [rsi + EM_NVSYNC]
    shl r10d, 13
    or r9d, r10d
    or r9d, 0x00050801                      ; 1 | (8<<8) | (5<<16)
    mov [rdi + rax*4], r9d
    inc eax
.do_upd:
    mov dword [rdi + rax*4], 0x00040080     ; (1<<18)|0x0080
    inc eax
    mov dword [rdi + rax*4], 0
    inc eax
    pret
pendfunc fevo_build_core_pb

; uint32_t fevo_build_base_flip_pb(pb, fb_va, w, h, pitch)
pfunc fevo_build_base_flip_pb
    ; rdi=pb, rsi=fb_va, edx=w, ecx=h, r8d=pitch
    mov dword [rdi + 0], 0x00040084
    shr rsi, 8
    mov [rdi + 4], esi
    mov dword [rdi + 8], 0x000C0088
    shl ecx, 16
    or ecx, edx
    mov [rdi + 12], ecx
    and r8d, 0xFFFFF
    or r8d, 0x00100000
    mov [rdi + 16], r8d
    mov dword [rdi + 20], 0x0000CF00
    mov dword [rdi + 24], 0x00040080
    mov dword [rdi + 28], 0
    mov eax, 8
    pret
pendfunc fevo_build_base_flip_pb

; static void evo_fill_smpte_bars(px, w, h, frame)
plfunc evo_fill_smpte_bars
    push rbx
    push r12
    push r13
    push r14
    push r15
    mov rbx, rdi                ; px
    mov r12d, esi               ; w
    mov r13d, edx               ; h
    mov r14d, ecx
    shl r14d, 5                 ; frame * 32
    lea r15, [k_smpte_bars]
    mov eax, r13d
    imul eax, eax, 3
    shr eax, 2
    mov r8d, eax                ; h34 = h * 3 / 4
    xor r9d, r9d                ; y = 0
.y_l:
    cmp r9d, r13d
    jae .done
    xor r10d, r10d              ; x = 0
    mov r11, r9
    imul r11, r12               ; y * w
    cmp r9d, r8d
    jae .grad_row
.bar_l:
    cmp r10d, r12d
    jae .y_next
    lea eax, [r10d + r14d]
    shl eax, 3                  ; (x + frame*32) * 8
    xor edx, edx
    div r12d
    and eax, 7
    mov eax, [r15 + rax*4]
    lea rcx, [r11 + r10]
    mov [rbx + rcx*4], eax
    inc r10d
    jmp .bar_l
.grad_row:
    imul eax, r9d, 255
    xor edx, edx
    div r13d
    shl eax, 8
    or eax, 0xFF000080          ; base = 0xFF000080 | ((y*255/h)<<8)
    mov ecx, eax                ; save base in ecx
.grad_l:
    cmp r10d, r12d
    jae .y_next
    imul eax, r10d, 255
    xor edx, edx
    div r12d
    shl eax, 16
    or eax, ecx
    lea rsi, [r11 + r10]
    mov [rbx + rsi*4], eax
    inc r10d
    jmp .grad_l
.y_next:
    inc r9d
    jmp .y_l
.done:
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    pret
pendfunc evo_fill_smpte_bars

include 'fermi_disp_evo_p3.inc'
