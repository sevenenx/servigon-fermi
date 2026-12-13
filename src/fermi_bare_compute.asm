; =============================================================================
; fermi_bare_compute.asm - 100% Nouveau-Free Bare-Metal GF108M Compute Driver
; Usage: fermi-bare-compute <bar0_path> <bar1_path> [--live]
;   Zero libc, zero RWX, zero proprietary firmware, zero VT-d required!
;   100% VRAM-only MMU + BAR1 doorbell + MIT FECS/GPCCS + 0x90C0 + hello_sm21!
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
include 'fermi_cp_init.inc'
include 'fermi_compute.inc'
include 'fermi_pfifo_hw.inc'
include 'fermi_pfifo.inc'
include 'fermi_bar1.inc'
include 'fermi_falcon.inc'
include 'fermi_pgraph.inc'
include 'fermi_bare_common.inc'
include 'fermi_bare_compute_util.inc'

BC_VRAM_INST    = 0x00100000
BC_VRAM_USERD   = 0x00101000
BC_VRAM_RUNL    = 0x00102000
BC_VRAM_B1_INST = 0x00103000
BC_VRAM_PD      = 0x00110000
BC_VRAM_SPT     = 0x00120000
BC_VRAM_B1_PD   = 0x00130000
BC_VRAM_B1_SPT  = 0x00140000
BC_VRAM_WORK    = 0x00200000
BC_VA_WORK      = 0x20000000                 ; +0x00000: GPFIFO (4K)
BC_VA_PB        = 0x20001000                 ; +0x01000: Pushbuffer (4K)
BC_VA_CODE      = 0x20002000                 ; +0x02000: hello_sm21.bin (4K)
BC_VA_CB0       = 0x20003000                 ; +0x03000: CB0 (4K)
BC_VA_OUT       = 0x20004000                 ; +0x04000: hello output (4K)
BC_VA_FENCE     = 0x20005000                 ; +0x05000: QUERY fence (4K)
BC_VA_TLS       = 0x20020000                 ; +0x20000: 128 KiB TLS
BC_VA_GRCTX     = 0x20040000                 ; +0x40000: 512 KiB PGRAPH context
BC_FENCE_SEQ    = 0xCAFEBABE

_start:
    mov rdi, rsp
    call bare_open_gf108
    test eax, eax
    jnz .die_eax

    ; 1. Map 2 MiB VRAM workspace (512x4K) + BAR1 VM + TLB flush + INST PDB
    mov edi, 512
    call bc_map_vram_range
    lea rdi, [hal_ctx]
    mov rsi, BC_VRAM_B1_INST
    mov rdx, BC_VRAM_B1_PD
    mov rcx, BC_VRAM_B1_SPT
    mov r8, BC_VRAM_USERD
    call fermi_bar1_bind_userd
    lea rdi, [hal_ctx]
    mov rsi, BC_VRAM_PD
    mov edx, 1
    call fermi_mmu_tlb_flush
    lea rdi, [hal_ctx]
    mov rsi, BC_VRAM_INST + 0x200
    mov rdx, BC_VRAM_PD
    call pramin_wr64
    lea rdi, [hal_ctx]
    mov rsi, BC_VRAM_INST + 0x208
    mov rdx, 0x000000FFFFFFFFFF
    call pramin_wr64

    ; 2. Boot PGRAPH MIT FECS/GPCCS, generate GF108 golden ctx, then bind PFIFO ch0
    lea rdi, [hal_ctx]
    mov esi, r15d
    call pgraph_boot_falcons
    test eax, eax
    js .fail_gr
    mov ebx, eax                             ; ctx_size
    lea rdi, [hal_ctx]
    mov rsi, BC_VRAM_INST
    mov rdx, BC_VA_GRCTX
    mov ecx, r15d
    call pgraph_bind_chan_ctx
    test eax, eax
    js .fail_gr
    lea rdi, [hal_ctx]
    xor esi, esi
    call pfifo_init_hw
    lea rdi, [hal_ctx]
    lea rsi, [chan_cfg]
    call pfifo_setup_chan_vram

    ; 3. Upload hello_sm21 (88 B) + silicon-proven 0x90C0 pushbuffer to VRAM
    lea rdi, [hal_ctx]
    mov rsi, BC_VRAM_WORK + 0x2000
    lea rdx, [k_hello_start]
    mov ecx, (k_hello_end - k_hello_start) / 4
    call pramin_copy_to_vram
    lea rdi, [pb_buf]
    mov esi, NV_SUBCH_COMPUTE
    mov edx, NV_CLASS_FERMI_COMPUTE_A
    call pb_emit_bind
    mov rdi, rax
    mov rsi, BC_VA_TLS
    mov edx, 0x20000
    mov ecx, 2
    call pb_emit_compute_init
    mov rdi, rax
    lea rsi, [cp_hello]
    call pb_emit_compute_launch
    mov rdi, rax
    mov esi, NV_SUBCH_COMPUTE
    mov rdx, BC_VA_FENCE
    mov ecx, BC_FENCE_SEQ
    call pb_emit_query_fence
    sub rax, pb_buf
    mov r14d, eax
    shr eax, 2
    lea rdi, [hal_ctx]
    mov rsi, BC_VRAM_WORK + 0x1000
    lea rdx, [pb_buf]
    mov ecx, eax
    call pramin_copy_to_vram
    lea rdi, [hal_ctx]
    mov rsi, BC_VRAM_WORK + 0x5000
    xor edx, edx
    call pramin_wr32
    mov rdi, BC_VA_PB
    mov esi, r14d
    shr esi, 2
    xor edx, edx
    call gpfifo_make_entry
    mov rdx, rax
    lea rdi, [hal_ctx]
    mov rsi, BC_VRAM_WORK
    call pramin_wr64

    ; 4. RING BAR1+0x8C HARDWARE DOORBELL & time via CLOCK_MONOTONIC!
    call bare_mono_ns
    mov r12, rax
    lea rdi, [bar1_ctx]
    mov esi, 1
    call hal_bar1_ring_ib_put
    xor r13d, r13d
    test r15d, r15d
    jz .done_ok
    call bc_poll_and_verify_live
    test eax, eax
    jnz .die_eax
    call bare_mono_ns
    sub rax, r12
    mov r13, rax

.done_ok:
    lea rdi, [s_ok]
    call io_puts
    mov edi, ebx
    call io_put_hex32
    lea rdi, [s_ns]
    call io_puts
    mov rdi, r13
    call io_put_u64
    lea rdi, [s_pb]
    call io_puts
    mov edi, r14d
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

.fail_gr:
    mov eax, 14
.die_eax:
    mov edi, eax
    mov eax, SYS_EXIT
    syscall

segment readable writeable

include 'fermi_bare_compute_data.inc'
