/* vdpau_fermi_abi.h - Exact libvdpau.so.1 Backend ABI for GF108M */
#ifndef VDPAU_FERMI_ABI_H
#define VDPAU_FERMI_ABI_H

#include <stdint.h>
#include <X11/Xlib.h>

typedef uint32_t VdpStatus, VdpDevice, VdpVideoSurface, VdpOutputSurface, VdpVideoMixer;
typedef uint32_t VdpChromaType, VdpYCbCrFormat, VdpRGBAFormat, VdpFuncId, VdpBool;
typedef uint32_t VdpDecoderProfile, VdpVideoMixerFeature, VdpVideoMixerParameter, VdpVideoMixerPictureStructure;

#define VDP_STATUS_OK                0
#define VDP_STATUS_INVALID_HANDLE    3
#define VDP_STATUS_INVALID_FUNC_ID   12
#define VDP_STATUS_RESOURCES         22
#define VDP_STATUS_ERROR             25

#define VDP_CHROMA_TYPE_420          0
#define VDP_YCBCR_FORMAT_NV12        0
#define VDP_RGBA_FORMAT_B8G8R8A8     0

#define VDP_FUNC_ID_GET_ERROR_STRING                   0
#define VDP_FUNC_ID_GET_PROC_ADDRESS                   1
#define VDP_FUNC_ID_GET_API_VERSION                    2
#define VDP_FUNC_ID_GET_INFORMATION_STRING             4
#define VDP_FUNC_ID_DEVICE_DESTROY                     5
#define VDP_FUNC_ID_VIDEO_SURFACE_CREATE               10
#define VDP_FUNC_ID_VIDEO_SURFACE_DESTROY              11
#define VDP_FUNC_ID_VIDEO_SURFACE_GET_BITS_Y_CB_CR     13
#define VDP_FUNC_ID_VIDEO_SURFACE_PUT_BITS_Y_CB_CR     14
#define VDP_FUNC_ID_OUTPUT_SURFACE_CREATE              17
#define VDP_FUNC_ID_OUTPUT_SURFACE_DESTROY             18
#define VDP_FUNC_ID_OUTPUT_SURFACE_GET_BITS_NATIVE     20
#define VDP_FUNC_ID_OUTPUT_SURFACE_PUT_BITS_NATIVE     21
#define VDP_FUNC_ID_DECODER_QUERY_CAPABILITIES         26
#define VDP_FUNC_ID_VIDEO_MIXER_CREATE                 35
#define VDP_FUNC_ID_VIDEO_MIXER_DESTROY                38
#define VDP_FUNC_ID_VIDEO_MIXER_RENDER                 39

typedef struct { uint32_t x0, y0, x1, y1; } VdpRect;
typedef VdpStatus VdpGetProcAddress(VdpDevice device, VdpFuncId function_id, void **function_pointer);

#endif
