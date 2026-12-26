; =============================================================================
; fermi_bare_fence.asm - 100% Nouveau-Free Bare-Metal GF108M PFIFO Fence Driver
; Usage: fermi-bare-fence <bar0_path> <bar1_path> [--live]
;   Zero libc, zero RWX, zero VT-d: 100% VRAM-only PRAMIN + BAR1 doorbell!
; =============================================================================
format ELF64 executable 3
entry _start

segment readable executable

include 'fermi_regs.inc'
include 'sys_io.inc'
include 'fermi_hal.inc'
include 'fermi_uio.inc'
include 'fermi_pramin.inc'
include 'fermi_mmu.inc'
include 'fermi_fifo.inc'
include 'fermi_pfifo_hw.inc'
include 'fermi_pfifo.inc'
include 'fermi_bar1.inc'
include 'fermi_bare_common.inc'

VRAM_INST    = 0x0000000000100000
VRAM_USERD   = 0x0000000000101000
VRAM_RUNL    = 0x0000000000102000
VRAM_B1_INST = 0x0000000000103000
VRAM_PD      = 0x0000000000110000
VRAM_SPT     = 0x0000000000120000
VRAM_B1_PD   = 0x0000000000130000
VRAM_B1_SPT  = 0x0000000000140000
VRAM_WORK    = 0x0000000000200000
GPU_VA_WORK  = 0x0000000020000000
GPU_VA_PB    = 0x0000000020000800
GPU_VA_FENCE = 0x0000000020000F00
FENCE_MAGIC  = 0xCAFEBABE

_start:
    mov rdi, rsp
    call bare_open_gf108
    test eax, eax
    jnz .die_eax

    ; 0. Zero VRAM channel/page-table structures (clears cold DDR3 noise)
    lea r12, [zero_pages]
.z_lp:
    mov rsi, qword [r12]
    test rsi, rsi
    jz .z_done
    lea rdi, [hal_ctx]
    call pramin_zero_4k
    add r12, 8
    jmp .z_lp
.z_done:
    ; 1. Map 100% VRAM-only Channel 0 page (GPU_VA_WORK -> VRAM_WORK)
    mov rdi, VRAM_SPT
    mov esi, GF100_PDE_PTSZ_16M
    call fermi_pde_encode_spt
    mov rdx, rax
    lea rdi, [hal_ctx]
    mov rsi, VRAM_PD + 4*8
    call pramin_wr64
    mov rdi, VRAM_WORK
    mov esi, GF100_TARGET_VRAM
    mov edx, GF100_PTE_PRESENT
    call fermi_pte_encode
    mov rdx, rax
    lea rdi, [hal_ctx]
    mov rsi, VRAM_SPT
    call pramin_wr64

    ; 2. Bind BAR1 VM (BAR1+0 -> VRAM_USERD), flush TLBs, init PFIFO & Chan 0
    lea rdi, [hal_ctx]
    mov rsi, VRAM_B1_INST
    mov rdx, VRAM_B1_PD
    mov rcx, VRAM_B1_SPT
    mov r8, VRAM_USERD
    call fermi_bar1_bind_userd
    lea rdi, [hal_ctx]
    mov rsi, VRAM_PD
    mov edx, 1
    call fermi_mmu_tlb_flush
    test r15d, r15d
    jz .skip_rst
    lea rdi, [hal_ctx]
    call pfifo_reset_hw
.skip_rst:
    lea rdi, [hal_ctx]
    xor esi, esi
    call pfifo_init_hw
    lea rdi, [hal_ctx]
    lea rsi, [chan_cfg]
    call pfifo_setup_chan_vram

    ; 3. Upload HOST SEMAPHORE (0xCAFEBABE) PB + GPFIFO IB[0] & ring BAR1+0x8C!
    lea rdi, [pb_buf]
    mov rsi, GPU_VA_FENCE
    mov edx, FENCE_MAGIC
    call pb_emit_host_semaphore
    sub rax, pb_buf
    shr rax, 2
    mov r14d, eax
    lea rdi, [hal_ctx]
    mov rsi, VRAM_WORK + 0x800
    lea rdx, [pb_buf]
    mov ecx, r14d
    call pramin_copy_to_vram
    lea rdi, [hal_ctx]
    mov rsi, VRAM_WORK + 0xF00
    xor edx, edx
    call pramin_wr32
    mov rdi, GPU_VA_PB
    mov esi, r14d
    xor edx, edx
    call gpfifo_make_entry
    mov rdx, rax
    lea rdi, [hal_ctx]
    mov rsi, VRAM_WORK
    call pramin_wr64

    call bare_mono_ns
    mov rbx, rax
    lea rdi, [bar1_ctx]
    mov esi, 1
    call hal_bar1_ring_ib_put

    test r15d, r15d
    jz .done_ok
    mov ecx, 2000000
.poll_lp:
    push rcx
    lea rdi, [hal_ctx]
    mov rsi, VRAM_WORK + 0xF00
    call pramin_rd32
    pop rcx
    cmp eax, FENCE_MAGIC
    je .done_ok
    pause
    dec ecx
    jnz .poll_lp
    mov eax, 15
    jmp .die_eax

.done_ok:
    call bare_mono_ns
    sub rax, rbx
    mov r14, rax
    lea rdi, [s_ok]
    call io_puts
    mov rdi, r14
    call io_put_u64
    lea rdi, [s_wr]
    call io_puts
    mov rdi, qword [hal_ctx + HAL_WR_COUNT]
    call io_put_u64
    lea rdi, [s_nl]
    call io_puts
    call bare_close_bars
    mov eax, SYS_EXIT
    xor edi, edi
    syscall

.die_eax:
    mov edi, eax
    mov eax, SYS_EXIT
    syscall

segment readable writeable

include 'fermi_pfifo_tbl.inc'

s_ok db 'fermi-bare-fence: PASS (BAR1_DOORBELL + PFIFO + MMU + HOST_SEM) fence_ns=', 0
s_wr db ' mmio_writes=', 0
s_nl db 10, 0

align 8
zero_pages:
    dq VRAM_INST, VRAM_USERD, VRAM_RUNL, VRAM_B1_INST
    dq VRAM_PD, VRAM_SPT, VRAM_B1_PD, VRAM_B1_SPT, VRAM_WORK, 0
chan_cfg:
    dq VRAM_INST, VRAM_USERD, VRAM_RUNL, VRAM_PD, GPU_VA_WORK
    dd 9, 0

pb_buf   rd 16
bar1_ctx rb BAR1_CTX_SIZE
hal_ctx  rb HAL_CTX_SIZE
