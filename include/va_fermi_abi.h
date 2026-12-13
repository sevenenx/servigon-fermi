/* va_fermi_abi.h - Exact LP64 libva.so.2 (VA-API 1.20) Driver Backend ABI */
#ifndef VA_FERMI_ABI_H
#define VA_FERMI_ABI_H

#include <stddef.h>
#include <stdint.h>

typedef int      VAStatus;
typedef uint32_t VAGenericID;
typedef VAGenericID VAConfigID, VAContextID, VASurfaceID, VABufferID, VAImageID, VASubpictureID;

#define VA_STATUS_SUCCESS                 0x00000000
#define VA_STATUS_ERROR_ALLOCATION_FAILED 0x00000002
#define VA_STATUS_ERROR_INVALID_PARAMETER 0x00000012
#define VA_STATUS_ERROR_UNIMPLEMENTED     0x00000014
#define VA_STATUS_ERROR_OPERATION_FAILED  0x00000001

#define VA_RT_FORMAT_YUV420 0x00000001
#define VA_RT_FORMAT_RGB32  0x00020000
#define VA_FOURCC_NV12      0x3231564EU
#define VA_FOURCC_BGRA      0x41524742U
#define VA_FOURCC_BGRX      0x58524742U
#define VA_FOURCC_RGBA      0x41424752U
#define VA_SURFACE_READY    4

/* VA Profiles & Entrypoints */
#define VAProfileNone        (-1)
#define VAProfileMPEG2Main   1
#define VAProfileH264Main    6
#define VAProfileH264High    7
#define VAProfileVP8         14
#define VAEntrypointVLD      1
#define VAEntrypointEncSlice 6
#define VAEntrypointVideoProc 10

/* Buffer types */
#define VASliceDataBufferType             4
#define VAImageBufferType                 5
#define VAProcPipelineParameterBufferType 41

typedef struct { int type; uint32_t value; } VAConfigAttrib;
typedef struct { uint32_t type, flags; struct { int type; union { int32_t i; float f; void *p; } value; } value; } VASurfaceAttrib;
typedef struct {
    uint32_t fourcc, byte_order, bits_per_pixel, depth;
    uint32_t red_mask, green_mask, blue_mask, alpha_mask;
    uint32_t va_reserved[4];
} VAImageFormat;
typedef struct {
    VAImageID image_id; VAImageFormat format; VABufferID buf;
    uint16_t width, height; uint32_t data_size, num_planes;
    uint32_t pitches[3], offsets[3]; int num_palette_entries, entry_bytes; int8_t component_order[4];
    uint32_t va_reserved[4];
} VAImage;
typedef struct { int16_t x, y; uint16_t width, height; } VARectangle;
typedef struct {
    VASurfaceID surface; const VARectangle *surface_region; uint32_t surface_color_standard;
    const VARectangle *output_region; uint32_t output_background_color, output_color_standard;
    uint32_t pipeline_flags, filter_flags; VABufferID *filters; uint32_t num_filters;
} VAProcPipelineParameterBuffer;

/* VADRMPRIMESurfaceDescriptor (VA_SURFACE_ATTRIB_MEM_TYPE_DRM_PRIME_2 = 0x40000000) */
typedef struct {
    uint32_t fourcc, width, height, num_objects;
    struct { int fd; uint32_t size; uint64_t drm_format_modifier; } objects[4];
    uint32_t num_layers;
    struct { uint32_t drm_format, num_planes, object_index[4], offset[4], pitch[4]; } layers[4];
} VADRMPRIMESurfaceDescriptor;

/* Slice/IDCT GPU batch header passed via VASliceDataBufferType for open sm_21 IDCT */
typedef struct {
    uint32_t magic;      /* 0x46494443 'FIDC' */
    uint32_t n_blocks;   /* number of 8x8 blocks */
    uint32_t has_pred;   /* 1 if MC pred follows coeffs */
    uint32_t reserved;
} fermi_va_idct_hdr_t;

struct VADriverContext;
typedef struct VADriverContext *VADriverContextP;

