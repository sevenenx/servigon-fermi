; =============================================================================
; fermi_regs.inc - Verified GF100/GF108 (Fermi, sm_21) MMIO, MMU & Pushbuffer
; Authoritative sources: envytools + Mesa nvc0_compute.c
; =============================================================================

; --- BAR0 MMIO Register Offsets (GF100..GF119 / NVS 5400M GF108M) ---
NV_BAR0_PROBE_SIZE       = 0x00500000        ; 5 MiB covers PMC..PGRAPH FECS
NV_BAR0_FULL_SIZE        = 0x01000000        ; 16 MiB full BAR0 (incl PRAMIN)
NV_PMC_BOOT_0            = 0x00000000        ; [28:20]=chipset, [7:0]=rev
NV_PMC_INTR_HOST         = 0x00000100        ; Host IRQ status bitmask
NV_PMC_INTR_EN_HOST      = 0x00000140        ; Host IRQ enable (bit0=HW)
NV_PMC_ENABLE            = 0x00000200        ; Engine reset/enable mask
NV_PBUS_BAR0_WINDOW      = 0x00001700        ; [23:0]=vram_addr>>16, [25:24]=tgt
NV_PBUS_BAR1_BLOCK       = 0x00001704        ; BAR1 VM instance block
NV_PBUS_BAR3_BLOCK       = 0x00001714        ; BAR3 VM instance block
NV_PTIMER_TIME_0         = 0x00009400        ; 64-bit ns timer low 32 bits
NV_PTIMER_TIME_1         = 0x00009410        ; 64-bit ns timer high 32 bits
NV_PTHERM_TEMP           = 0x00020400        ; I2C_SLAVE.TEMP_HIGH [8:0] C
NV_PTOP_NUM_GPCS         = 0x00022430        ; Hardware GPC count
NV_PTOP_NUM_TPCS         = 0x00022434        ; Hardware TPC/SM count
NV_PTOP_NUM_FBPS         = 0x00022438        ; Hardware FBP memory partition count
NV_PCOPY0_BASE           = 0x00104000        ; Copy engine 0 MMIO base
NV_PCOPY1_BASE           = 0x00105000        ; Copy engine 1 MMIO base
NV_PBFB_MEM_AMOUNT       = 0x0010F20C        ; VRAM per FBP in MiB (shr=20)
NV_GPCPLL_CFG            = 0x00137000        ; Core/Shader PLL config
NV_GPCPLL_COEFF          = 0x00137004        ; [7:0]=M, [15:8]=N, [21:16]=P
NV_FECS_MAILBOX0         = 0x00409040        ; PGRAPH FECS mailbox0
NV_FECS_CPUCTL           = 0x00409100        ; PGRAPH FECS Falcon CPUCTL
NV_PRAMIN_BASE           = 0x00700000        ; 1 MiB sliding VRAM window
NV_PRAMIN_SIZE           = 0x00100000

; --- Chipset IDs (NV_PMC_BOOT_0 bits 28:20) ---
NV_CHIP_GF100            = 0x0C0
NV_CHIP_GF108            = 0x0C1             ; NVS 5400M / GT 540M (sm_21)

; --- Channel Control Area (NV_USERD) ---
NV_USERD_DMA_PUT         = 0x0040
NV_USERD_DMA_GET         = 0x0044
NV_USERD_REF             = 0x0048
NV_USERD_IB_GET          = 0x0088
NV_USERD_IB_PUT          = 0x008C

; --- GF100 Object Classes & Subchannels ---
NV_CLASS_GF100_M2MF      = 0x9039            ; Inline / Linear DMA copy
NV_CLASS_GF100_PCOPY0    = 0x90B5            ; Async Copy Engine 0
NV_CLASS_FERMI_COMPUTE_A = 0x90C0            ; Fermi Compute Engine (sm_20/21)
NV_SUBCH_COMPUTE         = 0
NV_SUBCH_M2MF            = 2
NV_SUBCH_PCOPY0          = 4

; --- GF100 Pushbuffer Header Modes (bits 31:29) ---
NV_PB_MODE_INC           = 1                 ; Increasing methods
NV_PB_MODE_NONINC        = 3                 ; Non-increasing methods
NV_PB_MODE_INLINE        = 4                 ; Single inline 13-bit payload
NV_PB_MODE_INCONCE       = 5                 ; Increase once, then non-inc

; --- GPFIFO IB Entry Word1 Flags ---
NV_GPFIFO_NOT_MAIN       = (1 shl 9)
NV_GPFIFO_NO_PREFETCH    = (1 shl 31)

; --- Common Subchannel Method ---
NV_MTHD_SET_OBJECT       = 0x0000

