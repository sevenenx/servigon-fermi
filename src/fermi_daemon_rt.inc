; =============================================================================
; fermi_daemon_rt.inc - 240 MiB Dual-Bank 128K-LPT Bare-Metal 3D+Compute Runtime
; Ch0 PDE[4] (0x20000000): 2 MiB SPT (GPFIFO, 252 PB, GRCTX, 256K CODE, 3D aux)
; Ch0 PDE[5..6] (0x28000000..0x36FFFFFF): 240 MiB LPT (1920 x 128 KiB pages!)
; BAR1 PDE[0] (SPT+LPT0) & PDE[1] (LPT1): 240 MiB contiguous WC heap @ +0x01000000
; =============================================================================

FD_BAR1_MAP_SZ    = 0x10000000               ; Full 256 MiB BAR1 WC aperture!
FD_VRAM_INST      = 0x00100000
FD_VRAM_USERD     = 0x00101000
FD_VRAM_RUNL      = 0x00102000
FD_VRAM_B1_INST   = 0x00103000
FD_VRAM_PD        = 0x00110000
FD_VRAM_SPT       = 0x00120000
FD_VRAM_B1_PD     = 0x00130000
FD_VRAM_B1_SPT    = 0x00140000
FD_VRAM_LPT0      = 0x00150000               ; 8 KiB Ch0 LPT0 (128 MiB)
FD_VRAM_LPT1      = 0x00152000               ; 8 KiB Ch0 LPT1 (112 MiB)
FD_VRAM_B1_LPT0   = 0x00154000               ; 8 KiB BAR1 LPT0 (entries 128..1023)
FD_VRAM_B1_LPT1   = 0x00156000               ; 8 KiB BAR1 LPT1 (entries 0..1023)
FD_VRAM_WORK      = 0x00200000               ; 2 MiB system/code/ring/3D aux
FD_VRAM_HEAP_PHYS = 0x01000000               ; 240 MiB physical DDR3 client heap

FD_VA_WORK        = 0x20000000
FD_VA_GRCTX       = 0x20040000
FD_VA_CODE        = 0x20100000               ; 256 KiB resident sm_21 SASS arena
FD_VA_CB0         = 0x20140000               ; 4 KiB CB0
FD_VA_TS          = 0x20141000               ; 4 KiB GPU PTIMER query slots
FD_VA_3D_RUNOUT   = 0x20142000               ; 4 KiB 3D vertex runout (0.0f)
FD_VA_TLS         = 0x20160000               ; 128 KiB TLS
FD_VA_3D_TIC      = 0x20180000               ; 128 KiB TIC/TSC tables
FD_VA_3D_POLY     = 0x201A0000               ; 256 KiB 3D poly/quarantine cache
FD_VA_3D_PB       = 0x201E0000               ; 16 KiB dedicated 3D raw pushbuf
FD_VA_HEAP        = 0x28000000               ; 240 MiB 128K-LPT client VRAM heap!
FD_HEAP_BYTES     = 0x0F000000               ; 251,658,240 B (1920 x 128 KiB!)
FD_CODE_MAX       = 0x00040000               ; 256 KiB max uploaded SASS code

FD_BAR1_GP_OFF    = 0x00010000               ; GPFIFO ring in BAR1
FD_BAR1_PB_OFF    = 0x00011000               ; 252 x 1 KiB PB ring slots in BAR1
FD_BAR1_CODE_OFF  = 0x00100000               ; 256 KiB CODE in BAR1
FD_BAR1_TS_OFF    = 0x00141000               ; PTIMER query slots in BAR1
FD_BAR1_3DPB_OFF  = 0x001E0000               ; 128 KiB (8 x 16 KiB) 3D PB ring!
FD_BAR1_GTT_SPT   = 0x00200000               ; 1 MiB BAR1 aperture -> FD_VRAM_GTT_SPT (0 PRAMIN race!)
FD_BAR1_HEAP_OFF  = 0x01000000               ; 240 MiB contiguous WC heap in BAR1!
FD_PB_SLOTS       = 252
FD_3DPB_SLOTS     = 8
FD_3DPB_STRIDE    = 16384

; fd_map_240m() - maps 2M SPT + 240M LPT (128 KiB huge pages) for Ch0 & BAR1
fd_map_240m:
    push rbx
    lea rbx, [fd_zero_pages]
.zlp:
    mov rsi, qword [rbx]
    test rsi, rsi
    jz .zdone
    lea rdi, [hal_ctx]
    call pramin_zero_4k
    add rbx, 8
    jmp .zlp
.zdone:
    ; Ch0 PDE[4]=SPT, PDE[5]=LPT0 (128M), PDE[6]=LPT1 (112M)
    mov rdi, FD_VRAM_SPT
    mov esi, GF100_PDE_PTSZ_16M
    call fermi_pde_encode_spt
    mov rdx, rax
    lea rdi, [hal_ctx]
    mov rsi, FD_VRAM_PD + 4*8
    call pramin_wr64
    mov rdi, FD_VRAM_LPT0
    call fermi_pde_encode_lpt
    mov rdx, rax
    lea rdi, [hal_ctx]
    mov rsi, FD_VRAM_PD + 5*8
    call pramin_wr64
    mov rdi, FD_VRAM_LPT1
    call fermi_pde_encode_lpt
    mov rdx, rax
    lea rdi, [hal_ctx]
    mov rsi, FD_VRAM_PD + 6*8
    call pramin_wr64
    ; Fill 512 x 4K Ch0 SPT (2 MiB system/ring/code/TS/TLS/3D aux)
    xor rbx, rbx
