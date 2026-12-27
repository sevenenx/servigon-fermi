# Servigon Fermi `v5.1` — Self-Healing, Locked-PRAMIN, `2×–32×` Faster & System Offload Dossier

> **Release Summary:** `fermi_drv v5.1` builds on the 100 % Pure FASM2 `v5.0` architecture (`0` driver `.c` files across Ring-0 and Ring-3, `0 % nouveau`, `0` proprietary blobs, `0 BAR3`, `0 RWX`, `0 AVX2`) and delivers four major engineering upgrades:
> 1. **Kernel-Serialized PRAMIN (`FERMI_IOC_PRAMIN_OP`):** Permanently eliminates the Ring-0 KMS ↔ Ring-3 `NV_PBUS_BAR0_WIN (0x001700)` hardware window race under dual `1920×1200@60 Hz` DisplayPort scanout via `FDEV_DISP_LOCK` + strict `< 0x20000000` display-VRAM isolation (`kmod/fermi_bridge_pramin.asm`).
> 2. **Watchdog Self-Healing & Instant Lifecycle (`BUG-1`–`BUG-3`):** Automatic `< 10 ms` channel-0 soft-reset on fence timeout, `< 5 ms` `SIGTERM`/`--shutdown` via `signalfd4`, daemon ABI `0x0510` telemetry & `(deleted)` binary detection in `fermi-smi`.
> 3. **Zero-Socket SHM Ring & 4 MiB PCIe GTT Staging (`1.8×–76.9×` Live Speedup):** Lockless `256 KiB` `memfd` command ring, persistent `4 MiB` GTT DMA staging, 7-slot CB0 + `0x9197` state-delta cache, 2D dirty-rect scissor/detile, and double-buffered `RT0_A/B` (`7.7 → 124.4 / 247.4 FPS` on 720p 64-draw 3D end-to-end).
> 4. **Firefox & Safe System-Wide GPU Offload:** Dual-socket `--xdg-sock` (`$XDG_RUNTIME_DIR/fermi_drv.sock` + `/tmp/fermi_drv.sock`), 100 % Pure FASM2 `libwayland-egl.so.1`, WebGL 2 / GLES 3.0 sync & blit exports, `fermi_prime_present_dmabuf`, and `install_system_offload.sh` (Vulkan/VA-API/VDPAU/`fermi-firefox` without modifying system Mesa `libGL`/`libEGL`).

---

## Documents in This Release Folder

1. **[`01_v51_architecture_and_2x_perf.md`](01_v51_architecture_and_2x_perf.md)** — Lockless `256 KiB` `memfd` SHM command ring, `4 MiB` persistent GTT staging, `0x9197` state-delta cache, 2D dirty-rect scissor/detile, double-buffered `RT0_A/B`, and honest live GF108M `v5.0` vs `v5.1` benchmarks.
2. **[`02_pramin_lock_and_postmortems.md`](02_pramin_lock_and_postmortems.md)** — Complete forensic post-mortem of the Ring-0↔Ring-3 `0x001700` PRAMIN hardware race, how `FERMI_IOC_PRAMIN_OP` (`0xC0184608`) fixes it permanently, plus `BUG-1`/`BUG-2`/`BUG-3` and static CFG cycle elimination.
3. **[`03_safety_first_workflow_and_chaos.md`](03_safety_first_workflow_and_chaos.md)** — The permanent 4-step **Safety-First Hardware Workflow** (offline/mock & static verification before live silicon), `C1–C6` chaos & self-healing verification gates, 1-second GRUB failsafe (`fermi.noboot` / `fermi.noevo`), and `fermi-logbook`.
4. **[`04_firefox_and_system_offload.md`](04_firefox_and_system_offload.md)** — Dual-socket Wayland/XDG integration, `libwayland-egl.so.1`, WebGL 2 / GLES 3.0, zero-copy `fermi_prime_present_dmabuf`, safe system-wide Vulkan/VA-API/VDPAU offload, and honest Ubuntu Snap Firefox vs Mozilla `.deb` sandbox behavior.

