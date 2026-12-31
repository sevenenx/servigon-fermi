; =============================================================================
; fermi_bridge_defs.inc - Internal Struct Layouts for Pure FASM2 Ring-0 v6.0
; Automatically adapts to Linux 7.x struct sizes via kmod_offsets.inc!
; ZERO BAR3 / ZERO GPU-MMU TLB / Full Ring-0 Engine!
; =============================================================================

; --- struct fermi_dp_port (168 bytes) ---
DP_PORT_IDX   = 0
DP_SOR_IDX    = 1
DP_AUX_CH     = 2
DP_HPD_GPIO   = 3
DP_I2C_REG    = 4
DP_SINK_TYPE  = 8
DP_EDID_VALID = 12
DP_DPCD       = 16
DP_EDID       = 32
DP_LANES      = 160
DP_BW         = 161
DP_EF         = 162
DP_TRAINED    = 164
SZ_DP_PORT    = 168

; --- struct fermi_evo_mode (56 bytes) ---
EM_HACTIVE    = 0
EM_VACTIVE    = 4
EM_HSYNC_END  = 8
EM_HBLK_END   = 12
EM_HBLK_START = 16
EM_HTOTAL     = 20
EM_VSYNC_END  = 24
EM_VBLK_END   = 28
EM_VBLK_START = 32
EM_VTOTAL     = 36
EM_BLANKUS    = 40
EM_PCLK_KHZ   = 44
EM_NHSYNC     = 48
EM_NVSYNC     = 49
SZ_EVO_MODE   = 56

; --- struct fermi_dma_buf (48 bytes) ---
DBUF_REF      = 0
DBUF_FDEV     = 8
DBUF_PAGES    = 16
DBUF_DMAS     = 24
DBUF_NPAGES   = 32
DBUF_HANDLE   = 36
DBUF_SIZE     = 40
SZ_DMA_BUF    = 48

; --- struct fermi_file_ctx ---
FCTX_FDEV     = 0
FCTX_LOCK     = 8
FCTX_BUFS     = ((FCTX_LOCK + SZ_MUTEX + 7) and (not 7))
FCTX_ARMED    = FCTX_BUFS + (FERMI_BRIDGE_MAX_BUFS * 8)
FCTX_SEEN_IRQ = FCTX_ARMED + 8
FCTX_BOOSTED  = FCTX_SEEN_IRQ + 8
SZ_FILE_CTX   = FCTX_BOOSTED + 8

