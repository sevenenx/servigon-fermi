/* fermi_bridge_kms.h - Internal KMS Structures Shared by kms.c & conn.c */
#ifndef FERMI_BRIDGE_KMS_H
#define FERMI_BRIDGE_KMS_H

#include "fermi_bridge_priv.h"
#include <drm/drm_atomic.h>
#include <drm/drm_atomic_helper.h>
#include <drm/drm_crtc_helper.h>
#include <drm/drm_drv.h>
#include <drm/drm_edid.h>
#include <drm/drm_fourcc.h>
#include <drm/drm_framebuffer.h>
#include <drm/drm_gem.h>
#include <drm/drm_gem_atomic_helper.h>
#include <drm/drm_gem_framebuffer_helper.h>
#include <drm/drm_gem_shmem_helper.h>
#include <drm/drm_mode_config.h>
#include <drm/drm_modeset_helper_vtables.h>
#include <drm/drm_probe_helper.h>
#include <drm/drm_simple_kms_helper.h>
#include <drm/drm_vblank.h>
#include <linux/hrtimer.h>

struct fermi_head_ctx {
	struct drm_crtc    crtc;
	struct drm_plane   plane;
	struct hrtimer     vbl_timer;
	atomic_t           vbl_on;
	u8                 head_id;
	u8                 active_sor;
	struct fermi_kms  *kms;
};

struct fermi_conn_ctx {
	struct drm_connector conn;
	struct drm_encoder   enc;
	struct fermi_dp_port port;
	struct fermi_kms    *kms;
};

struct fermi_kms {
	struct drm_device      drm;
	struct fermi_dev      *fdev;
	struct fermi_head_ctx  heads[FERMI_HEADS];
	struct fermi_conn_ctx  conns[FERMI_DP_PORTS];
	struct delayed_work    hpd_work;
	u32                    last_hpd;
	atomic_t               hpd_active;
};

int  fermi_conns_init(struct fermi_kms *kms);
void fermi_hpd_start(struct fermi_kms *kms);
void fermi_hpd_stop(struct fermi_kms *kms);

#endif