*For the `v5.0` 100 % FASM2 migration dossier, see [`../v5.0/README.md`](../v5.0/README.md).*

---

## `v5.1` Architecture Overview (Zero Cross-Ring `0x1700` Race)

```mermaid
flowchart TD
    subgraph Apps["Standard Linux & Desktop Applications"]
        A1["OpenGL 4.5 / GLX / WebGL 2 / GLES 3.0 / Wayland EGL"]
        A2["Vulkan 1.1+ / DXVK (26 extensions) / VA-API / VDPAU"]
        A3["CAD / Compute / CUDA / Native libfermi Clients"]
    end

    subgraph R3["100 % Pure FASM2 Ring-3 Stack (34 targets, 37 sm_21 kernels, 0 driver .c)"]
        L["Drop-In PIC .so Libraries<br/>libGL | libGLESv2 (WebGL2) | libEGL | libwayland-egl.so.1<br/>libgbm | libvulkan_fermi | libcuda | fermi_drv_video | libvdpau_fermi"]
        CORE["libfermi.so v5.1<br/>256 KiB memfd SHM Ring | 4 MiB Persistent GTT Staging<br/>7-Slot CB0 + State-Delta Cache | 2D Dirty-Rect | RT0_A/B Swap"]
        DM["fermi-daemon v5.1 (ABI 0x0510, signalfd4)<br/>Dual-Socket (--xdg-sock + /tmp) | Watchdog Soft-Reset (&lt;10 ms)<br/>Zero Direct 0x1700 Writes (Routes PRAMIN via FERMI_IOC_PRAMIN_OP)"]
    end

    subgraph R0["100 % Pure FASM2 Ring-0 Micro-Bridge (kmod/, 22 .asm modules, 0 .c)"]
        KO["fermi_bridge.ko v5.1 (0 objtool warnings, 0 BAR3)<br/>FDEV_DISP_LOCK Serialized PRAMIN (KMS Scanout + FERMI_IOC_PRAMIN_OP)<br/>Hard &lt; 0x20000000 Display-VRAM Fence | 40-bit DMA-BUF GTT | MSI"]
    end

    subgraph HW["NVIDIA GF108M Silicon (PCI 0000:01:00.0, 96 Cores, 1.0 GiB VA)"]
        GPU["PFIFO | PGRAPH 0x9197 | Compute 0x90C0 | M2MF 0x9039 | Dual-DP EVO"]
    end

    Apps --> L --> CORE
    CORE -- "Lockless memfd SHM Ring + Dual Unix Socket" --> DM
    DM -- "/dev/fermi0 FERMI_IOC_PRAMIN_OP + MSI + GTT" --> KO
    KO -- "Serialized NV_PBUS_BAR0_WIN (0x001700)" --> GPU
```

---

## Safe Controlled Upgrade Procedure (Offline Verify → Install → Reboot)

```bash
# 1. Build & statically verify 100 % offline (0 live GPU hardware access)
make build build-kmod
make line-check
python3 -B tests/test_r1_kmod_build.py
python3 -B tests/test_v51_chaos_events.py

# 2. Controlled system installation (installs kmod v5.1, auto-rebuild hooks, 1s GRUB failsafe, logbook)
sudo ./tools/install_hw_helper.sh && ./tools/install_hw_helper.sh --verify

# 3. Optional: safe system-wide Vulkan/VA-API/VDPAU + fermi-firefox wrapper (leaves GNOME Mesa intact)
sudo ./tools/install_system_offload.sh --install

# 4. Controlled reboot (1-second visible GRUB menu provides fermi.noboot / fermi.noevo failsafe)
#    After reboot, verify Ring-0 PRAMIN-LOCK and daemon ABI 0x0510:
./tools/fermi_logbook.sh && ./dist/fermi-smi
```
