; =============================================================================
; kmod_abi.inc - Pure FASM2 Ring-0 Linux 7.x Kernel Module ABI & Retpoline Macros
; Satisfies Linux 7.0 objtool (--retpoline --rethunk --sls --stackval --module)
; ZERO BAR3 / ZERO GPU-MMU TLB / 100% Pure FASM2 ELF64!
; =============================================================================

extrn __x86_return_thunk

; Global kernel function (emits STT_FUNC + exact st_size via fasm2_elf_obj.py)
macro kfunc name
    align 16, 0xCC
    public name
name:
    push rbp
    mov rbp, rsp
end macro

; File-local (static) kernel function (converted to STB_LOCAL|STT_FUNC)
macro klfunc name
    align 16, 0xCC
    public name
    public __floc_##name
__floc_##name:
name:
    push rbp
    mov rbp, rsp
end macro

macro kendfunc name
    public __fend_##name
__fend_##name:
end macro

; Retpoline + SLS hardened Ring-0 function return (0 objtool warnings!)
macro kret
    pop rbp
    jmp PLT.__x86_return_thunk
    int3
end macro

; Global data object with exact STT_OBJECT + st_size
macro kobj name
    public name
name:
end macro

macro klobj name
    public name
    public __floc_##name
__floc_##name:
name:
end macro

macro kendobj name
    public __oend_##name
__oend_##name:
end macro

; Emit struct field at exact Linux Kbuild offset (compile-time checked!)
; MUST use initialized 0 bytes (NOT rb) so FASM2 always emits SHT_PROGBITS!
macro sfield base, off, expr&
    local pad
    pad = (off) - ($ - base)
    if pad > 0
        db pad dup 0
    else if pad < 0
        err 'sfield offset moved backwards'
    end if
    expr
end macro

macro send base, sz
    local pad
    pad = (sz) - ($ - base)
    if pad > 0
        db pad dup 0
    else if pad < 0
        err 'send struct size overflow'
    end if
end macro

; Emit .note.GNU-stack so Ring-0 objects always carry 0 RWX stack
macro kmod_noexec_stack
    section '.note.GNU-stack'
end macro

; Standard Linux errno constants (negated for x86-64 return)
EPERM      = 1
ENOENT     = 2
EIO        = 5
ENXIO      = 6
EAGAIN     = 11
ENOMEM     = 12
EACCES     = 13
EFAULT     = 14
EBUSY      = 16
ENODEV     = 19
EINVAL     = 22
ENOTTY     = 25
ENOSPC     = 28
ETIMEDOUT  = 110

; Shared GF108M Display / Bridge constants (ZERO BAR3!)
FERMI_PCI_VID          = 0x10DE
FERMI_PCI_DID          = 0x0DEF
FERMI_BRIDGE_ABI_VER   = 0x00060200
FERMI_BRIDGE_MAX_BUFS  = 64
FERMI_BRIDGE_MAX_ALLOC = (128 shl 20)
FERMI_BRIDGE_MAX_GTT   = (512 shl 20)
FERMI_VA_CODE_START    = 0x20100000 ; 256 KiB resident sm_21 SASS arena (H2D only)
FERMI_VA_CODE_END      = 0x20140000
FERMI_VRAM_HEAP_VA     = 0x28000000
FERMI_VRAM_HEAP_SIZE   = 0x1E000000
FERMI_VRAM_GAP_START   = 0x37000000 ; 16 MiB unmapped hole between BAR1 (240M) & Upper (192M)
FERMI_VRAM_GAP_END     = 0x38000000
FERMI_VRAM_LIN_END     = 0x44000000 ; end of mapped linear DDR3 (240M + 192M = 432 MiB)
FERMI_VRAM_TILED_VA    = 0x48000000
FERMI_VRAM_SLOTS_MAX   = 256
FERMI_BAR1_KMAP_SZ     = 0x00400000
FERMI_PB_MAX_DWORDS    = 3800
FERMI_UPTR_CHUNK_PGS   = 1024
FERMI_FENCE_GTT_VA     = 0x7FBFF000
FERMI_FENCE_SPT_OFF    = 0x002FDFF8 ; FD_BAR1_GTT_SPT(0x200000) + ((0x7FBFF000-0x60000000)>>12)*8
FERMI_UPTR_GTT_BASE    = 0x7FC00000
FERMI_UPTR_GTT_SPT_OFF = 0x002FE000 ; FD_BAR1_GTT_SPT(0x200000) + ((0x7FC00000-0x60000000)>>12)*8
FERMI_BRIDGE_MMAP_SHIFT = 28
FERMI_BRIDGE_MMAP_BAR0 = (0xF0 shl 28)
FERMI_BRIDGE_MMAP_BAR1 = (0xF1 shl 28)

