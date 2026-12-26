# GPU Driver Engineering Playbook — From Bare Silicon to Drop-In Linux 7.x & Microkernel Stack

> **New in `v5.0` (100 % Pure FASM2):** See **[`docs/v5.0/README.md`](v5.0/README.md)** for the complete `v5.0` engineering dossier covering 100 % Pure FASM2 Ring-0 (`fermi_bridge.ko`, `0 .c`, `17.6 KiB` `.text`, `0` Linux 7.0 `objtool` warnings) + Ring-3 `-nostartfiles` PIC `.so` stack (Shader Compiler v5, GL 4.5, VK 1.1+, VA-API/VDPAU), 13 real hardware/kernel/ELF post-mortems, `+63 %` to `+124 %` speedups, 1-second GRUB failsafe menu, and persistent boot logbook!

> **Reusable Engineering Blueprint** distilled from building **Fermi-Servigon `fermi_drv v4.0` (Standalone Linux 7.0 Desktop, AAA Graphics & Open GPU Video)**: a 100 % `nouveau`-free, blob-free, `0`-sudo-runtime hybrid microkernel GPU driver for **NVIDIA GF108M (NVS 5400M, PCI `10de:0def`, Fermi `sm_21`)** on **Linux `7.0.0-44-generic`** and **Servigon OS** — combining a minimal Linux 7.0 Atomic DRM/KMS + DMA-BUF/MSI micro-bridge (`fermi_bridge.ko`, dual-mode with pure Ring-3 `uio_pci_generic`) with a 98 % Ring-3 stack featuring **`2,138 MB/s` PCIe 2.0 DMA**, **`45 µs` hardware MSI-IRQ**, **`1.0 GiB` unified VRAM+GTT**, **`libgbm.so.1` + `EGL_LINUX_DMA_BUF_EXT` (`518.9 FPS`)**, **Shader Compiler v5 (GLSL 4.50 + SPIR-V 1.3 + CS/GS/TES)**, **OpenGL 4.5 Core + WebGL 2 / GLES 3.0 (`467–530 FPS`)**, **Vulkan 1.1+ DXVK (`26` extensions, `228 FPS`)**, **100 % open `sm_21` `VA-API 1.20`/`VDPAU` GPU Video (`361.2 FPS` `1080p`, `147.5 dB` IDCT)**, and **CUDA (`136.42 GFLOPS` FP32, `19.77 GFLOPS` FP64)**.

---

## 1. Why Build GPU Drivers in Ring 3?

Traditional monolithic Linux GPU drivers (`nouveau`, `amdgpu`, `nvidia.ko`) execute millions of lines of hardware initialization, shader compilation, command parsing, and memory management inside **Ring 0**:
- A single null dereference, spinlock inversion, or unexpected GPU interrupt locks up the entire kernel and forces a hard reboot.
- Upgrading from Linux 6.x to Linux 7.x breaks out-of-tree kernel modules (`nvidia-390xx` died at Linux 6.x).
- Interactive step-debugging of live GPU command streams requires dual-machine KGDB or crash dumps.

**The Fermi-Servigon Architecture** proves that **100 % of a modern GPU driver** — VBIOS DEVINIT, DVFS/thermal control, 40-bit MMU, PFIFO/GPFIFO, Falcon microcode boot, 3D (`0x9197`), Compute (`0x90C0`), DMA (`0x9039`), SPIR-V/GLSL JIT compilation, and multi-client VRAM isolation — belongs in **Ring 3**, leaving Ring 0 with nothing more than `uio_pci_generic` (on Linux) or a 3-call HAL (on a microkernel like Servigon OS).

### End-to-End Architecture

