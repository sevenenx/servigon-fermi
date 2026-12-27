; =============================================================================
; fermi_bar1.inc - GF100/GF108 MMU TLB Flush & BAR1 USERD Doorbell Setup
; Authoritative source: Linux nvkm subdev/bar/gf100.c & subdev/mmu/vmmgf100.c
; =============================================================================

NV_PBFB_FLUSH        = 0x00070000            ; PRAMIN/BAR2 -> DDR3 FB write flush
NV_PFB_MMU_TLB_STAT  = 0x00100C80            ; bit15=busy, [23:16]=free slots
NV_PFB_MMU_TLB_PDB   = 0x00100CB8            ; ((pd_vram>>12)<<4) | target(0)
NV_PFB_MMU_TLB_TRIG  = 0x00100CBC            ; 0x80000001=PAGE_ALL, |4=HUB_ONLY

; fermi_mmu_tlb_flush(rdi=hal_ctx, rsi=pd_vram, edx=type_flags)
; type_flags: 1=PAGE_ALL, 5=PAGE_ALL|HUB_ONLY (BAR1), 3=ALL_PDB|PAGE_ALL
fermi_mmu_tlb_flush:
    push rbx
    push r12
    push r13
    mov rbx, rdi
    mov r12d, edx
    mov r13, rsi
    ; 1. Flush PRAMIN/BAR write-posting buffer to DDR3 before invalidating TLB
    mov esi, NV_PBFB_FLUSH
    mov edx, 1
    call hal_mmio_wr32
    mov ecx, 10000
.fb_lp:
    push rcx
    mov rdi, rbx
    mov esi, NV_PBFB_FLUSH
    call hal_mmio_rd32
    pop rcx
    test eax, 3
    jz .fb_ok
    pause
    dec ecx
    jnz .fb_lp
.fb_ok:
    ; 2. Trigger GF100/GF108 MMU TLB invalidate and poll until busy bit15 clears
    mov rax, r13
    shr rax, 12
    shl rax, 4                               ; target = 0 (VRAM)
    mov rdi, rbx
    mov esi, NV_PFB_MMU_TLB_PDB
    mov edx, eax
    call hal_mmio_wr32
    mov rdi, rbx
    mov esi, NV_PFB_MMU_TLB_TRIG
    mov edx, r12d
    or edx, 0x80000000
    call hal_mmio_wr32
    mov ecx, 10000
.tlb_lp:
    push rcx
    mov rdi, rbx
    mov esi, NV_PFB_MMU_TLB_TRIG
    call hal_mmio_rd32
    pop rcx
    test eax, 0x80000000                     ; GF108 self-clears bit31 when TLB flush finishes!
    jz .tlb_ok
    pause
    dec ecx
    jnz .tlb_lp
.tlb_ok:
    pop r13
    pop r12
    pop rbx
    ret

; fermi_bar1_bind_userd(rdi=hal_ctx, rsi=bar1_inst, rdx=bar1_pd, rcx=bar1_spt, r8=userd_vram)
; Maps BAR1 VA 0x0000 -> userd_vram (4 KiB) via PRAMIN, writes PBUS_BAR1_BLOCK,
; and invalidates BAR1 HUB TLB so BAR1+0x8C rings the real GF100 PFIFO doorbell!
fermi_bar1_bind_userd:
    push rbx
    push r12
    push r13
    push r14
    push r15
    mov rbx, rdi                             ; hal_ctx
    mov r12, rsi                             ; bar1_inst (4K VRAM)
    mov r13, rdx                             ; bar1_pd   (64K VRAM)
    mov r14, rcx                             ; bar1_spt  (32K VRAM)
    mov r15, r8                              ; userd_vram (4K VRAM)
    ; 0. Ensure 128 KiB bigpage (128 MiB PDE, 0x100C80 bit 0 = 0)
    mov esi, NV_PFB_MMU_TLB_STAT
    call hal_mmio_rd32
    and eax, 0xFFFFFFFE
    mov rdi, rbx
    mov esi, NV_PFB_MMU_TLB_STAT
    mov edx, eax
    call hal_mmio_wr32
    ; 1. BAR1_PD[0] -> BAR1_SPT (PT_SIZE_16M), BAR1_SPT[0] -> userd_vram (VRAM)
    mov rdi, r14
    mov esi, GF100_PDE_PTSZ_16M
    call fermi_pde_encode_spt
    mov rdi, rbx
    mov rsi, r13
    mov rdx, rax
    call pramin_wr64
    mov rdi, r15
    mov esi, GF100_TARGET_VRAM
    mov edx, GF100_PTE_PRESENT
    call fermi_pte_encode
    mov rdi, rbx
    mov rsi, r14
    mov rdx, rax
    call pramin_wr64
    ; 2. BAR1_INST + 0x200 = BAR1_PD (VRAM), +0x208 = 0x0FFFFFFF (256 MiB BAR1)
    mov rdi, rbx
    lea rsi, [r12 + 0x200]
    mov rdx, r13
    call pramin_wr64
    mov rdi, rbx
    lea rsi, [r12 + 0x208]
    mov rdx, 0x000000000FFFFFFF
    call pramin_wr64
    ; 3. Program PBUS_BAR1_BLOCK (0x1704) = VALID | (bar1_inst >> 12) & flush TLB
    mov rax, r12
    shr rax, 12
    or eax, 0x80000000
    mov rdi, rbx
    mov esi, NV_PBUS_BAR1_BLOCK
    mov edx, eax
    call hal_mmio_wr32
    mov rdi, rbx
    mov rsi, r13
    mov edx, 5                               ; PAGE_ALL | HUB_ONLY
    call fermi_mmu_tlb_flush
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    ret