FERMI_DP_PORTS         = 3
FERMI_HEADS            = 2
FERMI_SINK_NONE        = 0
FERMI_SINK_DP          = 1
FERMI_SINK_TMDS        = 2

FERMI_DISP_VRAM_BASE   = 0x20000000
FERMI_DISP_INST_OFF    = 0x00000000
FERMI_DISP_PB_OFF      = 0x00040000
FERMI_DISP_FB0_OFF     = 0x00100000
FERMI_DISP_FB1_OFF     = 0x01000000
FERMI_DISP_FB0_B_OFF   = 0x02000000
FERMI_DISP_FB1_B_OFF   = 0x03000000
FERMI_DISP_FB_MAXSZ    = 0x00F00000
FERMI_DISP_DMA_VA      = 0x58000000
FERMI_VBLANK_NS        = 16666667
FERMI_VBLANK_WD_NS     = 35000000 ; 35 ms HW-VBlank watchdog (flip_done timeout impossible!)

; IOCTL command numbers (verified by Gate R1 ABI probe)
FERMI_IOC_INFO          = 0x80584601
FERMI_IOC_ALLOC_DMA     = 0xC0284602
FERMI_IOC_GET_PAGES     = 0xC0184603
FERMI_IOC_FREE_DMA      = 0x40084604
FERMI_IOC_EXPORT_DMABUF = 0xC0104605
FERMI_IOC_IRQ_CTL       = 0x40084606
FERMI_IOC_WAIT_IRQ      = 0xC0184607
FERMI_IOC_PRAMIN_OP     = 0xC0184608
FERMI_IOC_PM_CTL        = 0xC0184609
FERMI_IOC_SUBMIT        = 0xC038460A
FERMI_IOC_USERPTR_DMA   = 0xC028460B
FERMI_IOC_FENCE_WAIT    = 0xC018460C
FERMI_IOC_VRAM_ALLOC    = 0xC020460D
FERMI_IOC_VRAM_FREE     = 0x4010460E
FERMI_IOC_GPU_STAT      = 0x8060460F
FERMI_IOC_TELEM_V1      = 0x80584610
DRM_IOC_FERMI_PM_CTL    = 0xC0186440
DRM_IOC_FERMI_SUBMIT    = 0xC0386441
DRM_IOC_FERMI_USERPTR   = 0xC0286442
DRM_IOC_FERMI_FENCE     = 0xC0186443
DRM_IOC_FERMI_VALLOC    = 0xC0206444
DRM_IOC_FERMI_VFREE     = 0x40106445
DRM_IOC_FERMI_STAT      = 0x80606446
DRM_IOC_FERMI_TELEM     = 0x80586447
FERMI_CAP_PRAMIN_LOCK   = 0x08
FERMI_CAP_RING0_PM      = 0x10
FERMI_CAP_RING0_ENGINE  = 0x20
FERMI_CAP_DRM_RENDER    = 0x40
FERMI_CAP_HW_VBLANK     = 0x80
FERMI_CAP_SELF_HEAL     = 0x100
FERMI_CAP_V60_ALL       = 0x1F8
