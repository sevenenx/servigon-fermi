; =============================================================================
; fermi_viewer_defs.inc - Shared ABI Struct Offsets for Pure FASM2 fermi-viewer
; =============================================================================

; fermi_info_t (40 bytes)
FI_THERM         = 0
FI_MHZ           = 4
FI_BOOST         = 8
SZ_FERMI_INFO    = 40

; fermi_mesh_t (32 bytes)
FM_V_VA          = 0
FM_V_BYTES       = 8
FM_I_VA          = 16
FM_I_BYTES       = 24
FM_I_COUNT       = 28
SZ_FERMI_MESH    = 32

; fermi_3d_obj_t (192 bytes)
FO_MESH          = 0
FO_MVP           = 32
FO_MODEL         = 96
FO_AMB           = 160
FO_DIF           = 164
FO_SPEC          = 168
FO_TEXW          = 172
FO_ALPHA         = 176
FO_TEXSLOT       = 180
FO_FLAGS         = 184
SZ_FERMI_3D_OBJ  = 192

; fermi_3d_state_t (56 bytes)
FS3_W            = 0
FS3_H            = 4
FS3_PITCH        = 8
FS3_FB_VA        = 16
FS3_RT_VA        = 24
FS3_Z_VA         = 32
FS3_VP           = 40
FS3_FP           = 44
FS3_TIC          = 48
SZ_FERMI_3D_ST   = 56

; fermi_prime_t (136 bytes)
FP_TURBO_GTT     = 120
SZ_FERMI_PRIME   = 136

; Wayland fv_win (144 bytes)
WL_DPY           = 0
WL_REG           = 8
WL_COMP          = 16
WL_SHM           = 24
WL_WM_BASE       = 32
WL_SURF          = 40
WL_XDG_SURF      = 48
WL_TOPLEVEL      = 56
WL_BUF0          = 64
WL_BUF1          = 72
WL_PX0           = 80
WL_PX1           = 88
WL_BUSY0         = 96
WL_BUSY1         = 100
WL_POOL_MEM      = 104
WL_POOL_SZ       = 112
WL_W             = 120
WL_H             = 124
WL_CFG           = 128
WL_CLOSED        = 132
WL_CUR           = 136
SZ_WL_WIN        = 144

; Wayland opcodes & flags
WL_MARSHAL_FLAG_DESTROY    = 1
WL_SHM_FORMAT_XRGB8888     = 1
WL_DISPLAY_GET_REGISTRY    = 1
WL_REGISTRY_BIND           = 0
WL_COMPOSITOR_CREATE_SURF  = 0
WL_SHM_CREATE_POOL         = 0
WL_SHM_POOL_CREATE_BUFFER  = 0
WL_SHM_POOL_DESTROY        = 1
WL_BUFFER_DESTROY          = 0
WL_SURFACE_DESTROY         = 0
WL_SURFACE_ATTACH          = 1
WL_SURFACE_COMMIT          = 6
WL_SURFACE_DAMAGE_BUFFER   = 9
XDG_WM_BASE_DESTROY        = 0
XDG_WM_BASE_GET_XDG_SURF   = 2
XDG_WM_BASE_PONG           = 3
XDG_SURFACE_DESTROY        = 0
XDG_SURFACE_GET_TOPLEVEL   = 1
XDG_SURFACE_ACK_CONFIGURE  = 4
XDG_TOPLEVEL_DESTROY       = 0
XDG_TOPLEVEL_SET_TITLE     = 2
XDG_TOPLEVEL_SET_APP_ID    = 3

; Linux constants
MFD_CLOEXEC      = 1
PROT_RW          = 3
MAP_SHARED       = 1
CLOCK_MONOTONIC  = 1

; X11 fv_win (88 bytes)
X1_DPY           = 0
X1_WIN           = 8
X1_GC            = 16
X1_WM_DEL        = 24
X1_IMG           = 32
X1_SHMINFO       = 40
X1_SHM_SEG       = 40
X1_SHM_ID        = 48
X1_SHM_ADDR      = 56
X1_SHM_RO        = 64
X1_USE_SHM       = 72
X1_W             = 76
X1_H             = 80
X1_CLOSED        = 84
SZ_X11_WIN       = 88

; X11 ABI offsets & constants
XIMG_DATA        = 16
XIMG_BPL         = 44
XIMG_DESTROY     = 96
XEV_TYPE         = 0
XEV_DATA_L0      = 56
SZ_XEV           = 192
X11_ZPIXMAP      = 2
X11_EVENT_MASK   = 0x20001
X11_CLIENT_MSG   = 33
X11_KEYPRESS     = 2
IPC_PRIVATE      = 0
IPC_CREAT_0600   = 0x380
IPC_RMID         = 0
