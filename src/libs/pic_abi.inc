; =============================================================================
; pic_abi.inc - Pure FASM2 Ring-3 Shared Library (.so) & PIE Executable Macros
; 100% System V AMD64 ABI, 0 RWX, 0 AVX2, deterministic ELF64 PIC builds
; =============================================================================
include '.fermi_dist_dir.inc'

macro pfunc name
    align 16, 0x90
    public name
name:
    push rbp
    mov rbp, rsp
end macro

macro plfunc name
    align 16, 0x90
    public name
    public __floc_##name
__floc_##name:
name:
    push rbp
    mov rbp, rsp
end macro

macro pendfunc name
    public __fend_##name
__fend_##name:
end macro

macro pret
    pop rbp
    ret
end macro

macro pobj name
    public name
name:
end macro

macro plobj name
    public name
    public __floc_##name
__floc_##name:
name:
end macro

macro pendobj name
    public __oend_##name
__oend_##name:
end macro

macro pic_noexec_stack
    section '.note.GNU-stack'
end macro

; Shared fermi.h ABI struct offsets (LP64 Linux x86-64)
FERMI_TOTAL_VRAM = 0x1E000000

; fermi_stats_t (32 bytes)
ST_THERM         = 0
ST_MHZ           = 4
ST_DMAS          = 8
ST_LAUNCHES      = 16
ST_GPU_NS        = 24
SZ_FERMI_STATS   = 32

; fermi_mem_info_t (40 bytes)
MI_THERM         = 0
MI_MHZ           = 4
MI_CLIENTS       = 8
MI_PMAUTO        = 12
MI_BOOST         = 16
MI_USED          = 24
MI_TOTAL         = 32
SZ_FERMI_MI      = 40

; fermi_bridge_stat_t (40 bytes)
BR_ACTIVE        = 0
BR_MSI           = 4
BR_WAKE_US       = 8
BR_GTT_USED      = 16
BR_GTT_TOT       = 24
BR_IRQ_CNT       = 32
SZ_FERMI_BR      = 40

; fermi_gtt_buf_t (32 bytes)
GTT_VA           = 0
GTT_SIZE         = 8
GTT_HANDLE       = 16
GTT_FD           = 20
GTT_CPU          = 24
SZ_FERMI_GTT     = 32

; fermi_daemon_id_t (16 bytes, v5.1/v6.0)
FIPC_ABI_V51     = 0x0510
FIPC_ABI_V60     = 0x0600
DID_PID          = 0
DID_ABI          = 4
DID_RESETS       = 8
SZ_FERMI_DID     = 16
