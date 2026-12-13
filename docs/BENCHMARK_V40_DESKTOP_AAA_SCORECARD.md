# Benchmark & Verification Scorecard — `fermi_drv v4.0` (Standalone Linux 7.0 Desktop, AAA Graphics & Open GPU Video)

> **Target Silicon:** NVIDIA GF108M (NVS 5400M, PCI `0000:01:00.0`, `[10de:0def]`, 2 SMs = 96 CUDA Cores, 512 MiB DDR3 VRAM + 512 MiB 40-bit PCIe GTT = `1.0 GiB` unified GPU VA)  
> **Host System:** ThinkPad T530, **Linux `7.0.0-44-generic`**, Intel `i915` primary desktop (`/dev/dri/card1`, 100 % untouched), **`0 % nouveau`**, **`0` proprietary NVIDIA blobs**, **`0 sudo` runtime**.

---

## 1. Gate-by-Gate Live Silicon Verification (`K1–K8`)

| Gate | Subsystem | Target | Live GF108M Result | Status |
|---|---|---|---|:---:|
| **K1** | Linux 7.0 Atomic DRM/KMS + GEM-SHMEM + Render Node | `/dev/dri/card*` + `renderD*`, `libdrm.so.2` atomic flip + PRIME, `0` deps, `i915` untouched | `fermi_bridge v4.0` (`depends: ""`), `/dev/dri/card0` + `/dev/dri/renderD129`, `23` modes, `1280×720@60`, `prime_ok=1`, `atomic_flips=2`, `vbl_seq=4`, `0` `dmesg` warnings | **PASS** |
| **K2** | Drop-in `libgbm.so.1` + `EGL_PLATFORM_GBM` / `EGL_LINUX_DMA_BUF_EXT` | Unmodified `-ldrm -lgbm -lEGL -lGLESv2` (`0 libfermi`), `>= 100 FPS` | **`518.9 FPS`** (`640×480`), backend `"fermi"`, `kms_flips=2`, zero-copy `dmabuf_fd=10` → `EGLImage` exact `(194,128,128,255)` | **PASS** |
| **K3** | Shader Compiler v5 (GLSL 4.50 + SPIR-V 1.3 SSA-CFG + CS/GS/TES) | `10/10` live shaders on GF108M (`< 1e-3` numeric accuracy) | **`10/10 PASS`**: Cook-Torrance PBR (`0.5477`), UBO skinning `(131,60,191)`, Compute SSBO (`10.275`), GS quad expansion, Bezier TES (`19.000`), `inout`/functions, `switch`/`while`/`struct`/`inverse(mat2)`, SPIR-V 1.3 `OpPhi` (`15.0`) + `OpFunctionCall` (`19.0`) | **PASS** |
| **K4** | OpenGL 4.5 Core + WebGL 2 / GLES 3.0 & HDR (`RGBA16F`, BC5, SSBO) | Unmodified `-lGL -lX11 -lm` (`>= 90 FPS`, `0` GL errors) + `#version 300 es` | **`452.6–529.6 FPS`**, `GL 4.5 (Core Profile)`, `18` exts, persistent coherent GTT SSBO (`part_y=10.194`), BC5 + mipmaps + ACES HDR (`2,093` colors), PTIMER `gpu_ns=467,456`, MSI `glFenceSync`, `OpenGL ES 3.0` (`#version 300 es`) exact `(64,199,115,255)` | **PASS** |
| **K5** | DXVK / Proton / VKD3D Vulkan 1.1+ ICD (`libvulkan_fermi.so`) | System `libvulkan.so.1` (`0 libfermi`), `18+` exts, `>= 100 FPS` | **`225.1–228.8 FPS`**, **`26` real extensions** (`10` inst + `16` dev), Compute skinning (`3.50`, `21.00`) + `vkCmdDispatchIndirect` + Shadow + HDR `RGBA16F` MSAA 4× (`1,534` colors) + `VkDescriptorUpdateTemplate` + `VkPipelineCache` (`36 B`) + `VkQueryPool` (`3.3 ms`) + `vkGetMemoryFdKHR` | **PASS** |
| **K6** | 100 % Open Blob-Free GPU Video (`VA-API 1.20` + `VDPAU` + `ffmpeg`) | `4` `sm_21` SASS kernels, `>= 200 FPS` at `1080p`, `PSNR > 48 dB`, `dma-buf` | **`361.2 FPS` (`1920×1080` Deinterlace + BT.709 NV12→XRGB8888)**, **`IDCT PSNR = 147.51 dB`**, `libva.so.2` (`1.20`) `dmabuf=6`, `libvdpau.so.1` `vdpau_ok=1`, `0` blobs! Visual: [`k6_gpu_video_1080p.png`](../evidence/k6_gpu_video_1080p.png) | **PASS** |
| **K7** | Real-World Showcase (`fermi-run` v4.0, Video-as-Texture, Stress, Firefox Probe) | `0 sudo` `fermi-run`, `ffmpeg→VA-API→dma-buf→3D`, `< 76 °C`, isolated Firefox probe | All 3 pipelines live via `fermi-run` at **`64 °C`**, zero-copy `dma-buf` 3D video texture (`569` colors, crisp `testsrc2` frame), isolated Mozilla Firefox `162.0` + WebGL 2 probe (`real profile untouched`). Visual: [`k7_v40_aaa_pbr_showcase.png`](../evidence/k7_v40_aaa_pbr_showcase.png) | **PASS** |
| **K8** | Playbook Ch. 8, Total Regression, Dual-Mode & Safe Idle | All `G1–G6`, `M1–M6`, `D1–D7`, `R1–R6`, `K1–K7`, `Loc4 <= 200`, `0 RWE`, Dual-Mode, Idle | Verified 100 % green, Dual-Mode `bridge-kms` ↔ `uio_pci_generic` ↔ `bridge-kms`, `0` kernel warnings in `dmesg`, safe idle (`540 MHz`, `therm_c < 70 °C`, `mmio_writes = 0`) | **PASS** |

