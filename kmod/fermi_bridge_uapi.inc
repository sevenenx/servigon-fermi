; =============================================================================
; fermi_bridge_uapi.inc - UAPI & Ring-0 Engine Struct Offsets for v6.0
; =============================================================================

; struct fermi_vram_slot (24 bytes, 256 slots = 6 KiB kmalloc)
VSLOT_VA       = 0
VSLOT_SIZE     = 8
VSLOT_OWNER    = 16             ; struct fermi_file_ctx * (0 = free)
SZ_VRAM_SLOT   = 24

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

; struct fermi_pramin_op (24 bytes)
UPRAM_ADDR        = 0
UPRAM_VAL64       = 8
UPRAM_OP          = 16
UPRAM_FLAGS       = 20
SZ_UAPI_PRAMIN    = 24

; struct fermi_pm_ctl (24 bytes, v6.0)
UPM_CMD           = 0
UPM_ARG           = 4
UPM_MHZ           = 8
UPM_THERM         = 12
UPM_MODE          = 16
UPM_THROTTLE      = 20
SZ_UAPI_PM_CTL    = 24

; struct fermi_submit_req (56 bytes, v6.0)
USUB_PB_PTR       = 0
USUB_PB_DWORDS    = 8
USUB_FLAGS        = 12
USUB_WAIT_MS      = 16
USUB_STATUS       = 20
USUB_FENCE_SEQ    = 24
USUB_GPU_NS       = 32
USUB_AUX_VA       = 40
USUB_AUX_LEN      = 48
SZ_UAPI_SUBMIT    = 56

; struct fermi_userptr_dma (40 bytes, v6.0)
UUPTR_PTR         = 0
UUPTR_VRAM_VA     = 8
UUPTR_SIZE        = 16
UUPTR_DIR         = 24
UUPTR_FLAGS       = 28
UUPTR_GPU_NS      = 32
SZ_UAPI_USERPTR   = 40

; struct fermi_fence_wait (24 bytes, v6.0)
UFENCE_SEQ        = 0
UFENCE_TMO_MS     = 8
UFENCE_STATUS     = 12
UFENCE_COMP_SEQ   = 16
SZ_UAPI_FENCE     = 24

; struct fermi_vram_alloc (32 bytes, v6.0)
UVALLOC_SIZE      = 0
UVALLOC_ALIGN     = 8
UVALLOC_FLAGS     = 16
UVALLOC_GPU_VA    = 24
SZ_UAPI_VALLOC    = 32

; struct fermi_vram_free (16 bytes, v6.0)
UVFREE_GPU_VA     = 0
SZ_UAPI_VFREE     = 16

; struct fermi_gpu_stat (96 bytes, v6.0)
USTAT_ABI_VER     = 0
USTAT_MHZ         = 4
USTAT_THERM       = 8
USTAT_PM_MODE     = 12
USTAT_CLIENTS     = 16
USTAT_RESETS      = 20
USTAT_CAPS        = 24
USTAT_IRQ_NUM     = 28
USTAT_VRAM_USED   = 32
USTAT_VRAM_TOTAL  = 40
USTAT_GTT_USED    = 48
USTAT_GTT_TOTAL   = 56
USTAT_LAUNCHES    = 64
USTAT_DMAS        = 72
USTAT_GPU_NS      = 80
USTAT_IRQ_CNT     = 88
SZ_UAPI_GPU_STAT  = 96

; struct fermi_telem_v1 (88 bytes, v6.1)
UTEL_SIZE         = 0
UTEL_ABI_VER      = 4
UTEL_THERM        = 8
UTEL_MHZ          = 12
UTEL_PM_STATE     = 16
UTEL_CLIENTS      = 20
UTEL_THERM_CAP    = 24
UTEL_RESETS       = 28
UTEL_THROTTLES    = 32
UTEL_BOOST_REFS   = 36
UTEL_LAUNCHES     = 40
UTEL_GPU_BUSY_NS  = 48
UTEL_DMA_BYTES    = 56
UTEL_VRAM_USED    = 64
UTEL_VRAM_TOTAL   = 72
UTEL_VBL_CNT      = 80
SZ_UAPI_TELEM_V1  = 88