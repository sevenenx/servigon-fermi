/* fermi_display.c - Ring-3 GF108M Display / DCB / HPD / DP-AUX / I2C / Link-Training CLI */
#include "fermi.h"
#include "fermi_disp_dcb.h"
#include "fermi_disp_dp.h"
#include "fermi_disp_evo.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static void _print_json(const fdcb_info_t *dcb, uint32_t cap, uint32_t ch0, uint32_t ch1,
                        uint32_t ch2, uint32_t g0, uint32_t g1, const uint32_t sor[4],
                        const fdp_port_state_t ports[FDP_MAX_PORTS]) {
    printf("{\"pdisp_cap\":\"0x%08x\",\"evo_class\":\"0x%04x\",\"evo_ch\":[%u,%u,%u],"
           "\"gpio_ext\":[\"0x%08x\",\"0x%08x\"],\"sor_pwr\":[\"0x%08x\",\"0x%08x\",\"0x%08x\",\"0x%08x\"],"
           "\"dcb_ver\":\"0x%02x\",\"connectors\":[",
           cap, cap >> 16, ch0, ch1, ch2, g0, g1, sor[0], sor[1], sor[2], sor[3], dcb->dcb_ver);
    for (uint32_t i = 0; i < dcb->n_conns; i++) {
        const fdcb_conn_t *c = &dcb->conns[i];
        printf("%s{\"idx\":%u,\"type\":\"%s\",\"raw_type\":%u,\"hpd\":%u,\"hpd_gpio\":%u}",
               i ? "," : "", c->idx, fdcb_conn_type_name(c->type), c->type, c->hpd, c->hpd_gpio);
    }
    printf("],\"outputs\":[");
    for (uint32_t i = 0; i < dcb->n_outs; i++) {
        const fdcb_out_t *o = &dcb->outs[i];
        printf("%s{\"idx\":%u,\"type\":\"%s\",\"conn\":%u,\"i2c\":%u,\"ors\":%u}",
               i ? "," : "", o->idx, fdcb_out_type_name(o->type), o->conn_idx, o->i2c_idx, o->ors);
    }
    printf("],\"dp_aux\":[");
    for (int p = 0; p < FDP_MAX_PORTS; p++) {
        const fedid_info_t *e = &ports[p].edid;
        printf("%s{\"ch\":%d,\"hpd\":%d,\"sink\":%d,\"stat\":\"0x%08x\",\"edid_valid\":%d,"
               "\"mfg\":\"%s\",\"model\":\"%s\",\"serial\":\"%s\",\"w\":%u,\"h\":%u,\"hz\":%u}",
               p ? "," : "", p, ports[p].hpd_high, (int)ports[p].sink_type, ports[p].aux_stat,
               e->valid, e->valid ? e->mfg : "", e->model, e->serial, e->hactive, e->vactive, e->refresh_hz);
    }
    printf("]}\n");
}

static void _watch_hpd(fermi_ctx_t *gpu, int secs) {
    int prev[FDP_MAX_PORTS] = { -1, -1, -1 };
    for (int t = 0; t < secs * 2; t++) {
        for (int p = 0; p < FDP_MAX_PORTS; p++) {
            int gh = 0; uint32_t st = 0;
            int h = fdp_read_hpd(gpu, p, &gh, &st);
            if (h != prev[p]) {
                printf("HPD[DP-%d] t=%.1fs: hpd=%d (gpio=%d aux_stat=0x%08x)\n",
                       p + 1, t * 0.5, h, gh, st);
                fflush(stdout);
                prev[p] = h;
            }
        }
        usleep(500000);
    }
}

