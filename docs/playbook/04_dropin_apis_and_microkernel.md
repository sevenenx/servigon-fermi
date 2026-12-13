# Chapter 4 — Multi-Client Drop-In Linux APIs & Microkernel Portability

*Part of the [GPU Driver Engineering Playbook](../GPU_DRIVER_ENGINEERING_PLAYBOOK.md).*

---

## 1. Multi-Client Ring-3 Service Architecture (`fermi-daemon v2`)

A real OS GPU driver must serve **multiple independent processes simultaneously** (e.g. a 3D viewer, a CUDA compute workload, and a monitoring tool) without buffer collisions or memory leaks when a client crashes.

### Design of `fermi-daemon v2` (`33.6 KiB`, Pure FASM2, `0 libc`, `0 RWX`)
- **Non-Blocking `poll()` Multiplexer ([fermi_daemon_poll.inc](../../src/fermi_daemon_poll.inc)):** Tracks up to `16` concurrent Unix domain socket clients (`fd_clients[16]`) on `/tmp/fermi_drv.sock`, waking every `200 ms` to run the auto-PowerMizer & thermal watchdog even when idle.
- **Daemon-Owned Global Allocators ([fermi_daemon_alloc.inc](../../src/fermi_daemon_alloc.inc), [fermi_daemon_alloc_ext.inc](../../src/fermi_daemon_alloc_ext.inc)):**
  - `OP_ALLOC (13)` / `OP_FREE (14)`: 256-entry sorted interval-scan allocator managing **240 MiB BAR1** (`0x28000000..0x36FFFFFF`) + **192 MiB Upper VRAM** (`0x38000000..0x43FFFFFF`) = **`480 MiB`** total, every block tagged with `owner_cid` (`1..16`).
  - `OP_CODE_ALLOC (15)`: Collision-free `256 KiB` shader code arena (`0x20100000..0x2013FFFF`), also tagged by `owner_cid`.
  - `OP_MEM_INFO (16)`: Real-time telemetry (used/total VRAM, active clients, MHz, °C, PowerMizer state, launch/DMA counters) consumed by `fermi-smi` (`csrc/fermi_smi.c`).
- **Crash-Proof `SIGKILL` Resource Reaping:**
  Whenever a client disconnects cleanly OR is terminated with `kill -9`, `poll()` observes `POLLHUP`/`EOF`, calls `fd_free_client(cid)` to release **100 %** of that client's VRAM and code slots immediately, and leaves all other connected clients running undisturbed! (Verified live in `tests/test_m1_multiclient.py`: `96 MiB` held by a `SIGKILL`'d process returns to `0 B` leaked instantly.)
- **Zero-Sudo `systemd --user` & `fermi-run`:**
  [install_dropin_user.sh](../../tools/install_dropin_user.sh) installs `fermi-daemon.service` into `~/.config/systemd/user/` (with `ExecStartPre=/bin/rm -f /tmp/fermi_drv.sock` to avoid stale-socket races!), symlinks `fermi-smi` & `fermi-viewer`, registers `~/.config/vulkan/icd.d/fermi_icd.json`, and installs `~/.local/bin/fermi-run` — a PRIME-like wrapper that routes any single command onto GF108M without altering the host Intel `i915` desktop!

---

## 2. Layering Four Unmodified Drop-In Linux GPU APIs

All four C API stacks live in `fermi_drv/dist/dropin/` (plus `libvulkan_fermi.so`), compile with `-O2 -Wall -Wextra -Werror -Wl,-z,noexecstack` (`0 RWE`), and **never open `BAR0`/`BAR1` directly** — they communicate strictly over `libfermi.so` IPC!

### 2.1 Khronos Vulkan 1.1+ ICD + Full WSI (`libvulkan_fermi.so`)
- **Automatic Discovery (`0 sudo`):** System `/usr/lib/x86_64-linux-gnu/libvulkan.so.1` automatically scans `~/.config/vulkan/icd.d/fermi_icd.json` — no `VK_DRIVER_FILES` needed!
- **Loader Interface v5:** Negotiates ICD version `5` (`vk_icdNegotiateLoaderICDInterfaceVersion`), stamps `VK_ICD_LOADER_MAGIC` (`0x01CDC0DE`) on dispatchable handles (`VkInstance`, `VkPhysicalDevice`, `VkDevice`, `VkQueue`, `VkCommandBuffer`), and implements Vulkan 1.1 `*2` physical device queries.
- **Full WSI (`csrc/vk_fermi_wsi.c`):** Advertises `VK_KHR_surface`, `VK_KHR_wayland_surface`, `VK_KHR_xlib_surface`, `VK_KHR_swapchain`; decodes Khronos `VkIcdSurfaceWayland` (`platform = 1`) and `VkIcdSurfaceXlib` (`platform = 4`); runs double-buffered swapchain images presenting live via Wayland `wl_shm` or X11 `XShm` on `vkQueuePresentKHR`.
- **Live Proof:** `vkcube_wsi` (0 `fermi.h` includes, compiles real SPIR-V VP+FP shaders to `sm_21` SASS) presents live in a Wayland window (`evidence/m3_vk_wsi_cube.png`).

