// SPDX-License-Identifier: MIT
/* fermi_bridge_kms.c - Linux 7.0 Dual-Head Atomic DRM/KMS (HEAD 0/1 + Shadow Planes + EVO) */
#include "fermi_bridge_kms.h"
#include <linux/moduleparam.h>

#define FERMI_VBLANK_NS 16666667LL /* 60 Hz */

static int no_evo;
module_param(no_evo, int, 0644);
MODULE_PARM_DESC(no_evo, "Skip hardware EVO display init (default 0)");

static enum hrtimer_restart fermi_vbl_tick(struct hrtimer *t)
{
	struct fermi_head_ctx *h = container_of(t, struct fermi_head_ctx, vbl_timer);
	if (!atomic_read(&h->vbl_on)) return HRTIMER_NORESTART;
	drm_crtc_handle_vblank(&h->crtc);
	hrtimer_forward_now(t, ns_to_ktime(FERMI_VBLANK_NS));
	return HRTIMER_RESTART;
}

static int fermi_plane_check(struct drm_plane *p, struct drm_atomic_state *st)
{
	struct drm_plane_state *ps = drm_atomic_get_new_plane_state(st, p);
	struct drm_crtc_state *cs = ps->crtc ? drm_atomic_get_new_crtc_state(st, ps->crtc) : NULL;
	return drm_atomic_helper_check_plane_state(ps, cs, DRM_PLANE_NO_SCALING, DRM_PLANE_NO_SCALING, false, true);
}

static void fermi_plane_update(struct drm_plane *p, struct drm_atomic_state *st)
{
	struct drm_plane_state *ps = drm_atomic_get_new_plane_state(st, p);
	struct drm_shadow_plane_state *sps = to_drm_shadow_plane_state(ps);
	struct fermi_head_ctx *h = container_of(p, struct fermi_head_ctx, plane);
	if (ps->fb && !iosys_map_is_null(&sps->data[0]) && !sps->data[0].is_iomem)
		fermi_evo_upload_fb(h->kms->fdev, h->head_id, sps->data[0].vaddr + ps->fb->offsets[0],
				    ps->fb->pitches[0], ps->fb->width, ps->fb->height);
}

static const struct drm_plane_helper_funcs fermi_plane_hfuncs = {
	DRM_GEM_SHADOW_PLANE_HELPER_FUNCS, .atomic_check = fermi_plane_check, .atomic_update = fermi_plane_update,
};
static const struct drm_plane_funcs fermi_plane_funcs = {
	.update_plane = drm_atomic_helper_update_plane, .disable_plane = drm_atomic_helper_disable_plane,
	.destroy = drm_plane_cleanup, DRM_GEM_SHADOW_PLANE_FUNCS,
};

static void fermi_crtc_enable(struct drm_crtc *crtc, struct drm_atomic_state *st)
{
	struct fermi_head_ctx *h = container_of(crtc, struct fermi_head_ctx, crtc);
	struct drm_display_mode *dm = &crtc->state->adjusted_mode;
	struct drm_connector *c; struct drm_connector_state *cs;
	struct fermi_conn_ctx *tgt = NULL; int i;

	for_each_new_connector_in_state(st, c, cs, i)
		if (cs->crtc == crtc) { tgt = container_of(c, struct fermi_conn_ctx, conn); break; }
	if (tgt && tgt->port.sink_type != FERMI_SINK_NONE) {
		struct fermi_evo_mode em = {
			.hactive = dm->crtc_hdisplay, .vactive = dm->crtc_vdisplay,
			.htotal = dm->crtc_htotal, .vtotal = dm->crtc_vtotal,
			.hsync_end = dm->crtc_hsync_end - dm->crtc_hsync_start - 1,
			.hblank_end = dm->crtc_hblank_end - dm->crtc_hsync_start - 1,
			.vsync_end = dm->crtc_vsync_end - dm->crtc_vsync_start - 1,
			.vblank_end = dm->crtc_vblank_end - dm->crtc_vsync_start - 1,
			.pclk_khz = dm->crtc_clock,
			.nhsync = !!(dm->flags & DRM_MODE_FLAG_NHSYNC),
			.nvsync = !!(dm->flags & DRM_MODE_FLAG_NVSYNC),
		};
		u32 pitch = h->plane.state && h->plane.state->fb ? h->plane.state->fb->pitches[0] : dm->crtc_hdisplay * 4U;
		em.hblank_start = em.hblank_end + em.hactive;
		em.vblank_start = em.vblank_end + em.vactive;
		em.blankus = em.pclk_khz ? ((em.vtotal - em.vactive - 2U) * em.htotal * 1000U / em.pclk_khz) : 0;
		h->active_sor = tgt->port.sor_idx;
		fermi_evo_modeset(h->kms->fdev, h->head_id, &tgt->port, &em, pitch);
	}
	drm_crtc_vblank_on(crtc);
}

