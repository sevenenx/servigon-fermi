pfunc fermi_3d_upload_tex
    push rbx
    push r12
    push r13
    push r14
    push r15
    sub rsp, 344                ; [rsp]=pb[64](256), [256]=tic(32), [288]=tsc(32), [320]=n(4), [324]=w, [328]=h, [332]=lin
    mov rbx, rdi
    mov r12, rsi
    mov [rsp + 324], edx        ; w
    mov [rsp + 328], ecx        ; h
    mov r13, r8                 ; rgba
    mov [rsp + 332], r9d        ; linear
    lea r14d, [rdx*4]           ; pitch
    mov eax, r14d
    imul rax, rcx
    mov r15, rax                ; bytes
    mov rdi, rbx
    mov rsi, r15
    mov edx, 256
    xor ecx, ecx
    call PLT.fermi_alloc
    test rax, rax
    jz .om
    push rax                    ; tva
    mov rdi, rbx
    mov rsi, rax
    mov rdx, r13
    mov rcx, r15
    call PLT.fermi_write
    pop r13                     ; tva
    test eax, eax
    jnz .ret
    mov r15d, [r12 + OFF_3D_NTIC]
    inc dword [r12 + OFF_3D_NTIC]
    mov dword [rsp + 256], 0x2C692488
    mov [rsp + 260], r13d
    shr r13, 32
    and r13d, 0xFF
    or r13d, 0xD005D000
    mov [rsp + 264], r13d
    mov [rsp + 268], r14d       ; pitch
    mov eax, [rsp + 324]
    mov [rsp + 272], eax        ; w
    mov eax, [rsp + 328]
    or eax, 0x00010000
    mov [rsp + 276], eax        ; (1<<16)|h
    mov qword [rsp + 280], 0
    mov qword [rsp + 288], 0
    mov qword [rsp + 296], 0
    mov qword [rsp + 304], 0
    mov qword [rsp + 312], 0
    mov eax, 0x51
    mov ecx, 0x62
    cmp dword [rsp + 332], 0
    cmovnz eax, ecx
    mov [rsp + 292], eax
    mov dword [rsp + 320], 0
    mov rdi, rsp
    lea rsi, [rsp + 320]
    mov edx, r15d
    shl rdx, 5
    add rdx, VA_TIC
    lea rcx, [rsp + 256]
    mov r8d, 8
    call PLT.fermi_pb_m2mf_inline
    mov rdi, rsp
    lea rsi, [rsp + 320]
    mov edx, r15d
    shl rdx, 5
    add rdx, VA_TSC
    lea rcx, [rsp + 288]
    mov r8d, 8
    call PLT.fermi_pb_m2mf_inline
    mov eax, [rsp + 320]
    lea rcx, [rsp + rax*4]
    mov dword [rcx], (1 shl 29) or (1 shl 16) or (SUBCH_3D shl 13) or (0x1334 shr 2)
    mov dword [rcx + 4], 0
    mov dword [rcx + 8], (1 shl 29) or (1 shl 16) or (SUBCH_3D shl 13) or (0x1330 shr 2)
    mov dword [rcx + 12], 0
    mov dword [rcx + 16], (1 shl 29) or (1 shl 16) or (SUBCH_3D shl 13) or (0x1338 shr 2)
    mov dword [rcx + 20], 0
    add eax, 6
    mov rdi, rbx
    mov rsi, rsp
    mov edx, eax
    call PLT.fermi_push_raw_async
    test eax, eax
    jnz .ret
    mov rcx, [rbp + 16]         ; slot_out*
    test rcx, rcx
    jz .ret
    mov [rcx], r15d
    jmp .ret
.om: mov eax, -ENOMEM
.ret:
    add rsp, 344
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    pret
pendfunc fermi_3d_upload_tex

; int fermi_3d_render(ctx, st, objs, count, light3, cam3, [rbp+16]=clear4, [24]=detile, [32]=gpu_ns*)
