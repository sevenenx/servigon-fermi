; =============================================================================
; libva_fermi_defs.inc - Shared VA-API 1.20 ABI & Internal Struct Layout
; =============================================================================
VA_STATUS_SUCCESS       = 0x00000000
VA_STATUS_ERR_OP        = 0x00000001
VA_STATUS_ERR_ALLOC     = 0x00000002
VA_STATUS_ERR_PARAM     = 0x00000012
VA_RT_FORMAT_YUV420     = 0x00000001
VA_RT_FORMAT_RGB32      = 0x00020000
VA_FOURCC_NV12          = 0x3231564E
VA_FOURCC_BGRX          = 0x58524742
VA_SURFACE_READY        = 4

VAProfileNone           = -1
VAProfileMPEG2Main      = 1
VAProfileH264Main       = 6
VAProfileH264High       = 7
VAProfileVP8            = 14
VAEntrypointVLD         = 1
VAEntrypointEncSlice    = 6
VAEntrypointVideoProc   = 10

VASliceDataBufferType             = 4
VAImageBufferType                 = 5
VAProcPipelineParameterBufferType = 41

FVA_MAX_SURF = 32
FVA_MAX_BUF  = 32

; fva_surf_t (88 bytes)
VS_USED     = 0
VS_ISGTT    = 4
VS_W        = 8
VS_H        = 12
VS_FOURCC   = 16
VS_STRIDE   = 20
VS_PSRC     = 24
VS_PMODE    = 28
VS_SIZE     = 32
VS_GPUVA    = 40
VS_CPU      = 48
VS_GTT      = 56
SZ_VSURF    = 88

; fva_buf_t (32 bytes)
VB_USED     = 0
VB_TYPE     = 4
VB_SREF     = 8
VB_SIZE     = 16
VB_DATA     = 24
SZ_VBUF     = 32

; fva_drv_t
VD_GPU      = 0
VD_KNV2RGB  = 8
VD_KRGB2NV  = 12
VD_KIDCT    = 16
VD_KDEINT   = 20
VD_COSVA    = 24
VD_SCRVA    = 32
VD_SCRSZ    = 40
VD_CURTGT   = 48
VD_SURFS    = 56
VD_BUFS     = VD_SURFS + (FVA_MAX_SURF * SZ_VSURF)
SZ_VDRV     = VD_BUFS + (FVA_MAX_BUF * SZ_VBUF)

; VAImage (0x78 bytes)
OFF_VAI_FMT = 0x04
OFF_VAI_BUF = 0x34
OFF_VAI_W   = 0x38
OFF_VAI_H   = 0x3A
OFF_VAI_DSZ = 0x3C
OFF_VAI_NP  = 0x40
OFF_VAI_P0  = 0x44
OFF_VAI_O0  = 0x50
SZ_VAIMAGE  = 0x78

; VAProcPipelineParameterBuffer (0x40)
OFF_VAPPB_FFL = 0x2C
SZ_VAPPB      = 0x40

; VADRMPRIMESurfaceDescriptor (0x138)
OFF_VAP_OBJ   = 0x10
OFF_VAP_NLAY  = 0x50
OFF_VAP_LAY   = 0x54
SZ_VAPRIME    = 0x138

; VADriverContext offsets
OFF_VAC_DRV   = 0x00
OFF_VAC_VT    = 0x08
OFF_VAC_VMAJ  = 0x34
OFF_VAC_VEND  = 0x58
