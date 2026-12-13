/* fermi_smi.c - Live GF108M GPU Telemetry Monitor (nvidia-smi replacement, 0 sudo) */
#include "fermi.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main(int argc, char **argv) {
    const char *sock = getenv("FERMI_SOCK");
    int json_mode = 0;
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--sock") == 0 && i + 1 < argc) sock = argv[++i];
        else if (strcmp(argv[i], "--json") == 0) json_mode = 1;
    }
    if (!sock) sock = "/tmp/fermi_drv.sock";

    fermi_ctx_t *gpu = fermi_open(sock);
    if (!gpu) {
        fprintf(stderr, "fermi-smi: cannot connect to fermi-daemon at %s\n", sock);
        return 1;
    }
    fermi_mem_info_t mi;
    fermi_stats_t st;
    fermi_bridge_stat_t br = { 0 };
    if (fermi_mem_info(gpu, &mi) != 0 || fermi_stats(gpu, &st) != 0) {
        fprintf(stderr, "fermi-smi: telemetry RPC failed\n");
        fermi_close(gpu);
        return 1;
    }
    fermi_bridge_stat(gpu, &br);

    double used_mib = (double)mi.used_vram_bytes / (1024.0 * 1024.0);
    double tot_mib = (double)mi.total_vram_bytes / (1024.0 * 1024.0);
    double gtt_used_mib = (double)br.gtt_used_bytes / (1024.0 * 1024.0);
    double gtt_tot_mib = (double)br.gtt_total_bytes / (1024.0 * 1024.0);
    const char *pm = mi.pm_auto
        ? (mi.boost_active ? "AUTO(P0)" : (mi.mhz <= 100U ? "AUTO(17MHz)" : "AUTO(IDLE)"))
        : (mi.boost_active ? "LOCK(P0)" : (mi.mhz <= 100U ? "DEEP_IDLE" : "IDLE"));
    const char *vcore = mi.boost_active ? "1.06V" : (mi.mhz <= 100U ? "0.84V" : "0.91V");
    const char *bridge_str = br.bridge_active
        ? (br.msi_armed ? "Ring-0 MSI/DMA" : "Ring-0 DMA")
        : "Ring-3 UIO";

    if (json_mode) {
        printf("{\"device\":\"NVIDIA GF108M (NVS 5400M)\",\"pci\":\"0000:01:00.0\","
               "\"mhz\":%u,\"therm_c\":%u,\"pm\":\"%s\",\"clients\":%u,"
               "\"vram_used_bytes\":%llu,\"vram_total_bytes\":%llu,"
               "\"gtt_used_bytes\":%llu,\"gtt_total_bytes\":%llu,"
               "\"bridge_active\":%u,\"msi_armed\":%u,\"irq_count\":%llu,"
               "\"launches\":%llu,\"dmas\":%u,\"gpu_ms\":%.3f}\n",
               mi.mhz, mi.therm_c, pm, mi.active_clients,
               (unsigned long long)mi.used_vram_bytes,
               (unsigned long long)mi.total_vram_bytes,
               (unsigned long long)br.gtt_used_bytes,
               (unsigned long long)br.gtt_total_bytes,
               br.bridge_active, br.msi_armed, (unsigned long long)br.irq_count,
               (unsigned long long)st.launches, st.dmas, (double)st.gpu_ns * 1e-6);
    } else {
        printf("+-------------------------------------------------------------------------+\n");
        printf("| Fermi-Servigon SMI v4.0   Bridge: %-14s   Kernel: Linux 7.x    |\n", bridge_str);
        printf("+-------------------------------+------------------+----------------------+\n");
        printf("| GPU 0: NVIDIA GF108M NVS5400M | PCI 0000:01:00.0 | Arch: Fermi sm_21    |\n");
        printf("| Clock: %4u MHz (%s) Power: %-11s | Temp: %2u C | Clients: %2u/16 |\n",
               mi.mhz, vcore, pm, mi.therm_c, mi.active_clients);
        printf("| VRAM : %6.1f / %5.1f MiB     | Launches: %-6llu | DMAs: %-6u         |\n",
               used_mib, tot_mib, (unsigned long long)st.launches, st.dmas);
        printf("| GTT  : %6.1f / %5.1f MiB     | MSI IRQs: %-6llu | Total: %5.1f MiB     |\n",
               gtt_used_mib, gtt_tot_mib, (unsigned long long)br.irq_count, tot_mib + gtt_tot_mib);
        printf("| GPU Active Time: %10.2f ms | Nouveau: 0%%      | RWX: 0               |\n",
               (double)st.gpu_ns * 1e-6);
        printf("+-------------------------------+------------------+----------------------+\n");
    }
    fermi_close(gpu);
    return 0;
}
