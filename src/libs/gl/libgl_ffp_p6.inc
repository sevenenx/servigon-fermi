; =============================================================================
; libgl_ffp_p6.inc - glLightfv, glMaterialfv & glReadPixels (Lazy Detile)
; =============================================================================

pfunc glLightfv
    push rbx
    push r12
    push r13
    sub rsp, 8
    mov ebx, edi
    mov r12d, esi
    mov r13, rdx
    call PLT.fglx_cur
    test rax, rax
    jz .r
    test r13, r13
    jz .r
    cmp ebx, GL_LIGHT0
    jne .r
    cmp r12d, GL_POSITION
    jne .r
    movups xmm0, [r13]
    movups [rax + CTX_LIGHT0], xmm0
.r: add rsp, 8
    pop r13
    pop r12
    pop rbx
    pret
pendfunc glLightfv

pfunc glMaterialfv
    push rbx
    push r12
    mov ebx, esi
    mov r12, rdx
    call PLT.fglx_cur
    test rax, rax
    jz .r
    test r12, r12
    jz .r
    cmp ebx, GL_AMBIENT_AND_DIFFUSE
    je .ok
    cmp ebx, GL_DIFFUSE
    jne .r
.ok:
    movups xmm0, [r12]
    cmp dword [rax + CTX_CUR_LIST], 0
    je .mat
    movups [rax + CTX_LIST_MAT], xmm0
    mov dword [rax + CTX_LIST_HMAT], 1
    jmp .r
.mat:
    movups [rax + CTX_MAT_COL], xmm0
.r: pop r12
    pop rbx
    pret
pendfunc glMaterialfv

pfunc glReadPixels
    push rbx
    push r12
    push r13
    push r14
    push r15
    sub rsp, 40                 ; [0]=arg7, [16]=px, [24]=row
    mov r12d, edi               ; x
    mov r13d, esi               ; y
    mov r14d, edx               ; w
    mov r15d, ecx               ; h
    mov rax, [rbp + 16]         ; px
    mov [rsp + 16], rax
    call PLT.fglx_cur
    test rax, rax
    jz .done
    mov rbx, rax
    cmp qword [rsp + 16], 0
    je .done
    cmp dword [rbx + CTX_ST3D_RDY], 0
    je .done
    cmp qword [rbx + CTX_RAW_BUF], 0
    je .done
    test r14d, r14d
    jle .done
    test r15d, r15d
    jle .done
    mov rdi, rbx
    call PLT.fglx_flush_frame
    cmp dword [rbx + CTX_RT_DIRTY], 0
    je .rd
    mov rdi, [rbx + CTX_GPU]
    mov esi, FERMI_VA_TILED_RT
    mov rdx, [rbx + CTX_ST3D + ST3D_FB_VA]
    mov ecx, [rbx + CTX_RT_W]
    mov r8d, [rbx + CTX_WIN_H]
    mov r9d, 4
    mov qword [rsp], 0
    call PLT.fermi_adv_detile_rt
    mov dword [rbx + CTX_RT_DIRTY], 0
.rd:
    mov rdi, [rbx + CTX_GPU]
    lea rsi, [rbx + CTX_ST3D]
    mov rdx, [rbx + CTX_RAW_BUF]
    call PLT.fermi_3d_read_rgba
    mov dword [rsp + 24], 0     ; row = 0
.loop:
    mov eax, [rsp + 24]
    cmp eax, r15d
    jge .done
    lea ecx, [r13d + eax]       ; sy = y + row
    test ecx, ecx
    js .next
    cmp ecx, [rbx + CTX_WIN_H]
    jae .next
    test r12d, r12d
    js .next
    cmp r12d, [rbx + CTX_WIN_W]
    jae .next
    lea edx, [r12d + r14d]      ; x + w
    mov r8d, r14d               ; cw = w
    cmp edx, [rbx + CTX_WIN_W]
    jbe .cp
    mov r8d, [rbx + CTX_WIN_W]
    sub r8d, r12d               ; cw = win_w - x
.cp:
    ; dst = px + row * w * 4
    mov edx, eax                ; row
    movsxd rdi, r14d
    imul rdi, rdx
    shl rdi, 2
    add rdi, [rsp + 16]
    ; src = raw_buf + (sy * rt_w + x) * 4
    mov esi, [rbx + CTX_RT_W]
    mov eax, ecx                ; sy
    imul rax, rsi
    mov edx, r12d               ; x
    add rax, rdx
    shl rax, 2
    add rax, [rbx + CTX_RAW_BUF]
    mov rsi, rax
    mov edx, r8d
    shl rdx, 2
    call PLT.memcpy
.next:
    inc dword [rsp + 24]
    jmp .loop
.done:
    add rsp, 40
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    pret
pendfunc glReadPixels