```mermaid
flowchart TD
    subgraph Apps["Unmodified Standard Linux Applications (0 fermi headers)"]
        A1["Vulkan 1.1+ WSI Apps<br/>(vkcube_wsi, libvulkan.so.1)"]
        A2["OpenGL ES 2.0 + EGL Apps<br/>(es2gears_dropin, FBO RTT)"]
        A3["Desktop OpenGL 2.1 + GLX<br/>(glxgears_std, Display Lists)"]
        A4["CUDA / AI / Compute<br/>(libcuda.so.1, Transformer)"]
    end

    subgraph DropIn["Drop-In Ring-3 API Layer (dist/dropin/*.so*, -Werror, 0 RWX)"]
        L1["libvulkan_fermi.so<br/>(Khronos ICD v5 + WSI)"]
        L2["libEGL.so.1 + libGLESv2.so.2<br/>(XShm/wl_shm + FBO)"]
        L3["libGL.so.1<br/>(GLX 1.4 + FFP + Lists)"]
        L4["libcuda.so.1<br/>(Streams + Ctx Stack)"]
        SC["Unified Shader Compiler v3<br/>SPIR-V + GLSL -> 0x9197 SPHv2 & sm_21 SASS"]
        LF["libfermi.so<br/>(IPC Client + 3D Pushbuf Builder)"]
    end

    subgraph Service["Multi-Client Hardware Daemon (Pure FASM2, 0 libc, 0 RWX, 33.6 KiB)"]
        DM["fermi-daemon v2 (poll x16)<br/>Client-Tagged 480 MiB VRAM & Code Allocator<br/>Auto-PowerMizer (540 <-> 1575 MHz) & SIGKILL Reap"]
    end

    subgraph OS["Minimal Ring-0 Boundary (0 Custom Kernel Module)"]
        UIO["Linux 7.x: uio_pci_generic<br/>(BAR0 16 MiB + BAR1 256 MiB WC)"]
        SOS["Servigon OS Microkernel:<br/>3-Call HAL (MMIO, DMA, IRQ)"]
    end

    subgraph HW["NVIDIA GF108M Silicon (PCI 0000:01:00.0, 96 Cores, 512 MiB DDR3)"]
        ENG["PFIFO/GPFIFO -> FECS/GPCCS -> 0x9039 M2MF | 0x90C0 Compute | 0x9197 3D"]
    end

    A1 --> L1
    A2 --> L2
    A3 --> L3
    A4 --> L4
    L1 --> SC
    L2 --> SC
    L3 --> SC
    L1 --> LF
    L2 --> LF
    L3 --> LF
    L4 --> LF
    SC --> LF
    LF -- "Unix Socket IPC (/tmp/fermi_drv.sock)" --> DM
    DM --> UIO
    DM -. "Same Core via fermi_hal.inc" .-> SOS
    UIO --> ENG
    SOS -.-> ENG
```

---

## 2. The 8-Stage Universal GPU Bring-Up Methodology

Use this exact sequence when writing **Driver #2** (AMD RDNA/GCN, Intel Arc/Xe, NVIDIA Kepler/Maxwell/Ampere, or open RISC-V/FPGA GPUs). Never skip ahead until the current stage has an automated pass/fail regression test!

```mermaid
flowchart LR
    S0["Stage 0<br/>Safety Net &<br/>Hybrid Isolation"] --> S1["Stage 1<br/>STRICT_RO<br/>MMIO Probe"]
    S1 --> S2["Stage 2<br/>VBIOS DEVINIT,<br/>Clocks & Thermal"]
    S2 --> S3["Stage 3<br/>VRAM, PRAMIN<br/>& GPU MMU"]
    S3 --> S4["Stage 4<br/>PFIFO Ring,<br/>Fence & DMA"]
    S4 --> S5["Stage 5<br/>Compute ISA<br/>& GEMM Peak"]
    S5 --> S6["Stage 6<br/>3D Pipeline &<br/>Shader JIT"]
    S6 --> S7["Stage 7<br/>Multi-Client Daemon<br/>& Drop-In APIs"]
```

