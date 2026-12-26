; =============================================================================
; gl_defs.inc - OpenGL 4.5 / GLX 1.4 / X11 / IPC / Fermi Constants for libGL
; =============================================================================

; X11 / IPC / DL / GLX constants
RTLD_DEFAULT               = 0
IPC_PRIVATE                = 0
IPC_CREAT                  = 0x200
IPC_CREAT_0666             = 0x3B6
IPC_RMID                   = 0
ZPIXMAP                    = 2
VISUAL_SCREEN_MASK         = 0x2
VISUAL_ID_MASK             = 0x1
VISUAL_BOTH_MASK           = 0x3
GLX_VENDOR                 = 0x1
GLX_VERSION                = 0x2

; Fermi hardware / compiler constants
FERMI_VA_TILED_RT          = 0x48000000
FERMI_RT_FMT_RGBA8         = 0xD5
FERMI_RT_FMT_R32F          = 0xE5
FERMI_TEX_DXT1             = 0x24
FERMI_TEX_DXT5             = 0x26

FSC_STAGE_VP               = 0
FSC_STAGE_FP               = 4
FSC_STAGE_COMP             = 5
FSC_VK_SAMP                = 5
FSC_TY_SAMPCUBE            = 21

; Internal limits
FGLX_MAX_LISTS             = 64
FGLX_MAX_DRAWS             = 64
FGLX_IMM_CAP               = 0x400000
FGL_MAX_BUFS               = 64
FGL_MAX_VAOS               = 32
FGL_MAX_SH                 = 32
FGL_MAX_PROGS              = 16
FGL_MAX_TEX                = 64
FGL_MAX_FBOS               = 16
FGL_MAX_RBOS               = 16
FGL_MAX_ADV                = 64

; OpenGL 1.x / 2.1 / 3.3 / 4.5 enums
GL_NO_ERROR                = 0x0
GL_VENDOR                  = 0x1F00
GL_RENDERER                = 0x1F01
GL_VERSION                 = 0x1F02
GL_EXTENSIONS              = 0x1F03
GL_SHADING_LANGUAGE_VER    = 0x8B8C

GL_COLOR_BUFFER_BIT        = 0x4000
GL_DEPTH_BUFFER_BIT        = 0x0100
GL_STENCIL_BUFFER_BIT      = 0x0400

GL_CULL_FACE               = 0x0B44
GL_BLEND                   = 0x0BE2
GL_DEPTH_TEST              = 0x0B71
GL_LIGHTING                = 0x0B50
GL_STENCIL_TEST            = 0x0B90

GL_MODELVIEW               = 0x1700
GL_PROJECTION              = 0x1701
GL_LIGHT0                  = 0x4000
GL_POSITION                = 0x1203
GL_DIFFUSE                 = 0x1201
GL_AMBIENT_AND_DIFFUSE     = 0x1602

GL_LINES                   = 0x1
GL_TRIANGLES               = 0x4
GL_TRIANGLE_STRIP          = 0x5
GL_TRIANGLE_FAN            = 0x6
GL_QUADS                   = 0x7
GL_QUAD_STRIP              = 0x8
GL_POLYGON                 = 0x9
GL_COMPILE_AND_EXECUTE     = 0x1301

GL_ARRAY_BUFFER            = 0x8892
GL_ELEMENT_ARRAY_BUFFER    = 0x8893
GL_UNIFORM_BUFFER          = 0x8A11
GL_SHADER_STORAGE_BUFFER   = 0x90D2
GL_DRAW_INDIRECT_BUFFER    = 0x8F3F
GL_DISPATCH_INDIRECT_BUF   = 0x90EE

GL_MAJOR_VERSION           = 0x821B
GL_MINOR_VERSION           = 0x821C
GL_NUM_EXTENSIONS          = 0x821D
GL_MAX_SAMPLES             = 0x8D57
GL_MAX_COLOR_ATTACHMENTS   = 0x8CDF
GL_MAX_DRAW_BUFFERS        = 0x8824
GL_MAX_TEXTURE_IMG_UNITS   = 0x8872

GL_VERTEX_SHADER           = 0x8B31
GL_FRAGMENT_SHADER         = 0x8B30
GL_COMPUTE_SHADER          = 0x91B9
GL_COMPILE_STATUS          = 0x8B81
GL_LINK_STATUS             = 0x8B82

GL_TEXTURE0                = 0x84C0
GL_TEXTURE_2D              = 0x0DE1
GL_TEXTURE_CUBE_MAP        = 0x8513
GL_TEX_CUBE_POS_X          = 0x8515
GL_TEX_CUBE_NEG_Z          = 0x851A
GL_TEXTURE_MIN_FILTER      = 0x2801
GL_TEXTURE_MAG_FILTER      = 0x2800
GL_NEAREST                 = 0x2600
GL_TEXTURE_COMPARE_MODE    = 0x884C
GL_COMPARE_REF_TO_TEX      = 0x884E

GL_DEPTH_COMPONENT         = 0x1902
GL_DEPTH_COMPONENT24       = 0x81A6
GL_DEPTH_COMPONENT32F      = 0x8CAC
GL_DEPTH24_STENCIL8        = 0x88F0
GL_R32F                    = 0x822E

GL_RGBA                    = 0x1908
GL_RGBA8                   = 0x8058
GL_BGRA                    = 0x80E1
GL_RED                     = 0x1903
GL_RG                      = 0x8227
GL_RGB                     = 0x1907
GL_UNSIGNED_BYTE           = 0x1401
GL_FLOAT                   = 0x1406

GL_COMPRESSED_RGBA_DXT5    = 0x83F3
GL_RGTC1_UNORM             = 0x8DBB
GL_RGTC1_SNORM             = 0x8DBC
GL_RGTC2_UNORM             = 0x8DBD
GL_RGTC2_SNORM             = 0x8DBE

GL_FRAMEBUFFER             = 0x8D40
GL_READ_FRAMEBUFFER        = 0x8CA8
GL_COLOR_ATTACHMENT0       = 0x8CE0
GL_DEPTH_ATTACHMENT        = 0x8D00
GL_DEPTH_STENCIL_ATT       = 0x821A
GL_FRAMEBUFFER_COMPLETE    = 0x8CD5

GL_MAP_READ_BIT            = 0x01
GL_MAP_WRITE_BIT           = 0x02
GL_MAP_PERSISTENT_BIT      = 0x40
GL_MAP_COHERENT_BIT        = 0x80
GL_DYNAMIC_DRAW            = 0x88E8

GL_SAMPLES_PASSED          = 0x8914
GL_QUERY_RESULT_AVAILABLE  = 0x8867
GL_ALREADY_SIGNALED        = 0x911A
