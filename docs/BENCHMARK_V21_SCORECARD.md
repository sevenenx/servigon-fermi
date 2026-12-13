# Fermi-Servigon `fermi_drv v2.1` — Display Engine (EVO/PRIME) & Game-Class OpenGL 4.2 / Vulkan 1.1+ Scorecard

> **Target Silicon:** NVIDIA GF108M (NVS 5400M, PCI `0000:01:00.0`, `[10de:0def]`, rev `a1`, Fermi `sm_21`, 96 CUDA cores, 512 MiB DDR3)
> **Host OS:** Linux `7.0.0-44-generic` (x86_64), **0 % `nouveau`**, **0 custom kernel modules**, **0 `sudo` at build/install/runtime**, Intel `i915` (`00:02.0`, `LVDS-1`/`VGA-1`) 100 % untouched.
> **Reusable Playbook:** [GPU_DRIVER_ENGINEERING_PLAYBOOK.md](GPU_DRIVER_ENGINEERING_PLAYBOOK.md) ([Ch. 1](playbook/01_bringup_safety_mmu.md) · [Ch. 2](playbook/02_engines_isa_perf.md) · [Ch. 3](playbook/03_hardware_postmortems.md) · [Ch. 4](playbook/04_dropin_apis_and_microkernel.md) · [Ch. 5](playbook/05_display_kms_prime.md) · [Ch. 6](playbook/06_game_engines_gl4_dxvk.md))

---

## 1. Version Evolution (`v2.0` → `v2.1` Live Measurements on GF108M)

| Capability / Benchmark | `fermi_drv v2.0` | **`fermi_drv v2.1` (Measured Live)** | Delta / Upgrade |
|---|---|---|---|
| **External Physical Display Engine** | None | **VBIOS DCB 4.0 + `NV_PDISP` + DP-AUX + EVO `0x857D`/`0x857C`/`0x857A`** | New Ring-3 `fermi-display` + `720p`/`1080p` EVO scanout |
| **PRIME Vulkan WSI (`640×480` live)** | `25.4 FPS` | **`47.1–49.2 FPS`** | **`+94 %`** via GPU RGB565 async packer |
| **PRIME OpenGL ES 2.0 (`640×480` live)** | `26.1 FPS` | **`46.4–48.6 FPS`** | **`+86 %`** via GPU RGB565 async packer |
| **PRIME Desktop `glxgears` (`300×300` X11)** | `86.4 FPS` (`1,998` GPU) | **`143.2–166.4 FPS`** (`2,140–2,242` GPU) | **`+93 %`** live X11 window presentation |
| **PRIME 720p Viewer (`1280×720` Wayland)** | `~35 FPS` | **`50.3 FPS`** (`314.2–369.9 FPS` GPU+Detile) | Double-buffered async `2×2` / `1×1` GPU packer |
| **Shader Compiler (`fermi_sc`)** | v3 (straight-line + ternary) | **v4 (Real `SSY`/`PBK`/`BRA`/`BRK`/`KIL` CFG, `int`/`LOP`, `dFdx`/`dFdy`, UBO/SSBO)** | `0.04 ms` 3D raymarch sphere + `1024/1024` SPIR-V loops |
| **Advanced `0x9197` 3D Hardware** | Basic RT0 + Z32F + 2D TEX | **MSAA 4× + HW Resolve, Cubemaps, 6-Lvl Mips, Shadow Maps, 4× MRT, `Z24S8` Stencil, S3TC DXT1/DXT5** | All 5 hardware engines verified bit-exact live |
| **Drop-In Desktop OpenGL (`libGL.so.1`)** | OpenGL 2.1 / GLX 1.4 | **OpenGL 4.2 Core (`GLSL 4.20`) + VAO/UBO/Instancing/MRT/MSAA/DXT1-5** | Unmodified GL 3.3 Core scene (`1,447` colors) |
| **Drop-In Vulkan (`libvulkan_fermi.so`)** | Vulkan 1.1 Basic WSI (1 ext) | **Vulkan 1.1+ Game/DXVK (`5` exts, UBO/SSBO/Samplers, Multi-Pass Shadow→MSAA4, `DrawIndirect`, `ResolveImage`)** | Unmodified Vulkan multi-pass scene (`1,686` colors) |
| **FP32 / FP64 / AI Peak Compute** | `136.44` / `19.77` GFLOPS | **`136.44` FP32 / `19.77` FP64 GFLOPS · Transformer `222.7 µs`** | Zero regression (`90.2 %` / `98.1 %` peak) |

---

## 2. Complete `v2.1` Gate Matrix (`D1–D8`)

