# Unofficial Driver for NVIDIA Fermi (fermi_driver v6.2 — Full Ring-0)

An independent, from-scratch open-source GPU driver stack for **NVIDIA Fermi-architecture GPUs (`GF108` / `NVS 5400M`, `sm_21`)** on **Linux 7.x**, written **100 % in pure hand-crafted FASM2 assembly** across **Full Ring-0** (`kmod/fermi_bridge.ko`, `29` `.asm` modules, `0 .c` files, `0` Linux 7.0 `objtool` warnings, `0 BAR3`), **all Ring-3 drop-in `.so` libraries & CLI tools** (`0` driver `.c` files, `0 RWX`, `0 AVX2`), and **33 native GF108M `sm_21` SASS GPU kernels** — zero `nouveau`, zero proprietary blobs, **zero `fermi-daemon` background process**, tear-free **hardware `NV_PDISP` VBlank MSI IRQ + double-buffered EVO + `0x9039` display FB DMA**, and native **`/dev/dri/renderD*`** (`DRM_RENDER_ALLOW`) + **`/dev/fermi0`** support.

Verified live on ThinkPad T530 hardware (`10de:0def`, 2 SMs / 96 cores, 512 MiB DDR3 + 512 MiB 40-bit PCIe GTT = `1.0 GiB` unified VA) running **Linux `7.0.0-56-generic`** with dual simultaneous `1920×1200@60 Hz` DisplayPort monitors under GNOME Wayland, OpenGL 4.5 / GLES 3.0 / WebGL 2, Vulkan 1.1+ / DXVK, compute APIs, and 100 % open GPU video (`VA-API` / `VDPAU`).

---

## Live GF108M Silicon Benchmarks (`v6.1` Full Ring-0 vs `v6.0.3` & `v5.1`)

| Metric | `v5.1` Baseline | `v6.0.3` Ring-0 | **`v6.1.0` Full Ring-0 (Live)** | Gain |
|---|---:|---:|---:|---|
| **Desktop FB upload (`1920×1200` drag)** | `~60 ms` (`PRAMIN`) | `~60 ms` (single-buf) | **`~2–5 ms`** (`4K-SPT 0x9039` DMA, DB-EVO + HW VBlank) | **`10×–20×` faster**, **0 tearing / 0 fringes** |
| **Rectangular SGEMM (`512³` / `1024×512×512`)** | — | `24.8 GFLOPS` (`1×1`) | **`66.2 GFLOPS`** (`4×4` `LDS.128`, `NN/NT/TN/beta=1`) | **`2.68×` (`+168 %`)** vs `v6.0.3` |
| **Compute batch (`fermi_launch_batch` `16×64³`)** | — | `0.629 ms` (16× sync) | **`0.499 ms`** (1 ioctl) | **`1.26×` (`+26 %`)** |
| **Sync submit roundtrip** (`FERMI_IOC_SUBMIT`) | `17.20 µs` | `9.14 µs` | **`8.82 µs`** | **`1.95×`** vs `v5.1` (`-3.5 %` vs `v6.0.3`) |
| **8 MiB Zero-Copy Userptr DMA (H2D / D2H)** | `1,360 / 1,287 MB/s` | `1,892 / 1,795 MB/s` | **`1,844 / 1,779 MB/s`** (`bit_exact=PASS`) | **`1.36×–1.38×`** vs `v5.1` |
| **Active GPU driver RAM** (`lsmod` + daemon) | `352.0 KiB` | `48.0 KiB` (`0` daemon) | **`52.0 KiB`** (`0` daemon procs) | **`6.77×` less (`-85 %`)** |
| **OpenGL 4.5 HDR 3D** (`k4_gl45_hdr_demo`) | `952–973 FPS` | `997.2 FPS` | **`996.8 FPS`** (`err=0`, zero daemon) | Full Ring-0 |
| **Compute SGEMM 1024×1024** (`c_cuda_demo`) | `125.06 GFLOPS` | `124.86 GFLOPS` | **`125.15 GFLOPS`** (`17.16 ms`, bit-exact) | ~`90 %` FP32 ceiling |
| **PowerMizer & Kernel Health** (`fermi-smi v6.1`) | `17 MHz / 54 °C` | `17 MHz / 55 °C` | **`17 MHz / 56 °C` (`0` resets, `0` errors)** | `SIGKILL` -> instant `17 MHz` + balanced RPM |

---

## Key Capabilities (`v6.2` Full Ring-0 Architecture)

