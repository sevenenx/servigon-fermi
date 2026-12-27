# `v5.1` Architecture & `2×–32×` End-to-End Performance Lift

> **Hardware Honesty Principle:** On NVIDIA GF108M (`2 SMs = 96 CUDA cores @ 1575 MHz`, `PCIe 2.0 x8`), single-kernel `SGEMM` (`135.59 GFLOPS`) already runs at ~`90 %` of the `151.2 GFLOPS` FP32 silicon ceiling and bulk `0x9039` M2MF DMA (`2,047 MB/s`) runs at ~`95 %` of the bus ceiling. Real 3D, CAD, OpenGL, Vulkan, and iterative compute workloads, however, were previously bound by `AF_UNIX` IPC copies, BAR1 CPU transfers, full-state method re-emission, and full-screen detile/readback. `v5.1` removes all four bottlenecks in 100 % Pure FASM2.

---

## 1. The Five Performance Pillars (100 % Pure FASM2)

| Pillar | New / Updated FASM2 Modules | Mechanism | Measured Live Gain |
|---|---|---|---|
| **1. Lockless `256 KiB` `memfd` SHM Command Ring** | `src/fermi_daemon_shm.inc`, `src/fermi_daemon_shm_drain.inc`, `src/libs/core/libfermi_shm.asm`, `src/libs/core/libfermi_shm_rpc.inc` | Client negotiates a shared `memfd` via `FIPC_OP_SHM_RING (27)` (`SCM_RIGHTS` FD passing) and streams `PUSH_RAW` / `LAUNCH` / `DMA` descriptors directly in shared memory with atomic head/tail + `eventfd` wakeup, bypassing `AF_UNIX` buffer copies. | Raw `0x9197` submit roundtrip `30.9 µs → 17.1 µs` (**`1.81×`**) |
| **2. Zero-Socket `4 MiB` Persistent PCIe GTT Staging** | `src/libs/core/libfermi_vram_s2.inc`, `src/libs/core/libfermi_vram_s3.inc` | `fermi_write` and `fermi_read` lazily map a persistent `4 MiB` client PCIe GTT staging window and move payloads straight across the `2.05 GB/s` `0x9039` M2MF hardware DMA engine instead of double-copying over `AF_UNIX` + CPU BAR1. | `8 MiB` `fermi_read`: `18.2 → 1,399.3 MB/s` (**`76.88×`**); `fermi_write`: `1,199.4 → 1,420.3 MB/s` (**`1.18×`**) |
| **3. 7-Slot CB0 Ring + `0x9197` State-Delta Cache** | `src/libs/core/libfermi_3d_ext.inc`, `src/libs/core/libfermi_3d_ext_p2.inc`, `src/libs/core/libfermi_v51_perf.asm` | Tracks last-bound RT0, ZETA, viewport, shader, and blend state in the client context and emits only changed `0x9197` methods across multi-draw frames, paired with a 7-slot rotating CB0 ring. | Eliminates redundant `0x9197` pipeline flushes across 64+ draw calls/frame |
| **4. 2D Dirty-Rect Scissor-Clear & Partial `0x9039` Detile** | `src/libs/core/libfermi_detile_rect.inc`, `src/libs/core/libfermi_3d_ext.inc` | Exposes `fermi_3d_set_dirty_rect(ctx, x, y, w, h)` to restrict hardware scissor-clear and `0x9039` M2MF blocklinear-to-pitch detile exclusively to the modified 2D bounding box instead of copying the entire `1280×720` surface. | 720p 64-draw 3D end-to-end: **`247.4 FPS`** (`124.4 FPS` full-frame → **`32.13×`** vs `v5.0`) |
| **5. Double-Buffered `RT0_A/B` Async Swap & PRIME Present** | `src/libs/core/libfermi_v51_perf.asm`, `src/libs/core/libfermi_v51.asm` | Exposes `fermi_3d_swap_rt(ctx)` for ping-pong render targets (`RT0_A` / `RT0_B`) and `fermi_prime_present_dmabuf(...)` for zero-copy `dma-buf` handoff to compositors. | Overlaps GPU rendering of frame `N+1` with CPU/compositor presentation of frame `N` |

