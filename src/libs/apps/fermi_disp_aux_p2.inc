; fermi_disp_aux_p2.inc - fdp_aux_xfer implementation

; int fdp_aux_xfer(gpu, ch, type, addr, buf, len, stat_out=[rbp+16])
; Locals (5 callee=40B, sub rsp, 72 -> 112B aligned):
;  [rsp+0..15]=x[4], [rsp+16]=type, [rsp+20]=addr, [rsp+24]=buf, [rsp+32]=len,
;  [rsp+36]=ctrl, [rsp+40]=st, [rsp+44]=rc, [rsp+48]=r, [rsp+52]=t
pfunc fdp_aux_xfer
    push rbx
    push r12
    push r13
    push r14
    push r15
    sub rsp, 72
    test rdi, rdi
    jz .err1
    cmp esi, 3
    ja .err1
    movzx r9d, r9b
    cmp r9d, 16
    ja .err1
    mov rbx, rdi                ; gpu
    mov r12d, esi               ; ch
    imul r13d, esi, 0x50        ; b = ch * 0x50
    movzx edx, dl
    mov [rsp + 16], edx         ; type
    mov [rsp + 20], ecx         ; addr
    mov [rsp + 24], r8          ; buf
    mov [rsp + 32], r9d         ; len
    mov r14, [rbp + 16]         ; stat_out
    mov rdi, rbx
    mov esi, r12d
    xor edx, edx
    call aux_pad_mode
    mov rdi, rbx
    lea esi, [r13d + 0x00E4E4]
    mov edx, 0x00300000
    mov ecx, 0x00100000
    call aux_msk
    xor r15d, r15d              ; t = 0
.wait_rdy:
    cmp r15d, 200
    jge .rdy_done
    mov rdi, rbx
    lea esi, [r13d + 0x00E4E4]
    call aux_rd
    and eax, 0x03000000
    cmp eax, 0x01000000
    je .rdy_done
    mov edi, 5
    call PLT.usleep
    inc r15d
    jmp .wait_rdy
.rdy_done:
    mov rdi, rbx
    lea esi, [r13d + 0x00E4E8]
    call aux_rd
    mov [rsp + 40], eax         ; st
    mov rdi, rbx
    lea esi, [r13d + 0x00E4E8]
    mov edx, eax
    call PLT.fermi_disp_wr32
    mov eax, [rsp + 40]
    test eax, 0x10000000
    jnz .hpd_ok
    test r14, r14
    jz .no_s2
    mov [r14], eax
.no_s2:
    mov rdi, rbx
    lea esi, [r13d + 0x00E4E4]
    mov edx, 0x00310000
    xor ecx, ecx
    call aux_msk
    mov eax, -2
    jmp .ret
.hpd_ok:
    test dword [rsp + 16], 1
    jnz .build_ctrl
    mov rsi, [rsp + 24]
    test rsi, rsi
    jz .build_ctrl
    mov edx, [rsp + 32]
    test edx, edx
    jz .build_ctrl
    mov qword [rsp], 0
    mov qword [rsp + 8], 0
    mov rdi, rsp
    call PLT.memcpy
    xor r15d, r15d
.tx_l:
    cmp r15d, 4
    jae .build_ctrl
    mov rdi, rbx
    lea esi, [r13d + r15d*4 + 0x00E4C0]
    mov edx, [rsp + r15*4]
    call PLT.fermi_disp_wr32
    inc r15d
    jmp .tx_l
.build_ctrl:
    mov rdi, rbx
    lea esi, [r13d + 0x00E4E4]
    call aux_rd
    and eax, not 0x0001F1FF
    mov edx, [rsp + 16]
    shl edx, 12
    or eax, edx
    mov ecx, [rsp + 32]
    mov edx, 0x100
    test ecx, ecx
    jz .len_ok
    lea edx, [ecx - 1]
.len_ok:
    or eax, edx
    mov [rsp + 36], eax         ; ctrl
    mov rdi, rbx
    lea esi, [r13d + 0x00E4E0]
    mov edx, [rsp + 20]
    and edx, 0xFFFFF
    call PLT.fermi_disp_wr32
    mov dword [rsp + 44], -3    ; rc = -3
    mov dword [rsp + 48], 0     ; r = 0

include 'fermi_disp_aux_p2b.inc'