; --- Class 0x9039 (GF100_M2MF) Methods ---
NV9039_OFFSET_OUT_HIGH   = 0x0238
NV9039_OFFSET_OUT_LOW    = 0x023C
NV9039_EXEC              = 0x0300
NV9039_DATA              = 0x0304
NV9039_OFFSET_IN_HIGH    = 0x030C
NV9039_OFFSET_IN_LOW     = 0x0310
NV9039_PITCH_IN          = 0x0314
NV9039_PITCH_OUT         = 0x0318
NV9039_LINE_LENGTH_IN    = 0x031C
NV9039_LINE_COUNT        = 0x0320
NV9039_QUERY_ADDR_HIGH   = 0x032C
NV9039_QUERY_ADDR_LOW    = 0x0330
NV9039_QUERY_SEQUENCE    = 0x0334
NV9039_EXEC_PUSH         = (1 shl 0)
NV9039_EXEC_LINEAR_IN    = (1 shl 4)
NV9039_EXEC_LINEAR_OUT   = (1 shl 8)
NV9039_EXEC_QUERY_YES    = (2 shl 12)
NV9039_EXEC_QUERY_SHORT  = (1 shl 20)

; --- Class 0x90C0 (FERMI_COMPUTE_A) Methods ---
NV90C0_LOCAL_POS_ALLOC   = 0x0204
NV90C0_LOCAL_NEG_ALLOC   = 0x0208
NV90C0_WARP_CSTACK_SIZE  = 0x020C
NV90C0_SHARED_BASE       = 0x0214
NV90C0_MEM_BARRIER       = 0x021C
NV90C0_GRIDDIM_YX        = 0x0238
NV90C0_GRIDDIM_Z         = 0x023C
NV90C0_SHARED_SIZE       = 0x024C
NV90C0_THREADS_ALLOC     = 0x0250
NV90C0_BARRIER_ALLOC     = 0x0254
NV90C0_COMPUTE_BEGIN     = 0x029C
NV90C0_UNK02A0           = 0x02A0
NV90C0_CP_GPR_ALLOC      = 0x02C0
NV90C0_UNK02C4           = 0x02C4
NV90C0_GLOBAL_BASE       = 0x02C8
NV90C0_CACHE_SPLIT       = 0x0308            ; 1=16K_S/48K_L1, 3=48K_S/16K_L1
NV90C0_UNK0360           = 0x0360
NV90C0_LAUNCH            = 0x0368
NV90C0_UNK036C           = 0x036C
NV90C0_BLOCKDIM_YX       = 0x03AC
NV90C0_BLOCKDIM_Z        = 0x03B0
NV90C0_CP_START_ID       = 0x03B4
NV90C0_MP_LIMIT          = 0x0758
NV90C0_LOCAL_BASE        = 0x077C
NV90C0_GRIDID            = 0x0780
NV90C0_TEMP_ADDR_HIGH    = 0x0790
NV90C0_TEMP_ADDR_LOW     = 0x0794
NV90C0_TEMP_SIZE_HIGH    = 0x0798
NV90C0_TEMP_SIZE_LOW     = 0x079C
NV90C0_WARP_TEMP_ALLOC   = 0x07A0
NV90C0_COMPUTE_END       = 0x0A04
NV90C0_UNK0A08           = 0x0A08
NV90C0_CALL_LIMIT_LOG    = 0x0D64
NV90C0_CODE_ADDR_HIGH    = 0x1608
NV90C0_CODE_ADDR_LOW     = 0x160C
NV90C0_CB_BIND           = 0x1694            ; [12:8]=index, [0]=valid
NV90C0_FLUSH             = 0x1698            ; bit0=CODE,4=GLOBAL,8=UNK8,12=CB
NV90C0_QUERY_ADDR_HIGH   = 0x1B00
NV90C0_QUERY_ADDR_LOW    = 0x1B04
NV90C0_QUERY_SEQUENCE    = 0x1B08
NV90C0_QUERY_GET         = 0x1B0C            ; [1:0]=MODE, bit20=INTR, bit28=SHORT
NV90C0_CB_SIZE           = 0x2380
NV90C0_CB_ADDR_HIGH      = 0x2384
NV90C0_CB_ADDR_LOW       = 0x2388
NV90C0_CB_POS            = 0x238C
NV90C0_CB_DATA           = 0x2390

NV90C0_FLUSH_ALL         = 0x1111            ; CODE | GLOBAL | UNK8 | CB
NV90C0_LAUNCH_ARG        = 0x00001000
NV90C0_QUERY_WRITE_SHORT = 0x10000000        ; MODE=WRITE(0) | SHORT(bit28)

; --- GF100 40-bit GPU-MMU (2-level PDE/PTE, 128 MiB/PDE, 4 KiB SPT) ---
GF100_PDE_LPT_PRESENT    = (1 shl 0)
GF100_PDE_PTSZ_FULL      = (0 shl 2)
GF100_PDE_PTSZ_64M       = (1 shl 2)
GF100_PDE_PTSZ_32M       = (2 shl 2)
GF100_PDE_PTSZ_16M       = (3 shl 2)
GF100_PDE_SPT_PRESENT    = (1 shl 32)
GF100_PTE_PRESENT        = (1 shl 0)
GF100_PTE_SUPERVISOR     = (1 shl 1)
GF100_PTE_READ_ONLY      = (1 shl 2)
GF100_PTE_ENCRYPTED      = (1 shl 3)
GF100_TARGET_VRAM        = 0
GF100_TARGET_SYS_SNOOP   = 2
GF100_TARGET_SYS_NOSNOOP = 3
GF100_STORAGE_PITCH      = 0x00