| Gate | Deliverable | Test Suite | Verified Live GF108M Silicon Result |
|---|---|---|---|
| **D1** | VBIOS DCB 4.0 parser, `NV_PDISP` allowlist & DP-AUX EDID (`fermi-display`) | [test_d1_display_probe.py](../tests/test_d1_display_probe.py) | Decoded all 8 T530 DCB outputs (`DP`/`TMDS`/`ANALOG`), safe `DP-AUX` probe, `i915` untouched |
| **D2** | Ring-3 EVO Display Engine (`0x857D` Core + `0x857C` Base + `0x857A` Cursor) | [test_d2_evo_scanout.py](../tests/test_d2_evo_scanout.py) | `1280×720@74.25 MHz` & `1920×1080@148.5 MHz` EVO Core/Base/Cursor PIO + `HEAD0` RG + 2 flips |
| **D3** | Double-buffered async GPU RGB565 PRIME (`libfermi_prime.c`) | [test_d3_prime_async.py](../tests/test_d3_prime_async.py) | **VK `49.2 FPS` · ES2 `48.6 FPS` · GLX `166.4 FPS` (`2,140` GPU) · 720p `50.3 FPS`** |
| **D4** | Shader Compiler v4 (`SSY`/`PBK`/`BRA`/`BRK`/`KIL`, `int`/`LOP`, `dFdx`/`dFdy`) | [test_d4_shader_cfg.py](../tests/test_d4_shader_cfg.py) | `5/5` live CFG shaders: Raymarch `0.04 ms`, `KIL`, XOR checker, `dFdx/dFdy`, SPIR-V loop `1024/1024` |
| **D5** | Advanced `0x9197` 3D HW (`libfermi_tex_adv.c`, `libfermi_3d_adv.c`, `Z24S8`) | [test_d5_hw_features.py](../tests/test_d5_hw_features.py) | `5/5` bit-exact: DXT1/DXT5+Mips, Cubemap, 4× MRT, `Z24S8` Stencil, Shadow Map + MSAA 4× (`aa_edge_px=77`) |
| **D6** | OpenGL 4.2 Core Profile drop-in `dist/dropin/libGL.so.1` | [test_d6_gl33_engine.py](../tests/test_d6_gl33_engine.py) | Unmodified `-lGL -lX11 -lm` app (`0 libfermi`): 9 instanced DXT1 cubes + Shadow + Cubemap + MSAA 4× + UBO (`1,447` colors) |
| **D7** | Game-ready Vulkan 1.1+ & DXVK layer `dist/libvulkan_fermi.so` | [test_d7_vk_game_stack.py](../tests/test_d7_vk_game_stack.py) | Unmodified `libvulkan.so.1` app (`0 libfermi`): 5 extensions, Shadow Pass→MSAA 4×→`DrawIndirect`→`ResolveImage`→WSI (`1,686` colors) |
| **D8** | Playbook Ch. 5–6, Scorecard v2.1, total regression, security & idle verify | `make line-check build test test-gates test-v2 test-v21` | **100 % PASS** across `fermi_drv` unit + `G1–G6` + `M1–M6` + `D1–D7` |

---

## 3. Visual Silicon Evidence (`fermi_drv v2.1`)

All 4 new `v2.1` visual proofs were captured live from GF108M (`0x9197`) VRAM and visually verified:
- **D4 — 3D Raymarching Sphere (`for` + `PBK`/`BRK` + `if/else` Phong in `0.04 ms`):** [d4_raymarch_cfg.png](../evidence/d4_raymarch_cfg.png)
- **D5 — 4-Panel Advanced `0x9197` Showcase (DXT1/DXT5+Mips, Cubemap, MRT/Stencil, Shadow+MSAA 4×):** [d5_msaa_cubemap_shadow.png](../evidence/d5_msaa_cubemap_shadow.png)
- **D6 — Unmodified OpenGL 3.3/4.2 Core Scene (9× Instanced DXT1 Cubes + Shadow Map + Cubemap + MSAA 4× + UBO):** [d6_gl33_engine.png](../evidence/d6_gl33_engine.png)
- **D7 — Unmodified Vulkan 1.1+ Multi-Pass Game Pipeline (Shadow→MSAA 4×→`DrawIndirect`→`ResolveImage`→Wayland WSI):** [d7_vk_game_pipeline.png](../evidence/d7_vk_game_pipeline.png)

---

## 4. Security, Determinism, Hygiene & Microkernel Regression Summary

| Audit Check | Command / Scope | Verified Result |
|---|---|---|
| **Root Line Limit (`<= 200`)** | `make line-check` | `770 files, 85,857 lines, errors=0, over_limit=0` |
| **`fermi_drv` Line Limit (`<= 200`)** | `make -C fermi_drv line-check` | `232 files, 29,854 lines, errors=0, over_limit=0` |
| **Core ELF Static Hygiene** | `make test` | **100 % PASS** (`29/29` 0-libc/0-RWX, QEMU ring-0, KGDB, ktrace) |
| **Servigon OS Microkernel Parity** | `make line-check build test` | **100 % PASS** (`23 files`, `2×` det., BGA + Fermi `CPL=3→0→3`) |
| **FASM2 Determinism (`2×` SHA-256)** | `fermi_drv/tools/build_fermi.py` | **10/10 ELF64 (`0 libc`, `0 RWX`) + 28 `sm_21` kernels bit-exact** |
| **ELF `readelf -lW` NX Audit** | All `31` ELF binaries & `.so` libs (`dist/` + `dist/dropin/`) | **`RWE = 0`** (`-O2 -Wall -Wextra -Werror -Wl,-z,noexecstack`) |
| **ELF `0-RWX` / `0-libc` Audit** | All `10` FASM2 binaries | **`UNLOAD_VERIFIED=1 RWX_MAPPINGS=0` on 10/10** |
| **Zero-Sudo User Drop-In Install** | `fermi_drv/tools/install_dropin_user.sh` | Installed `fermi-run`, `fermi-smi`, `fermi-viewer`, `fermi-display`, `fermi_icd.json`, `systemd --user` |
| **Bytecode & Docs Link Hygiene** | `find ... __pycache__/*.pyc` + internal markdown link check | **`0` `__pycache__`/`.pyc`**, **`0` broken doc links** |
| **Safe Idle State (`STRICT_RO`)** | `/usr/local/libexec/fermi-probe` | **`540 MHz` (`M=9,N=35,P=1`, `cfg=0x00010000`), `therm_c < 70 °C`, `mmio_writes = 0`** |
