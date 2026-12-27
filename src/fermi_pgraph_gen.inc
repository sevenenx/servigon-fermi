; =============================================================================
; fermi_pgraph_gen.inc - GF108 Golden Context Generation & Channel Unload
; =============================================================================

; pgraph_bind_chan_ctx(rdi=hal, rsi=inst_vram, rdx=grctx_va, ecx=live_poll)
; Generates full GF108 golden context (gf100_grctx_generate) & unloads ch0.
pgraph_bind_chan_ctx:
    push rbx
    push r12
    push r13
    push r14
    mov rbx, rdi
    mov r12, rsi
    mov r13d, ecx
    or rdx, 4
    lea rsi, [r12 + 0x210]
    call pramin_wr64
    mov rdi, rbx
    mov esi, 0x00070000                      ; NV_PBFB_FLUSH: drain PRAMIN -> DDR3 before FECS!
    mov edx, 1
    call hal_mmio_wr32
    mov rdi, rbx
    mov esi, 0x00070000
    call hal_mmio_rd32
    ; 1. FE FORCE_ON -> FECS RED_SWITCH -> FE AUTO -> SCC RAM init
    mov rdi, rbx
    mov esi, 0x12
    mov edx, r13d
    call pgraph_fe_pwr_mode
    mov rdi, rbx
    mov esi, 0x00409614
    mov edx, 0x70
    call hal_mmio_wr32
    mov rdi, rbx
    mov esi, 0x00409614
    mov edx, 0x700
    mov ecx, 0x700
    call pgraph_mask32
    mov rdi, rbx
    mov esi, 0x10
    mov edx, r13d
    call pgraph_fe_pwr_mode
    mov rdi, rbx
    mov esi, 0x0040802C
    mov edx, 1
    call hal_mmio_wr32
    ; 2. MIT FUC cmd 1 = HUB_SET_CHAN
    mov rdi, rbx
    mov esi, NV_PGRAPH_FECS_CTXCLR
    mov edx, 0x80000000
    call hal_mmio_wr32
    shr r12, 12
    or r12d, 0x80000000
    mov rdi, rbx
    mov esi, NV_PGRAPH_FECS_MTHD_D
    mov edx, r12d
    call hal_mmio_wr32
    mov rdi, rbx
    mov esi, NV_PGRAPH_FECS_MTHD_P
    mov edx, 1
    call hal_mmio_wr32
    mov rdi, rbx
    mov esi, r13d
    call pgraph_poll_fecs_bit31
    test eax, eax
    js .ret
    ; 3. gf100_grctx_generate_main (ctx_mmio + buffers + floorsweep + icmd + mthd)
    mov rdi, rbx
    mov esi, NV_PMC_UNK260
    xor edx, edx
    call hal_mmio_wr32
    lea rsi, [fw_gr_tables]
    mov eax, dword [rsi + 12]                ; sec3 = ctx_mmio
    add rsi, rax
    mov rdi, rbx
    call pgraph_run_init_list
    mov rdi, rbx
    mov esi, r13d
    call pgraph_wait_idle
    mov rdi, rbx
    mov esi, 0x00404154
    call hal_mmio_rd32
    mov r14d, eax                            ; save idle_timeout
    mov rdi, rbx
    mov esi, 0x00404154
    xor edx, edx
    call hal_mmio_wr32
    mov rdi, rbx
    lea rsi, [pgraph_grctx_tbl]
    call pgraph_wr_pairs
    lea r12, [pgraph_unkn_masks]
.um_lp:
    mov esi, dword [r12]
    test esi, esi
    jz .ab_init
    mov edx, dword [r12 + 4]
    mov ecx, edx
    mov rdi, rbx
    call pgraph_mask32
    add r12, 8
    jmp .um_lp
.ab_init:
    xor r12d, r12d
.ab_lp:
    cmp r12d, 32
    jae .ab_done
    mov eax, r12d
    shl eax, 5
    lea esi, [0x00406800 + eax]
    mov rdi, rbx
    mov edx, 1
    call hal_mmio_wr32
    mov eax, r12d
    shl eax, 5
    lea esi, [0x00406C00 + eax]
    mov rdi, rbx
    mov edx, 2
    call hal_mmio_wr32
    inc r12d
    jmp .ab_lp
.ab_done:
    mov rdi, rbx
    mov esi, 0x0017E91C
    mov edx, 0x001F0000
    mov ecx, 0x00090000
    call pgraph_mask32
    mov rdi, rbx
    mov esi, r13d
    call pgraph_wait_idle
    lea rsi, [fw_gr_tables]
    mov eax, dword [rsi + 16]                ; sec4 = ctx_icmd
    add rsi, rax
    mov rdi, rbx
    mov edx, r13d
    call pgraph_run_icmd
    mov rdi, rbx
    mov esi, 0x00404154
    mov edx, r14d
    call hal_mmio_wr32
    lea rsi, [fw_gr_tables]
    mov eax, dword [rsi + 20]                ; sec5 = ctx_mthd
    add rsi, rax
    mov rdi, rbx
    call pgraph_run_mthd
    mov rdi, rbx
    mov esi, NV_PMC_UNK260
    mov edx, 1
    call hal_mmio_wr32
    mov rdi, rbx
    mov esi, 0x00419CB8
    mov edx, 0x00007C00
    xor ecx, ecx
    call pgraph_mask32
    mov rdi, rbx
    mov esi, r13d
    call pgraph_wait_idle
    ; 4. Trigger golden ctx save & unload (clear CHAN_NEXT bit31 + FECS SW IRQ)
    mov rdi, rbx
    mov esi, 0x00409B04
    mov edx, 0x80000000
    xor ecx, ecx
    call pgraph_mask32
    mov rdi, rbx
    mov esi, 0x00409000
    mov edx, 0x00000100
    call hal_mmio_wr32
    test r13d, r13d
    jz .ok
    mov ecx, 2000000
.wait_unld:
    push rcx
    mov rdi, rbx
    mov esi, 0x00409B00
    call hal_mmio_rd32
    pop rcx
    test eax, 0x80000000
    jz .ok
    pause
    dec ecx
    jnz .wait_unld
    mov eax, -1
    jmp .ret
.ok:
    xor eax, eax
.ret:
    pop r14
    pop r13
    pop r12
    pop rbx
    ret