.ch_spt:
    cmp rbx, 512
    jae .ch_lpt
    mov rax, rbx
    shl rax, 12
    lea rdi, [FD_VRAM_WORK + rax]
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
    lea rsi, [FD_VRAM_SPT + rbx*8]
    call pramin_wr64
    inc rbx
    jmp .ch_spt
.ch_lpt:
    mov rdi, FD_VRAM_LPT0
    mov rsi, FD_VRAM_HEAP_PHYS               ; 0x01000000..0x08FFFFFF (128 MiB)
    xor edx, edx
    mov ecx, 1024
    call fd_fill_lpt
    mov rdi, FD_VRAM_LPT1
    mov rsi, FD_VRAM_HEAP_PHYS + 0x08000000  ; 0x09000000..0x0FFFFFFF (112 MiB)
    xor edx, edx
    mov ecx, 896
    call fd_fill_lpt
    ; BAR1 setup: PDE[0] combines SPT (0..16M) + LPT0 (16..128M), PDE[1]=LPT1 (128..256M)
    lea rdi, [hal_ctx]
    mov rsi, FD_VRAM_B1_INST
    mov rdx, FD_VRAM_B1_PD
    mov rcx, FD_VRAM_B1_SPT
    mov r8, FD_VRAM_USERD
    call fermi_bar1_bind_userd
    mov rdi, FD_VRAM_B1_SPT
    mov esi, GF100_PDE_PTSZ_FULL             ; FULL PDE required when combining SPT + LPT0!
    call fermi_pde_encode_spt
    push rax
    mov rdi, FD_VRAM_B1_LPT0
    call fermi_pde_encode_lpt
    pop rdx
    or rdx, rax                              ; dual SPT + LPT0 in BAR1 PDE[0]!
    lea rdi, [hal_ctx]
    mov rsi, FD_VRAM_B1_PD + 0*8
    call pramin_wr64
    mov rdi, FD_VRAM_B1_LPT1
    call fermi_pde_encode_lpt
    mov rdx, rax
    lea rdi, [hal_ctx]
    mov rsi, FD_VRAM_B1_PD + 1*8
    call pramin_wr64
    ; Map BAR1 SPT: GPFIFO+252 PB (64p @ 0x10), CODE+CB0+TS (66p @ 0x100), 3D PB (4p @ 0x1E0)
    xor rbx, rbx
.b1_pb:
    cmp rbx, 64
    jae .b1_cd
    mov rax, rbx
    shl rax, 12
    lea rdi, [FD_VRAM_WORK + rax]
    mov esi, GF100_TARGET_VRAM
    mov edx, GF100_PTE_PRESENT
    call fermi_pte_encode
    mov rdx, rax
    lea rdi, [hal_ctx]
    lea rsi, [FD_VRAM_B1_SPT + (0x10 + rbx)*8]
    call pramin_wr64
    inc rbx
    jmp .b1_pb
.b1_cd:
    xor rbx, rbx
.b1_cd_lp:
    cmp rbx, 256                             ; 0x100..0x1FF covers CODE+CB0+TS+128K 3D_PB ring!
    jae .b1_lpt
    mov rax, rbx
    shl rax, 12
    lea rdi, [FD_VRAM_WORK + 0x100000 + rax]
    mov esi, GF100_TARGET_VRAM
    mov edx, GF100_PTE_PRESENT
    call fermi_pte_encode
    mov rdx, rax
    lea rdi, [hal_ctx]
    lea rsi, [FD_VRAM_B1_SPT + (0x100 + rbx)*8]
    call pramin_wr64
    inc rbx
    jmp .b1_cd_lp
.b1_lpt:
    ; BAR1 LPT0[128..1023] = 112M @ BAR1+0x01000000..0x07FFFFFF
    mov rdi, FD_VRAM_B1_LPT0
    mov rsi, FD_VRAM_HEAP_PHYS
    mov edx, 128
    mov ecx, 896
    call fd_fill_lpt
    ; BAR1 LPT1[0..1023] = 128M @ BAR1+0x08000000..0x0FFFFFFF
    mov rdi, FD_VRAM_B1_LPT1
    mov rsi, FD_VRAM_HEAP_PHYS + 0x07000000
    xor edx, edx
    mov ecx, 1024
    call fd_fill_lpt
    call fd_map_upper_and_tiled
    lea rdi, [hal_ctx]
    mov rsi, FD_VRAM_B1_PD
    mov edx, 5
    call fermi_mmu_tlb_flush
    lea rdi, [hal_ctx]
    mov rsi, FD_VRAM_PD
    mov edx, 1
    call fermi_mmu_tlb_flush
    pop rbx
    ret

include 'fermi_daemon_rt_ext.inc'
