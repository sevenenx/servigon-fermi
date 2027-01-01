; =============================================================================
; fermi_bridge_userptr.asm - Pure FASM2 Ring-0 Zero-Copy Userptr 0x9039 DMA
; Pins user pages via pin_user_pages_fast(), maps 40-bit DMA, programs transient
; BAR1 GTT SPT (0 PRAMIN), fires 0x9039 DMA, guarantees unmap+unpin on ALL paths!
; =============================================================================
format ELF64
include 'kmod_offsets.inc'
include 'kmod_abi.inc'
include 'fermi_bridge_defs.inc'

NV_PBFB_FLUSH_REG = 0x070000
NV_MMU_TLB_PDB    = 0x100CB8
NV_MMU_TLB_CTRL   = 0x100CBC
FD_VRAM_PD_PHYS   = 0x00110000
GF100_PTE_SYS_VOL = 0x0000000500000001

extrn pin_user_pages_fast
extrn unpin_user_pages_dirty_lock
extrn dma_map_page_attrs
extrn dma_unmap_page_attrs
extrn mutex_lock
extrn mutex_unlock
extrn _copy_from_user
extrn _copy_to_user
extrn fermi_pm_boost_turbo_locked
extrn fermi_pfifo_run_m2mf
extrn fermi_compute_claim_nl

section '.text' executable align 16

; void fermi_mmu_tlb_flush_ch0(rdi=bar0) - GF100/GF108 FB flush + Ch0 PDB TLB inv
; Authoritative GF100 format: NV_MMU_TLB_PDB = ((pd_vram >> 12) << 4) = pd >> 8!
kfunc fermi_mmu_tlb_flush_ch0
    test rdi, rdi
    jz .done
    mov dword [rdi + NV_PBFB_FLUSH_REG], 1
    mov ecx, 10000
.fb_lp:
    test dword [rdi + NV_PBFB_FLUSH_REG], 3
    jz .fb_ok
    pause
    dec ecx
    jnz .fb_lp
.fb_ok:
    mov dword [rdi + NV_MMU_TLB_PDB], (FD_VRAM_PD_PHYS shr 8)
    mov dword [rdi + NV_MMU_TLB_CTRL], 0x80000001
    mov ecx, 10000
.tlb_lp:
    test dword [rdi + NV_MMU_TLB_CTRL], 0x80000000 ; GF108 self-clears bit31 on completion!
    jz .done
    pause
    dec ecx
    jnz .tlb_lp
.done:
    kret
kendfunc fermi_mmu_tlb_flush_ch0

; void fermi_uptr_write_gtt_ptes(r8=bar1, r9=bar0, rdx=dmas, ecx=n_pages)
kfunc fermi_uptr_write_gtt_ptes
    lea r10, [r8 + FERMI_UPTR_GTT_SPT_OFF]
    xor eax, eax
    mov r11, GF100_PTE_SYS_VOL
.lp: cmp eax, ecx
    jae .flush
    xor esi, esi
    test rdx, rdx
    jz .wr
    mov rsi, [rdx + rax*8]
    shr rsi, 12
    and rsi, 0x0FFFFFFF
    shl rsi, 4
    or rsi, r11
.wr: mov [r10 + rax*8], rsi
    inc eax
    jmp .lp
.flush: sfence
    mov rax, [r10]
    lfence
    mov rdi, r9
    call fermi_mmu_tlb_flush_ch0
    kret
kendfunc fermi_uptr_write_gtt_ptes

; int fermi_userptr_exec(rdi=kreq, rdx=ctx)
kfunc fermi_userptr_exec
    push rbx
    push r12
    push r13
    push r14
    push r15
    sub rsp, 64                 ; [56]=ctx
    mov r12, rdi
    mov [rsp + 56], rdx
    mov rbx, [rdx + FCTX_FDEV]
    test rbx, rbx
    jz .enodev
    cmp qword [rbx + FDEV_BAR0], 0
    je .enodev
    cmp qword [rbx + FDEV_BAR1], 0
    je .enodev
    cmp qword [rbx + FDEV_UPTR_PAGES], 0
    je .enodev
    mov rax, [r12 + UUPTR_SIZE]
    cmp rax, 4
    jb .einval
    cmp rax, FERMI_BRIDGE_MAX_ALLOC
    ja .einval
    mov edx, [r12 + UUPTR_DIR]
    cmp edx, 1
    ja .einval
    mov rcx, [r12 + UUPTR_VRAM_VA]
    lea r8, [rcx + rax]
    cmp r8, rcx
    jb .einval
    cmp rcx, FERMI_VRAM_HEAP_VA ; < 0x28000000: ONLY H2D into FD_VA_CODE [0x20100000..0x20140000]!
    jae .va_heap
    test edx, edx
    jnz .einval
    cmp rcx, FERMI_VA_CODE_START
    jb .einval
    cmp r8, FERMI_VA_CODE_END
    ja .einval
    jmp .g2_ok
.va_heap:
    cmp r8, 0x51000000          ; reject Ring-0 display FB VA [0x58000000..] & >0x51000000!
    ja .einval
    cmp rcx, FERMI_VRAM_GAP_END ; reject unmapped [0x37000000..0x38000000) hole!
    jae .g1_ok
    cmp r8, FERMI_VRAM_GAP_START
    ja .einval
.g1_ok:
    cmp rcx, FERMI_VRAM_TILED_VA ; reject unmapped [0x44000000..0x48000000) hole!
    jae .g2_ok
    cmp r8, FERMI_VRAM_LIN_END
    ja .einval
.g2_ok:
    mov [rsp + 0], rax
    mov rax, [r12 + UUPTR_PTR]
    mov [rsp + 8], rax
    mov [rsp + 16], rcx
    mov eax, K_DMA_TO_DEV
    mov ecx, K_DMA_FROM_DEV
    test edx, edx
    cmovnz eax, ecx
    mov [rsp + 24], eax
    mov qword [r12 + UUPTR_GPU_NS], 0
.chunk_lp:
    mov rax, [rsp + 0]
    test rax, rax
    jz .ok
    mov r13, [rsp + 8]
    mov r14, r13
    and r14, 4095
    mov rcx, (FERMI_UPTR_CHUNK_PGS shl 12)
    sub rcx, r14
    cmp rax, rcx
    cmova rax, rcx
    cmp rax, 65536
    jbe .sz_ok
    and rax, -4096
.sz_ok:
    mov [rsp + 48], rax
    lea r15, [r14 + rax + 4095]
    shr r15, 12
    lea rdi, [rbx + FDEV_PFIFO_LOCK]
    call PLT.mutex_lock
    mov rdi, rbx
    mov rsi, [rsp + 56]
    call PLT.fermi_compute_claim_nl
    test eax, eax
    js .claim_err
    mov rdi, rbx
    call PLT.fermi_pm_boost_turbo_locked
include 'fermi_bridge_userptr_p2.inc'
kmod_noexec_stack