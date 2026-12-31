; =============================================================================
; fermi_daemon_rt_ext.inc - Upper 192M Linear + 32M Block-Linear + 16M ZETA MMU
; Total mapped distinct DDR3 = 240M (BAR1) + 192M (Upper) + 32M (BL) + 16M (Z)
;                            = 480 MiB of 512 MiB (leaving top 16M for VBIOS!)
; =============================================================================

FD_VRAM_LPT2      = 0x00158000               ; Ch0 PDE[7]: 128 MiB linear (0x38000000)
FD_VRAM_LPT3      = 0x0015A000               ; Ch0 PDE[8]:  64 MiB linear (0x40000000)
FD_VRAM_LPT_BL    = 0x0015C000               ; Ch0 PDE[9]:  32 MiB kind=0xFE (0x48000000)
FD_VRAM_LPT_Z     = 0x0015E000               ; Ch0 PDE[10]: 16 MiB kind=0x7B (0x50000000)
FD_VRAM_DISP_SPT  = 0x00500000               ; Ch0 PDE[11]: 256K FULL 4KiB SPT (unswizzled linear EVO FB DMA!)

FD_VRAM_UPPER_P   = 0x10000000               ; 192 MiB upper linear DDR3
FD_VRAM_BL_PHYS   = 0x1C000000               ;  32 MiB block-linear color/tex DDR3
FD_VRAM_Z_PHYS    = 0x1E000000               ;  16 MiB block-linear Z32_FLOAT DDR3

FD_VA_UPPER       = 0x38000000
FD_VA_TILED_RT    = 0x48000000
FD_VA_TILED_Z     = 0x50000000
FD_VA_TILED_Z24S8 = 0x50800000

GF100_KIND_BL_GEN = 0xFE                     ; Block-linear 32bpp RGBA8/R32F/DXT/Cube/MSAA
GF100_KIND_Z32F   = 0x7B                     ; Block-linear Z32_FLOAT uncompressed ZETA
GF100_KIND_Z24S8  = 0x11                     ; Block-linear Z24_UNORM_S8_UINT ZETA+Stencil