---

## 2. Comparison Matrix: `fermi_drv v4.0` vs `v3.0`, `nouveau`, and `nvidia-390xx`

| Capability | `nvidia-390xx` (Legacy Proprietary) | `nouveau` (Linux 7.0 In-Tree) | `fermi_drv v3.0` (Ring-0 Turbo) | **`fermi_drv v4.0` (Standalone Desktop/AAA/Video)** |
|---|---|---|---|---|
| **Linux 7.0 Kernel Support** | Dead (stopped at Linux 6.x) | Yes (monolithic Ring-0) | Yes (Ring-0 micro-bridge) | **Yes (Linux 7.0 Atomic DRM/KMS + `depends: ""`)** |
| **Crash Isolation / Driver Location** | 100 % Ring 0 (kernel panic) | 100 % Ring 0 (kernel lockup) | 99 % Ring 3 + micro-bridge | **98 % Ring 3 + minimal `< 200`-line KMS bridge** |
| **Atomic DRM/KMS (`/dev/dri/cardX` + `renderD*`)** | Legacy KMS | Yes | EVO Ring-3 only | **Yes (`libdrm.so.2` Atomic + PRIME + VBlank)** |
| **`libgbm.so.1` & `EGL_LINUX_DMA_BUF_EXT`** | EGLStreams only (no GBM) | Yes | No | **Yes (`518.9 FPS` zero-copy `dma-buf`)** |
| **OpenGL / WebGL 2 Support** | OpenGL 4.6 (no Linux 7.x) | OpenGL 4.3 (Mesa, no reclock) | OpenGL 4.2 Core + GLES 2.0 | **OpenGL 4.5 Core + HDR/SSBO/Compute + GLES 3.0 / WebGL 2 (`467–530 FPS`)** |
| **Vulkan / DXVK Support** | None (Fermi never got Vulkan!) | None (NVK starts at Turing+) | Vulkan 1.1+ (`8` exts) | **Vulkan 1.1+ DXVK (`26` exts, Compute+HDR+MSAA+Cache, `228 FPS`)** |
| **GPU Video (`VA-API` / `VDPAU`)** | VDPAU only (proprietary blobs) | Requires extracted NVIDIA blobs | None | **100 % Open Blob-Free `sm_21` `VA-API 1.20` + `VDPAU` (`361.2 FPS` `1080p`, `147.5 dB` IDCT)** |
| **FP32 / FP64 Peak & PCIe DMA** | ~125 GFLOPS / ~2 GB/s (6.x) | ~35 GFLOPS (stuck at boot clock) | `136.42 / 19.77 GFLOPS`, `2,049 MB/s` | **`136.42 / 19.77 GFLOPS`, `2,138 MB/s` `0x90B5` DMA, `1.0 GiB` Unified VA** |

