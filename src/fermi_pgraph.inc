; =============================================================================
; fermi_pgraph.inc - Bare-Metal GF108 PGRAPH Init & MIT FECS/GPCCS Boot
; Authoritative sources: Linux nvkm/engine/gr/{gf100,gf104,gf108,ctxgf10*}.c
; =============================================================================

include 'fermi_pgraph_init.inc'
include 'fermi_pgraph_csdata.inc'
include 'fermi_pgraph_ctx.inc'
include 'fermi_pgraph_gen.inc'

; pgraph_boot_falcons(rdi=hal, esi=live_poll) -> eax = ctx_size (or <0 err)
pgraph_boot_falcons:
    push rbx
    push r12
    mov rbx, rdi
    mov r12d, esi
    ; 1. Cleanly stop ch0 & pulse PGRAPH+PFIFO (0x1100) in live mode
    test r12d, r12d
    jz .skip_rst
    mov esi, 0x00003004
    xor edx, edx
    call hal_mmio_wr32
    mov rdi, rbx
    mov esi, 0x00002634
    xor edx, edx
    call hal_mmio_wr32
    mov rdi, rbx
    mov esi, 0x00003000
    xor edx, edx
    call hal_mmio_wr32
    mov rdi, rbx
    mov esi, NV_PMC_ENABLE
    call hal_mmio_rd32
    push rax
    mov edx, eax
    and edx, not 0x1100
    mov rdi, rbx
    mov esi, NV_PMC_ENABLE
    call hal_mmio_wr32
    mov ecx, 100000
.d1:
    pause
    dec ecx
    jnz .d1
    pop rdx
    or edx, 0x1100
    mov rdi, rbx
    mov esi, NV_PMC_ENABLE
    call hal_mmio_wr32
    mov ecx, 100000
.d2:
    pause
    dec ecx
    jnz .d2
.skip_rst:
    ; 2. Full GF108 gf100_gr_init (GPC MMU, gr_mmio, ZCULL, active LTCs, IRQs)
    mov rdi, rbx
    mov esi, NV_PGRAPH_FIFO_CTL
    mov edx, 0x00010001
    xor ecx, ecx
    call pgraph_mask32
    mov rdi, rbx
    mov esi, 0x00100C80
    call hal_mmio_rd32
    and eax, 1
    mov edx, eax
    mov rdi, rbx
    mov esi, 0x00418880
    call hal_mmio_wr32
    mov rdi, rbx
    lea rsi, [pgraph_pre_tbl]
    call pgraph_wr_pairs
    lea rsi, [fw_gr_tables]
    mov eax, dword [rsi + 0]                 ; sec0 = gr_mmio
    add rsi, rax
    mov rdi, rbx
    call pgraph_run_init_list
    mov rdi, rbx
    mov esi, r12d
    call pgraph_wait_idle
    mov rdi, rbx
    mov esi, 0x0050405C
    mov edx, 1
    mov ecx, 1
    call pgraph_mask32
    mov rdi, rbx
    mov esi, 0x00100800
    call hal_mmio_rd32
    mov edx, eax
    mov rdi, rbx
    mov esi, 0x004188AC
    call hal_mmio_wr32
    mov rdi, rbx
    lea rsi, [pgraph_post_tbl]
    call pgraph_wr_pairs
    mov rdi, rbx
    mov esi, 0x00419CC0
    mov edx, 8
    mov ecx, 8
    call pgraph_mask32
    mov rdi, rbx
    mov esi, 0x00419EB4
    mov edx, 0x1000
    mov ecx, 0x1000
    call pgraph_mask32
    ; 3. Upload MIT FECS/GPCCS + full GF108 csdata & boot FECS
    mov rdi, rbx
    mov esi, NV_PMC_UNK260
    xor edx, edx
    call hal_mmio_wr32
    mov rdi, rbx
    mov esi, NV_PGRAPH_FECS_BASE
    lea rdx, [fw_fecs_data]
    mov ecx, (fw_fecs_data_end - fw_fecs_data) / 4
    call falcon_upload_dmem
    mov rdi, rbx
    mov esi, NV_PGRAPH_FECS_BASE
    lea rdx, [fw_fecs_code]
    mov ecx, (fw_fecs_code_end - fw_fecs_code) / 4
    call falcon_upload_imem
    mov rdi, rbx
    mov esi, NV_PGRAPH_GPCCS_BASE
    lea rdx, [fw_gpccs_data]
    mov ecx, (fw_gpccs_data_end - fw_gpccs_data) / 4
    call falcon_upload_dmem
    mov rdi, rbx
    mov esi, NV_PGRAPH_GPCCS_BASE
    lea rdx, [fw_gpccs_code]
    mov ecx, (fw_gpccs_code_end - fw_gpccs_code) / 4
    call falcon_upload_imem
    mov rdi, rbx
    mov esi, NV_PMC_UNK260
    mov edx, 1
    call hal_mmio_wr32
    mov rdi, rbx
    call pgraph_load_csdata
    mov rdi, rbx
    mov esi, NV_PGRAPH_FECS_CTXSTAT
    xor edx, edx
    call hal_mmio_wr32
    mov rdi, rbx
    mov esi, NV_PGRAPH_FECS_BASE
    xor edx, edx
    call falcon_boot
    mov rdi, rbx
    mov esi, r12d
    call pgraph_poll_fecs_bit31
    test eax, eax
    js .out
    test r12d, r12d
    jz .sim_ok
    mov rdi, rbx
    mov esi, NV_PGRAPH_FECS_CTXSIZE
    call hal_mmio_rd32
    jmp .out
.sim_ok:
    mov eax, 0x00015C00
.out:
    pop r12
    pop rbx
    ret