static void fermi_crtc_disable(struct drm_crtc *crtc, struct drm_atomic_state *st)
{
	struct fermi_head_ctx *h = container_of(crtc, struct fermi_head_ctx, crtc);
	(void)st;
	atomic_set(&h->vbl_on, 0);
	hrtimer_cancel(&h->vbl_timer);
	drm_crtc_vblank_off(crtc);
	if (h->active_sor) { fermi_evo_disable_head(h->kms->fdev, h->head_id, h->active_sor); h->active_sor = 0; }
}

static void fermi_crtc_flush(struct drm_crtc *crtc, struct drm_atomic_state *st)
{
	unsigned long fl;
	(void)st;
	spin_lock_irqsave(&crtc->dev->event_lock, fl);
	if (crtc->state->event) { drm_crtc_send_vblank_event(crtc, crtc->state->event); crtc->state->event = NULL; }
	spin_unlock_irqrestore(&crtc->dev->event_lock, fl);
}

static int fermi_vbl_en(struct drm_crtc *crtc)
{
	struct fermi_head_ctx *h = container_of(crtc, struct fermi_head_ctx, crtc);
	atomic_set(&h->vbl_on, 1);
	hrtimer_start(&h->vbl_timer, ns_to_ktime(FERMI_VBLANK_NS), HRTIMER_MODE_REL);
	return 0;
}

static void fermi_vbl_dis(struct drm_crtc *crtc)
{
	struct fermi_head_ctx *h = container_of(crtc, struct fermi_head_ctx, crtc);
	atomic_set(&h->vbl_on, 0);
	hrtimer_try_to_cancel(&h->vbl_timer);
}

static const struct drm_crtc_helper_funcs fermi_crtc_hfuncs = {
	.atomic_enable = fermi_crtc_enable, .atomic_disable = fermi_crtc_disable, .atomic_flush = fermi_crtc_flush,
};
static const struct drm_crtc_funcs fermi_crtc_funcs = {
	.set_config = drm_atomic_helper_set_config, .page_flip = drm_atomic_helper_page_flip,
	.reset = drm_atomic_helper_crtc_reset, .destroy = drm_crtc_cleanup,
	.atomic_duplicate_state = drm_atomic_helper_crtc_duplicate_state,
	.atomic_destroy_state = drm_atomic_helper_crtc_destroy_state,
	.enable_vblank = fermi_vbl_en, .disable_vblank = fermi_vbl_dis,
};
static const struct drm_mode_config_funcs fermi_mode_funcs = {
	.fb_create = drm_gem_fb_create, .atomic_check = drm_atomic_helper_check,
	.atomic_commit = drm_atomic_helper_commit,
};
static const u32 fermi_formats[] = { DRM_FORMAT_XRGB8888, DRM_FORMAT_ARGB8888 };
DEFINE_DRM_GEM_FOPS(fermi_drm_fops);