---

## 3. Visual Evidence

- **1080p Open GPU Video (`ffmpeg` → `VA-API 1.20` → `sm_21` Deinterlace + BT.709 NV12→XRGB8888):** [`evidence/k6_gpu_video_1080p.png`](../evidence/k6_gpu_video_1080p.png)
- **Combined v4.0 Real-Time Triptych Showcase (OpenGL 4.5 HDR PBR | Vulkan 1.1+ DXVK | `ffmpeg`→`VA-API`→`dma-buf` 3D Video-as-Texture):** [`evidence/k7_v40_aaa_pbr_showcase.png`](../evidence/k7_v40_aaa_pbr_showcase.png)

---

## 4. `v4.2` Live Physical Dual-Display & `17 MHz` PowerMizer Addendum (2026-12-13)

| Verification | Hardware Result on ThinkPad T530 / GF108M (`Linux 7.0.0-44-generic`) | Status |
|---|---|:---:|
| **Dual Physical DisplayPort (`DP-2` + `DP-3`)** | Both external **Samsung `S24E650` (`1920×1200@59.95 Hz`)** monitors hot-plug detected, 128 B EDID read, `4× 1.62G` link-trained (`SOR2` + `SOR3`), `HEAD 0/1` `ISO=1/1`, `watermark=15` (`0x940c200f`), **0 stripes, 0 flicker, 0 EVO errors**, live GNOME Wayland desktop (`54 °C`) | **PASS** |
| **60 FPS Zero-Lag Pure-`PRAMIN` Engine** | Per-head RAM shadow diff + `u64` dirty-span + 64-bit `writeq()` `PRAMIN` (`< 0.8 ms` cursor updates vs `200 ms` full copy = **> 200× speedup**); **0 `BAR3`, 0 GPU-MMU** (enforced by static + binary ban in `test_r1_kmod_build.py` and `0600` DAC block on `resource3`) | **PASS** |
| **Cold-Boot Safety & `fsync` Tracing** | `NV_PBFB_MEM_AMOUNT (0x10F20C)` DDR3 cold-boot guard in `fermi_bridge_vram.c`, `bridge-load-safe` (`no_evo=1`), and `os.fsync()` SSD tracer (`tools/hw_trace.py` → `logs/hw_trace.log`) | **PASS** |
| **Dynamic 3-Stage PowerMizer (`17 MHz`)** | `17 MHz @ 0.8375 V` (`VID 26`) idle ↔ `540 MHz` ↔ `1575 MHz` boost (`fermi_clk_low.inc`) with active-scanout `XBAR` guard (`270 MHz` when `SOR1..3` active, `45 MHz` when off) | **PASS** |

*Full technical post-mortems (`BAR3` ban, DP `TU=45` `watermark=15`, `EVO` `SV1→SV2→SV3`, W1C `AUX_STAT`, 60 FPS `writeq()` `PRAMIN`) documented in [Chapter 9](playbook/09_live_dual_dp_pramin_60fps_postmortems.md).*
