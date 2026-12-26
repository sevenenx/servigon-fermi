.xl:
    cmp r11d, [rsp]
    jae .yn
    lea ebx, [r11*2]            ; x0
    lea r12d, [rbx + 1]         ; x1
    cmp r12d, [rsp + 8]
    cmovae r12d, ebx
    lea eax, [r8 + rbx]
    shl rax, 2
    lea rdi, [r14 + rax]        ; p00
    lea eax, [r8 + r12]
    shl rax, 2
    lea rsi, [r14 + rax]        ; p10
    lea eax, [r9 + rbx]
    shl rax, 2
    lea rdx, [r14 + rax]        ; p01
    lea eax, [r9 + r12]
    shl rax, 2
    lea rcx, [r14 + rax]        ; p11
    lea eax, [r10 + r11]
    shl rax, 2
    lea r13, [r15 + rax]        ; o
    xor ebx, ebx
.cl:
    movzx eax, byte [rdi + rbx]
    movzx r12d, byte [rsi + rbx]
    add eax, r12d
    movzx r12d, byte [rdx + rbx]
    add eax, r12d
    movzx r12d, byte [rcx + rbx]
    add eax, r12d
    add eax, 2
    shr eax, 2
    mov [r13 + rbx], al
    inc ebx
    cmp ebx, 4
    jb .cl
    inc r11d
    jmp .xl
.yn:
    inc dword [rsp + 16]
    jmp .yl
.done:
    add rsp, 24
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    pret
pendfunc box_downsample

; int fermi_tex_upload_mips(ctx, st, w, h, rgba_l0, max_levels, out)
pfunc fermi_tex_upload_mips
    push rbx
    push r12
    push r13
    push r14
    push r15
    sub rsp, 376                ; [rsp+0]=arg7, [16]=tic(32), [48]=tsc(32), [80]=l_off(48), [128]=l_tm(48), [176]=l_p(48), [224]=l_w(48), [272]=l_h(48), [320..375]=locals
    mov rbx, rdi                ; ctx
    mov r12, rsi                ; st
    mov [rsp + 320], edx        ; w
    mov [rsp + 324], ecx        ; h
    mov [rsp + 328], r8         ; rgba_l0
    test r9d, r9d
    jz .def_ml
    cmp r9d, 10
    jbe .ml_ok
.def_ml: mov r9d, 10
.ml_ok:
    mov [rsp + 336], r9d        ; max_levels
    mov edi, ecx
    call fermi_adv_tile_mode
    mov [rsp + 340], eax        ; tm0
    mov r13d, [rsp + 320]       ; cw
    mov r14d, [rsp + 324]       ; ch
    xor r15d, r15d              ; total = 0
    xor eax, eax                ; l = 0
.m_plan:
    cmp eax, [rsp + 336]
    jae .m_done
    push rax
    mov edi, r14d
    call fermi_adv_tile_mode
    mov r8d, eax                ; tm
    mov edi, r8d
    call tile_y
    mov r9d, eax                ; ty
    pop rax
    mov [rsp + 80 + rax*4], r15d
    mov [rsp + 128 + rax*4], r8d
    lea ecx, [r13*4 + 63]
    and ecx, -64                ; bl_p
    mov [rsp + 176 + rax*4], ecx
    mov [rsp + 224 + rax*4], r13d
    mov [rsp + 272 + rax*4], r14d
    lea edx, [r14 + r9 - 1]
    neg r9d
    and edx, r9d
    imul edx, ecx
    add r15d, edx
    lea edx, [rax + 1]
    mov [rsp + 344], edx        ; lvls
    cmp r13d, 1
    jne .sh
    cmp r14d, 1
    je .m_done
.sh:
    cmp r13d, 1
    jbe .sh_h
    shr r13d, 1
.sh_h:
    cmp r14d, 1
    jbe .sh_n
    shr r14d, 1
.sh_n:
    inc eax
    jmp .m_plan
.m_done:
    mov rdi, r15
    call fermi_bl_alloc
    mov [rsp + 352], rax        ; bl_va
    mov eax, [rsp + 320]
    mov ecx, [rsp + 324]
    imul rax, rcx
    shl rax, 2
    mov r15, rax                ; l0_sz
    mov rdi, r15
    call PLT.malloc
    mov r13, rax                ; cur
    mov rdi, r15
    call PLT.malloc
    mov r14, rax                ; nxt
    test r13, r13
    jz .om_f
    test r14, r14
    jz .om_f
    mov rdi, r13
    mov rsi, [rsp + 328]
    mov rdx, r15
    call PLT.memcpy
    xor r15d, r15d              ; l = 0
    mov dword [rsp + 360], 0    ; rc = 0
