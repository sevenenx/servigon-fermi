; =============================================================================
; libgl_core45_p5b.inc - fgl_upload_rgtc (BC4 RGTC1 / BC5 RGTC2 Normal Maps)
; =============================================================================

pfunc fgl_upload_rgtc
    push rbx
    push r12
    push r13
    push r14
    push r15
    sub rsp, 104                ; [0]=arg7,[8]=bc5,[12]=bw,[16]=bh,[20]=bsz,[24]=w,[28]=h,[32]=blk,[40]=rgba,[48..63]=ch0,[64..79]=ch1,[80]=by,[84]=bx,[88]=c,[96]=t
    mov [rsp + 88], rdi         ; c
    mov [rsp + 96], rsi         ; t
    xor eax, eax
    cmp edx, GL_RGTC2_UNORM
    je .s5
    cmp edx, GL_RGTC2_SNORM
    jne .s4
.s5: mov eax, 1
.s4: mov [rsp + 8], eax         ; is_bc5
    mov [rsp + 24], ecx         ; w
    mov [rsp + 28], r8d         ; h
    mov [rsp + 32], r9          ; blk
    mov rdi, rcx
    imul rdi, r8
    shl rdi, 2
    call PLT.malloc
    test rax, rax
    jz .done
    mov [rsp + 40], rax         ; rgba
    mov eax, [rsp + 24]
    add eax, 3
    shr eax, 2
    mov [rsp + 12], eax         ; bw
    mov eax, [rsp + 28]
    add eax, 3
    shr eax, 2
    mov [rsp + 16], eax         ; bh
    mov eax, 8
    cmp dword [rsp + 8], 0
    je .bsz
    mov eax, 16
.bsz: mov [rsp + 20], eax
    mov dword [rsp + 80], 0     ; by = 0
.lby:
    mov eax, [rsp + 80]
    cmp eax, [rsp + 16]
    jae .up
    mov dword [rsp + 84], 0     ; bx = 0
.lbx:
    mov eax, [rsp + 84]
    cmp eax, [rsp + 12]
    jae .nby
    mov eax, [rsp + 80]
    mov edx, [rsp + 12]
    imul rax, rdx
    mov edx, [rsp + 84]
    add rax, rdx
    mov edx, [rsp + 20]
    imul rax, rdx
    add rax, [rsp + 32]         ; b
    mov rbx, rax
    mov rdi, rbx
    lea rsi, [rsp + 48]
    call _dec_bc4_chan
    cmp dword [rsp + 8], 0
    je .fill128
    lea rdi, [rbx + 8]
    lea rsi, [rsp + 64]
    call _dec_bc4_chan
    jmp .pix
.fill128:
    lea rdi, [rsp + 64]
    mov esi, 128
    mov edx, 16
    call PLT.memset
.pix:
    xor r12d, r12d              ; py = 0..3
.lpy:
    mov r13d, [rsp + 80]
    shl r13d, 2
    add r13d, r12d              ; y = by*4 + py
    cmp r13d, [rsp + 28]
    jae .nbx
    xor r14d, r14d              ; px = 0..3
.lpx:
    mov r15d, [rsp + 84]
    shl r15d, 2
    add r15d, r14d              ; x = bx*4 + px
    cmp r15d, [rsp + 24]
    jae .npy
    mov eax, [rsp + 24]         ; w
    imul rax, r13               ; y * w
    add rax, r15                ; + x
    shl rax, 2
    add rax, [rsp + 40]         ; d
    lea ecx, [r12d*4 + r14d]
    mov dl, [rsp + 48 + rcx]
    mov [rax], dl
    mov dl, [rsp + 64 + rcx]
    mov [rax + 1], dl
    mov byte [rax + 2], 255
    mov byte [rax + 3], 255
    inc r14d
    cmp r14d, 4
    jb .lpx
.npy:
    inc r12d
    cmp r12d, 4
    jb .lpy
.nbx:
    inc dword [rsp + 84]
    jmp .lbx
.nby:
    inc dword [rsp + 80]
    jmp .lby
.up:
    mov rbx, [rsp + 96]         ; t
    mov rdi, [rbx + TX_L0]
    call PLT.free
    mov rax, [rsp + 40]
    mov [rbx + TX_L0], rax
    mov edx, [rsp + 24]
    mov ecx, [rsp + 28]
    mov [rbx + TX_W], edx
    mov [rbx + TX_H], ecx
    mov r12, [rsp + 88]         ; c
    mov rdi, [r12 + CTX_GPU]
    lea rsi, [r12 + CTX_ST3D]
    mov r8, rax
    mov r9d, [rbx + TX_LIN]
    lea rax, [rbx + TX_TIC]
    mov [rsp], rax
    call PLT.fermi_3d_upload_tex
    mov dword [rbx + TX_HTIC], 1
.done:
    add rsp, 104
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    pret
pendfunc fgl_upload_rgtc
