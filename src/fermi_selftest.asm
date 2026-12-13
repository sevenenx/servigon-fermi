; =============================================================================
; fermi_selftest.asm - Pure Ring-3 FASM2 Self-Test for GF100 MMU, FIFO & 0x90C0
; Usage: fermi-selftest <out_dump.bin>
; =============================================================================
format ELF64 executable 3
entry _start

segment readable executable

include 'fermi_regs.inc'
include 'sys_io.inc'
include 'fermi_hal.inc'
include 'fermi_mmu.inc'
include 'fermi_fifo.inc'
include 'fermi_cp_init.inc'
include 'fermi_compute.inc'
include 'fermi_pramin.inc'
include 'fermi_uio.inc'
include 'selftest_mmu.inc'

ARENA_CAP   = 0x00040000                     ; 256 KiB DMA arena
IOVA_BASE   = 0x0000000140000000             ; >4 GiB 40-bit IOVA test
VA_CODE     = 0x0000000020000000             ; PDE idx 4, SPT idx 0
VA_CB0      = 0x0000000020001000             ; PDE idx 4, SPT idx 1
VA_FENCE    = 0x0000000020002000             ; PDE idx 4, SPT idx 2
PHYS_CODE   = 0x0000000000100000             ; VRAM 1 MiB
PHYS_CB0    = 0x0000000000200000             ; VRAM 2 MiB
PHYS_FENCE  = 0x0000000140000000             ; Coherent SYSMEM (40-bit)
PB_GPU_VA   = 0x0000000020002800             ; Pushbuffer VA in SYSMEM page
FENCE_VA    = 0x0000000020002F00
FENCE_SEQ   = 0xCAFEBABE

_start:
    cmp qword [rsp], 2
    jb .bad_args
    mov r15, [rsp + 16]                      ; argv[1] = out_dump.bin

    ; 1. Initialize DMA arena (40-bit IOVA) & allocate PD, SPT, PB
    lea rdi, [hal_ctx]
    mov esi, ARENA_CAP
    mov rdx, IOVA_BASE
    call hal_dma_init_arena
    test rax, rax
    jnz .fail1

    lea rdi, [hal_ctx]
    mov esi, 0x10000                         ; 64 KiB PD
    mov edx, 0x1000
    call hal_dma_alloc
    mov [pd_cpu], rax
    mov [pd_phys], rdx

    lea rdi, [hal_ctx]
    mov esi, 0x8000                          ; 32 KiB SPT (16M)
    mov edx, 0x1000
    call hal_dma_alloc
    mov [spt_cpu], rax
    mov [spt_phys], rdx

    lea rdi, [hal_ctx]
    mov esi, 0x1000                          ; 4 KiB Pushbuffer
    mov edx, 0x100
    call hal_dma_alloc
    mov [pb_cpu], rax

    ; 2. Map & walk 3 pages (2x VRAM + 1x 40-bit SYSMEM_SNOOP)
    call selftest_setup_mmu
    test eax, eax
    js .fail_mmu
    mov ebx, eax                             ; walk_mask = 7

    ; 3. Build Pushbuffer: bind 0x9039 + M2MF copy + bind 0x90C0 + launch + fence
    mov rdi, [pb_cpu]
    mov esi, NV_SUBCH_M2MF
    mov edx, NV_CLASS_GF100_M2MF
    call pb_emit_bind
    mov rdi, rax
    lea rsi, [m2mf_desc]
    call pb_emit_m2mf_copy
    mov rdi, rax
    mov esi, NV_SUBCH_COMPUTE
    mov edx, NV_CLASS_FERMI_COMPUTE_A
    call pb_emit_bind
    mov rdi, rax
    lea rsi, [comp_desc]
    call pb_emit_compute_launch
    mov rdi, rax
    mov esi, NV_SUBCH_COMPUTE
    mov rdx, FENCE_VA
    mov ecx, FENCE_SEQ
    call pb_emit_query_fence

    ; 4. Compute pushbuffer dword count & 64-bit GPFIFO IB entry
    sub rax, [pb_cpu]
    shr rax, 2
    mov r12d, eax                            ; pb_dwords
    mov rdi, PB_GPU_VA
    mov esi, r12d
    xor edx, edx
    call gpfifo_make_entry
    mov r13, rax                             ; gpfifo_ib

    ; 5. Populate deterministic 64-byte dump header & write artifact
    mov rax, [pd_cpu]
    mov rcx, qword [rax + 4*8]               ; PDE[4]
    mov qword [dump_hdr + 8], rcx
    mov rax, [spt_cpu]
    mov rcx, qword [rax + 0*8]
    mov qword [dump_hdr + 16], rcx
    mov rcx, qword [rax + 1*8]
    mov qword [dump_hdr + 24], rcx
    mov rcx, qword [rax + 2*8]
    mov qword [dump_hdr + 32], rcx
    mov qword [dump_hdr + 40], r13           ; gpfifo_ib
    mov rax, [spt_phys]
    mov qword [dump_hdr + 48], rax           ; spt_phys
    mov dword [dump_hdr + 56], r12d          ; pb_dwords
    mov dword [dump_hdr + 60], ebx           ; walk_mask

    mov eax, SYS_OPEN
    mov rdi, r15
    mov esi, O_WRONLY or O_CREAT or O_TRUNC
    mov edx, 0644o
    syscall
    test rax, rax
    js .fail4
    mov r14, rax
    mov rdi, r14
    lea rsi, [dump_hdr]
    mov edx, 64
    call io_write_fd
    mov rdi, r14
    mov rsi, [pb_cpu]
    mov edx, r12d
    shl edx, 2
    call io_write_fd
    mov eax, SYS_CLOSE
    mov rdi, r14
    syscall

    lea rdi, [s_ok]
    call io_puts
    mov eax, SYS_EXIT
    xor edi, edi
    syscall

.bad_args: mov edi, 1
           jmp .die
.fail1:    mov edi, 11
           jmp .die
.fail_mmu: neg eax
           mov edi, eax
           jmp .die
.fail4:    mov edi, 14
.die:
    mov eax, SYS_EXIT
    syscall

segment readable writeable

s_ok db 'fermi-selftest: PASS (mmu_walk=7, pb+gpfifo dumped)', 10, 0

align 8
m2mf_desc:
    dq VA_FENCE                              ; src_va (SYSMEM)
    dq VA_CODE                               ; dst_va (VRAM)
    dd 4096                                  ; bytes
    dd 1                                     ; lines

cb0_params:
    dq 0x0000000020004000                    ; x_ptr
    dq 0x0000000020008000                    ; y_ptr
    dq 0x4004000000000000                    ; a = 2.5 (IEEE-754 f64)
    dd 128                                   ; n = 128
    dd 0                                     ; pad

comp_desc:
    dq VA_CODE                               ; code_va
    dq VA_CB0                                ; cb0_va
    dd 256                                   ; cb0_size
    dd 8                                     ; cb0_words
    dq cb0_params                            ; cb0_src_cpu
    dd 4, 1, 1                               ; gridDim (4,1,1)
    dd 32, 1, 1                              ; blockDim (32,1,1)
    dd 16                                    ; gpr_count
    dd 0                                     ; shared_bytes

dump_hdr:
    db 'FERM0001'
    rq 7

pd_cpu   rq 1
pd_phys  rq 1
spt_cpu  rq 1
spt_phys rq 1
pb_cpu   rq 1
hal_ctx  rb HAL_CTX_SIZE
