# Fermi-Servigon `fermi_drv v2.0` — Drop-In Linux 7.x Benchmark & Verification Scorecard

> **Target Silicon:** NVIDIA GF108M (NVS 5400M, PCI `0000:01:00.0`, `[10de:0def]`, rev `a1`, Fermi `sm_21`, 96 CUDA cores, 512 MiB DDR3)
> **Host OS:** Linux `7.0.0-44-generic` (x86_64), **0 % `nouveau`**, **0 custom kernel modules**, **0 `sudo` at build/install/runtime**, Intel `i915` (`00:02.0`) 100 % untouched.
> **Reusable Blueprint:** [GPU_DRIVER_ENGINEERING_PLAYBOOK.md](GPU_DRIVER_ENGINEERING_PLAYBOOK.md) (+ [01](playbook/01_bringup_safety_mmu.md) · [02](playbook/02_engines_isa_perf.md) · [03](playbook/03_hardware_postmortems.md) · [04](playbook/04_dropin_apis_and_microkernel.md))

---

## 1. Executive Comparison on Linux 7.x (`GF108M / NVS 5400M`)

| Capability / Metric | `nvidia-390xx` (Closed Legacy) | `nouveau` (Linux 7.x Stock) | **Fermi-Servigon `fermi_drv v2.0` (Measured Live)** |
|---|---|---|---|
| **Linux 7.0+ Kernel Support** | Broken (abandoned at Linux 6.x) | Supported (monolithic Ring 0) | **Native Ring-3 (`uio_pci_generic`), kernel-version independent** |
| **Crash Containment** | Ring-0 kernel panic / hard reboot | Ring-0 lockup / reboot | **Ring-3 isolated (`SIGKILL` auto-reap `0 B` leak, `< 40 ms` restart)** |
| **FP32 Peak Compute (`2048²`)** | ~110–130 GFLOPS (legacy CUDA 8) | No CUDA / limited OpenCL | **`136.44 GFLOPS` (`90.2 %` theoretical peak, C `libfermi.so` & SASS)** |
| **FP64 Peak Compute (`512²`)** | ~18 GFLOPS | N/A | **`19.77 GFLOPS` (`98.1 %` theoretical peak)** |
| **Transformer AI Block (`S=64,D=64,H=128`)** | N/A on Linux 7.x | N/A | **`220.3 µs` (`max_err = 8.57e-8`, Softmax + LayerNorm + GELU)** |
| **Drop-In Vulkan 1.1+ WSI** | **None** (Fermi never got Vulkan!) | **None** (`nvk` skips Fermi!) | **Full Khronos ICD v5 + Wayland/Xlib `VkSwapchainKHR` (`25.4 FPS` live WSI)** |
| **Drop-In EGL 1.4 / OpenGL ES 2.0 + FBO** | Broken on Linux 7.x | Basic (often stuck at boot clock) | **`libEGL.so.1` + `libGLESv2.so.2` (`26.1 FPS` live X11 + GPU FBO RTT)** |
| **Drop-In Desktop OpenGL 2.1 / GLX (`glxgears`)** | Broken on Linux 7.x | Often throttled / no P0 reclock | **`libGL.so.1`: `1,998–2,109 FPS` GPU render / `86.4 FPS` live X11 `XShm`** |
| **Drop-In CUDA Driver API** | Broken on Linux 7.x | None | **`libcuda.so.1`: `126.55 GFLOPS` SGEMM + Streams + Context Stack** |
| **Dynamic Shader JIT Compiler** | Proprietary binary blob | Mesa NIR (~50+ MB) | **Built-in SPIR-V + GLSL → `sm_21` SPHv2 JIT (`0.01–0.05 ms` compile!)** |
| **Multi-Client Isolation & Monitoring** | `nvidia-smi` | None | **`fermi-daemon v2` (`poll×16`, `480 MiB` tagged VRAM) + `fermi-smi` + `fermi-run`** |
| **Microkernel Portability** | Impossible | Impossible | **Verified on Servigon OS (`3-call HAL`, `CPL=3→0→3`)** |

---

## 2. Complete Verified Gate Matrix (`M1–M8` + `G1–G6`)

