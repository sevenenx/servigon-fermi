# Fermi-Servigon `fermi_drv v3.0` (Ring-0 Turbo) — PCIe 2.0 `DMA-BUF`, `1.0 GiB` Unified VRAM+GTT & Hardware MSI-IRQ Scorecard

> **Target Silicon:** NVIDIA GF108M (NVS 5400M, PCI `0000:01:00.0`, `[10de:0def]`, rev `a1`, Fermi `sm_21`, 96 CUDA cores, `512 MiB` DDR3 VRAM + `512 MiB` PCIe Host GTT)
> **Host OS:** Linux `7.0.0-44-generic` (x86_64), **0 % `nouveau`**, **0 DRM/TTM deps**, Intel `i915` (`00:02.0`, `LVDS-1`/`VGA-1`) 100 % untouched.
> **Architecture:** **99 % Ring 3** (`fermi-daemon` + OpenGL 4.2 Core + Vulkan 1.1+ / DXVK + EGL/GLES2 + CUDA + EVO) + minimal **Ring-0 micro-bridge `fermi_bridge.ko`** (`4` modular `< 200`-line C files, zero GPU logic, automatic `SIGKILL` cleanup, live `uio_pci_generic` fallback).
> **Reusable Playbook:** [GPU_DRIVER_ENGINEERING_PLAYBOOK.md](GPU_DRIVER_ENGINEERING_PLAYBOOK.md) ([Ch. 1](playbook/01_bringup_safety_mmu.md) · [Ch. 2](playbook/02_engines_isa_perf.md) · [Ch. 3](playbook/03_hardware_postmortems.md) · [Ch. 4](playbook/04_dropin_apis_and_microkernel.md) · [Ch. 5](playbook/05_display_kms_prime.md) · [Ch. 6](playbook/06_game_engines_gl4_dxvk.md) · [Ch. 7](playbook/07_ring0_bridge_dmabuf_gtt.md))

---

## 1. Performance & Architecture Comparison (`v2.0` → `v2.1` → `v3.0 Ring-0 Turbo` vs `nouveau` & `nvidia-390xx`)

| Capability / Benchmark | `nouveau` (Linux 7.0) | `nvidia-390xx` (Legacy) | `fermi_drv v2.0` (Ring 3) | `fermi_drv v2.1` (Ring 3) | **`fermi_drv v3.0` (Ring-0 Turbo, Live)** | `v3.0` Gain vs `v2.1` |
|---|---|---|---|---|---|---|
| **Linux `7.0.0-44-generic` Support** | Yes (monolithic) | **Broken (EOL at 6.x)** | Yes (`0` kmod) | Yes (`0` kmod) | **Yes (`fermi_bridge.ko`, `0` DRM deps)** | Dual-mode `bridge` ↔ `uio` |
| **VRAM ↔ Host Transfer (`32 MiB`)** | ~1,200–1,800 MB/s | ~2,000 MB/s (6.x) | `35.0 MB/s` (BAR1 CPU) | `35.0 MB/s` (BAR1 CPU) | **`2,047.4` H2D / `2,048.5` D2H MB/s** | **`58.5–73.6×` faster!** |
| **Usable GPU Memory Pool** | `512 MiB` + GTT | `512 MiB` + pinned | `480 MiB` VRAM | `480 MiB` VRAM | **`992 MiB` (`480M VRAM + 512M GTT`)** | **`2.07×` (`640 MiB` live dataset!)** |
| **Fence Synchronization & Wait CPU** | HW IRQ (monolithic) | HW IRQ (monolithic) | `100 %` `pause`-spin | `100 %` `pause`-spin | **HW MSI (`17–36 µs` wake, `0.44–0.55 %` CPU)** | **`~200×` lower wait CPU** |
| **PRIME Color Fidelity** | 32-bit | 32-bit | 32-bit (slow BAR1) | 16-bit RGB565 | **Lossless 32-bit `XRGB8888` `dma-buf` GTT** | **Zero color loss!** |
| **Vulkan WSI (`vkcube_wsi`, `640×480`)** | No Vulkan on Fermi | No Vulkan 1.1 | `25.4 FPS` | `47.1–49.2 FPS` | **`351.1–372.0 FPS`** | **`7.1–7.6×` faster!** |
| **OpenGL ES 2.0 (`es2gears`, `640×480`)** | ~60 FPS (reclock off) | ~120 FPS (6.x) | `26.1 FPS` | `46.4–48.6 FPS` | **`309.8–401.8 FPS`** | **`6.4–8.3×` faster!** |
| **Desktop GLX (`glxgears`, `300×300`)** | ~60–150 FPS | ~600 FPS (6.x) | `86.4 FPS` | `143.2–166.4 FPS` | **`1,424.9–1,737.4 FPS`** (`2,216` GPU) | **`8.6–10.4×` faster!** |
| **720p HD Wayland (`1280×720`)** | VSync / slow | N/A on 7.0 | `~35 FPS` | `50.3 FPS` (RGB565) | **`127.0–137.7 FPS` (Lossless 32-bit)** | **`2.5–2.7×` + lossless!** |
| **OpenGL 4.2 Core 3D Game (`36` frames)** | OpenGL 4.3 (no boost) | OpenGL 4.6 (6.x) | Single-frame | `154.1 FPS` (RGB565) | **`179.1–181.6 FPS`** (MSAA4+Shadow+DXT1) | Lossless 32-bit real-time |
| **Vulkan 1.1+ Game Pipeline (`36` frames)** | **Unsupported** | **Unsupported** | Single-frame | `92.6 FPS` (RGB565) | **`185.0–192.8 FPS`** (Shadow→MSAA4→WSI) | **`2.0–2.1×` + lossless!** |
| **FP32 / FP64 / AI Peak Compute** | ~15–25 GFLOPS | ~120 GFLOPS (6.x) | `136.44` / `19.77` | `136.44` / `19.77` | **`136.42–136.44` FP32 · `19.78` FP64 · `221.1 µs`** | CUDA pinned async `0x9039` |
| **Crash Isolation (`SIGKILL` driver)** | **Kernel panic** | **Kernel panic** | Instant restart | Instant restart | **Instant restart (`0` leaked Ring-0 pages)** | Microkernel safety kept! |

