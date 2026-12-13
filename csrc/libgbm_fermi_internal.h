/* libgbm_fermi_internal.h - Shared ABI between Drop-in libgbm.so.1 & libEGL.so.1 */
#ifndef LIBGBM_FERMI_INTERNAL_H
#define LIBGBM_FERMI_INTERNAL_H

#include "fermi.h"
#include <gbm.h>
#include <stdint.h>

#define FGBM_DEV_MAGIC  0x47424D46U /* "GBMF" */
#define FGBM_SURF_MAGIC 0x47424D53U /* "GBMS" */
#define FGBM_BO_MAGIC   0x47424D42U /* "GBMB" */

struct gbm_device {
    uint32_t     magic;
    int          drm_fd;
    fermi_ctx_t *gpu;
};

struct gbm_bo {
    uint32_t           magic;
    struct gbm_device *dev;
    uint32_t           width, height, stride, format, flags;
    uint32_t           gem_handle;
    int                dmabuf_fd;
    uint64_t           size, modifier;
    void              *cpu_ptr;
    fermi_gtt_buf_t    gtt;
    int                has_gtt, is_dumb, is_imported;
    void              *user_data;
    void             (*destroy_user_data)(struct gbm_bo *, void *);
};

struct gbm_surface {
    uint32_t           magic;
    struct gbm_device *dev;
    uint32_t           width, height, format, flags;
    struct gbm_bo     *bos[2];
    int                front_idx, back_idx, locked[2];
};

typedef struct {
    uint32_t magic;
    uint32_t width, height, fourcc, pitch, offset;
    int      dmabuf_fd;
    void    *map_ptr;
    size_t   map_size;
} fegl_image_t;

#define FEGL_IMG_MAGIC 0x45494D47U /* "EIMG" */

#endif
