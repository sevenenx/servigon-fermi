pfunc fermi_tex_upload_cube
    push rbx
    push r12
    push r13
    push r14
    push r15
    sub rsp, 136                ; [rsp]=arg7, [16]=tic(32), [48]=tsc(32), [80..135]=locals
    mov rbx, rdi
    mov r12, rsi
    mov [rsp + 80], edx         ; size
    mov [rsp + 88], rcx         ; faces
    mov [rsp + 96], r8          ; out
    mov edi, edx
    call fermi_adv_tile_mode
    mov [rsp + 84], eax         ; tm
    mov edi, eax
    call tile_y
    mov r13d, eax               ; ty
    mov eax, [rsp + 80]
    lea ecx, [rax*4 + 63]
    and ecx, -64                ; bl_p
    mov [rsp + 104], ecx
    mov r8d, r13d
    shl r8d, 6                  ; tile_sz = 64 * ty
    lea edx, [rax + r13 - 1]
    mov r9d, r13d
    neg r9d
    and edx, r9d                ; align(size, ty)
    imul edx, ecx
    add edx, r8d
    dec edx
    neg r8d
    and edx, r8d                ; face_sz
    mov [rsp + 108], edx
    imul rdi, rdx, 6
    call fermi_bl_alloc
    mov r14, rax                ; bl_va
    mov eax, [rsp + 80]
    imul rax, rax
    shl rax, 2                  ; lin_sz
    mov [rsp + 112], rax
    mov rdi, rbx
    mov rsi, rax
    mov edx, 256
    xor ecx, ecx
    call PLT.fermi_alloc
    test rax, rax
    jz .om
    mov [rsp + 120], rax        ; tmp
    xor r15d, r15d              ; f = 0..5
    mov dword [rsp + 128], 0    ; rc = 0
.fl:
    cmp r15d, 6
    jae .fd
    cmp dword [rsp + 128], 0
    jne .fd
    mov rax, [rsp + 88]
    mov rdx, [rax + r15*8]
    mov rdi, rbx
    mov rsi, [rsp + 120]
    mov rcx, [rsp + 112]
    call PLT.fermi_write
    mov eax, [rsp + 84]
    mov [rsp], rax
    mov eax, [rsp + 108]
    imul rax, r15
    lea rcx, [r14 + rax]
    mov rdi, rbx
    mov rsi, [rsp + 120]
    mov edx, [rsp + 80]
    shl edx, 2
    mov r8d, [rsp + 104]
    mov r9d, [rsp + 80]
    call m2mf_swizzle
    mov [rsp + 128], eax
    inc r15d
    jmp .fl
.fd:
    mov rdi, rbx
    mov rsi, [rsp + 120]
    call PLT.fermi_free
    mov eax, [rsp + 128]
    test eax, eax
    jnz .ret
    mov r13d, [r12 + OFF_3D_NTIC]
    inc dword [r12 + OFF_3D_NTIC]
    mov dword [rsp + 16], 0x2C692488
    mov [rsp + 20], r14d
    mov rax, r14
    shr rax, 32
    and eax, 0xFF
    mov ecx, [rsp + 84]
    and ecx, 0xF0
    shl ecx, 18
    or eax, ecx
    or eax, 0xD000C000
    mov [rsp + 24], eax
    mov dword [rsp + 28], 0x00300000
    mov eax, [rsp + 80]
    or eax, 0x80000000
    mov [rsp + 32], eax
    mov eax, [rsp + 80]
    or eax, 0x00010000
    mov [rsp + 36], eax
    mov dword [rsp + 40], 0x03000000
    mov dword [rsp + 44], 0
    mov dword [rsp + 48], 0x00000092
    mov dword [rsp + 52], 0x00000062
    mov qword [rsp + 56], 0
    mov qword [rsp + 64], 0
    mov qword [rsp + 72], 0
    mov rdi, rbx
    mov esi, r13d
    lea rdx, [rsp + 16]
    lea rcx, [rsp + 48]
    call write_tic_tsc
    test eax, eax
    jnz .ret
    mov rcx, [rsp + 96]
    test rcx, rcx
    jz .ret
    mov [rcx], r13d
    mov edx, [rsp + 80]
    mov [rcx + 4], edx
    mov [rcx + 8], edx
    mov dword [rcx + 12], 1
    mov dword [rcx + 16], 1
    mov edx, [rsp + 84]
    mov [rcx + 20], edx
    mov [rcx + 24], r14
    jmp .ret
.om: mov eax, -ENOMEM
.ret:
    add rsp, 136
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    pret
pendfunc fermi_tex_upload_cube

; int fermi_tex_create_rt_view(ctx, st, bl_va, w, h, tm, [rbp+16]=r32f, [24]=sh_cmp, [32]=lin, [40]=slot_out*)
pfunc fermi_tex_create_rt_view
    push rbx
    push r12
    push r13
    push r14
    push r15
    sub rsp, 88                 ; [rsp]=tic(32), [rsp+32]=tsc(32), [rsp+64]=slot
    mov rbx, rdi
    mov r12, rsi
    mov r13, rdx                ; bl_va
    mov r14d, ecx               ; w
    mov r15d, r8d               ; h
    mov eax, r9d                ; tm
    test eax, eax
    jnz .tm_ok
    mov edi, r15d
    call fermi_adv_tile_mode