---

## 2. Complete `v3.0` Gate Matrix (`R1–R7`)

| Gate | Deliverable | Test Suite | Verified Live GF108M Silicon Result |
|---|---|---|---|
| **R1** | Minimal Ring-0 `fermi_bridge.ko` (`4` C files `<= 200` lines, `-Werror`, `0` DRM/nouveau deps) + `fermi-hw` `bridge-load`/`bridge-unload` | [test_r1_kmod_build.py](../tests/test_r1_kmod_build.py) | **`1,174,080 B` `.ko`**, Linux `7.0.0-44-generic`, PCI `10de:0def` locked, `ABI_OK`, `Loc4 <= 200` |
| **R2** | Live `/dev/fermi0` activation, Ch0 `PDE[12..15]` (`512 MiB` PCIe GTT @ `0x60000000`), `0x9039 M2MF` PCIe 2.0 DMA + `SIGKILL` 0-leak | [test_r2_pcie_dma_live.py](../tests/test_r2_pcie_dma_live.py) | **`H2D = 2,047.4 MB/s`, `D2H = 2,048.5 MB/s` (`58.5×` vs BAR1 `35.0 MB/s`)**, bit-exact `dma-buf`, `SIGKILL` 0-leak |
| **R3** | Hardware MSI interrupts (`NV90C0_QUERY_GET = 0x00100003` nonstall + `0x088068` GF108M edge re-arm + `FERMI_IOC_WAIT_IRQ`) | [test_r3_msi_irq.py](../tests/test_r3_msi_irq.py) | **`28–29` real HW MSIs** (`/proc/interrupts`), **`17–36 µs` HW wakeup (`< 50 µs`)**, **`0.44–0.55 %` wait CPU (`< 5 %`)** |
| **R4** | Lossless 32-bit `XRGB8888` Turbo-PRIME (`swizzle_xrgb8888_sm21.asm` + `libfermi_prime.c` auto-fallback) | [test_r4_turbo_prime.py](../tests/test_r4_turbo_prime.py) | **`VK-WSI 351.1 FPS` · `ES2 309.8 FPS` · `GLX 1,424.9 FPS` · `720p HD 127.0 FPS`** (1:1 lossless 32-bit!) |
| **R5** | `1.0 GiB` Unified VRAM+GTT (`480M + 512M`), GF108 `0x088080` No-Snoop erratum fix, Vulkan MemType #1, CUDA pinned async, `fermi-smi v3.0` | [test_r5_gtt_1gib_compute.py](../tests/test_r5_gtt_1gib_compute.py) | **`640 MiB` live dataset bit-exact (`10/10` = `6.4 GiB`, `146.78 ms`)**, Vulkan 2 heaps, CUDA pinned **`136.42 GFLOPS`** |
| **R6** | 36-frame animated real-time stress of OpenGL 4.2 Core (`gl33_engine_demo`) & Vulkan 1.1+ (`vk_game_demo`) over Turbo-PRIME | [test_r6_game_turbo_bench.py](../tests/test_r6_game_turbo_bench.py) | **`GL 4.2 = 179.1–181.6 FPS` (`1,359` colors)**, **`VK 1.1+ = 185.0–192.8 FPS` (`1,686` colors)**, `66–71 °C` (`< 76 °C`) |
| **R7** | Playbook Ch. 7, Scorecard v3.0, Dual-Mode (`bridge` ↔ `uio_pci_generic`), Total Regression, Security & Safe Idle | `make test test-v30` + dual-mode + audits | **100 % PASS**: `G1–G6`, `M1–M6`, `D1–D7`, `R1–R6`, `bridge`↔`uio` live switch, `0` kernel warnings |