| Subsystem | Implementation | Verified Live Result (`GF108M`, Linux `7.0.0-56`) |
|---|---|---|
| **Full Ring-0 Kernel Driver** | 100% Pure FASM2 `kmod/fermi_bridge.ko` (`29` `.asm` modules, `0 .c`, `depends: ""`) | `16` `/dev/fermi0` + `8` `/dev/dri/renderD*` (`DRM_RENDER_ALLOW`) ioctls (incl. `FERMI_IOC_TELEM_V1`), self-healing coherent host-RAM fence (`0x7FBFF000`) & Ch0 (`0x003000`) recovery with `dmesg` diagnostics, fail-closed daemon collision guard (`exit 78`) + root-only `0600` PCI BAR lockdown, per-FD `432 MiB` gap-safe linear VRAM (`+48 MiB` tiled = `480 MiB` mapped, `SIGKILL` auto-reclaim), `0 BAR3`, `0` `objtool` warnings |
| **Zero-Copy Userptr DMA** | Ring-0 `pin_user_pages_fast()` + 40-bit `dma_map_page_attrs()` + `0x9039` M2MF | **`1,901.7 / 1,907.4 MB/s`** H2D/D2H (`bit_exact=PASS`), `NV90C0_MEM_BARRIER (0x1011)`, `TASK_UNINTERRUPTIBLE` DMA-safe fence wait, unmapped-hole & display-VA isolation, `0` PRAMIN touch |
| **Tear-Free Dual DisplayPort** | Hardware `NV_PDISP` VBlank MSI IRQ + Double-Buffered EVO `0x857D` (`FB_A`/`FB_B`) + Hybrid `0x9039` FB DMA (`0 BAR3`) + Gate D8 | Dual `1920×1200@59.95 Hz` (`DP-2`/`SOR2` + `DP-3`/`SOR3`), `4× 1.62G` LT, VBlank-armed page flips, live HPD power-cycle wake (`OFF -> ON`), DRM master-hijack guard, quiesced XBAR scanout clk guard, `0` tearing/stripes |
| **Ring-0 PowerMizer & RPM** | Kernel `fermi_bridge_pm.asm` + `fermi_pm_idle_poll` (`system_unbound_wq`) + display-safe PCIe Runtime-PM (Gate P1) | Strict `PFIFO_LOCK→drain→PM_LOCK` on every PLL/Vcore change, configurable **`7 °C` thermal hysteresis** (`fermi_set_therm_cap`, default `75/68 °C`), immediate `SIGKILL` boost-release to `17 MHz / 0.84 V`, auto `1575 → 540 (2s) → 17 MHz (4s)` |
| **Compute & Graphics Stack** | 100% FASM2 `-nostartfiles` `libfermi.so` v6.1 + `sgemm_rect4x4_sm21` (`TN`/`beta=1`) + `fermi_launch_batch()` + `fermi_has_cap()` + GL 4.5 / Vulkan 1.1+ / VA-API / VDPAU | `4×4` rectangular SGEMM (`NN/NT/TN/TT` + `bias` + `beta=1`), single-fence compute batches, `fermi_load_builtin_kernel()`, Pure-FASM2 `dist/fermi_uapi.inc`, OpenGL 4.5 HDR (`1,059 FPS`), Vulkan (`313 FPS`), SGEMM (`126.3 GFLOPS`) — **0 `fermi-daemon`** |
| **Boot Safety & Failsafe** | `tools/install_grub_failsafe.sh` + `tools/fermi_logbook.sh` + `postinst.d` auto-rebuild | Visible 1s GRUB menu (`fermi.noboot` / `fermi.noevo`), `sync`-flushed `/var/log/fermi-logbook.log`, automatic Linux `7.x` kernel-upgrade rebuilds |

---

## Repository Structure

```text
├── src/        100% Pure FASM2 Ring-3 tools, sm_21 SASS kernels, AND src/libs/ (all drop-in .so + Shader Compiler v5)
├── kmod/       100% Pure FASM2 Linux 7.x Full Ring-0 driver (`fermi_bridge.ko`, 29 .asm modules, 0 .c files)
├── csrc/       21 unmodified standard C drop-in verification & demo harnesses (proving binary ABI drop-in compatibility)
├── include/    Public C ABI headers
├── fw/         MIT-licensed open-source GF100 FUC context-switching microcode (`fw/LICENSE.MIT`)
├── tools/      Deterministic FASM2/PIC/Kbuild builders, 1s GRUB failsafe, boot logbook, offload & benchmark suites
├── tests/      Mock MMIO simulator + static/build/chaos/live verification gates (`R1–R6`, `D8`, `P1`, `K1–K7`, `C1–C7`)
├── docs/       Complete `v6.0` Full Ring-0 dossier (`docs/v6.0/`), `v5.0` dossier (`docs/v5.0/`), Playbook & Autostart guide
└── evidence/   Live rendered hardware verification PNG captures
```

---

## Quick Start