| Gate | Scope | Test Suite | Key Live GF108M Silicon Result |
|---|---|---|---|
| **M1** | Multi-client `fermi-daemon v2` (`33.6 KiB`, `0 libc`), `fermi-smi`, `systemd --user` | [test_m1_multiclient.py](../tests/test_m1_multiclient.py) | 3 parallel clients (`0` collisions), `SIGKILL` `96 MiB -> 0 B` leaked, `540 MHz` idle `65 °C` |
| **M2** | Unified Shader Compiler v3 (GLSL ES 1.00/1.20 + SPIR-V VP/FP/Compute → `sm_21`) | [test_m2_shader_compiler.py](../tests/test_m2_shader_compiler.py) | `7/7` dynamic shaders bit-exact/pixel-verified on silicon (`0.01–0.05 ms` compile) |
| **M3** | Drop-in Vulkan 1.1+ WSI ICD (`~/.config/vulkan/icd.d/fermi_icd.json`, NO `VK_DRIVER_FILES`) | [test_m3_vk_wsi.py](../tests/test_m3_vk_wsi.py) | System `libvulkan.so.1` auto-discovers GF108M, Wayland `VkSwapchainKHR` `25.4 FPS` |
| **M4** | Drop-in `dist/dropin/libEGL.so.1` + `libGLESv2.so.2` + GPU FBO Render-to-Texture | [test_m4_gles2_dropin.py](../tests/test_m4_gles2_dropin.py) | Unmodified `es2gears_dropin`: `26.1 FPS` live X11 + FBO plasma PIP (`10,192` lit px) |
| **M5** | Drop-in `dist/dropin/libGL.so.1` + GLX 1.4 (`glBegin`/`glEnd` + VRAM Display Lists) | [test_m5_glxgears.py](../tests/test_m5_glxgears.py) | Classic unmodified `glxgears_std`: **`1,998.3 FPS` GPU / `86.4 FPS` live X11 `XShm`** |
| **M6** | Zero-sudo `install_dropin_user.sh`, `fermi-run`, `fermi-smi`, `libcuda.so.1` streams | [test_m6_dropin_ux.py](../tests/test_m6_dropin_ux.py) | All 4 stacks live via `fermi-run` + `systemd --user`; Intel `i915` 100 % untouched |
| **M7** | Reusable 5-document GPU Driver Engineering Playbook | [GPU_DRIVER_ENGINEERING_PLAYBOOK.md](GPU_DRIVER_ENGINEERING_PLAYBOOK.md) | 5 docs, 29 internal links verified (`broken = 0`), 8 real silicon post-mortems |
| **M8** | Total regression, Servigon OS parity, security/hygiene audit & idle verify | `make line-check build test test-gates test-v2` | **100 % PASS** across all unit, QEMU, Servigon OS, v1.0 (`G1–G6`) & v2.0 (`M1–M6`) suites |

---

## 3. Visual Silicon Evidence (All Captured Live from GF108M `0x9197`)

- **Vulkan 1.1+ WSI Rotating 3D Cube (SPIR-V VP+FP → `sm_21`, Wayland Swapchain):** [m3_vk_wsi_cube.png](../evidence/m3_vk_wsi_cube.png) (`640×480`, `32.3 %` coverage, 3 vividly lit cube faces)
- **Drop-In OpenGL ES 2.0 3D Gears + Live GPU FBO Plasma PIP:** [m4_es2gears.png](../evidence/m4_es2gears.png) (`640×480`, `R=49,497`, `G=12,518`, `B=12,295`, `FBO_PIP=10,192`)
- **Drop-In Desktop OpenGL 2.1 / GLX Classic `glxgears`:** [m5_glxgears.png](../evidence/m5_glxgears.png) (`300×300`, `1,998–2,109 FPS` GPU / `86.4 FPS` live X11, `R=16,144`, `G=3,732`, `B=3,195`)
- **v1.0 Foundation Proofs:** [g1_scene_720p.png](../evidence/g1_scene_720p.png) (`504.9 FPS` HD) · [g5_vulkan_3d.png](../evidence/g5_vulkan_3d.png) · [g5_gles2_3d.png](../evidence/g5_gles2_3d.png)

---

## 4. Security, Determinism, Code Hygiene & Microkernel Parity

| Audit Check | Command / Tool | Measured Result |
|---|---|---|
| **Root Repository Line Limit (`<= 200`)** | `make line-check` | `768 files, 85,568 lines, errors=0, over_limit=0` |
| **`fermi_drv` Line Limit (`<= 200`)** | `make -C fermi_drv line-check` | `198 files, errors=0, over_limit=0` |
| **FASM2 Determinism (`2×` SHA-256)** | `tools/build_fermi.py` | **10/10 ELF64 binaries (`0 libc`, `0 RWX`) + 26 `sm_21` kernels bit-exact** |
| **ELF `readelf -lW` NX Security** | All 26 ELF binaries/SOs (incl. `dist/dropin/*`) | **`RWE = 0`** (`-O2 -Wall -Wextra -Werror -Wl,-z,noexecstack`) |
| **ELF `0-RWX` / `0-libc` Audit** | All 10 FASM2 binaries | **`UNLOAD_VERIFIED=1 RWX_MAPPINGS=0` on 10/10** |
| **Servigon OS Microkernel Parity** | `make line-check build test` | **100 % PASS** (`23 files`, `2×` det., 3-call HAL `CPL=3→0→3`) |
| **Bytecode Hygiene** | `find . -name '__pycache__' -o -name '*.pyc'` | **`0` files** |
| **Safe Idle Verification** | `/usr/local/libexec/fermi-probe` (`STRICT_RO`) | **`540 MHz` (`M=9,N=35,P=1`), `therm_c < 70 °C`, `mmio_writes = 0`** |
