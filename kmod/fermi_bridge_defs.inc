; =============================================================================
; fermi_bridge_defs.inc - Internal & UAPI Struct Layouts for Pure FASM2 Ring-0
; Automatically adapts to Linux 7.x struct sizes via kmod_offsets.inc!
; ZERO BAR3 / ZERO GPU-MMU TLB.
; =============================================================================

; Align helper expression: ((x) + 7) and (not 7)
; --- struct fermi_dp_port (168 bytes, 8-byte aligned) ---
DP_PORT_IDX   = 0      ; u8
DP_SOR_IDX    = 1      ; u8
DP_AUX_CH     = 2      ; u8
DP_HPD_GPIO   = 3      ; u8
DP_I2C_REG    = 4      ; u32
DP_SINK_TYPE  = 8      ; s32
DP_EDID_VALID = 12     ; s32
DP_DPCD       = 16     ; u8[16]
DP_EDID       = 32     ; u8[128]
DP_LANES      = 160    ; u8
DP_BW         = 161    ; u8
DP_EF         = 162    ; u8
DP_TRAINED    = 164    ; s32
SZ_DP_PORT    = 168

; --- struct fermi_evo_mode (56 bytes) ---
EM_HACTIVE    = 0      ; u32
EM_VACTIVE    = 4      ; u32
EM_HSYNC_END  = 8      ; u32
EM_HBLK_END   = 12     ; u32
EM_HBLK_START = 16     ; u32
EM_HTOTAL     = 20     ; u32
EM_VSYNC_END  = 24     ; u32
EM_VBLK_END   = 28     ; u32
EM_VBLK_START = 32     ; u32
EM_VTOTAL     = 36     ; u32
EM_BLANKUS    = 40     ; u32
EM_PCLK_KHZ   = 44     ; u32
EM_NHSYNC     = 48     ; u8
EM_NVSYNC     = 49     ; u8
SZ_EVO_MODE   = 56

; --- struct fermi_dma_buf (48 bytes) ---
DBUF_REF      = 0      ; refcount_t (4 bytes)
DBUF_FDEV     = 8      ; struct fermi_dev *
DBUF_PAGES    = 16     ; struct page **
DBUF_DMAS     = 24     ; dma_addr_t *
DBUF_NPAGES   = 32     ; u32
DBUF_HANDLE   = 36     ; u32
DBUF_SIZE     = 40     ; u64
SZ_DMA_BUF    = 48

; --- struct fermi_file_ctx ---
FCTX_FDEV     = 0
FCTX_LOCK     = 8
FCTX_BUFS     = ((FCTX_LOCK + SZ_MUTEX + 7) and (not 7))
FCTX_ARMED    = FCTX_BUFS + (FERMI_BRIDGE_MAX_BUFS * 8)
FCTX_SEEN_IRQ = FCTX_ARMED + 8
SZ_FILE_CTX   = FCTX_SEEN_IRQ + 8

; --- struct fermi_dev ---
FDEV_PDEV         = 0
FDEV_BAR0         = 8
FDEV_VRAM_RDY     = 16
FDEV_EVO_RDY      = 20
FDEV_EVO_PUT      = 24
FDEV_HEAD_PITCH   = 28     ; u32[2]
FDEV_FB_SHADOW    = 40     ; u8*[2]
FDEV_SH_PITCH     = 56     ; u32[2]
FDEV_SH_H         = 64     ; u32[2]
FDEV_DISP_LOCK    = 72
FDEV_DEVT         = ((FDEV_DISP_LOCK + SZ_MUTEX + 7) and (not 7))
FDEV_CDEV         = FDEV_DEVT + 8
FDEV_CLS          = ((FDEV_CDEV + SZ_CDEV + 7) and (not 7))
FDEV_DEVNODE      = FDEV_CLS + 8
FDEV_MSI_EN       = FDEV_DEVNODE + 8
FDEV_IRQ_NUM      = FDEV_MSI_EN + 4
FDEV_IRQ_ARMED    = FDEV_IRQ_NUM + 4
FDEV_SPURIOUS     = FDEV_IRQ_ARMED + 4
FDEV_IRQ_CNT      = FDEV_SPURIOUS + 8
FDEV_LAST_INTR    = FDEV_IRQ_CNT + 8
FDEV_IRQ_MODE     = FDEV_LAST_INTR + 4
FDEV_IRQ_WQ       = FDEV_IRQ_MODE + 8
FDEV_GTT_LOCK     = ((FDEV_IRQ_WQ + SZ_WAIT_QUEUE_HEAD + 7) and (not 7))
FDEV_GTT_USED     = ((FDEV_GTT_LOCK + SZ_MUTEX + 7) and (not 7))
FDEV_ACT_BUFS     = FDEV_GTT_USED + 8
FDEV_KMS_ACTIVE   = FDEV_ACT_BUFS + 4
FDEV_KMS          = FDEV_KMS_ACTIVE + 8
SZ_FERMI_DEV      = FDEV_KMS + 8