| Stage | Goal | Key Deliverable | Verification Gate |
|---|---|---|---|
| **0. Safety Net** | Prevent desktop lockups & password fatigue | `blacklist` old DRM driver, `udev` RW permissions on secondary GPU `resource0/1`, `STRICT_RO` logger | Reboot cleanly on primary iGPU (`i915`); `0 sudo` access confirmed |
| **1. Passive Probe** | Identify silicon without writing a single bit | `fermi-probe` (`mmio_writes == 0`) | Reads chip ID, `PTIMER` tick delta, VRAM size, temperature, clocks |
| **2. Bring-Up & Thermal** | Cold-boot GPU safely & protect silicon | VBIOS script interpreter, voltage/PLL tables, thermal watchdog (`< 76/82 °C`) | `fermi-devinit` + QEMU mock MMIO tests + live clock sweep |
| **3. Memory & MMU** | Give GPU virtual address space | PRAMIN/BAR1 windowing + page tables (`4 KiB` / `128 KiB` + tiled PTEs) | Bit-exact host↔VRAM read/write/stride test + MMU TLB flush |
| **4. Submission & DMA** | Prove GPU executes ring commands | Instance block + GPFIFO/USERD ring + hardware semaphore fence + Copy Engine | `bare-fence-live` (`PTIMER` fence advances) + `0x9039` DMA checksum |
| **5. Compute & ISA** | Master GPU execution units & memory hierarchy | Native ISA encoder/assembler + microbenchmarks (`SGEMM`, `DGEMM`, AI ops) | `> 85 %` of theoretical FP32/FP64 peak, bit-exact vs CPU FP64 ref |
| **6. 3D & Compiler** | Full hardware rasterization & arbitrary shaders | `0x9197` RT/ZETA/TIC/TSC bring-up + SPIR-V & GLSL → native ISA JIT | Live visual PNG proofs (`g1_scene_720p.png`, 7/7 dynamic shaders) |
| **7. Drop-In Stack** | Run unmodified OS apps transparently | Multi-client daemon v2 + Vulkan ICD/WSI + EGL/GLES2 + GL/GLX + CUDA + `fermi-run` | `vkcube_wsi`, `es2gears`, `glxgears`, `c_cuda_demo`, `fermi-smi` all live |

---

## 3. Playbook Chapters

1. **[Chapter 1 — Safe Ring-3 Bring-Up, VBIOS/Thermal & GPU MMU](playbook/01_bringup_safety_mmu.md)**
   `uio_pci_generic`, `STRICT_RO`, one-time `sudo`-less helper setup, VBIOS DEVINIT/PLL/VID, thermal governor, PRAMIN, 40-bit `SPT`/`LPT` MMU, and `16GOB` Block-Linear PTE `storage_type`.
2. **[Chapter 2 — Command Rings, Engines, ISA Optimization & Shader Compilers](playbook/02_engines_isa_perf.md)**
   PFIFO/GPFIFO/USERD, FECS/GPCCS Falcon boot, `0x9039` M2MF, `0x90C0` Compute, `0x9197` 3D, scaling `sm_21` from `11 -> 136.45 GFLOPS` FP32 (`90.1 %` peak) and `19.77 GFLOPS` FP64 (`98.1 %` peak), Transformer AI, and building a `< 0.05 ms` SPIR-V + GLSL → SASS compiler.
3. **[Chapter 3 — Real Silicon Post-Mortems & 10-Second Hang Triage](playbook/03_hardware_postmortems.md)**
   Every real hardware bug we encountered and resolved live on GF108M silicon — exact symptoms, root causes, register traps (`TPC0_MP_ESR`, `0x1608`, `0x0110`, `0x191C`, BAR1 `MOVNTDQA`), and a 10-second GPU hang diagnosis checklist.
4. **[Chapter 4 — Multi-Client Drop-In Linux APIs & Microkernel Portability](playbook/04_dropin_apis_and_microkernel.md)**
   Multi-client `poll()` daemon with `SIGKILL` reaping, `systemd --user`, `fermi-smi`, `fermi-run`, Khronos Vulkan ICD v5 + WSI, EGL/GLES2 + FBO, Desktop GL/GLX `glxgears`, CUDA Driver API, and Servigon OS 3-call microkernel portability.
