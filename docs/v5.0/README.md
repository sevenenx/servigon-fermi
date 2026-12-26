# Servigon Fermi `v5.0` — 100 % Pure FASM2 Linux 7.x GPU Driver Dossier

> **Release Summary:** `fermi_drv v5.0` replaces every remaining C driver source file in `v4.2` — across **Ring-0** (`kmod/fermi_bridge.ko`, `10` `.c` files → **`0` `.c` files**), **Ring-3** (daemon, Core, Shader Compiler v5, OpenGL 4.5, GLES 3.0, EGL, Vulkan 1.1+ DXVK, GBM, CUDA, VA-API, VDPAU, SMI, Display, Viewer — `58` driver `.c` files → **`0` driver `.c` files**), and **32 native GF108M `sm_21` SASS GPU kernels** — with **100 % pure hand-written FASM2 assembly**.  
> **Live Silicon Verified:** ThinkPad T530 / NVIDIA GF108M (`NVS 5400M`, PCI `0000:01:00.0`, `[10de:0def]`, 96 cores, `512 MiB` DDR3 + `512 MiB` 40-bit PCIe GTT = `1.0 GiB` VA) on **Linux `7.0.0-56-generic`** driving **dual `1920×1200@60 Hz` DisplayPort monitors** under GNOME Wayland, **`0 % nouveau`**, **`0` proprietary blobs**, **`0 BAR3`**, **`0` kernel errors**, and **`+63 %` to `+124 %` faster** than `v4.2`.

---

## Documents in This Release Folder

1. **[`01_pure_fasm2_architecture_and_speed.md`](01_pure_fasm2_architecture_and_speed.md)** — How the 100 % Pure FASM2 Ring-0 kernel module, Ring-3 PIC `.so` drop-in stack, and `sm_21` GPU kernels are built, auto-adapted across Linux `7.x` upgrades, and optimized for `+63 %` to `+124 %` live speedup.
2. **[`02_mistakes_and_postmortems.md`](02_mistakes_and_postmortems.md)** — All **13 real mistakes, unexpected kernel/hardware/ELF traps, and post-mortems** encountered while moving from `v4.2` to 100 % Pure FASM2 `v5.0` — exact symptoms, root causes, fixes, and automated guards.
3. **[`03_engineering_checklist.md`](03_engineering_checklist.md)** — Practical **"What to Think About"** engineering checklist for maintaining `v5.0` or building a future pure-assembly GPU driver from scratch.
4. **[`04_benchmarks_failsafe_and_logbook.md`](04_benchmarks_failsafe_and_logbook.md)** — Verified `v4.2` vs `v5.0` live silicon benchmarks, binary footprint & stack-depth hardening, **1-second GRUB failsafe menu** (`fermi.noboot` / `fermi.noevo`), and **persistent boot & crash logbook** (`fermi-logbook`).

*For earlier architecture bring-up history (`v1.0` through `v4.2`), see [`../GPU_DRIVER_ENGINEERING_PLAYBOOK.md`](../GPU_DRIVER_ENGINEERING_PLAYBOOK.md) and [`../playbook/`](../playbook/).*

---

## End-to-End `v5.0` Architecture (100 % Pure FASM2)

```mermaid
flowchart TD
    subgraph Apps["Unmodified Standard Linux Applications (0 fermi headers)"]
        A1["OpenGL 4.5 / GLX / WebGL 2 / GLES 3.0"]
        A2["Vulkan 1.1+ / DXVK (26 extensions, WSI)"]
        A3["VA-API 1.20 / VDPAU / ffmpeg 1080p Video"]
        A4["CUDA Driver API / Compute / AI"]
    end

    subgraph R3["100 % Pure FASM2 Ring-3 Stack (0 driver .c files, 0 RWX, 0 AVX2)"]
        L["Drop-In PIC .so Libraries (src/libs/)<br/>libGL.so.1 | libGLESv2.so.2 | libEGL.so.1 | libgbm.so.1<br/>libvulkan_fermi.so | libcuda.so.1 | fermi_drv_video.so | libvdpau_fermi.so.1"]
        CORE["libfermi.so (Core + Shader Compiler v5 + 7-Slot CB0 Ring)"]
        DM["fermi-daemon (Zero-Libc FASM2, 38 KiB)<br/>8-Slot Async 3D Ring | BAR1 WC Page Tables | 17-540-1575 MHz PowerMizer"]
        TOOLS["CLI & Display Tools: fermi-smi | fermi-display | fermi-viewer | fermi-devinit | fermi-probe"]
    end

    subgraph R0["100 % Pure FASM2 Linux 7.x Ring-0 Micro-Bridge (kmod/, 0 .c files)"]
        KO["fermi_bridge.ko (21 FASM2 units, 17.6 KiB .text, 0 objtool warnings, 0 BAR3)<br/>Atomic DRM/KMS | Pure-PRAMIN 60 FPS Dirty-Span EVO | 40-bit DMA-BUF GTT | Hardware MSI"]
    end

    subgraph HW["NVIDIA GF108M Silicon (PCI 0000:01:00.0, 96 Cores, 1.0 GiB Unified VA)"]
        SASS["32 Native sm_21 SASS Kernels (0x90C0) | 3D (0x9197) | M2MF DMA (0x9039) | EVO Dual-DP (SOR2/SOR3)"]
    end

    Apps --> L --> CORE
    CORE -- "Unix Socket Async IPC" --> DM
    TOOLS --> DM
    DM -- "/dev/fermi0 ioctl + mmap + MSI" --> KO
    KO --> SASS
```

---

## Quick Upgrade From `v4.2` to `v5.0`

```bash
# 1. Build all Ring-3 FASM2 binaries/libraries + 100 % FASM2 Ring-0 fermi_bridge.ko
make build build-kmod

# 2. Verify code hygiene (<= 200 lines/file), Ring-0 ABI/BAR3/reloc/objtool gates
make line-check
python3 -B tests/test_r1_kmod_build.py

# 3. Install helper, 100 % FASM2 kmod, kernel postinst auto-rebuild, 1s GRUB failsafe & logbook
sudo ./tools/install_hw_helper.sh && ./tools/install_hw_helper.sh --verify

# 4. Reboot, then inspect boot logbook + live GPU status
./tools/fermi_logbook.sh && ./dist/fermi-smi
```
