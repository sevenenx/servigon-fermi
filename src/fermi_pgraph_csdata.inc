; =============================================================================
; fermi_pgraph_csdata.inc - FECS/GPCCS Context-Save List Loader & Poll Helpers
; =============================================================================

; pgraph_poll_fecs_bit31(rdi=hal, esi=live_poll) -> eax (0=ok, -1=timeout)
pgraph_poll_fecs_bit31:
    test esi, esi
    jz .ok
    push rbx
    mov rbx, rdi
    mov ecx, 2000000
.lp:
    push rcx
    mov rdi, rbx
    mov esi, NV_PGRAPH_FECS_CTXSTAT
    call hal_mmio_rd32
    pop rcx
    test eax, 0x80000000
    jnz .ok_pop
    pause
    dec ecx
    jnz .lp
    pop rbx
    mov eax, -1
    ret
.ok_pop:
    pop rbx
.ok:
    xor eax, eax
    ret

; pgraph_fe_pwr_mode(rdi=hal, esi=val, edx=live_poll)
pgraph_fe_pwr_mode:
    push rbx
    push r12
    mov rbx, rdi
    mov r12d, edx
    mov edx, esi
    mov esi, 0x00404170
    call hal_mmio_wr32
    test r12d, r12d
    jz .ok
    mov ecx, 200000
.lp:
    push rcx
    mov rdi, rbx
    mov esi, 0x00404170
    call hal_mmio_rd32
    pop rcx
    test eax, 0x10
    jz .ok
    pause
    dec ecx
    jnz .lp
.ok:
    pop r12
    pop rbx
    ret

; pgraph_load_csdata(rdi=hal) - writes FECS & GPCCS csdata from fw_gr_tables
pgraph_load_csdata:
    push rbx
    push r12
    push r13
    push r14
    mov rbx, rdi
    ; 1. FECS csdata (section 1) -> DMEM[0x304..], update DMEM[4]
    lea r12, [fw_gr_tables]
    mov eax, dword [r12 + 4]
    add r12, rax
    mov r13d, dword [r12]
    add r12, 4
    mov esi, 0x004091C0
    mov edx, 0x01000304
    call hal_mmio_wr32
    xor r14d, r14d
.f_lp:
    cmp r14d, r13d
    jae .f_tail
    mov rdi, rbx
    mov esi, 0x004091C4
    mov edx, dword [r12 + r14*4]
    call hal_mmio_wr32
    inc r14d
    jmp .f_lp
.f_tail:
    mov rdi, rbx
    mov esi, 0x004091C0
    mov edx, 0x01000004
    call hal_mmio_wr32
    lea edx, [0x304 + r13d*4]
    mov rdi, rbx
    mov esi, 0x004091C4
    call hal_mmio_wr32
    ; 2. GPCCS csdata (section 2) -> DMEM[0x64..], update DMEM[0..3]
    lea r12, [fw_gr_tables]
    mov eax, dword [r12 + 8]
    add r12, rax
    mov r13d, dword [r12 + 0]                ; n_gpc
    mov r14d, dword [r12 + 4]                ; n_tpc
    add r12, 8
    mov rdi, rbx
    mov esi, 0x0041A1C0
    mov edx, 0x01000064
    call hal_mmio_wr32
    lea ecx, [r13d + r14d]
    push rcx
    xor eax, eax
.g_lp:
    cmp eax, ecx
    jae .g_hdr
    push rax
    push rcx
    mov rdi, rbx
    mov esi, 0x0041A1C4
    mov edx, dword [r12 + rax*4]
    call hal_mmio_wr32
    pop rcx
    pop rax
    inc eax
    jmp .g_lp
.g_hdr:
    pop rcx
    mov rdi, rbx
    mov esi, 0x0041A1C0
    mov edx, 0x01000000
    call hal_mmio_wr32
    mov rdi, rbx
    mov esi, 0x0041A1C4
    mov edx, 0x64
    call hal_mmio_wr32
    lea edx, [0x64 + r13d*4]
    mov rdi, rbx
    mov esi, 0x0041A1C4
    call hal_mmio_wr32
    lea edx, [r13d + r14d]
    lea edx, [0x64 + edx*4]
    push rdx
    mov rdi, rbx
    mov esi, 0x0041A1C4
    call hal_mmio_wr32
    pop rdx
    mov rdi, rbx
    mov esi, 0x0041A1C4
    call hal_mmio_wr32
    pop r14
    pop r13
    pop r12
    pop rbx
    ret