; --- struct fermi_head_ctx ---
HEAD_CRTC         = 0
HEAD_PLANE        = ((HEAD_CRTC + SZ_DRM_CRTC + 7) and (not 7))
HEAD_VBL_TIMER    = ((HEAD_PLANE + SZ_DRM_PLANE + 7) and (not 7))
HEAD_VBL_ON       = ((HEAD_VBL_TIMER + SZ_HRTIMER + 7) and (not 7))
HEAD_ID           = HEAD_VBL_ON + 4
HEAD_ACT_SOR      = HEAD_VBL_ON + 5
HEAD_KMS          = HEAD_VBL_ON + 8
SZ_HEAD_CTX       = HEAD_KMS + 8

; --- struct fermi_conn_ctx ---
CONN_DRM          = 0
CONN_ENC          = ((CONN_DRM + SZ_DRM_CONN + 7) and (not 7))
CONN_PORT         = ((CONN_ENC + SZ_DRM_ENC + 7) and (not 7))
CONN_KMS          = CONN_PORT + SZ_DP_PORT
SZ_CONN_CTX       = CONN_KMS + 8

; --- struct fermi_kms (drm MUST be at offset 0 for __devm_drm_dev_alloc) ---
KMS_DRM           = 0
KMS_FDEV          = ((KMS_DRM + SZ_DRM_DEVICE + 7) and (not 7))
KMS_HEADS         = KMS_FDEV + 8
KMS_CONNS         = KMS_HEADS + (FERMI_HEADS * SZ_HEAD_CTX)
KMS_HPD_WORK      = KMS_CONNS + (FERMI_DP_PORTS * SZ_CONN_CTX)
KMS_LAST_HPD      = ((KMS_HPD_WORK + SZ_DELAYED_WORK + 7) and (not 7))
KMS_HPD_ACTIVE    = KMS_LAST_HPD + 4
SZ_FERMI_KMS      = ((KMS_HPD_ACTIVE + 15) and (not 7))

; --- UAPI Struct Offsets (verified by Gate R1 abi_probe) ---
; struct fermi_bridge_info (88 bytes)
UINFO_ABI_VER     = 0
UINFO_VENDOR      = 4
UINFO_DEVICE      = 6
UINFO_PCI_BUS     = 8
UINFO_PCI_DEVFN   = 12
UINFO_BAR0_PHYS   = 16
UINFO_BAR0_SIZE   = 24
UINFO_BAR1_PHYS   = 32
UINFO_BAR1_SIZE   = 40
UINFO_MSI_EN      = 48
UINFO_IRQ_NUM     = 52
UINFO_IRQ_CNT     = 56
UINFO_GTT_USED    = 64
UINFO_GTT_MAX     = 72
UINFO_ACT_BUFS    = 80
UINFO_PCIE_GEN    = 84
SZ_UAPI_INFO      = 88

; struct fermi_dma_alloc (40 bytes)
UALLOC_SIZE       = 0
UALLOC_FLAGS      = 8
UALLOC_HANDLE     = 12
UALLOC_NPAGES     = 16
UALLOC_MMAP_OFF   = 24
UALLOC_FIRST_DMA  = 32
SZ_UAPI_ALLOC     = 40

; struct fermi_dma_pages (24 bytes)
UPAGES_HANDLE     = 0
UPAGES_START      = 4
UPAGES_COUNT      = 8
UPAGES_USER_PTR   = 16
SZ_UAPI_PAGES     = 24

; struct fermi_dma_free (8 bytes)
UFREE_HANDLE      = 0
SZ_UAPI_FREE      = 8

; struct fermi_dma_export (16 bytes)
UEXP_HANDLE       = 0
UEXP_FLAGS        = 4
UEXP_FD           = 8
SZ_UAPI_EXPORT    = 16

; struct fermi_irq_ctl (8 bytes)
UICTL_ENABLE      = 0
UICTL_MASK        = 4
SZ_UAPI_IRQ_CTL   = 8

; struct fermi_irq_wait (24 bytes)
UIWAIT_MIN_SEQ    = 0
UIWAIT_TMO_MS     = 8
UIWAIT_LAST_INTR  = 12
UIWAIT_IRQ_CNT    = 16
SZ_UAPI_IRQ_WAIT  = 24
