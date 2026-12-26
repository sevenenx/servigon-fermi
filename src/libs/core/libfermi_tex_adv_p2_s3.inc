.up_l:
    cmp r15d, [rsp + 344]
    jae .up_done
    cmp dword [rsp + 360], 0
    jne .up_done
    mov eax, [rsp + 224 + r15*4]
    mov ecx, [rsp + 272 + r15*4]
    imul rax, rcx
    shl rax, 2                  ; sz
    mov [rsp + 368], rax
    mov rdi, rbx
    mov rsi, rax
    mov edx, 256
    xor ecx, ecx
    call PLT.fermi_alloc
    test rax, rax
    jz .set_om
    push rax                    ; tmp
    mov rdi, rbx
    mov rsi, rax
    mov rdx, r13
    mov rcx, [rsp + 376]        ; sz (+8)
    call PLT.fermi_write
    mov eax, [rsp + 136 + r15*4] ; l_tm[l] (+8)
    mov [rsp + 8], rax          ; arg7? wait: stack pushed 8B! let's pop first into r8!
    pop r8                      ; tmp
    mov eax, [rsp + 128 + r15*4]
    mov [rsp], rax              ; arg7 = l_tm[l]
    mov edx, [rsp + 224 + r15*4]
    shl edx, 2                  ; src_pitch
    mov eax, [rsp + 80 + r15*4]
    mov rcx, [rsp + 352]
    add rcx, rax                ; bl_va + l_off[l]
    mov r9d, [rsp + 272 + r15*4] ; h
    push r8
    mov rdi, rbx
    mov rsi, r8
    mov r8d, [rsp + 184 + r15*4] ; l_p[l] (+8)
    ; Wait: stack shifted by push r8 -> [rsp] is r8, arg7 was at [rsp+8]! Move arg7 properly:
    pop rsi                     ; tmp
    push rsi
    sub rsp, 16                 ; [rsp]=arg7, [rsp+16]=tmp
    mov eax, [rsp + 152 + r15*4] ; l_tm[l] (+24)
    mov [rsp], rax
    mov rdi, rbx
    mov r8d, [rsp + 200 + r15*4] ; l_p[l] (+24)
    call m2mf_swizzle
    add rsp, 16
    mov [rsp + 368], eax        ; rc (+8)
    pop rsi                     ; tmp
    mov rdi, rbx
    call PLT.fermi_free
    lea eax, [r15 + 1]
    cmp eax, [rsp + 344]
    jae .up_nx
    mov rdi, r13
    mov esi, [rsp + 224 + r15*4]
    mov edx, [rsp + 272 + r15*4]
    mov rcx, r14
    call box_downsample
    mov eax, [rsp + 228 + r15*4]
    mov ecx, [rsp + 276 + r15*4]
    imul rax, rcx
    shl rax, 2
    mov rdi, r13
    mov rsi, r14
    mov rdx, rax
    call PLT.memcpy
.up_nx:
    inc r15d
    jmp .up_l
.set_om:
    mov dword [rsp + 360], -ENOMEM
.up_done:
    mov rdi, r13
    call PLT.free
    mov rdi, r14
    call PLT.free
    mov eax, [rsp + 360]
    test eax, eax
    jnz .ret
    mov r13d, [r12 + OFF_3D_NTIC]
    inc dword [r12 + OFF_3D_NTIC]
    mov r14, [rsp + 352]        ; bl_va
    mov r15d, [rsp + 344]
    dec r15d                    ; last = lvls - 1
    mov dword [rsp + 16], 0x2C692488
    mov [rsp + 20], r14d
    mov rax, r14
    shr rax, 32
    and eax, 0xFF
    mov ecx, [rsp + 340]        ; tm0
    and ecx, 0xF0
    shl ecx, 18
    or eax, ecx
    or eax, 0xD0004000
    mov [rsp + 24], eax
    mov dword [rsp + 28], 0x00300000
    mov eax, [rsp + 320]
    or eax, 0x80000000
    mov [rsp + 32], eax
    mov eax, r15d
    shl eax, 28
    or eax, 0x00010000
    or eax, [rsp + 324]
    mov [rsp + 36], eax
    mov dword [rsp + 40], 0x03000000
    mov eax, r15d
    shl eax, 4
    mov [rsp + 44], eax
    mov qword [rsp + 48], 0
    mov dword [rsp + 52], 0x000000E2
    mov dword [rsp + 56], 0x00F00000
    mov dword [rsp + 60], 0
    mov qword [rsp + 64], 0
    mov qword [rsp + 72], 0
    mov rdi, rbx
    mov esi, r13d
    lea rdx, [rsp + 16]
    lea rcx, [rsp + 48]
    call write_tic_tsc
    test eax, eax
    jnz .ret
    mov rcx, [rbp + 16]         ; 7th arg = out*
    test rcx, rcx
    jz .ret
    mov [rcx], r13d
    mov edx, [rsp + 320]
    mov [rcx + 4], edx
    mov edx, [rsp + 324]
    mov [rcx + 8], edx
    mov edx, [rsp + 344]
    mov [rcx + 12], edx
    mov dword [rcx + 16], 0
    mov edx, [rsp + 340]
    mov [rcx + 20], edx
    mov [rcx + 24], r14
    jmp .ret
.om_f:
    mov rdi, r13
    call PLT.free
    mov rdi, r14
    call PLT.free
    mov eax, -ENOMEM
.ret:
    add rsp, 376
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    pret
pendfunc fermi_tex_upload_mips

; int fermi_tex_upload_cube(ctx, st, size, faces[6], out)
