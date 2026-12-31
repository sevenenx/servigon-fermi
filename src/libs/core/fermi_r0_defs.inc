; =============================================================================
; fermi_r0_defs.inc - Ring-0 Direct Engine IOCTL & Capability Constants (v6.0)
; =============================================================================
FIPC_ABI_V60           = 0x0600
FIPC_ABI_V61           = 0x00060100
FIPC_ABI_V62           = 0x00060200
R0_IOC_INFO            = 0x80584601
R0_IOC_PM_CTL          = 0xC0184609
R0_IOC_SUBMIT          = 0xC038460A
R0_IOC_USERPTR_DMA     = 0xC028460B
R0_IOC_FENCE_WAIT      = 0xC018460C
R0_IOC_VRAM_ALLOC      = 0xC020460D
R0_IOC_VRAM_FREE       = 0x4010460E
R0_IOC_GPU_STAT        = 0x8060460F
R0_IOC_TELEM_V1        = 0x80584610
R0_DRM_PM_CTL          = 0xC0186440
R0_DRM_SUBMIT          = 0xC0386441
R0_DRM_USERPTR_DMA     = 0xC0286442
R0_DRM_FENCE_WAIT      = 0xC0186443
R0_DRM_VRAM_ALLOC      = 0xC0206444
R0_DRM_VRAM_FREE       = 0x40106445
R0_DRM_GPU_STAT        = 0x80606446
R0_DRM_TELEM_V1        = 0x80586447
R0_CAP_RING0_ENGINE    = 0x20