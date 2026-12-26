; =============================================================================
; egl_defs.inc - LP64 ABI Offsets & Constants for Pure FASM2 libEGL.so.1
; =============================================================================

FGBM_DEV_MAGIC  = 0x47424D46
FGBM_SURF_MAGIC = 0x47424D53
FEGL_IMG_MAGIC  = 0x45494D47

; EGL 1.4 / 1.5 / EXT Constants
EGL_FALSE                   = 0
EGL_TRUE                    = 1
EGL_SUCCESS                 = 0x3000
EGL_ALPHA_SIZE              = 0x3021
EGL_BLUE_SIZE               = 0x3022
EGL_GREEN_SIZE              = 0x3023
EGL_RED_SIZE                = 0x3024
EGL_DEPTH_SIZE              = 0x3025
EGL_NATIVE_VISUAL_ID        = 0x302E
EGL_NONE                    = 0x3038
EGL_VENDOR                  = 0x3053
EGL_VERSION                 = 0x3054
EGL_EXTENSIONS              = 0x3055
EGL_HEIGHT                  = 0x3056
EGL_WIDTH                   = 0x3057
EGL_CLIENT_APIS             = 0x308D
EGL_LINUX_DMA_BUF_EXT       = 0x3270
EGL_LINUX_DRM_FOURCC_EXT    = 0x3271
EGL_DMA_BUF_PLANE0_FD_EXT   = 0x3272
EGL_DMA_BUF_PLANE0_OFF_EXT  = 0x3273
EGL_DMA_BUF_PLANE0_PITCH_EXT = 0x3274

; X11 / SysV SHM / mmap Constants
X_ZPIXMAP       = 2
X_FALSE         = 0
IPC_PRIVATE     = 0
IPC_CREAT_0600  = 0x380
IPC_RMID        = 0
PROT_READ       = 1
MAP_SHARED      = 1

; fegl_dpy_t (24B = 0x18)
DPY_IS_WL  = 0x00
DPY_IS_X11 = 0x04
DPY_IS_GBM = 0x08
DPY_NATIVE = 0x10
SZ_FEGL_DPY = 24

; fegl_surf_t (232B = 0xE8)
SURF_DPY      = 0x00
SURF_W        = 0x08
SURF_H        = 0x0C
SURF_IS_WIN   = 0x10
SURF_GBM_SURF = 0x18
SURF_XWIN     = 0x20
SURF_XGC      = 0x28
SURF_XIMG     = 0x30
SURF_XSHM     = 0x38
SURF_USE_XSHM = 0x58
SURF_PRIME    = 0x60
SZ_FEGL_SURF  = 232

; fermi_prime_t (136B = 0x88)
PRIME_READY = 0x74

; fegl_image_t (48B = 0x30)
IMG_MAGIC    = 0x00
IMG_W        = 0x04
IMG_H        = 0x08
IMG_FOURCC   = 0x0C
IMG_PITCH    = 0x10
IMG_OFFSET   = 0x14
IMG_FD       = 0x18
IMG_MAP_PTR  = 0x20
IMG_MAP_SIZE = 0x28
SZ_FEGL_IMG  = 48

; struct gbm_surface (64B) & struct gbm_bo (136B)
GS_MAGIC  = 0x00
GS_W      = 0x10
GS_H      = 0x14
GS_BOS    = 0x20
GS_FRONT  = 0x30
GS_BACK   = 0x34
GS_LOCKED = 0x38

GB_STRIDE  = 0x18
GB_CPU_PTR = 0x40

; X11 LP64 Struct Offsets (verified via GCC probe)
XWA_W           = 0x08
XWA_H           = 0x0C
XSHM_SHMID      = 0x08
XSHM_SHMADDR    = 0x10
XSHM_RDONLY     = 0x18
XIMG_DATA       = 0x10
XIMG_DESTROY    = 0x60
XDPY_DEF_SCR    = 0xE0
XDPY_SCREENS    = 0xE8
XSCR_ROOT_DEPTH = 0x38
XSCR_ROOT_VIS   = 0x40