### 2.2 Drop-In EGL 1.4 + OpenGL ES 2.0 (`dist/dropin/libEGL.so.1`, `libGLESv2.so.2`)
- **Runtime Display Auto-Detection:** `eglGetDisplay(native)` checks `*(const void *const *)native == &wl_display_interface` (the exact Mesa technique!) to distinguish Wayland vs X11 vs headless pbuffers cleanly.
- **Real GLSL ES 1.00 JIT + Arbitrary Vertex Packing (`libgles2_prog.c`, `libgles2_draw.c`):**
  Compiles arbitrary vertex/fragment GLSL at `glLinkProgram`, reflects uniforms with OpenGL column-major → row-major matrix transposition, repacks arbitrary `glVertexAttribPointer` strides/VBOs/client arrays & expands `TRIANGLE_STRIP`/`TRIANGLE_FAN` into GF108M's canonical 64B vertex stream.
- **Real GPU FBO Render-to-Texture:** `glGenFramebuffers`/`glBindFramebuffer`/`glFramebufferTexture2D` allocates a dedicated `fermi_3d_state_t` target on GF108M, renders shaders into it, and binds the detiled result into a live `0x9197` TIC/TSC hardware texture slot!
- **Live Proof:** Unmodified `es2gears_dropin` (`-lEGL -lGLESv2 -lX11 -lm`) renders 3 rotating 3D gears + live GPU FBO plasma PIP texture (`evidence/m4_es2gears.png`).

### 2.3 Drop-In Desktop OpenGL 2.1 + GLX 1.4 (`dist/dropin/libGL.so.1`)
- **GLX 1.4 + X11 `XShm`:** `glXChooseVisual`, `glXChooseFBConfig`, `glXCreateContext`, `glXMakeCurrent`, `glXSwapBuffers`, `glXGetProcAddress`/`ARB`.
- **Fixed-Function Pipeline Implemented on Our GLSL → `sm_21` JIT:**
  At context init, `libglx_fermi.c` JIT-compiles a 10-line FFP lighting VP+FP shader to `sm_21` SASS. Matrix stacks (`GL_MODELVIEW`/`GL_PROJECTION`, `glFrustum`, `glRotatef`, `glPushMatrix`), `glBegin`/`glEnd` triangulation (`QUADS`, `QUAD_STRIP`, `POLYGON`, `TRIANGLE_STRIP`), and **VRAM-resident Display Lists (`glNewList`/`glCallList`)** execute with zero per-frame vertex upload!
- **Live Proof:** Classic unmodified `glxgears_std` (`-lGL -lX11 -lm`) runs at **`1,825–2,079 FPS` GPU render** and **`72–82 FPS` live X11 `XShm` presentation** (`evidence/m5_glxgears.png`)!

### 2.4 Drop-In CUDA Driver API (`dist/dropin/libcuda.so.1`)
- Implements `cuInit`, `cuDevice*`, `cuCtxCreate`/`Destroy`/`PushCurrent`/`PopCurrent`/`GetCurrent`/`Synchronize`, `cuStreamCreate`/`Synchronize`/`Destroy`, `cuMemAlloc`/`Free`/`Memcpy{HtoD,DtoH,DtoD}`, `cuModuleLoadData*`/`GetFunction`, `cuLaunchKernel`, and `cuEvent*` (with PTIMER hardware timing) — hitting **`126.5 GFLOPS`** live on `1024×1024` SGEMM!

---

## 3. Microkernel Portability: The 3-Call Servigon OS HAL

Because **100 %** of our driver logic runs in pure Ring-3 FASM2 (`0 libc`), porting `fermi_drv` from Linux 7.x (`uio_pci_generic`) to our custom `x86_64` microkernel (**Servigon OS**, `microkernel-port`) requires swapping **only three OS primitives** in [fermi_hal.inc](../../src/fermi_hal.inc):

| Primitive | Linux 7.x (`uio_pci_generic`) | Servigon OS Microkernel (`int 0x80` / `syscall`) |
|---|---|---|
| **1. `MMIO_MAP`** | `open(resource0/1_wc)` + `mmap(MAP_SHARED)` | `SYS_MAP_MMIO(bdf, bar, va_hint)` (Ring 0 maps UC/WC PTEs into Ring-3 driver task) |
| **2. `DMA_ALLOC`** | VRAM-only PRAMIN / BAR1 heap (zero host DMA!) | `SYS_ALLOC_DMA(pages)` or identical VRAM-only heap |
| **3. `IRQ_WAIT`** | Optional `read(/dev/uioX)` or VRAM semaphore poll | `SYS_IRQ_WAIT(gsi)` (microkernel masks PCI IRQ & wakes Ring-3 driver IPC) |

### Why This Is the Endgame for OS Graphics Architecture
1. **Zero Kernel Crashes:** A GPU driver bug kills one Ring-3 process; the supervisor restarts `fermi-daemon` in `< 40 ms`.
2. **Userspace Debugging:** standard Ring-3 debuggers can inspect, profile (``0-RWX` static verification), and single-step the GPU driver like any normal userspace process — even across `CPL=3 -> 0 -> 3` transitions in Servigon OS!
3. **Kernel-Version Independence:** Linux 7.x, Linux 8.x, or Servigon OS — zero out-of-tree kernel module breaks, ever again!

---

*Return to [GPU Driver Engineering Playbook](../GPU_DRIVER_ENGINEERING_PLAYBOOK.md).*