5. **[Chapter 5 — Physical Display Outputs (`NV_PDISP` / EVO), EDID & High-FPS Async PRIME](playbook/05_display_kms_prime.md)**
   ThinkPad T530 VBIOS DCB 4.0 connector decoding, Ring-3 `PMGR` I2C/DP-AUX EDID, EVO `0x857D`/`0x857C`/`0x857A` scanout & `HEAD0` VBlank, double-buffered GPU RGB565 PRIME, and the `0x90C0` vs `0x9197` Stage-0 `CB0` silicon post-mortem.
6. **[Chapter 6 — Shader CFG Compiler v4, Advanced `0x9197` 3D Silicon, OpenGL 4.2 Core & Vulkan 1.1+ / DXVK](playbook/06_game_engines_gl4_dxvk.md)**
   Structured `sm_21` CFG (`SSY`/`PBK`/`BRA`/`BRK`/`KIL`), `SPHV2` flags, hardware MSAA 4× resolve, Cubemaps, Mipmaps, Shadow Maps, 4× MRT, `Z24S8` Stencil, S3TC/DXT1–5, OpenGL 4.2 Core (`libGL.so.1`), and game-ready Vulkan 1.1+ / DXVK (`libvulkan_fermi.so`).
7. **[Chapter 7 — Minimal Ring-0 Micro-Bridge (`fermi_bridge.ko`), PCIe 2.0 `DMA-BUF`, `1.0 GiB` GTT & Hardware MSI-IRQ](playbook/07_ring0_bridge_dmabuf_gtt.md)**
   Linux 7.0 Kbuild micro-bridge (`< 200` lines/file, `0` DRM/nouveau deps), 40-bit `GF100_TARGET_SYS_SNOOP` GPU-MMU (`512 MiB` PCIe GTT → `640 MiB` live dataset), `2,049 MB/s` (`61.2×`) `0x9039` DMA, GF108M nonstall MSI (`0x00100003` + `0x088068` re-arm, `45 µs` wakeup, `1.1 %` CPU), lossless 32-bit `XRGB8888` Turbo-PRIME (`356–1,549 FPS`), Vulkan MemType #1, CUDA pinned streams, and dual-mode `bridge` ↔ `uio_pci_generic` fallback.
8. **[Chapter 8 — Linux 7.0 Atomic DRM/KMS, `libgbm`, Shader Compiler v5, OpenGL 4.5 / DXVK & Blob-Free GPU Video (`VA-API`/`VDPAU`)](playbook/08_kms_gbm_gl45_dxvk_video.md)**
   Linux 7.0 Atomic DRM/KMS + `drm_gem_shmem` + `TAG+="mutter-device-ignore"` (`/dev/dri/card0` + `renderD129`, `depends: ""`), `libgbm.so.1` + `EGL_LINUX_DMA_BUF_EXT` (`518.9 FPS`), Shader Compiler v5 (`BAR.SYNC` `shared > 0` silicon rule), OpenGL 4.5 HDR PBR + WebGL 2 / GLES 3.0 + XShm error safety, `26`-extension DXVK Vulkan 1.1+ ICD, and 100 % open `sm_21` SASS `VA-API 1.20` + `VDPAU` GPU video (`361.2 FPS` `1080p`, `147.51 dB` IDCT, VRAM + `0x90B5` `2,138 MB/s` DMA post-mortem).
