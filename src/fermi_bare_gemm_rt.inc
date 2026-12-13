; =============================================================================
; fermi_bare_gemm_rt.inc - Persistent Bare-Metal BAR1+PGRAPH Compute Runtime
; Zero libc, zero nouveau, zero syscalls on kernel launch!
; =============================================================================

BG_BAR1_MAP_SZ  = 0x00600000                 ; 6 MiB BAR1 WC aperture
BG_VRAM_INST    = 0x00100000
BG_VRAM_USERD   = 0x00101000
BG_VRAM_RUNL    = 0x00102000
BG_VRAM_B1_INST = 0x00103000
BG_VRAM_PD      = 0x00110000
BG_VRAM_SPT     = 0x00120000
BG_VRAM_B1_PD   = 0x00130000
BG_VRAM_B1_SPT  = 0x00140000
BG_VRAM_WORK    = 0x00200000                 ; 6 MiB VRAM workspace
BG_VA_WORK      = 0x20000000                 ; +0x00000: GPFIFO, +0x01000: PB ring
BG_VA_GRCTX     = 0x20040000
BG_VA_GEMM      = 0x20100000                 ; 4 MiB GEMM arena (BAR1+0x100000)

; bg_map_tables() - zeroes control pages & maps 1536 ch0 pages + BAR1 aperture
bg_map_tables:
    push rbx
    push r12
    lea rbx, [bg_zero_pages]
.zlp:
    mov rsi, qword [rbx]
    test rsi, rsi
    jz .zdone
    lea rdi, [hal_ctx]
    call pramin_zero_4k
    add rbx, 8
    jmp .zlp
.zdone:
    ; 1. Channel 0 PDE[4] -> BG_VRAM_SPT (1536 x 4K = 6 MiB @ VA 0x20000000)
    mov rdi, BG_VRAM_SPT
    mov esi, GF100_PDE_PTSZ_16M
    call fermi_pde_encode_spt
    mov rdx, rax
    lea rdi, [hal_ctx]
    mov rsi, BG_VRAM_PD + 4*8
    call pramin_wr64
    xor rbx, rbx
.ch_lp:
    cmp rbx, 1536
    jae .bar1
    mov rax, rbx
    shl rax, 12
    lea rdi, [BG_VRAM_WORK + rax]
    mov esi, GF100_TARGET_VRAM
    mov edx, GF100_PTE_PRESENT
    cmp rbx, 0x40
    jb .u1
    cmp rbx, 0xA0
    jae .u1
    or edx, GF100_PTE_SUPERVISOR
.u1:
    call fermi_pte_encode
    mov rdx, rax
    lea rdi, [hal_ctx]
    lea rsi, [BG_VRAM_SPT + rbx*8]
    call pramin_wr64
    inc rbx
    jmp .ch_lp
.bar1:
    ; 2. BAR1 VM: page 0 -> USERD, pages 0x10..0x1F -> GPFIFO/PB, 0x100..0x4FF -> GEMM
    lea rdi, [hal_ctx]
    mov rsi, BG_VRAM_B1_INST
    mov rdx, BG_VRAM_B1_PD
    mov rcx, BG_VRAM_B1_SPT
    mov r8, BG_VRAM_USERD
    call fermi_bar1_bind_userd
    xor rbx, rbx
.b1_pb:
    cmp rbx, 16
    jae .b1_gm
    mov rax, rbx
    shl rax, 12
    lea rdi, [BG_VRAM_WORK + rax]
    mov esi, GF100_TARGET_VRAM
    mov edx, GF100_PTE_PRESENT
    call fermi_pte_encode
    mov rdx, rax
    lea rdi, [hal_ctx]
    lea rsi, [BG_VRAM_B1_SPT + (0x10 + rbx)*8]
    call pramin_wr64
    inc rbx
    jmp .b1_pb
.b1_gm:
    xor rbx, rbx
.gm_lp:
    cmp rbx, 1024
    jae .flush
    mov rax, rbx
    shl rax, 12
    lea rdi, [BG_VRAM_WORK + 0x100000 + rax]
    mov esi, GF100_TARGET_VRAM
    mov edx, GF100_PTE_PRESENT
    call fermi_pte_encode
    mov rdx, rax
    lea rdi, [hal_ctx]
    lea rsi, [BG_VRAM_B1_SPT + (0x100 + rbx)*8]
    call pramin_wr64
    inc rbx
    jmp .gm_lp
.flush:
    lea rdi, [hal_ctx]
    mov rsi, BG_VRAM_B1_PD
    mov edx, 5
    call fermi_mmu_tlb_flush
    lea rdi, [hal_ctx]
    mov rsi, BG_VRAM_PD
    mov edx, 1
    call fermi_mmu_tlb_flush
    pop r12
    pop rbx
    ret

; bg_pb_slot_cpu() -> rax = CPU ptr to current 4K pushbuffer slot in BAR1
; bg_pb_slot_va()  -> rax = GPU VA  of current 4K pushbuffer slot
bg_pb_slot_cpu:
    mov eax, dword [bg_pb_slot]
    shl eax, 12
    add rax, qword [bar1_ctx + BAR1_BASE]
    add rax, 0x011000
    ret

; bg_submit_and_wait(rdi=pb_end_ptr, esi=wait_seq) -> eax (0=ok, -1=timeout)
bg_submit_and_wait:
    push rbx
    push r12
    mov r12d, esi                            ; wait_seq
    call bg_pb_slot_cpu
    sub rdi, rax
    shr rdi, 2                               ; pb_dwords
    mov esi, edi
    mov eax, dword [bg_pb_slot]
    shl eax, 12
    add rax, BG_VA_WORK + 0x1000
    mov rdi, rax                             ; pb_gpu_va
    xor edx, edx
    call gpfifo_make_entry
    mov ecx, dword [bg_ib_put]
    and ecx, 511
    mov rbx, qword [bar1_ctx + BAR1_BASE]
    mov qword [rbx + 0x010000 + rcx*8], rax
    sfence
    mov eax, dword [bg_ib_put]
    inc eax
    and eax, 511
    mov dword [bg_ib_put], eax
    mov dword [rbx + NV_USERD_IB_PUT], eax   ; RING BAR1+0x8C HARDWARE DOORBELL!
    sfence
    ; Flush PCIe WC buffer via non-posted BAR0 read
    lea rdi, [hal_ctx]
    mov esi, NV_PMC_BOOT_0
    call hal_mmio_rd32
    mov eax, dword [bg_pb_slot]
    inc eax
    cmp eax, 15
    jb .keep_slot
    xor eax, eax
.keep_slot:
    mov dword [bg_pb_slot], eax
    test r15d, r15d
    jz .ok
    mov rbx, qword [bo_vram + BO_CPU_PTR]
    mov ecx, 80000000
.poll:
    mov eax, dword [rbx + GEMM_OFF_TS + 16]
    cmp eax, r12d
    je .ok
    pause
    dec ecx
    jnz .poll
    mov eax, -1
    jmp .out
.ok:
    xor eax, eax
.out:
    pop r12
    pop rbx
    ret
