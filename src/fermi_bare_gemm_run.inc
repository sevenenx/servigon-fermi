; =============================================================================
; fermi_bare_gemm_run.inc - Bare-Metal Init, Timed Kernel Launcher & Reporter
; =============================================================================

; bg_open_and_init(rdi=rsp_at_entry) -> eax (0=ok, >0 err), r15d=live_flag
bg_open_and_init:
    cmp qword [rdi], 3
    jb .e1
    mov r12, [rdi + 16]                      ; argv[1] = bar0_path
    mov r13, [rdi + 24]                      ; argv[2] = bar1_path
    xor r15d, r15d
    mov rcx, qword [rdi]                     ; argc
    mov rdx, 3
.arg_lp:
    cmp rdx, rcx
    jae .open
    mov rax, [rdi + 8 + rdx*8]
    cmp word [rax], '--'
    jne .arg_next
    cmp byte [rax + 2], 'l'
    jne .chk_b
    mov r15d, 1
    jmp .arg_next
.chk_b:
    cmp byte [rax + 2], 'b'
    jne .arg_next
    mov dword [bg_want_boost], 1
.arg_next:
    inc rdx
    jmp .arg_lp
.open:
    mov rdi, r12
    mov esi, NV_BAR0_FULL_SIZE
    lea rdx, [hal_ctx]
    call hal_bar0_open_rw
    test rax, rax
    js .e2
    mov rdi, r13
    mov esi, BG_BAR1_MAP_SZ
    lea rdx, [bar1_ctx]
    call hal_bar1_open_rw
    test rax, rax
    js .e2
    lea rdi, [hal_ctx]
    mov esi, NV_PMC_BOOT_0
    call hal_mmio_rd32
    shr eax, 20
    and eax, 0x1FF
    cmp eax, NV_CHIP_GF108
    jne .e3
    call bg_map_tables
    lea rdi, [hal_ctx]
    mov rsi, BG_VRAM_INST + 0x200
    mov rdx, BG_VRAM_PD
    call pramin_wr64
    lea rdi, [hal_ctx]
    mov rsi, BG_VRAM_INST + 0x208
    mov rdx, 0x000000FFFFFFFFFF
    call pramin_wr64
    lea rdi, [hal_ctx]
    mov esi, r15d
    call pgraph_boot_falcons
    test eax, eax
    js .e14
    lea rdi, [hal_ctx]
    mov rsi, BG_VRAM_INST
    mov rdx, BG_VA_GRCTX
    mov ecx, r15d
    call pgraph_bind_chan_ctx
    test eax, eax
    js .e14
    lea rdi, [hal_ctx]
    xor esi, esi
    call pfifo_init_hw
    lea rdi, [hal_ctx]
    lea rsi, [bg_chan_cfg]
    call pfifo_setup_chan_vram
    mov rax, qword [bar1_ctx + BAR1_BASE]
    add rax, 0x100000
    mov qword [bo_vram + BO_CPU_PTR], rax
    mov qword [bo_vram + BO_GPU_VA], BG_VA_GEMM
    mov rbx, rax
    lea rdi, [rbx + GEMM_OFF_NOOP]
    lea rsi, [k_noop_start]
    mov ecx, k_noop_end - k_noop_start
    rep movsb
    lea rdi, [rbx + GEMM_OFF_SGEMM]
    lea rsi, [k_sgemm_start]
    mov ecx, k_sgemm_end - k_sgemm_start
    rep movsb
    lea rdi, [rbx + GEMM_OFF_DGEMM]
    lea rsi, [k_dgemm_start]
    mov ecx, k_dgemm_end - k_dgemm_start
    rep movsb
    lea rdi, [rbx + GEMM_OFF_SG4X4]
    lea rsi, [k_sg4x4_start]
    mov ecx, k_sg4x4_end - k_sg4x4_start
    rep movsb
    sfence
    ; One-time 0x90C0 channel setup + sync fence (seq=1)
    mov qword [rbx + GEMM_OFF_TS + 16], 0
    call bg_pb_slot_cpu
    mov rdi, rax
    mov esi, NV_SUBCH_COMPUTE
    mov edx, NV_CLASS_FERMI_COMPUTE_A
    call pb_emit_bind
    mov rdi, rax
    mov rsi, BG_VA_GEMM + GEMM_OFF_TLS
    mov edx, GEMM_TLS_SIZE
    mov ecx, 2
    call pb_emit_compute_init
    mov rdi, rax
    mov esi, NV_SUBCH_COMPUTE
    mov rdx, BG_VA_GEMM + GEMM_OFF_TS + 16
    mov ecx, 1
    call pb_emit_query_ts
    mov rdi, rax
    mov esi, 1
    call bg_submit_and_wait
    test eax, eax
    js .e15
    xor eax, eax
    ret