; fd_map_upper_and_tiled() - programs Ch0 PDE[7..10] & 4 LPT tables (240 MiB ext)
fd_map_upper_and_tiled:
    ; PDE[7] = LPT2 (128 MiB linear @ 0x38000000 -> phys 0x10000000)
    mov rdi, FD_VRAM_LPT2
    call fermi_pde_encode_lpt
    mov rdx, rax
    lea rdi, [hal_ctx]
    mov rsi, FD_VRAM_PD + 7*8
    call pramin_wr64
    mov rdi, FD_VRAM_LPT2
    mov rsi, FD_VRAM_UPPER_P
    xor edx, edx
    mov ecx, 1024
    xor r8d, r8d
    call fd_fill_lpt_kind

    ; PDE[8] = LPT3 (64 MiB linear @ 0x40000000 -> phys 0x18000000)
    mov rdi, FD_VRAM_LPT3
    call fermi_pde_encode_lpt
    mov rdx, rax
    lea rdi, [hal_ctx]
    mov rsi, FD_VRAM_PD + 8*8
    call pramin_wr64
    mov rdi, FD_VRAM_LPT3
    mov rsi, FD_VRAM_UPPER_P + 0x08000000
    xor edx, edx
    mov ecx, 512
    xor r8d, r8d
    call fd_fill_lpt_kind

    ; PDE[9] = LPT_BL (32 MiB block-linear kind=0xFE @ 0x48000000 -> phys 0x1C000000)
    mov rdi, FD_VRAM_LPT_BL
    call fermi_pde_encode_lpt
    mov rdx, rax
    lea rdi, [hal_ctx]
    mov rsi, FD_VRAM_PD + 9*8
    call pramin_wr64
    mov rdi, FD_VRAM_LPT_BL
    mov rsi, FD_VRAM_BL_PHYS
    xor edx, edx
    mov ecx, 256
    mov r8d, GF100_KIND_BL_GEN
    call fd_fill_lpt_kind

    ; PDE[10] = LPT_Z: 8 MiB Z32F (0x50000000, kind=0x7B) + 8 MiB Z24S8 (0x50800000, kind=0x11)
    mov rdi, FD_VRAM_LPT_Z
    call fermi_pde_encode_lpt
    mov rdx, rax
    lea rdi, [hal_ctx]
    mov rsi, FD_VRAM_PD + 10*8
    call pramin_wr64
    mov rdi, FD_VRAM_LPT_Z
    mov rsi, FD_VRAM_Z_PHYS
    xor edx, edx
    mov ecx, 64
    mov r8d, GF100_KIND_Z32F
    call fd_fill_lpt_kind
    mov rdi, FD_VRAM_LPT_Z
    mov rsi, FD_VRAM_Z_PHYS + 0x00800000
    mov edx, 64
    mov ecx, 64
    mov r8d, GF100_KIND_Z24S8
    call fd_fill_lpt_kind
    ; PDE[11] = FULL 4 KiB SPT (64 MiB @ 0x58000000 -> phys 0x20000000..0x23FFFFFF)
    ; CRITICAL GF108 HW LAW: 128 KiB LPT applies 4-way 1 KiB partition swizzle (bits [15:14]<->[13:10])
    ; even for kind=0, breaking linear EVO scanout! 4 KiB SPT is 100% unswizzled raw physical DDR3!
    mov rdi, FD_VRAM_DISP_SPT
    mov esi, GF100_PDE_PTSZ_FULL
    call fermi_pde_encode_spt
    mov rdx, rax
    lea rdi, [hal_ctx]
    mov rsi, FD_VRAM_PD + 11*8
    call pramin_wr64
    push rbx
    xor rbx, rbx
.disp_spt_lp:
    cmp rbx, 16384                           ; 16384 x 4 KiB = 64 MiB (0x20000000..0x23FFFFFF)
    jae .disp_spt_z
    mov rax, rbx
    shl rax, 12
    lea rdi, [0x20000000 + rax]
    mov esi, GF100_TARGET_VRAM
    mov edx, GF100_PTE_PRESENT
    call fermi_pte_encode
    mov rdx, rax
    lea rdi, [hal_ctx]
    lea rsi, [FD_VRAM_DISP_SPT + rbx*8]
    call pramin_wr64
    inc rbx
    jmp .disp_spt_lp
.disp_spt_z:
    xor rbx, rbx
.disp_z_lp:
    cmp rbx, 32                              ; zero upper 128 KiB (0x5C000000..0x5FFFFFFF unmapped!)
    jae .disp_spt_done
    mov rax, rbx
    shl rax, 12
    lea rdi, [hal_ctx]
    lea rsi, [FD_VRAM_DISP_SPT + 0x20000 + rax]
    call pramin_zero_4k
    inc rbx
    jmp .disp_z_lp
.disp_spt_done:
    pop rbx
    ; Map 1 MiB FD_VRAM_GTT_SPT into BAR1+0x200000 (SPT[0x200..0x2FF]) -> 0 PRAMIN race!
    push rbx
    xor rbx, rbx
.b1_gtt_lp:
    cmp rbx, 256
    jae .b1_gtt_done
    mov rax, rbx
    shl rax, 12
    lea rdi, [FD_VRAM_GTT_SPT + rax]
    mov esi, GF100_TARGET_VRAM
    mov edx, GF100_PTE_PRESENT
    call fermi_pte_encode
    mov rdx, rax
    lea rdi, [hal_ctx]
    lea rsi, [FD_VRAM_B1_SPT + (0x200 + rbx)*8]
    call pramin_wr64
    inc rbx
    jmp .b1_gtt_lp
.b1_gtt_done:
    pop rbx
    ret
