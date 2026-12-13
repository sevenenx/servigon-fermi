/* k1_kms_probe.c - Unprivileged libdrm.so.2 Live Atomic DRM/KMS + PRIME Verifier */
#include <drm/drm_fourcc.h>
#include <errno.h>
#include <fcntl.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <unistd.h>
#include <xf86drm.h>
#include <xf86drmMode.h>

static uint32_t _find_prop(int fd, uint32_t obj_id, uint32_t obj_type, const char *name) {
    drmModeObjectPropertiesPtr ps = drmModeObjectGetProperties(fd, obj_id, obj_type);
    if (!ps) return 0;
    uint32_t res = 0;
    for (uint32_t i = 0; i < ps->count_props && !res; i++) {
        drmModePropertyPtr p = drmModeGetProperty(fd, ps->props[i]);
        if (p) {
            if (strcmp(p->name, name) == 0) res = p->prop_id;
            drmModeFreeProperty(p);
        }
    }
    drmModeFreeObjectProperties(ps);
    return res;
}

static int _create_dumb_fb(int fd, uint32_t w, uint32_t h, uint32_t color,
                           uint32_t *out_hdl, uint32_t *out_fb, uint32_t *out_pitch, uint64_t *out_sz) {
    struct drm_mode_create_dumb cd = { .height = h, .width = w, .bpp = 32 };
    if (drmIoctl(fd, DRM_IOCTL_MODE_CREATE_DUMB, &cd) != 0) return -1;
    struct drm_mode_map_dumb md = { .handle = cd.handle };
    if (drmIoctl(fd, DRM_IOCTL_MODE_MAP_DUMB, &md) != 0) return -2;
    uint32_t *px = (uint32_t *)mmap(NULL, cd.size, PROT_READ | PROT_WRITE, MAP_SHARED, fd, (off_t)md.offset);
    if (px == MAP_FAILED) return -3;
    for (uint32_t y = 0; y < h; y++)
        for (uint32_t x = 0; x < w; x++) px[y * (cd.pitch / 4U) + x] = color ^ ((x & 0xFFU) << 8);
    munmap(px, cd.size);
    uint32_t hs[4] = { cd.handle, 0, 0, 0 }, ps[4] = { cd.pitch, 0, 0, 0 }, os[4] = { 0 };
    if (drmModeAddFB2(fd, w, h, DRM_FORMAT_XRGB8888, hs, ps, os, out_fb, 0) != 0) return -4;
    *out_hdl = cd.handle; *out_pitch = cd.pitch; *out_sz = cd.size;
    return 0;
}

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s /dev/dri/cardX /dev/dri/renderDY\n", argv[0]); return 1; }
    int fd = open(argv[1], O_RDWR | O_CLOEXEC);
    if (fd < 0) { perror("open card"); return 2; }
    int rfd = open(argv[2], O_RDWR | O_CLOEXEC);
    if (rfd < 0) { perror("open render"); close(fd); return 3; }

    drmVersionPtr ver = drmGetVersion(fd);
    if (!ver || strcmp(ver->name, "fermi_bridge") != 0) {
        fprintf(stderr, "wrong drm driver: %s\n", ver ? ver->name : "null");
        return 4;
    }
    if (drmSetClientCap(fd, DRM_CLIENT_CAP_UNIVERSAL_PLANES, 1) != 0 ||
        drmSetClientCap(fd, DRM_CLIENT_CAP_ATOMIC, 1) != 0) {
        perror("drmSetClientCap ATOMIC");
        return 5;
    }
    drmModeResPtr res = drmModeGetResources(fd);
    if (!res || res->count_connectors < 1 || res->count_crtcs < 1) {
        fprintf(stderr, "drmModeGetResources failed\n");
        return 6;
    }
    drmModeConnectorPtr conn = drmModeGetConnector(fd, res->connectors[0]);
    if (!conn || conn->count_modes < 1) { fprintf(stderr, "no modes\n"); return 7; }
    drmModeModeInfo mode = conn->modes[0];
    for (int i = 0; i < conn->count_modes; i++)
        if (conn->modes[i].hdisplay == 1280 && conn->modes[i].vdisplay == 720) { mode = conn->modes[i]; break; }
    uint32_t crtc_id = res->crtcs[0], conn_id = conn->connector_id;
    drmModePlaneResPtr pres = drmModeGetPlaneResources(fd);
    if (!pres || pres->count_planes < 1) { fprintf(stderr, "no planes\n"); return 8; }
    uint32_t plane_id = pres->planes[0];

    uint32_t h0 = 0, fb0 = 0, pitch0 = 0, h1 = 0, fb1 = 0, pitch1 = 0; uint64_t sz0 = 0, sz1 = 0;
    if (_create_dumb_fb(fd, mode.hdisplay, mode.vdisplay, 0xFF104080U, &h0, &fb0, &pitch0, &sz0) != 0 ||
        _create_dumb_fb(fd, mode.hdisplay, mode.vdisplay, 0xFF208040U, &h1, &fb1, &pitch1, &sz1) != 0) {
        perror("create_dumb_fb"); return 9;
    }
    /* Export PRIME dma-buf from card and import into renderD node! */
    int prime_fd = -1; uint32_t imp_hdl = 0;
    if (drmPrimeHandleToFD(fd, h0, DRM_CLOEXEC | DRM_RDWR, &prime_fd) != 0 || prime_fd < 0) {
        perror("drmPrimeHandleToFD"); return 10;
    }
    if (drmPrimeFDToHandle(rfd, prime_fd, &imp_hdl) != 0 || imp_hdl == 0) {
        perror("drmPrimeFDToHandle render"); return 11;
    }
    struct drm_gem_close gc = { .handle = imp_hdl };
    drmIoctl(rfd, DRM_IOCTL_GEM_CLOSE, &gc);
    close(prime_fd);

    /* Atomic modeset + 2 page flips */
    uint32_t mode_blob = 0;
    if (drmModeCreatePropertyBlob(fd, &mode, sizeof(mode), &mode_blob) != 0) { perror("mode blob"); return 12; }
    drmModeAtomicReqPtr req = drmModeAtomicAlloc();
    drmModeAtomicAddProperty(req, conn_id, _find_prop(fd, conn_id, DRM_MODE_OBJECT_CONNECTOR, "CRTC_ID"), crtc_id);
    drmModeAtomicAddProperty(req, crtc_id, _find_prop(fd, crtc_id, DRM_MODE_OBJECT_CRTC, "ACTIVE"), 1);
    drmModeAtomicAddProperty(req, crtc_id, _find_prop(fd, crtc_id, DRM_MODE_OBJECT_CRTC, "MODE_ID"), mode_blob);
    drmModeAtomicAddProperty(req, plane_id, _find_prop(fd, plane_id, DRM_MODE_OBJECT_PLANE, "FB_ID"), fb0);
    drmModeAtomicAddProperty(req, plane_id, _find_prop(fd, plane_id, DRM_MODE_OBJECT_PLANE, "CRTC_ID"), crtc_id);
    drmModeAtomicAddProperty(req, plane_id, _find_prop(fd, plane_id, DRM_MODE_OBJECT_PLANE, "SRC_X"), 0);
    drmModeAtomicAddProperty(req, plane_id, _find_prop(fd, plane_id, DRM_MODE_OBJECT_PLANE, "SRC_Y"), 0);
    drmModeAtomicAddProperty(req, plane_id, _find_prop(fd, plane_id, DRM_MODE_OBJECT_PLANE, "SRC_W"), (uint64_t)mode.hdisplay << 16);
    drmModeAtomicAddProperty(req, plane_id, _find_prop(fd, plane_id, DRM_MODE_OBJECT_PLANE, "SRC_H"), (uint64_t)mode.vdisplay << 16);
    drmModeAtomicAddProperty(req, plane_id, _find_prop(fd, plane_id, DRM_MODE_OBJECT_PLANE, "CRTC_X"), 0);
    drmModeAtomicAddProperty(req, plane_id, _find_prop(fd, plane_id, DRM_MODE_OBJECT_PLANE, "CRTC_Y"), 0);
    drmModeAtomicAddProperty(req, plane_id, _find_prop(fd, plane_id, DRM_MODE_OBJECT_PLANE, "CRTC_W"), mode.hdisplay);
    drmModeAtomicAddProperty(req, plane_id, _find_prop(fd, plane_id, DRM_MODE_OBJECT_PLANE, "CRTC_H"), mode.vdisplay);
    if (drmModeAtomicCommit(fd, req, DRM_MODE_ATOMIC_ALLOW_MODESET, NULL) != 0) {
        perror("drmModeAtomicCommit modeset"); return 13;
    }
    drmModeAtomicFree(req);

    /* Non-modeset atomic flip to fb1 + vblank check */
    req = drmModeAtomicAlloc();
    drmModeAtomicAddProperty(req, plane_id, _find_prop(fd, plane_id, DRM_MODE_OBJECT_PLANE, "FB_ID"), fb1);
    if (drmModeAtomicCommit(fd, req, 0, NULL) != 0) { perror("drmModeAtomicCommit flip"); return 14; }
    drmModeAtomicFree(req);

    drmVBlank vbl; memset(&vbl, 0, sizeof(vbl));
    vbl.request.type = DRM_VBLANK_RELATIVE; vbl.request.sequence = 1;
    if (drmWaitVBlank(fd, &vbl) != 0) { perror("drmWaitVBlank"); return 15; }

    printf("K1_KMS_OK drv=%s v%d.%d card=%s render=%s modes=%d active=%ux%u@%u prime_ok=1 atomic_flips=2 vbl_seq=%u\n",
           ver->name, ver->version_major, ver->version_minor, argv[1], argv[2],
           conn->count_modes, mode.hdisplay, mode.vdisplay, mode.vrefresh, vbl.reply.sequence);

    drmModeDestroyPropertyBlob(fd, mode_blob);
    drmModeRmFB(fd, fb1); drmModeRmFB(fd, fb0);
    struct drm_mode_destroy_dumb dd = { .handle = h1 }; drmIoctl(fd, DRM_IOCTL_MODE_DESTROY_DUMB, &dd);
    dd.handle = h0; drmIoctl(fd, DRM_IOCTL_MODE_DESTROY_DUMB, &dd);
    drmModeFreePlaneResources(pres); drmModeFreeConnector(conn); drmModeFreeResources(res);
    drmFreeVersion(ver); close(rfd); close(fd);
    return 0;
}