.e1:  mov eax, 1
      ret
.e2:  mov eax, 2
      ret
.e3:  mov eax, 3
      ret
.e14: mov eax, 14
      ret
.e15: mov eax, 15
      ret

; run_timed_kernel(edi=code_off, esi=N, edx=grid_dim, ecx=shared_sz, r8d=bx, r9d=by)
;   -> rax = gpu_ns (16-byte GPU hardware PTIMER QUERY before & after launch)
run_timed_kernel:
    push rbx
    push r12
    mov rbx, qword [bo_vram + BO_GPU_VA]
    lea rax, [rbx + rdi]
    mov qword [cp_desc + COMP_CODE_VA], rax
    lea rax, [rbx + GEMM_OFF_CB0]
    mov qword [cp_desc + COMP_CB0_VA], rax
    lea rax, [rbx + GEMM_OFF_A]
    mov qword [cb_gemm + 0], rax
    lea rax, [rbx + GEMM_OFF_B]
    mov qword [cb_gemm + 8], rax
    lea rax, [rbx + GEMM_OFF_C]
    mov qword [cb_gemm + 16], rax
    mov dword [cb_gemm + 24], esi
    mov dword [cp_desc + COMP_GRID_X], edx
    mov dword [cp_desc + COMP_GRID_Y], edx
    mov dword [cp_desc + COMP_GRID_Z], 1
    mov dword [cp_desc + COMP_BLOCK_X], r8d
    mov dword [cp_desc + COMP_BLOCK_Y], r9d
    mov dword [cp_desc + COMP_BLOCK_Z], 1
    mov eax, 28
    mov edx, 48
    cmp ecx, 8000
    cmovae eax, edx
    mov dword [cp_desc + COMP_GPR_ALLOC], eax
    mov dword [cp_desc + COMP_SHARED_SZ], ecx
    mov r12d, dword [bg_seq]
    add r12d, 2
    mov dword [bg_seq], r12d
    mov rax, qword [bo_vram + BO_CPU_PTR]
    mov qword [rax + GEMM_OFF_TS + 16], 0
    call bg_pb_slot_cpu
    mov rdi, rax
    mov esi, NV_SUBCH_COMPUTE
    lea rdx, [rbx + GEMM_OFF_TS]
    lea ecx, [r12d - 1]
    call pb_emit_query_ts
    mov rdi, rax
    lea rsi, [cp_desc]
    call pb_emit_compute_launch
    mov rdi, rax
    mov esi, NV_SUBCH_COMPUTE
    lea rdx, [rbx + GEMM_OFF_TS + 16]
    mov ecx, r12d
    call pb_emit_query_ts
    mov rdi, rax
    mov esi, r12d
    call bg_submit_and_wait
    test eax, eax
    js .err
    mov r12, qword [bo_vram + BO_CPU_PTR]
    mov rax, qword [r12 + GEMM_OFF_TS + 24]
    sub rax, qword [r12 + GEMM_OFF_TS + 8]
    pop r12
    pop rbx
    ret
.err:
    mov rax, -1
    pop r12
    pop rbx
    ret
