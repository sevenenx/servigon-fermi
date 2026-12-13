# Servigon Fermi (`fermi_drv`)

An independent, from-scratch open-source GPU driver stack for **NVIDIA Fermi-architecture GPUs (`GF108` / `NVS 5400M`, `sm_21`)** on **Linux 7.x**, built around a minimal Ring-0 kernel micro-bridge (`fermi_bridge.ko`, `< 200` lines per file, zero `nouveau` / zero proprietary blobs) and a crash-isolated Ring-3 userspace driver stack.

Verified live on ThinkPad T530 hardware (`10de:0def`, 2 SMs / 96 cores, 1024 MiB DDR3) running **Linux `7.0.0-44-generic`** with dual simultaneous `1920×1200@60 Hz` DisplayPort monitors under GNOME Wayland, OpenGL 4.5 / GLES 3.0, Vulkan 1.1+ / DXVK, compute APIs, and 100 % open GPU video (`VA-API` / `VDPAU`).

---

## Key Capabilities (Live Silicon Verified)

| Subsystem | Implementation | Verified Result (`GF108M`, Linux `7.0.0-44`) |
|---|---|---|
| **Ring-0 Micro-Bridge** | `kmod/fermi_bridge.ko` (`v4.2`, `depends: ""`, `Dual MIT/GPL`) | Atomic DRM/KMS (`/dev/dri/card0` + `renderD129`), 40-bit PCIe DMA-BUF, MSI IRQ (`45 µs`), **0 `BAR3` / 0 GPU-MMU display path** |
| **Physical Dual DisplayPort** | Pure-`PRAMIN` EVO `0x857D` + 60 FPS dirty-span `writeq()` | Dual `1920×1200@59.95 Hz` (`DP-2`/`SOR2` + `DP-3`/`SOR3`), `4× 1.62G` LT, live HPD, `watermark=15`, `0` stripes/flicker (`54 °C`) |
| **Dynamic PowerMizer** | 3-stage `fermi_clk_low.inc` + active-scanout `XBAR` guard | `17 MHz @ 0.8375 V` (`VID 26`) idle ↔ `540 MHz` ↔ `1575 MHz` boost (`XBAR 270 MHz` while scanning out, `45 MHz` idle) |
| **Compute & PCIe DMA** | Zero-libc FASM2 daemon + `sm_21` SASS assembler (`0 RWX`) | **`136.45 GFLOPS`** FP32 (`90.1 %` peak), **`19.77 GFLOPS`** FP64 (`98.1 %` peak), **`2,138 MB/s`** `0x90B5` DMA, `1.0 GiB` unified VA |
| **Graphics Stack** | Custom GLSL 4.50 / SPIR-V 1.3 → `sm_21` compiler v5 | **`518.9 FPS`** GBM/EGL (`libgbm.so.1`), **`452–530 FPS`** OpenGL 4.5 HDR + GLES 3.0, **`228.8 FPS`** Vulkan 1.1+ (`26` exts) |
| **Blob-Free GPU Video** | 4 open `sm_21` SASS kernels (`VA-API 1.20` + `VDPAU`) | **`361.2 FPS`** `1080p` deinterlace + BT.709 NV12→XRGB8888, **`147.51 dB`** IDCT PSNR, zero-copy `dma-buf` |
| **Cold-Boot Autostart** | `tools/fermi-bridge-boot.service` + `tools/fermi_boot.sh` | Automatic `DEVINIT` + `fermi_bridge` before `display-manager.service`, GRUB `fermi.noboot` escape hatch |

---

## Repository Structure

```text
├── src/        Zero-libc FASM2 Ring-3 daemon, cold-boot VBIOS DEVINIT, sm_21 SASS kernels
├── csrc/       Native C drop-in libraries (OpenGL, Vulkan ICD, EGL/GBM, VA-API, VDPAU, compute ABI)
├── include/    Public C ABI headers
├── kmod/       Minimal Linux 7.x Ring-0 micro-bridge (`fermi_bridge.ko` + `dkms.conf`)
├── fw/         MIT-licensed open-source GF100 FUC context-switching microcode (`fw/LICENSE.MIT`)
├── tools/      Deterministic builders, least-privilege helper (`fermi_hw.sh`), systemd autostart, `hw_trace.py`
├── tests/      Mock MMIO simulator + static/build/live verification gates (`G1–G6`, `M1–M6`, `D1–D7`, `R1–R6`, `K1–K7`)
├── docs/       Engineering Playbook (Chapters 1–9), Boot Autostart guide, and Scorecards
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

- **[`docs/GPU_DRIVER_ENGINEERING_PLAYBOOK.md`](docs/GPU_DRIVER_ENGINEERING_PLAYBOOK.md)** — Complete 9-chapter engineering handbook & hardware post-mortems for building open-source GPU drivers from scratch.
- **[`docs/BOOT_AUTOSTART.md`](docs/BOOT_AUTOSTART.md)** — Automatic cold-boot `systemd` initialization & recovery guide.
- **[`docs/BENCHMARK_V40_DESKTOP_AAA_SCORECARD.md`](docs/BENCHMARK_V40_DESKTOP_AAA_SCORECARD.md)** — Verified v4.0–v4.2 live silicon benchmarks.

---

## Legal, Licensing & Trademark Notice

- **License:** Userspace code is licensed under the **MIT License**; `kmod/` is dual-licensed under **MIT / GPL-2.0** (`MODULE_LICENSE("Dual MIT/GPL")`). See [`LICENSE`](LICENSE) and [`fw/LICENSE.MIT`](fw/LICENSE.MIT).
- **No Proprietary Firmware:** Zero proprietary GPU firmware blobs or VBIOS images are included in this repository.
- **Trademark Notice:** Servigon Fermi is an independent, community-developed open-source project and is **not** affiliated with, endorsed by, or sponsored by NVIDIA Corporation, Lenovo, Samsung, The Khronos Group, or any other trademark holder. References to third-party hardware codenames, PCI device IDs (`10de:0def`), GPU models (such as GF108M / NVS 5400M), or open/compatible API specifications (OpenGL, OpenGL ES, Vulkan, EGL, VA-API, VDPAU, and experimental driver-ABI compute compatibility) are strictly nominative and used solely to describe factual hardware support and software interoperability.