; --- struct fermi_dev (v6.0 Full Ring-0 Engine) ---
; Strict lock order: PFIFO_LOCK(1) -> PM_LOCK(2) -> DISP_LOCK(3) -> GTT_LOCK(4)
FDEV_PDEV         = 0
FDEV_BAR0         = 8
FDEV_VRAM_RDY     = 16
FDEV_EVO_RDY      = 20
FDEV_EVO_PUT      = 24
FDEV_HEAD_PITCH   = 28
FDEV_FB_SHADOW    = 40
FDEV_SH_PITCH     = 56
FDEV_SH_H         = 64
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
FDEV_KMS          = ((FDEV_KMS_ACTIVE + 7) and (not 7))
; --- v6.0 Full Ring-0 fields ---
FDEV_BAR1         = FDEV_KMS + 8
FDEV_PFIFO_LOCK   = FDEV_BAR1 + 8
FDEV_PM_LOCK      = ((FDEV_PFIFO_LOCK + SZ_MUTEX + 7) and (not 7))
FDEV_PB_BUF       = ((FDEV_PM_LOCK + SZ_MUTEX + 7) and (not 7))
FDEV_UPTR_PAGES   = FDEV_PB_BUF + 8
FDEV_UPTR_DMAS    = FDEV_UPTR_PAGES + 8
FDEV_VRAM_SLOTS   = FDEV_UPTR_DMAS + 8
FDEV_VRAM_USED    = FDEV_VRAM_SLOTS + 8
FDEV_FENCE_SEQ    = FDEV_VRAM_USED + 8
FDEV_COMP_SEQ     = FDEV_FENCE_SEQ + 8
FDEV_LAUNCHES     = FDEV_COMP_SEQ + 8
FDEV_DMAS         = FDEV_LAUNCHES + 8
FDEV_GPU_NS       = FDEV_DMAS + 8
FDEV_ENG_READY    = FDEV_GPU_NS + 8
FDEV_IB_PUT       = FDEV_ENG_READY + 4
FDEV_PM_MODE      = FDEV_IB_PUT + 4
FDEV_PM_MHZ       = FDEV_PM_MODE + 4
FDEV_THROTTLE_CNT = FDEV_PM_MHZ + 4
FDEV_RESET_CNT    = FDEV_THROTTLE_CNT + 4
FDEV_CLIENTS      = FDEV_RESET_CNT + 4
FDEV_PB_SLOT      = FDEV_CLIENTS + 4
FDEV_FENCE_CPU    = FDEV_PB_SLOT + 4
FDEV_FENCE_DMA    = FDEV_FENCE_CPU + 8
FDEV_PM_WORK      = ((FDEV_FENCE_DMA + 15) and (not 7))
FDEV_PM_LAST_SEQ  = ((FDEV_PM_WORK + SZ_DELAYED_WORK + 7) and (not 7))
FDEV_PM_IDLE_SEC  = FDEV_PM_LAST_SEQ + 8
FDEV_PM_ACTIVE    = FDEV_PM_IDLE_SEC + 4
FDEV_PM_THROTTLED = FDEV_PM_ACTIVE + 4
; --- v6.1 fields (appended after v6.0 locks so PFIFO/PM offsets stay invariant!) ---
FDEV_THERM_CAP    = FDEV_PM_THROTTLED + 4
FDEV_BOOST_REFS   = FDEV_THERM_CAP + 4
FDEV_VBL_MASK     = FDEV_BOOST_REFS + 4
FDEV_MODESET_BUSY = FDEV_VBL_MASK + 4
FDEV_DMA_BYTES    = ((FDEV_MODESET_BUSY + 11) and (not 7))
FDEV_VBL_CNT      = FDEV_DMA_BYTES + 8
FDEV_DISP_DMA_OK  = FDEV_VBL_CNT + 8
FDEV_FB_BACK      = FDEV_DISP_DMA_OK + 4        ; 2 x u32 back-buffer index (0=A, 1=B)
FDEV_FB_PDIRTY    = FDEV_FB_BACK + 8            ; 2 x 256B prev-frame dirty-row bitmap
FDEV_COMPUTE_OWNER = ((FDEV_FB_PDIRTY + 512 + 7) and (not 7)) ; exclusive Ring-0 Ch0 compute ctx
FDEV_CH0_BIND     = FDEV_COMPUTE_OWNER + 8    ; u32: cold-boot NV_PFIFO_CH_BASE (0x003000) snapshot
FDEV_PTE_HEAL_CNT = FDEV_CH0_BIND + 4         ; u32: self-healed fence-PTE / Ch0 mismatches
SZ_FERMI_DEV      = FDEV_PTE_HEAL_CNT + 4

; --- struct fermi_head_ctx ---
HEAD_CRTC         = 0
HEAD_PLANE        = ((HEAD_CRTC + SZ_DRM_CRTC + 7) and (not 7))
HEAD_VBL_TIMER    = ((HEAD_PLANE + SZ_DRM_PLANE + 7) and (not 7))
HEAD_VBL_ON       = ((HEAD_VBL_TIMER + SZ_HRTIMER + 7) and (not 7))
HEAD_ID           = HEAD_VBL_ON + 4
HEAD_ACT_SOR      = HEAD_VBL_ON + 5
HEAD_HW_VBL_SEEN  = HEAD_VBL_ON + 6 ; u8: set to 1 by fermi_bridge_isr on every real HW VBlank
HEAD_HW_VBL_MODE  = HEAD_VBL_ON + 7 ; u8: 1=HW VBlank + 35ms watchdog, 0=pure 16.67ms hrtimer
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

include 'fermi_bridge_uapi.inc'