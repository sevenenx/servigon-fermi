// SPDX-License-Identifier: MIT
/* fermi_bridge_conn.c - GF108M DP-1/DP-2/DP-3 Connectors, EDID & 500ms Live HPD Hotplug */
#include "fermi_bridge_kms.h"
#include <linux/moduleparam.h>

static int force_dp;
module_param(force_dp, int, 0644);
MODULE_PARM_DESC(force_dp, "Force virtual DP-1 connected for headless KMS testing (default 0)");

static void fermi_hpd_poll(struct work_struct *w)
{
	struct fermi_kms *kms = container_of(to_delayed_work(w), struct fermi_kms, hpd_work);
	u32 cur;

	if (!atomic_read(&kms->hpd_active))
		return;
	cur = fermi_dp_hpd_mask(kms->fdev);
	if (cur != kms->last_hpd) {
		dev_info(&kms->fdev->pdev->dev,
			 "fermi_bridge: live HPD 0x%x -> 0x%x (DP-1=%u DP-2=%u DP-3=%u)\n",
			 kms->last_hpd, cur, !!(cur & 1), !!(cur & 2), !!(cur & 4));
		kms->last_hpd = cur;
		drm_kms_helper_hotplug_event(&kms->drm);
	}
	schedule_delayed_work(&kms->hpd_work, msecs_to_jiffies(500));
}

static int fermi_conn_get_modes(struct drm_connector *c)
{
	struct fermi_conn_ctx *cc = container_of(c, struct fermi_conn_ctx, conn);

	if (cc->port.edid_valid) {
		const struct drm_edid *de = drm_edid_alloc(cc->port.edid, sizeof(cc->port.edid));
		int cnt = 0;

		if (de) {
			drm_edid_connector_update(c, de);
			cnt = drm_edid_connector_add_modes(c);
			drm_edid_free(de);
		}
		if (cnt > 0)
			return cnt;
	}
	drm_edid_connector_update(c, NULL);
	drm_add_modes_noedid(c, 1920, 1200);
	drm_set_preferred_mode(c, 1280, 720);
	return 1;
}

static enum drm_connector_status fermi_conn_detect(struct drm_connector *c, bool force)
{
	struct fermi_conn_ctx *cc = container_of(c, struct fermi_conn_ctx, conn);
	(void)force;
	if (fermi_dp_probe_port(cc->kms->fdev, &cc->port))
		return connector_status_connected;
	if (force_dp && cc->port.port_idx == 0)
		return connector_status_connected;
	return connector_status_disconnected;
}

static const struct drm_connector_helper_funcs fermi_conn_hfuncs = {
	.get_modes = fermi_conn_get_modes,
};

static const struct drm_connector_funcs fermi_conn_funcs = {
	.detect                 = fermi_conn_detect,
	.fill_modes             = drm_helper_probe_single_connector_modes,
	.destroy                = drm_connector_cleanup,
	.reset                  = drm_atomic_helper_connector_reset,
	.atomic_duplicate_state = drm_atomic_helper_connector_duplicate_state,
	.atomic_destroy_state   = drm_atomic_helper_connector_destroy_state,
};

int fermi_conns_init(struct fermi_kms *kms)
{
	struct drm_device *drm = &kms->drm;
	int i, err;

	for (i = 0; i < (int)FERMI_DP_PORTS; i++) {
		struct fermi_conn_ctx *cc = &kms->conns[i];
		cc->kms = kms;
		fermi_dp_init_port(&cc->port, i);
		err = drm_connector_init(drm, &cc->conn, &fermi_conn_funcs,
					 DRM_MODE_CONNECTOR_DisplayPort);
		if (err)
			return err;
		drm_connector_helper_add(&cc->conn, &fermi_conn_hfuncs);
		cc->conn.polled = DRM_CONNECTOR_POLL_HPD;
		err = drm_simple_encoder_init(drm, &cc->enc, DRM_MODE_ENCODER_TMDS);
		if (err)
			return err;
		cc->enc.possible_crtcs = (1U << FERMI_HEADS) - 1U;
		drm_connector_attach_encoder(&cc->conn, &cc->enc);
	}
	return 0;
}

void fermi_hpd_start(struct fermi_kms *kms)
{
	kms->last_hpd = fermi_dp_hpd_mask(kms->fdev);
	INIT_DELAYED_WORK(&kms->hpd_work, fermi_hpd_poll);
	atomic_set(&kms->hpd_active, 1);
	schedule_delayed_work(&kms->hpd_work, msecs_to_jiffies(500));
}

void fermi_hpd_stop(struct fermi_kms *kms)
{
	atomic_set(&kms->hpd_active, 0);
	cancel_delayed_work_sync(&kms->hpd_work);
}
