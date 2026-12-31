# Servigon Fermi `6.0` — 100 % Pure FASM2 Full Ring-0 Linux 7.x DRM/KMS & Render Node Dossier

> **Release Summary:** `fermi_drv 6.0` evolves the 100 % Pure FASM2 driver stack into a **Full Ring-0 Linux `7.x` GPU kernel driver** (`27` pure FASM2 `.asm` modules in `kmod/fermi_bridge.ko`, `0` `.c` driver files, `0 % nouveau`, `0` proprietary blobs, `0` BAR3, `0` RWX, `0` AVX2). The Ring-3 `fermi-daemon` process is eliminated in normal operation: standard applications, Vulkan 1.1+, OpenGL 4.5, WebGL 2 / Firefox, VA-API, VDPAU, CUDA, and native `libfermi.so` clients talk directly to **`/dev/dri/renderD*`** (`DRM_RENDER_ALLOW`) and **`/dev/fermi0`** over Ring-0 ioctls.

---

## Documents in This Release Folder

1. **[`01_full_ring0_architecture_and_perf.md`](01_full_ring0_architecture_and_perf.md)** — Full Ring-0 engine architecture (`PFIFO`, `PM`, `Userptr DMA`, `Per-FD VRAM Heap`, `DRM Render Node`) and **live GF108M silicon benchmarks vs `v5.1`**: **`1.64×` faster sync submit (`10.46 µs`), `7.3×` faster async batch (`2.35 µs`), `+40 %` write (`1,901.7 MB/s`), `+48 %` read (`1,907.4 MB/s`), and `7.33×` less RAM (`48 KiB`, `-86 %`, `0` `fermi-daemon`)**.
2. **[`02_lock_hierarchy_and_safety_verification.md`](02_lock_hierarchy_and_safety_verification.md)** — Strict 5-level Ring-0 lock hierarchy (`PFIFO -> PM -> DISP -> GTT -> FCTX`), zero-SSE / zero-red-zone / `<= 1024 B` kernel frame invariants, automatic `SIGKILL` VRAM/DMA reclamation, and 100 % offline verification gates.
3. **[`03_drm_render_node_and_zero_daemon_upgrade.md`](03_drm_render_node_and_zero_daemon_upgrade.md)** — How `/dev/dri/renderD*` (`DRM_IOCTL_FERMI_*`) unlocks sandboxed Wayland & browser clients, cold-boot one-shot `fermi-engine-init` handoff, 1-second GRUB failsafe, and safe controlled upgrade commands.
4. **[`04_release_history_and_benchmarks.md`](04_release_history_and_benchmarks.md)** — Living version-by-version RAM footprint (`v4.2 → v6.0.3`), live GF108M silicon benchmark ledger (`push_us`, `MB/s`, `GFLOPS`, `FPS`, idle `°C`), and template for all future releases.

---

## Full Ring-0 `6.0` Architecture (Zero `fermi-daemon`, Zero Ring-3 MMIO)

```mermaid
flowchart TD
    subgraph Apps["Standard Linux, CAD, Video & Browser Applications"]
        A1["OpenGL 4.5 / GLX / WebGL 2 / GLES 3.0 / Wayland EGL"]
        A2["Vulkan 1.1+ DXVK / VA-API 1.20 / VDPAU / Firefox"]
        A3["CAD / CUDA / Native libfermi.so v6.0 / fermi-smi v6.0"]
    end

    subgraph R3["Thin 100 % Pure FASM2 User Libraries (0 daemon, 0 Ring-3 BAR0 MMIO)"]
        L["Drop-In PIC .so Libraries<br/>libGL | libGLESv2 | libEGL | libwayland-egl | libgbm<br/>libvulkan_fermi | libcuda | fermi_drv_video | libvdpau_fermi"]
        CORE["libfermi.so v6.0<br/>Auto-Selects Direct Ring-0 (/dev/fermi0 or /dev/dri/renderD*)<br/>7-Slot CB0 + State-Delta Cache + 2D Dirty-Rect + Zero-Copy Userptr"]
    end

    subgraph R0["100 % Pure FASM2 Full Ring-0 Kernel Driver: fermi_bridge.ko v6.0 (27 .asm modules)"]
        DRM["Atomic Dual-DP 1920x1200@60Hz KMS + /dev/dri/renderD* (7 DRM_RENDER_ALLOW IOCTLs)"]
        ENG["PFIFO Submit + Adaptive Spin / Direct Kernel MSI Wait + <10ms Watchdog"]
        UPTR["Zero-Copy pin_user_pages_fast() Scatter-Gather 0x9039 M2MF DMA"]
        PM["Ring-0 PowerMizer (17 <-> 540 <-> 1575 MHz) + Quiesced 75/68C Hysteresis + 5-Pin GPIO VID"]
        HEAP["Per-FD 432 MiB Gap-Safe Linear VRAM (+48 MiB Tiled) + 512 MiB 40-bit PCIe GTT + PRAMIN-LOCK"]
    end

    subgraph HW["NVIDIA GF108M Silicon (PCI 0000:01:00.0, 96 Cores, 1.0 GiB VA)"]
        GPU["PFIFO | PGRAPH 0x9197 | Compute 0x90C0 | M2MF 0x9039 | Dual-DP EVO"]
    end

    Apps --> L --> CORE
    CORE -- "Direct Ring-0 IOCTL (0 IPC hops, 0 daemon)" --> DRM
    DRM --> ENG & UPTR & PM & HEAP
    ENG & UPTR & PM & HEAP --> GPU
```

---

## Safe Controlled Upgrade Procedure (Offline Verify → Install → Reboot)

```bash
# 1. Build & verify 100 % offline (0 live GPU writes)
make build build-kmod
make line-check
python3 -B tests/test_v60_ring0_offline.py

# 2. Controlled system installation (installs 27-module kmod v6.0, cold-boot pre-init, 1s GRUB failsafe)
sudo ./tools/install_hw_helper.sh && ./tools/install_hw_helper.sh --verify

# 3. Update user drop-ins (automatically disables legacy fermi-daemon.service once v6.0 is booted!)
./tools/install_dropin_user.sh

# 4. Controlled reboot (1-second GRUB failsafe menu: fermi.noboot / fermi.noevo)
#    After reboot, verify Full Ring-0 v6.0 (0 daemon processes) & benchmark vs v5.1:
./tools/fermi_logbook.sh && ./dist/fermi-smi
python3 -B tools/bench_v60_vs_v51.py
```
