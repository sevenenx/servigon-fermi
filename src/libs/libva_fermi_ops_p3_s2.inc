.launch_idct:
    mov rax, [rbx + VD_SCRVA]
    mov [rsp + 64], rax
    add rax, r14
    mov [rsp + 72], rax
    mov rax, [r12 + VS_GPUVA]
    mov [rsp + 80], rax
    mov rax, [rbx + VD_COSVA]
    mov [rsp + 88], rax
    mov edx, [r15 + 4]          ; n_blocks
    mov [rsp + 96], edx
    mov eax, [r15 + 8]          ; has_pred
    mov [rsp + 100], eax
    mov qword [rsp], 1          ; by
    mov qword [rsp + 8], 1      ; bz
    mov qword [rsp + 16], 32    ; gpr
    mov qword [rsp + 24], 512   ; shared
    lea rax, [rsp + 64]
    mov [rsp + 32], rax
    mov qword [rsp + 40], 40
    mov qword [rsp + 48], 0     ; sync
    mov qword [rsp + 56], 0
    mov rdi, [rbx + VD_GPU]
    mov esi, [rbx + VD_KIDCT]
    mov ecx, 1
    mov r8d, 1
    mov r9d, 64
    call PLT.fermi_launch
.next:
    inc r13d
    jmp .loop
.ok:
    xor eax, eax
    jmp .ret
.err:
    mov eax, VA_STATUS_ERR_PARAM
.ret:
    add rsp, 136
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    pret
pendfunc fva_ren_pic

pfunc fva_end_pic
    push rbx
    sub rsp, 8
    mov rbx, [rdi + OFF_VAC_DRV]
    mov eax, [rbx + VD_CURTGT]
    test eax, eax
    jz .sync
    cmp eax, FVA_MAX_SURF
    jae .sync
    imul rax, rax, SZ_VSURF
    lea rsi, [rbx + VD_SURFS + rax]
    mov rdi, rbx
    call fva_materialize_deint
.sync:
    mov rdi, [rbx + VD_GPU]
    xor esi, esi
    xor edx, edx
    call PLT.fermi_sync
    xor eax, eax
    add rsp, 8
    pop rbx
    pret
pendfunc fva_end_pic

pfunc fva_q_img_fmt
    mov rdi, rsi
    xor eax, eax
    mov ecx, 12                 ; 2 * 48B = 96B
    rep stosq
    mov dword [rsi], VA_FOURCC_NV12
    mov dword [rsi + 8], 12
    mov dword [rsi + 48], VA_FOURCC_BGRX
    mov dword [rsi + 56], 32
    mov dword [rsi + 60], 24
    mov dword [rsi + 64], 0x00FF0000
    mov dword [rsi + 68], 0x0000FF00
    mov dword [rsi + 72], 0x000000FF
    mov dword [rdx], 2
    xor eax, eax
    pret
pendfunc fva_q_img_fmt

pfunc fva_mk_img
    push rbx
    push r12
    push r13
    push r14
    mov rbx, rdi                ; ctx
    mov r12, r8                 ; im
    mov r13d, edx               ; w
    mov r14d, ecx               ; h
    mov rdi, r12
    xor eax, eax
    mov ecx, SZ_VAIMAGE / 8
    rep stosq
    lea rdi, [r12 + OFF_VAI_FMT]
    mov edx, 48
    call PLT.memcpy
    mov [r12 + OFF_VAI_W], r13w
    mov [r12 + OFF_VAI_H], r14w
    cmp dword [r12 + OFF_VAI_FMT], VA_FOURCC_NV12
    jne .bgrx
    mov dword [r12 + OFF_VAI_NP], 2
    mov [r12 + OFF_VAI_P0], r13d
    mov [r12 + OFF_VAI_P0 + 4], r13d
    mov eax, r13d
    imul eax, r14d
    mov [r12 + OFF_VAI_O0 + 4], eax
    mov ecx, eax
    shr ecx, 1
    add eax, ecx
    jmp .mkb
.bgrx:
    mov dword [r12 + OFF_VAI_NP], 1
    lea eax, [r13*4]
    mov [r12 + OFF_VAI_P0], eax
    imul eax, r14d
.mkb:
    mov [r12 + OFF_VAI_DSZ], eax
    sub rsp, 16
    lea rcx, [r12 + OFF_VAI_BUF]
    mov [rsp], rcx
    mov rdi, rbx
    xor esi, esi
    mov edx, VAImageBufferType
    mov ecx, eax
    mov r8d, 1
    xor r9d, r9d
    call fva_mk_buf
    add rsp, 16
    mov eax, [r12 + OFF_VAI_BUF]
    mov [r12], eax
    xor eax, eax
    pop r14
    pop r13
    pop r12
    pop rbx
    pret
pendfunc fva_mk_img