struct VADriverVTable {
    VAStatus (*vaTerminate)(VADriverContextP);
    VAStatus (*vaQueryConfigProfiles)(VADriverContextP, int *, int *);
    VAStatus (*vaQueryConfigEntrypoints)(VADriverContextP, int, int *, int *);
    VAStatus (*vaGetConfigAttributes)(VADriverContextP, int, int, VAConfigAttrib *, int);
    VAStatus (*vaCreateConfig)(VADriverContextP, int, int, VAConfigAttrib *, int, VAConfigID *);
    VAStatus (*vaDestroyConfig)(VADriverContextP, VAConfigID);
    VAStatus (*vaQueryConfigAttributes)(VADriverContextP, VAConfigID, int *, int *, VAConfigAttrib *, int *);
    VAStatus (*vaCreateSurfaces)(VADriverContextP, int, int, int, int, VASurfaceID *);
    VAStatus (*vaDestroySurfaces)(VADriverContextP, VASurfaceID *, int);
    VAStatus (*vaCreateContext)(VADriverContextP, VAConfigID, int, int, int, VASurfaceID *, int, VAContextID *);
    VAStatus (*vaDestroyContext)(VADriverContextP, VAContextID);
    VAStatus (*vaCreateBuffer)(VADriverContextP, VAContextID, int, uint32_t, uint32_t, void *, VABufferID *);
    VAStatus (*vaBufferSetNumElements)(VADriverContextP, VABufferID, uint32_t);
    VAStatus (*vaMapBuffer)(VADriverContextP, VABufferID, void **);
    VAStatus (*vaUnmapBuffer)(VADriverContextP, VABufferID);
    VAStatus (*vaDestroyBuffer)(VADriverContextP, VABufferID);
    VAStatus (*vaBeginPicture)(VADriverContextP, VAContextID, VASurfaceID);
    VAStatus (*vaRenderPicture)(VADriverContextP, VAContextID, VABufferID *, int);
    VAStatus (*vaEndPicture)(VADriverContextP, VAContextID);
    VAStatus (*vaSyncSurface)(VADriverContextP, VASurfaceID);
    VAStatus (*vaQuerySurfaceStatus)(VADriverContextP, VASurfaceID, int *);
    void *vaQuerySurfaceError;
    void *vaPutSurface;
    VAStatus (*vaQueryImageFormats)(VADriverContextP, VAImageFormat *, int *);
    VAStatus (*vaCreateImage)(VADriverContextP, VAImageFormat *, int, int, VAImage *);
    VAStatus (*vaDeriveImage)(VADriverContextP, VASurfaceID, VAImage *);
    VAStatus (*vaDestroyImage)(VADriverContextP, VAImageID);
    void *vaSetImagePalette;
    VAStatus (*vaGetImage)(VADriverContextP, VASurfaceID, int, int, uint32_t, uint32_t, VAImageID);
    VAStatus (*vaPutImage)(VADriverContextP, VASurfaceID, VAImageID, int, int, uint32_t, uint32_t, int, int, uint32_t, uint32_t);
    void *vaQuerySubpictureFormats, *vaCreateSubpicture, *vaDestroySubpicture, *vaSetSubpictureImage;
    void *vaSetSubpictureChromakey, *vaSetSubpictureGlobalAlpha, *vaAssociateSubpicture, *vaDeassociateSubpicture;
    void *vaQueryDisplayAttributes, *vaGetDisplayAttributes, *vaSetDisplayAttributes;
    void *vaBufferInfo, *vaLockSurface, *vaUnlockSurface, *vaCreateBuffer2;
    VAStatus (*vaCreateSurfaces2)(VADriverContextP, uint32_t, uint32_t, uint32_t, VASurfaceID *, uint32_t, VASurfaceAttrib *, uint32_t);
    VAStatus (*vaQuerySurfaceAttributes)(VADriverContextP, VAConfigID, VASurfaceAttrib *, uint32_t *);
    void *vaAcquireBufferHandle, *vaReleaseBufferHandle;
    void *vaCreateMFContext, *vaMFAddContext, *vaMFReleaseContext, *vaMFSubmit, *vaCreateBuffer2_pad, *vaQueryProcessingRate;
    VAStatus (*vaExportSurfaceHandle)(VADriverContextP, VASurfaceID, uint32_t, uint32_t, void *);
};

_Static_assert(offsetof(struct VADriverVTable, vaCreateSurfaces2) == 0x168, "vaCreateSurfaces2 offset mismatch");
_Static_assert(offsetof(struct VADriverVTable, vaQuerySurfaceAttributes) == 0x170, "vaQuerySurfaceAttributes offset mismatch");
_Static_assert(offsetof(struct VADriverVTable, vaExportSurfaceHandle) == 0x1b8, "vaExportSurfaceHandle offset mismatch");

struct VADriverContext {
    void *pDriverData; struct VADriverVTable *vtable;
    void *vtable_glx, *vtable_egl, *vtable_tpi, *native_dpy;
    int x11_screen, version_major, version_minor;
    int max_profiles, max_entrypoints, max_attributes;
    int max_image_formats, max_subpic_formats, max_display_attributes;
    const char *str_vendor;
};
_Static_assert(offsetof(struct VADriverContext, str_vendor) == 0x58, "str_vendor offset mismatch");

#endif