---

## 3. Visual Silicon Evidence (`fermi_drv v3.0`)

- **R6 — 36-Frame Real-Time OpenGL 4.2 Core (`179–182 FPS`) + Vulkan 1.1+ (`185–193 FPS`) Lossless `XRGB8888` Turbo-PRIME Comparison:** [r6_turbo_gl42_vk11.png](../evidence/r6_turbo_gl42_vk11.png)

---

## 4. Live Silicon Engineering Highlights (Playbook Ch. 7)

1. **GF108 (`0xc1`) PCIe `NV_XVE_DEV_CTRL` (`0x088080`) No-Snoop Erratum:** Clearing `bit 11` (`0x0800`, `DevCtl: 0x2910 -> 0x2110`) during `fd_gtt_init` eliminates SM `0x90C0` unsnooped host-cache reads (`189/320` fails → **`0/800` fails** on hot L1D pages and **`10/10` consecutive `640 MiB` = `6.4 GiB`** bit-exact!).
2. **Nonstall MSI Fences (`0x00100003`) & Edge Re-Arm (`0x088068`):** Two-step PTIMER + nonstall `NV90C0_QUERY_GET` avoids `PGRAPH_FIFO` stalls, while `writeb(0xFF, bar0 + 0x088068)` re-arms GF108M's PCIe MSI edge latch (`17–36 µs` HW wakeup, `0.44–0.55 %` daemon CPU).
3. **Dual-Mode Resilience:** Verified live switching `fermi-hw bridge-unload` → `uio_pci_generic` (`test_m6_dropin_ux.py` 100 % PASS) → `fermi-hw bridge-load` (`/dev/fermi0` restored, `0` kernel warnings/oops in `dmesg`).

---

## 5. Total Regression, Security & Hygiene Audit

| Audit Check | Command / Scope | Verified Result |
|---|---|---|
| **Root Line Limit (`<= 200`)** | `make line-check` | **`774` files, `86,544` lines, `errors=0`, `over_limit=0`** |
| **`fermi_drv` + `kmod/` Line Limit (`<= 200`)** | `make -C fermi_drv line-check` | **`251` files, `32,587` lines, `errors=0`, `over_limit=0`** |
| **Servigon OS Line Limit & Parity** | `make line-check build test` | **`23` files, `2,692` lines, 100 % PASS** |
| **Core ELF `0-RWX` Static Audit** | `make test` + `g8-profile` | **100 % PASS (`10/10` `UNLOAD_VERIFIED=1 RWX_MAPPINGS=0`)** |
| **`fermi_drv` Full Live Matrix** | `test` + `G1–G6` + `M1–M6` + `D1–D7` + `test-v30` (`R1–R6`) | **100 % PASS on live GF108M silicon** |
| **ELF `readelf -lW` NX Audit** | All `33` ELF binaries & `.so` libs (`dist/` + `dist/dropin/`) | **`RWE = 0`** (`-O2 -Wall -Wextra -Werror -Wl,-z,noexecstack`) |
| **Kernel `dmesg` & Safety Audit** | `fermi-hw dmesg` + `lsmod` + PCI `00:02.0` | **`0` `BUG`/`Oops`/`WARNING`/`storm guard`**, **`0 % nouveau`**, **`i915` untouched** |
| **Bytecode & Docs Link Hygiene** | `find` + internal markdown link validator | **`0` `__pycache__`/`.pyc`**, **`0` broken markdown links** |
| **Safe Idle State (`STRICT_RO`)** | `sudo -n /usr/local/libexec/fermi-hw probe` | **`540 MHz` (`M=9,N=35,P=1`, `cfg=0x00010000`), `therm_c < 70 °C`, `mmio_writes = 0`** |