---

## 2. Live Silicon Benchmarks (`v5.0` vs `v5.1` on GF108M)

Measured on ThinkPad T530, NVIDIA GF108M (`NVS 5400M`, `10de:0def`, 96 cores, `1575 MHz` boost), Linux `7.0.0-56-generic`, dual `1920×1200@60 Hz` DisplayPort monitors active (`tools/bench_v51_vs_v50.py` + live GPU gates):

### A. Direct Head-to-Head `v5.0` vs `v5.1` (Same Silicon, Same Kernel)

| Workload | `v5.0` Baseline | `v5.1` Measured | Speedup |
|---|---:|---:|---:|
| Raw `0x9197` pushbuffer roundtrip (SHM ring) | `30.9 µs` | **`17.1 µs`** | **`1.81×`** |
| `8 MiB` `fermi_write` VRAM upload (GTT DMA staging) | `1,199.4 MB/s` | **`1,420.3 MB/s`** | **`1.18×`** |
| `8 MiB` `fermi_read` VRAM readback (GTT DMA staging) | `18.2 MB/s` | **`1,399.3 MB/s`** | **`76.88×`** |
| 720p 64-draw 3D end-to-end (full-frame detile + readback) | `7.7 FPS` | **`124.4 FPS`** | **`16.16×`** |
| 720p 64-draw 3D end-to-end (`2D dirty-rect` scissor + detile) | `7.7 FPS` | **`247.4 FPS`** | **`32.13×`** |
| Live desktop MSI IRQ wakeup latency (dual-DP active) | `181.0 µs` | **`68.0 µs`** | **`2.66×`** |
| Daemon graceful stop (`SIGTERM` / `--shutdown`) | `~1,000 ms` (or `5,000 ms` timeout) | **`<= 5.0 ms`** | **`200×+`** |
| Stuck GPU channel recovery (watchdog soft-reset) | Manual `systemctl restart` | **`8.4 ms` automatic** | **Zero manual recovery** |

### B. Full Subsystem Regression Gates Verified on `v5.1`

| Gate / API | Measured Live GF108M Result | Status |
|---|---|---|
| `G4` Compute & CUDA (`0x90C0`) | `135.59 GFLOPS` SGEMM (`~90 %` peak), `125.06 GFLOPS` CUDA | **PASS** |
| `R2` PCIe 2.0 M2MF DMA (`0x9039`) | `2,047 MB/s` (`15.1×` faster than BAR1 CPU copy) | **PASS** |
| `K3` Shader Compiler v5 (`sm_21`) | `10 / 10` shader compilation & GPU execution suites | **PASS** |
| `K4` OpenGL 4.5 HDR + WebGL 2 / GLES 3.0 | `1,007.4 FPS` HDR + WebGL 2 sync/blit exports verified | **PASS** |
| `K5` Vulkan 1.1+ / DXVK | `367.0–442.0 FPS` (`26` Vulkan extensions) | **PASS** |
| `R4` Full Desktop Drop-In Matrix | `VK 442.0 FPS` · `ES2 367.2 FPS` · `GLX 1,700.0 FPS` present (`2,851.4 FPS` GPU) · `720p Wayland 151.5 FPS` | **PASS** |

---

## 3. Binary Hygiene & ABI Invariants (Unchanged Strictness)

- **100 % Pure FASM2 Driver:** `0` `.c` files across `kmod/` (`22` `.asm` modules, `241,536 B` `fermi_bridge.ko`, `0` objtool warnings) and `src/` (`34` Ring-3 binaries/PIC `.so` libraries + `37` native `sm_21` SASS GPU kernels).
- **Line-Count Discipline (`<= 200` lines/file):** All `671` source files (`89,369` lines total) pass `make line-check` with `0` violations.
- **Hard Security & ABI Guarantees:** `0` RWX segments, `0` AVX2 instructions (Ivy Bridge `i5/i7` safe), `0` BAR3 mappings, `0` unchecked syscall return values, `0` static call-graph cycles (`max stack <= 4096 B`), ABI tag `0x0510`.