9. **[Chapter 9 — Live Dual-Monitor DisplayPort (`1920×1200@60 Hz`), Pure-`PRAMIN` 60 FPS Engine, `BAR3` Post-Mortem & `17 MHz` Dynamic PowerMizer](playbook/09_live_dual_dp_pramin_60fps_postmortems.md)**
   Real-silicon dual Samsung `S24E650` (`DP-2`/`SOR2` + `DP-3`/`SOR3`) GNOME Wayland bring-up on Linux 7.0, permanent `BAR3`/MMU ban + `os.fsync()` SSD hardware tracer (`hw_trace.py`), cold-boot `NV_PBFB_MEM_AMOUNT` DDR3 guard, W1C `AUX_STAT`, DP `TU=45` `watermark=15` visual stripe fix, `EVO` `SV1→SV2→SV3` `saw_sv` fix, 200× faster dirty-span 64-bit `writeq()` `PRAMIN` 60 FPS upload, `systemd` cold-boot autostart ([BOOT_AUTOSTART.md](BOOT_AUTOSTART.md)), and 3-stage `17 MHz ↔ 540 MHz ↔ 1575 MHz` dynamic PowerMizer with active-scanout `XBAR` guard.

---

## 4. Concrete "Driver #2" Checklist (Day 1 to Drop-In)

When starting a brand-new GPU driver tomorrow, follow this exact checklist:

- [ ] **Hardware Isolation:** Verify primary display runs on a separate GPU (or headless SSH). Blacklist the stock kernel module for the target PCI BDF only (`modprobe.d` + `update-initramfs`).
- [ ] **One-Time Permission Setup:** Install a single `udev` rule granting the developer user RW on `/sys/bus/pci/devices/<BDF>/resource{0,1,1_wc}` (NEVER expose unstable apertures like `resource3`/`BAR3`!) and log every risky hardware step with `os.fsync()` (`tools/hw_trace.py`) before execution.
- [ ] **Build a Pure Read-Only Probe First:** Assert `mmio_writes == 0`. Capture chip ID, timer ticks, VRAM size, temperature, PLL registers, and active status registers.
- [ ] **Mirror Silicon in a Mock MMIO Simulator:** Build a fast Python/C register simulator (`tests/gf108_sim.py` pattern) so 90 % of page-table, pushbuffer, and parser bugs are caught in `< 1 s` without touching hardware.
- [ ] **Thermal Guardrail Before Any Boost:** Never raise clocks/voltage until you have a live temperature sensor read + automatic idle downclock (`1.5 s`) + hard thermal cutoff (`>= 82 °C`) running inside the daemon event loop.
- [ ] **Keep Code Modular & Deterministic:** Enforce strict per-file line limits (`<= 200` lines), `-Wall -Wextra -Werror`, `0 RWX` segments (`readelf -lW`), and `2×` bit-exact builds from day 1.
- [ ] **Pin Shared State & Serialize Hazards:** Keep shared shader base addresses constant (use per-stage offsets), keep Compute/3D constant buffers at disjoint GPU VAs, and emit hardware serialization before inline constant updates.
- [ ] **Verify Visually AND Numerically:** Never trust exit codes alone — always write pixel/checksum assertions AND inspect rendered PNGs directly (that caught our `0x191C FRONT_FACE` winding bug immediately!).
- [ ] **Ship Drop-In SONAMEs + Isolation Wrapper:** Place `libEGL.so.1`, `libGLESv2.so.2`, `libGL.so.1`, `libcuda.so.1` in `dist/dropin/`, register `~/.config/vulkan/icd.d/*.json`, and expose a PRIME-style launcher (`<gpu>-run`) so the host desktop stays 100 % unaffected.

---

*Verified against live GF108M silicon on Linux `7.0.0-44-generic` — see [BENCHMARK_V2_DROPIN_SCORECARD.md](BENCHMARK_V2_DROPIN_SCORECARD.md), [BENCHMARK_V21_SCORECARD.md](BENCHMARK_V21_SCORECARD.md), [BENCHMARK_V30_TURBO_SCORECARD.md](BENCHMARK_V30_TURBO_SCORECARD.md), and [BENCHMARK_V40_DESKTOP_AAA_SCORECARD.md](BENCHMARK_V40_DESKTOP_AAA_SCORECARD.md) for all final measurements.*