static const struct drm_driver fermi_drm_driver = {
	.driver_features = DRIVER_GEM | DRIVER_MODESET | DRIVER_ATOMIC | DRIVER_RENDER,
	.fops = &fermi_drm_fops, .name = "fermi_bridge",
	.desc = "Fermi-Servigon GF108M Dual-Head DP/TMDS Atomic KMS Bridge",
	.major = 4, .minor = 0, .patchlevel = 1,
	DRM_GEM_SHMEM_DRIVER_OPS, .gem_prime_import_sg_table = drm_gem_shmem_prime_import_sg_table,
};

int fermi_kms_init(struct fermi_dev *fdev)
{
	struct fermi_kms *kms; struct drm_device *drm; int i, err;

	kms = devm_drm_dev_alloc(&fdev->pdev->dev, &fermi_drm_driver, struct fermi_kms, drm);
	if (IS_ERR(kms)) return PTR_ERR(kms);
	kms->fdev = fdev; drm = &kms->drm;
	if ((err = drmm_mode_config_init(drm)) != 0) return err;
	drm->mode_config.min_width = 64; drm->mode_config.min_height = 64;
	drm->mode_config.max_width = 4096; drm->mode_config.max_height = 4096;
	drm->mode_config.preferred_depth = 24;
	drm->mode_config.cursor_width = 64; drm->mode_config.cursor_height = 64;
	drm->mode_config.funcs = &fermi_mode_funcs;
	for (i = 0; i < (int)FERMI_HEADS; i++) {
		struct fermi_head_ctx *h = &kms->heads[i];
		h->head_id = (u8)i; h->kms = kms;
		hrtimer_setup(&h->vbl_timer, fermi_vbl_tick, CLOCK_MONOTONIC, HRTIMER_MODE_REL);
		if ((err = drm_universal_plane_init(drm, &h->plane, BIT(i), &fermi_plane_funcs,
						    fermi_formats, ARRAY_SIZE(fermi_formats), NULL,
						    DRM_PLANE_TYPE_PRIMARY, NULL)) != 0) return err;
		drm_plane_helper_add(&h->plane, &fermi_plane_hfuncs);
		drm_plane_enable_fb_damage_clips(&h->plane);
		if ((err = drm_crtc_init_with_planes(drm, &h->crtc, &h->plane, NULL, &fermi_crtc_funcs, NULL)) != 0) return err;
		drm_crtc_helper_add(&h->crtc, &fermi_crtc_hfuncs);
	}
	if ((err = fermi_conns_init(kms)) != 0) return err;
	if ((err = drm_vblank_init(drm, FERMI_HEADS)) != 0) return err;
	if (!no_evo) fermi_evo_init(fdev);
	drm_mode_config_reset(drm);
	drm_kms_helper_poll_init(drm);
	if ((err = drm_dev_register(drm, 0)) != 0) return err;
	fermi_hpd_start(kms);
	fdev->kms = kms; fdev->kms_active = 1;
	return 0;
}

void fermi_kms_resume(struct fermi_dev *fdev)
{
	if (!fdev || !fdev->kms) return;
	if (!no_evo) fermi_evo_init(fdev);
	fdev->kms->last_hpd = ~fermi_dp_hpd_mask(fdev);
	drm_kms_helper_hotplug_event(&fdev->kms->drm);
}

void fermi_kms_fini(struct fermi_dev *fdev)
{
	int i;
	if (!fdev || !fdev->kms) return;
	fermi_hpd_stop(fdev->kms);
	drm_kms_helper_poll_fini(&fdev->kms->drm);
	for (i = 0; i < (int)FERMI_HEADS; i++) {
		atomic_set(&fdev->kms->heads[i].vbl_on, 0);
		hrtimer_cancel(&fdev->kms->heads[i].vbl_timer);
	}
	drm_atomic_helper_shutdown(&fdev->kms->drm);
	fermi_evo_fini(fdev);
	drm_dev_unplug(&fdev->kms->drm);
	fdev->kms_active = 0; fdev->kms = NULL;
}
