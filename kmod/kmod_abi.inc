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
FERMI_BRIDGE_ABI_VER   = 0x00030000
FERMI_BRIDGE_MAX_BUFS  = 64
FERMI_BRIDGE_MAX_ALLOC = (128 shl 20)
FERMI_BRIDGE_MAX_GTT   = (512 shl 20)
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
FERMI_DISP_FB_MAXSZ    = 0x00F00000
FERMI_VBLANK_NS        = 16666667

; IOCTL command numbers (verified by Gate R1 ABI probe)
FERMI_IOC_INFO          = 0x80584601
FERMI_IOC_ALLOC_DMA     = 0xC0284602
FERMI_IOC_GET_PAGES     = 0xC0184603
FERMI_IOC_FREE_DMA      = 0x40084604
FERMI_IOC_EXPORT_DMABUF = 0xC0104605
FERMI_IOC_IRQ_CTL       = 0x40084606
FERMI_IOC_WAIT_IRQ      = 0xC0184607
