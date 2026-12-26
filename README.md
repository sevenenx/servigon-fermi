# Servigon Fermi (`fermi_drv v5.0` — 100% Pure FASM2)

An independent, from-scratch open-source GPU driver stack for **NVIDIA Fermi-architecture GPUs (`GF108` / `NVS 5400M`, `sm_21`)** on **Linux 7.x**, written **100 % in pure hand-crafted FASM2 assembly** across **Ring-0** (`kmod/fermi_bridge.ko`, `0 .c` files, `17.6 KiB` `.text`, `0` Linux 7.0 `objtool` warnings, `0 BAR3`), **all 22 Ring-3 driver binaries & `-nostartfiles` drop-in `.so` libraries** (`0` driver `.c` files, `0 RWX`, `0 AVX2`), and **32 native GF108M `sm_21` SASS GPU kernels** — zero `nouveau`, zero proprietary blobs, **`+63 %` to `+124 %` faster** than `v4.2`.

Verified live on ThinkPad T530 hardware (`10de:0def`, 2 SMs / 96 cores, 512 MiB DDR3 + 512 MiB 40-bit PCIe GTT = `1.0 GiB` unified VA) running **Linux `7.0.0-56-generic`** with dual simultaneous `1920×1200@60 Hz` DisplayPort monitors under GNOME Wayland, OpenGL 4.5 / GLES 3.0, Vulkan 1.1+ / DXVK, compute APIs, and 100 % open GPU video (`VA-API` / `VDPAU`).

---

## Key Capabilities (Live Silicon Verified — `v5.0` 100% Pure FASM2)

| Subsystem | Implementation | Verified Live Result (`GF108M`, Linux `7.0.0-56`) |
|---|---|---|
| **Ring-0 Micro-Bridge** | 100% Pure FASM2 `kmod/fermi_bridge.ko` (`0 .c`, `17.6 KiB` `.text`, `depends: ""`) | Atomic DRM/KMS, 40-bit PCIe DMA-BUF, MSI IRQ, **0 `BAR3`**, `0` `objtool` warnings, auto-rebuilds on kernel upgrade |
| **Physical Dual DisplayPort** | Pure-`PRAMIN` EVO `0x857D` + 60 FPS dirty-span `writeq()` + race-safe `0x1700` | Dual `1920×1200@59.95 Hz` (`DP-2`/`SOR2` + `DP-3`/`SOR3`), `4× 1.62G` LT, live HPD, `watermark=15`, `0` stripes/flicker |
| **Dynamic PowerMizer** | 3-stage `fermi_clk_low.inc` + active-scanout `XBAR` guard + `fd_drain_sync` | `17 MHz @ 0.8375 V` (`VID 26`) idle ↔ `540 MHz` ↔ `1575 MHz` boost (`XBAR 270 MHz` while scanning out, `45 MHz` idle) |
| **Compute & PCIe DMA** | Zero-libc FASM2 daemon + `sm_21` SASS assembler (`0 RWX`) | **`135.6–136.4 GFLOPS`** FP32 (`90 %` peak), **`19.8 GFLOPS`** FP64, **`2,049 MB/s`** `0x9039` DMA (`64×` vs BAR1), `1.0 GiB` VA |
| **Graphics Stack** | 100% FASM2 `-nostartfiles` `libfermi.so` (Core + Shader Compiler v5), `libGL.so.1`, `libEGL.so.1`, `libGLESv2.so.2`, `libvulkan_fermi.so`, `libgbm.so.1` | **`952–973 FPS`** OpenGL 4.5 HDR (`+119–124 %`), **`362–368 FPS`** Vulkan 1.1+ DXVK (`26` exts, `+75–78 %`), **`2,649 FPS`** `glxgears` (`+89 %`) |
| **Blob-Free GPU Video** | 100% FASM2 `VA-API 1.20` + `VDPAU` + 128-bit fused `sm_21` SASS kernels | **`788–831 FPS`** `1080p` deinterlace + BT.709 NV12→XRGB8888 (`+79–89 %`), **`147.51 dB`** IDCT PSNR, zero-copy `dma-buf` |
| **Boot Safety & Failsafe** | `tools/install_grub_failsafe.sh` + `tools/fermi_logbook.sh` + `postinst.d` auto-rebuild | Visible 1s GRUB menu (`fermi.noboot` / `fermi.noevo`), `sync`-flushed `/var/log/fermi-logbook.log` crash forensics, automatic Linux `7.x` kernel-upgrade rebuilds |

---

## Repository Structure

```text
├── src/        100% Pure FASM2 Ring-3 daemon, tools, sm_21 SASS kernels, AND src/libs/ (all drop-in .so + Shader Compiler v5)
├── kmod/       100% Pure FASM2 Linux 7.x Ring-0 micro-bridge (`fermi_bridge.ko`, 0 .c files) + auto-offset extractor
├── csrc/       21 unmodified standard C drop-in verification & demo harnesses (proving binary ABI drop-in compatibility)
├── include/    Public C ABI headers
├── fw/         MIT-licensed open-source GF100 FUC context-switching microcode (`fw/LICENSE.MIT`)
├── tools/      Deterministic FASM2/PIC/Kbuild builders, 1s GRUB failsafe, boot logbook, least-privilege helper, systemd autostart
├── tests/      Mock MMIO simulator + static/build/live verification gates (`G1–G6`, `M1–M6`, `D1–D7`, `R1–R6`, `K1–K7`)
├── docs/       Complete `v5.0` pure-FASM2 dossier (`docs/v5.0/`), Playbook v1, Boot Autostart guide, and scorecards
└── evidence/   Live rendered hardware verification PNG captures
```

