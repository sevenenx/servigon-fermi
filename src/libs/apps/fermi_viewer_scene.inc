; fermi_viewer_scene.inc - checker, rgba_to_xrgb, up_mesh, make_floor, build_objs

; static void fm_make_checker_rgba(buf, w, h, cells)
plfunc fm_make_checker_rgba
    push rbx
    push r12
    push r13
    mov rbx, rdi                ; buf
    mov r12d, esi               ; w
    mov r13d, edx               ; h
    mov eax, esi
    cdq
    idiv ecx                    ; cs = w / cells
    mov r8d, eax                ; cs
    xor r9d, r9d                ; y = 0
.cy_l:
    cmp r9d, r13d
    jge .done
    mov eax, r9d
    cdq
    idiv r8d
    mov r10d, eax               ; y / cs
    xor r11d, r11d              ; x = 0
.cx_l:
    cmp r11d, r12d
    jge .cy_n
    mov eax, r11d
    cdq
    idiv r8d
    xor eax, r10d
    mov ecx, 0xFF945820         ; RGBA(32, 88, 148, 255)
    test eax, 1
    jz .st_px
    mov ecx, 0xFFAFD2EB         ; RGBA(235, 210, 175, 255)
.st_px:
    mov eax, r9d
    imul eax, r12d
    add eax, r11d
    mov [rbx + rax*4], ecx
    inc r11d
    jmp .cx_l
.cy_n:
    inc r9d
    jmp .cy_l
.done:
    pop r13
    pop r12
    pop rbx
    pret
pendfunc fm_make_checker_rgba

; static void fv_rgba_to_xrgb(dst_xrgb, src_rgba, npx)
plfunc fv_rgba_to_xrgb
    xor ecx, ecx
.l:
    cmp rcx, rdx
    jae .done
    movzx eax, byte [rsi + rcx*4]
    shl eax, 16
    movzx r8d, byte [rsi + rcx*4 + 1]
    shl r8d, 8
    or eax, r8d
    movzx r8d, byte [rsi + rcx*4 + 2]
    or eax, r8d
    or eax, 0xFF000000
    mov [rdi + rcx*4], eax
    inc rcx
    jmp .l
.done:
    pret
pendfunc fv_rgba_to_xrgb

; static void fv_up_mesh(gpu, out_mesh, v, vsz, idx, ni)
plfunc fv_up_mesh
    push rbx
    push r12
    push r13
    push r14
    push r15
    sub rsp, 8
    mov rbx, rdi                ; gpu
    mov r12, rsi                ; out_mesh
    mov r13, rdx                ; v
    mov r14, rcx                ; vsz
    mov r15, r8                 ; idx
    mov [r12 + FM_V_BYTES], r14d
    mov dword [r12 + 12], 0
    mov [r12 + FM_I_COUNT], r9d
    shl r9d, 2
    mov [r12 + FM_I_BYTES], r9d
    mov rdi, rbx
    mov rsi, r14
    mov edx, 256
    xor ecx, ecx
    call PLT.fermi_alloc
    mov [r12 + FM_V_VA], rax
    mov rdi, rbx
    mov esi, [r12 + FM_I_BYTES]
    mov edx, 256
    xor ecx, ecx
    call PLT.fermi_alloc
    mov [r12 + FM_I_VA], rax
    mov rsi, [r12 + FM_V_VA]
    test rsi, rsi
    jz .wr_i
    mov rdi, rbx
    mov rdx, r13
    mov rcx, r14
    call PLT.fermi_write
.wr_i:
    mov rsi, [r12 + FM_I_VA]
    test rsi, rsi
    jz .done
    mov rdi, rbx
    mov rdx, r15
    mov ecx, [r12 + FM_I_BYTES]
    call PLT.fermi_write
.done:
    add rsp, 8
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    pret
pendfunc fv_up_mesh

; static void fv_make_floor(gpu, out_mesh)
plfunc fv_make_floor
    lea rdx, [k_floor_v]
    mov ecx, 256
    lea r8, [k_floor_idx]
    mov r9d, 6
    call fv_up_mesh
    pret
pendfunc fv_make_floor

include 'fermi_viewer_scene2.inc'