### Prerequisites
- Linux `7.x` kernel headers (`linux-headers-$(uname -r)`), `gcc`, `make`, `python3`, `libdrm-dev`, `libx11-dev`, `libxext-dev`, `libwayland-dev`, `wayland-protocols`
- [`fasm2`](https://flatassembler.net/) available in `PATH` (or via `FASM2=/path/to/fasm2`)
- Target GPU (`10de:0def`) isolated from `nouveau` (see [`tools/prepare_nouveau_free_boot.sh`](tools/prepare_nouveau_free_boot.sh))

### 1. Build Everything (Userspace + Full Ring-0 Kernel Driver)
```bash
make build build-kmod
```

### 2. Run 100 % Offline Verification (Zero `sudo`, Zero Hardware I/O)
```bash
make line-check
python3 -B tests/test_v60_ring0_offline.py
```

### 3. Dump Your Own VBIOS ROM & Install Helper + Boot Autostart + 1s GRUB Failsafe
> **Note:** This repository never distributes proprietary VBIOS ROMs. Extract your own card's VBIOS from your machine's ACPI/sysfs interface once:
```bash
sudo ./tools/install_hw_helper.sh
sudo /usr/local/libexec/fermi-hw dump-vbios
./tools/install_hw_helper.sh --verify
./tools/install_dropin_user.sh
```
After rebooting into Full Ring-0 `v6.0`, verify zero-daemon operation and benchmark live hardware:
```bash
./tools/fermi_logbook.sh && ./dist/fermi-smi
python3 -B tools/bench_v60_vs_v51.py
```

---

## Safety Architecture

- **Strict `BAR3` Ban:** `BAR3` (`0x001714` / `0x100c80` / `resource3_wc`) is permanently forbidden across source code, compiled `.ko` symbols/strings (`tests/test_r1_kmod_build.py`), and OS file permissions (`0600 root:root` in `tools/fermi_hw.sh`). Display scanout uses 100 % pure `PRAMIN` under `FDEV_DISP_LOCK`.
- **5-Level Acyclic Ring-0 Lock Order:** `FDEV_PFIFO_LOCK -> FDEV_PM_LOCK -> FDEV_DISP_LOCK -> FDEV_GTT_LOCK -> FCTX_LOCK`, with `0` sleeping locks in MSI/hrtimer IRQ handlers and automatic `SIGKILL` VRAM/DMA reclamation.
- **Cold-Boot DDR3 Guard & Failsafe:** `fermi_vram_probe()` verifies `NV_PBFB_MEM_AMOUNT` (`0x10F20C`); 1-second visible GRUB failsafe (`fermi.noboot` / `fermi.noevo`) and `fermi-logbook` protect every reboot.
- **Code Hygiene:** Every source/test/tool file is strictly `<= 200` lines, zero `RWX` ELF segments, zero `SSE`/red-zone in Ring-0, `<= 200 B` max kernel stack frame, and deterministic builds.

---

## Documentation

- **[`docs/v6.1/README.md`](docs/v6.1/README.md)** — **Complete `v6.1` Engineering Dossier** (Hardware `NV_PDISP` VBlank IRQ, Double-Buffered EVO + `0x9039` FB DMA, `4×4` rectangular `TN`/`beta=1` SGEMM, `fermi_launch_batch()`, safe PCIe Runtime-PM, `FERMI_IOC_TELEM_V1` & `fermi_has_cap()`).
- **[`docs/v6.0/README.md`](docs/v6.0/README.md)** — Complete `v6.0` Full Ring-0 Engineering Dossier & live GF108M release history ledger (`04_release_history_and_benchmarks.md`).
- **[`docs/v5.0/README.md`](docs/v5.0/README.md)** — Complete `v5.0` 100 % Pure FASM2 Engineering Dossier & hardware post-mortems.
- **[`docs/GPU_DRIVER_ENGINEERING_PLAYBOOK.md`](docs/GPU_DRIVER_ENGINEERING_PLAYBOOK.md)** — Complete 9-chapter v1–v4.2 engineering handbook.
- **[`docs/BOOT_AUTOSTART.md`](docs/BOOT_AUTOSTART.md)** — Automatic cold-boot `systemd` initialization & recovery guide.

---

## Legal, Licensing & Trademark Notice

- **License:** Userspace code is licensed under the **MIT License**; `kmod/` is dual-licensed under **MIT / GPL-2.0** (`MODULE_LICENSE("Dual MIT/GPL")`). See [`LICENSE`](LICENSE) and [`fw/LICENSE.MIT`](fw/LICENSE.MIT).
- **No Proprietary Firmware:** Zero proprietary GPU firmware blobs or VBIOS images are included in this repository.
- **Trademark Notice:** Servigon Fermi is an independent, community-developed open-source project and is **not** affiliated with, endorsed by, or sponsored by NVIDIA Corporation, Lenovo, Samsung, The Khronos Group, or any other trademark holder. References to third-party hardware codenames, PCI device IDs (`10de:0def`), GPU models (such as GF108M / NVS 5400M), or open/compatible API specifications (OpenGL, OpenGL ES, Vulkan, EGL, VA-API, VDPAU, and experimental driver-ABI compute compatibility) are strictly nominative and used solely to describe factual hardware support and software interoperability.