int main(int argc, char **argv) {
    const char *sock = getenv("FERMI_SOCK");
    if (!sock) sock = "/tmp/fermi_drv.sock";
    const char *vbios = "/var/lib/fermi-drv/gf108m_vbios.rom";
    int as_json = 0, do_aux = 1, do_evo = 0, do_train = 0, watch_s = 0, use_1080p = 0;
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--json") == 0) as_json = 1;
        else if (strcmp(argv[i], "--no-aux") == 0) do_aux = 0;
        else if (strcmp(argv[i], "--evo-test") == 0) do_evo = 1;
        else if (strcmp(argv[i], "--train") == 0) do_train = 1;
        else if (strcmp(argv[i], "--1080p") == 0) use_1080p = 1;
        else if (strcmp(argv[i], "--watch-hpd") == 0 && i + 1 < argc) watch_s = atoi(argv[++i]);
        else if (strcmp(argv[i], "--sock") == 0 && i + 1 < argc) sock = argv[++i];
        else if (strcmp(argv[i], "--vbios") == 0 && i + 1 < argc) vbios = argv[++i];
    }
    fdcb_info_t dcb;
    if (fdcb_parse_vbios(vbios, &dcb) != 0) { fprintf(stderr, "fermi-display: bad VBIOS %s\n", vbios); return 1; }
    fermi_ctx_t *gpu = fermi_open(sock);
    if (!gpu) { fprintf(stderr, "fermi-display: cannot connect to %s\n", sock); return 2; }
    if (watch_s > 0) { _watch_hpd(gpu, watch_s); fermi_close(gpu); return 0; }

    uint32_t cap = 0, ch0 = 0, ch1 = 0, ch2 = 0, g0 = 0, g1 = 0, sor[4] = { 0 };
    fermi_disp_rd32(gpu, 0x610000U, &cap);
    fermi_disp_rd32(gpu, 0x610200U, &ch0);
    fermi_disp_rd32(gpu, 0x610210U, &ch1);
    fermi_disp_rd32(gpu, 0x610220U, &ch2);
    fermi_disp_rd32(gpu, 0x00E104U, &g0);
    fermi_disp_rd32(gpu, 0x00E108U, &g1);
    for (int s = 0; s < 4; s++) fermi_disp_rd32(gpu, 0x61C004U + (uint32_t)s * 0x800U, &sor[s]);

    fdp_port_state_t ports[FDP_MAX_PORTS];
    memset(ports, 0, sizeof(ports));
    if (do_aux) {
        for (int p = 0; p < FDP_MAX_PORTS; p++) {
            fdp_probe_port(gpu, p, &ports[p]);
            if (do_train && ports[p].sink_type == FDP_SINK_DP) {
                uint32_t pclk = ports[p].edid.valid ? ports[p].edid.pclk_khz : 154000U;
                fdp_train_link(gpu, &ports[p], pclk);
            }
        }
    }

    if (do_evo) {
        fevo_mode_t mode;
        int sink = -1;
        for (int p = 0; p < FDP_MAX_PORTS; p++) if (ports[p].edid.valid) { sink = p; break; }
        if (sink >= 0) fevo_mode_from_edid(&ports[sink].edid, &mode);
        else if (use_1080p) fevo_mode_1080p(&mode);
        else fevo_mode_720p(&mode);
        fevo_report_t er;
        int rc = fevo_run_scanout_test(gpu, &mode, (sink >= 0) ? (sink + 1) : 1, sink >= 0, &er);
        if (rc != 0) { fprintf(stderr, "fermi-display: EVO scanout test failed (%d)\n", rc); fermi_close(gpu); return 3; }
        printf("EVO_TEST_OK class=0x%04x mode=%ux%u@%ukHz core_dw=%u base_dw=%u "
               "curs_ch=(0x%x->0x%x->0x%x) head0_rg=(0x%x,0x%x) pos=(%u,%u) flips=%u sink=%d\n",
               er.evo_class, er.mode.hactive, er.mode.vactive, er.mode.pclk_khz,
               er.core_pb_dwords, er.base_pb_dwords, er.curs_ch_before, er.curs_ch_active,
               er.curs_ch_after, er.head0_rg_ctrl, er.head0_rg_size,
               er.head0_hline, er.head0_vline, er.flips_ok, er.sink_connected);
    } else if (as_json) {
        _print_json(&dcb, cap, ch0, ch1, ch2, g0, g1, sor, ports);
    } else {
        printf("=== Fermi-Servigon GF108M Display Engine (NV_PDISP EVO 0x%04X, DCB 0x%02X) ===\n", cap >> 16, dcb.dcb_ver);
        printf("  PDISP_CAP=0x%08x  EVO_CH[0..2]=(0x%08x, 0x%08x, 0x%08x)\n", cap, ch0, ch1, ch2);
        printf("  PMGR_GPIO_EXT=(0x%08x, 0x%08x)  SOR_PWR[0..3]=(0x%x,0x%x,0x%x,0x%x)\n", g0, g1, sor[0], sor[1], sor[2], sor[3]);
        printf("  Physical Connectors (%u):\n", dcb.n_conns);
        for (uint32_t i = 0; i < dcb.n_conns; i++)
            printf("    CONN[%u]: %-7s (type=0x%02x, hpd=0x%02x, gpio=%u) %s\n", dcb.conns[i].idx,
                   fdcb_conn_type_name(dcb.conns[i].type), dcb.conns[i].type, dcb.conns[i].hpd, dcb.conns[i].hpd_gpio,
                   (dcb.conns[i].type == 0x40 || dcb.conns[i].type == 0x00) ? "[i915-muxed: PROTECTED]" : "[GF108M-direct]");
        for (int p = 0; p < FDP_MAX_PORTS; p++) {
            const char *kind = ports[p].sink_type == FDP_SINK_DP ? "DP" : (ports[p].sink_type == FDP_SINK_TMDS ? "TMDS/DVI" : "disconnected");
            if (ports[p].edid.valid)
                printf("  DP-%d (SOR%u/AUX%u/GPIO%u): CONNECTED [%s] %s %s (%s) %ux%u@%uHz pclk=%ukHz%s\n",
                       p + 1, ports[p].sor_idx, ports[p].aux_ch, ports[p].hpd_gpio, kind,
                       ports[p].edid.mfg, ports[p].edid.model, ports[p].edid.serial,
                       ports[p].edid.hactive, ports[p].edid.vactive, ports[p].edid.refresh_hz, ports[p].edid.pclk_khz,
                       ports[p].trained_ok ? " [LINK-TRAINED]" : "");
            else
                printf("  DP-%d (SOR%u/AUX%u/GPIO%u): %s (HPD=%d, AUX_STAT=0x%08x)\n",
                       p + 1, ports[p].sor_idx, ports[p].aux_ch, ports[p].hpd_gpio, kind, ports[p].hpd_high, ports[p].aux_stat);
        }
    }
    fermi_close(gpu);
    return 0;
}