---

## Quick Start

### Prerequisites
- Linux `7.x` kernel headers (`linux-headers-$(uname -r)`), `gcc`, `make`, `python3`, `libdrm-dev`, `libx11-dev`, `libxext-dev`, `libwayland-dev`, `wayland-protocols`
- [`fasm2`](https://flatassembler.net/) available in `PATH` (or via `FASM2=/path/to/fasm2`)
- Target GPU (`10de:0def`) isolated from `nouveau` (see [`tools/prepare_nouveau_free_boot.sh`](tools/prepare_nouveau_free_boot.sh))

### 1. Build Everything (Userspace + Ring-0 Micro-Bridge)
```bash
make build build-kmod
```

### 2. Run Static & Unit Verification (Zero `sudo`, Zero Hardware I/O)
```bash
make line-check
python3 -B tests/test_r1_kmod_build.py
```

### 3. Dump Your Own VBIOS ROM & Install Helper + Boot Autostart
> **Note:** This repository never distributes proprietary VBIOS ROMs. Extract your own card's VBIOS from your machine's ACPI/sysfs interface once:
```bash
sudo ./tools/install_hw_helper.sh
sudo /usr/local/libexec/fermi-hw dump-vbios
./tools/install_hw_helper.sh --verify
```
See **[`docs/BOOT_AUTOSTART.md`](docs/BOOT_AUTOSTART.md)** for full boot-service setup, GRUB recovery (`fermi.noboot`), `--ignore-mutter`, and DKMS kernel-upgrade instructions.

---

## Safety Architecture

- **Strict `BAR3` Ban:** `BAR3` (`0x001714` / `resource3_wc`) is permanently forbidden across source code, compiled `.ko` symbols/strings (`tests/test_r1_kmod_build.py`), and OS file permissions (`0600 root:root` in `tools/fermi_hw.sh`). Display scanout uses 100 % pure `PRAMIN` (`0x001700` + `BAR0+0x700000`).
- **Cold-Boot DDR3 Guard:** `fermi_vram_probe()` checks `NV_PBFB_MEM_AMOUNT` (`0x10F20C`) and refuses to touch VRAM if VBIOS `DEVINIT` has not run yet.
- **Synchronous `fsync` Hardware Tracing:** [`tools/hw_trace.py`](tools/hw_trace.py) commits every step to SSD via `os.fsync()` before executing hardware operations.
- **Code Hygiene:** Every source/test/tool file is strictly `<= 200` lines, compiled with `-Wall -Wextra -Werror`, zero `RWX` ELF segments, and deterministic `2×` builds.

---

## Documentation

- **[`docs/v5.0/README.md`](docs/v5.0/README.md)** — **Complete `v5.0` 100 % Pure FASM2 Engineering Dossier** (architecture & speedup breakdown, 13 real hardware/kernel/ELF post-mortems, engineering checklist, `v4.2` vs `v5.0` benchmarks, stack-depth & `-nostartfiles` hardening, 1-second GRUB failsafe menu, and boot logbook).
- **[`docs/GPU_DRIVER_ENGINEERING_PLAYBOOK.md`](docs/GPU_DRIVER_ENGINEERING_PLAYBOOK.md)** — Complete 9-chapter v1–v4.2 engineering handbook & bring-up post-mortems.
- **[`docs/BOOT_AUTOSTART.md`](docs/BOOT_AUTOSTART.md)** — Automatic cold-boot `systemd` initialization & recovery guide.
- **[`docs/BENCHMARK_V40_DESKTOP_AAA_SCORECARD.md`](docs/BENCHMARK_V40_DESKTOP_AAA_SCORECARD.md)** — Verified v4.0–v4.2 live silicon benchmarks.

---

## Legal, Licensing & Trademark Notice

- **License:** Userspace code is licensed under the **MIT License**; `kmod/` is dual-licensed under **MIT / GPL-2.0** (`MODULE_LICENSE("Dual MIT/GPL")`). See [`LICENSE`](LICENSE) and [`fw/LICENSE.MIT`](fw/LICENSE.MIT).
- **No Proprietary Firmware:** Zero proprietary GPU firmware blobs or VBIOS images are included in this repository.
- **Trademark Notice:** Servigon Fermi is an independent, community-developed open-source project and is **not** affiliated with, endorsed by, or sponsored by NVIDIA Corporation, Lenovo, Samsung, The Khronos Group, or any other trademark holder. References to third-party hardware codenames, PCI device IDs (`10de:0def`), GPU models (such as GF108M / NVS 5400M), or open/compatible API specifications (OpenGL, OpenGL ES, Vulkan, EGL, VA-API, VDPAU, and experimental driver-ABI compute compatibility) are strictly nominative and used solely to describe factual hardware support and software interoperability.
