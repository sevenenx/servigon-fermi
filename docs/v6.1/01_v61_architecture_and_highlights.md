# `fermi_driver v6.1` — Architecture, Tear-Free HW VBlank Display & Compute Enhancements

## 1. Tear-Free 60 FPS Display Engine (Hardware VBlank + Double-Buffered EVO + `0x9039` FB DMA)

In `v6.0.x`, desktop updates used single-buffered front-buffer overwrites via uncached BAR0 `PRAMIN` (`40–100 ms` on large window drags) paired with a software `hrtimer` VBlank tick, causing visible horizontal fringes during fast window dragging.

`v6.1` replaces all three pieces while preserving **0 BAR3** and strict ascending lock order (`PFIFO_LOCK(1) -> PM_LOCK(2) -> DISP_LOCK(3)`):

1. **Hardware `NV_PDISP` VBlank MSI IRQ (`kmod/fermi_bridge_irq.asm`, `fermi_bridge_kms_p2.inc`):**
   - Routes real GF108M Head 0 (`0x04`) and Head 1 (`0x08`) vertical-blanking interrupts via `NV_PDISP_INTR_1 (0x610024)` / `NV_PDISP_INTR_EN_1 (0x61002C)` and `NV_PMC_INTR_0` bit 26 (`0x04000000`) directly into the existing PCIe MSI handler (`fermi_bridge_isr` → `drm_crtc_handle_vblank()`).
   - `fermi_crtc_flush()` arms flip completion with `drm_crtc_arm_vblank_event()` so GNOME/Mutter receives page-flip timestamps locked to the physical `59.95 Hz` DisplayPort raster beam.
   - `evo_push_kick()` temporarily masks `NV_PMC_PDISP_BIT` during modeset supervisor handshakes (`SV1..SV3`) to guarantee zero MSI storms. The `hrtimer` remains purely as an automatic fallback when booted with `no_evo=1`.
2. **Double-Buffered EVO Page Flips (`FB_A` ↔ `FB_B`):**
   - Dedicated display VRAM (`0x20000000..0x23FFFFFF`, inside the existing `1 GiB` EVO DMA object limit) hosts two `15 MiB` framebuffers per head: Head 0 (`0x20100000` / `0x22000000`) and Head 1 (`0x21000000` / `0x23000000`).
   - `fermi_evo_upload_fb()` writes exclusively to the **invisible back buffer**, tracks previous-frame dirty rows (`FDEV_FB_PDIRTY`), and commits a 4-dword VBlank-interlocked flip (`NV507D_HEAD_SET_OFFSET` + `NV507D_UPDATE = 0`) via `fermi_evo_flip_nl()`.
3. **Hybrid Ring-0 `0x9039` Display FB DMA (`kmod/fermi_bridge_fb_dma.asm`):**
   - Cold-boot `fermi-engine-init` maps `Ch0 PDE[11]` (`0x58000000..0x5BFFFFFF` → physical `0x20000000..0x23FFFFFF`), while `fermi_userptr_exec()` tightens Ring-3 VA validation to `<= 0x51000000` so userspace cannot access display VRAM.
   - Small desktop updates (`< 64 KiB`, cursor/clock/typing) continue via ultra-light `PRAMIN` (`< 0.1 ms`, keeping GPU at `17 MHz` idle).
   - Large drags/scrolls (`>= 64 KiB`) release `DISP_LOCK(3)`, transfer the dirty shadow band via `vmalloc_to_page()` + `0x9039` M2MF DMA at balanced `540 MHz` (`~1.5–1.9 GB/s`, `< 2–5 ms` even full-screen), then re-acquire `DISP_LOCK(3)` for the atomic VBlank flip.

---

## 2. Ring-0 Submit Hotpath, Safe PCIe Runtime-PM, Per-FD Boost Release & `FERMI_IOC_TELEM_V1`

- **Submit Hotpath Optimization (`kmod/fermi_bridge_pfifo_p3.inc`):** Inlined steady-state turbo check (skipping retpoline on 63/64 submits), L1-hot `256 B` stack staging + 64-bit `rep movsq` WC bursts for `<= 64`-dword pushbuffers, inlined start/end PTIMER query emit, and inlined L1 coherent fence fast-spin — maintaining **`0` fastpath BAR0/BAR1 PCIe reads**.
- **Per-FD `SIGKILL` Boost Cleanup (`kmod/fermi_bridge_pm_v61.inc`):** Tracks `FCTX_BOOSTED` per open `/dev/fermi0` and `/dev/dri/renderD*` file descriptor; `fermi_pm_release_ctx()` drops clocks to `17 MHz / 0.84 V` immediately when the last boosted client exits or is killed with `SIGKILL` (strict `PFIFO_LOCK -> drain -> PM_LOCK`).
- **Configurable Soft Thermal Cap (`FERMI_PM_CMD_SET_THERM_CAP = 4` / `fermi_set_therm_cap()`):** Clamps soft ceiling in `[60..82 °C]` (default `75 °C`) with preserved `7 °C` hysteresis floor (`cap - 7 °C`), eliminating userspace sleep-loop throttling.
- **Display-Safe PCIe Runtime-PM:** Registers `runtime_suspend`/`runtime_resume` in `fermi_pm_ops` and enables 5 s autosuspend; `fermi_pm_runtime_suspend()` returns `-EBUSY` whenever any compute client is open **or** any DisplayPort SOR is powered on, and parks GPC/XBAR at `17 / 45 MHz` only when completely idle with all monitors off.
- **Versioned `FERMI_IOC_TELEM_V1` (`0x80584610` / DRM `0x80586447`, `88 B`):** Single lock-minimal ioctl returning `struct_size`, `abi_version` (`0x00060100`), `therm_c`, `mhz`, `power_state`, `active_clients`, `therm_cap_c`, `resets`, `thermal_throttles`, `boost_refs`, `launches`, `gpu_busy_ns`, `dma_bytes`, `vram_used_bytes`, `vram_total_bytes`, and `vblank_count`. Existing `FERMI_IOC_GPU_STAT (0x8060460F)` remains 100 % backward-compatible.

---

## 3. High-Throughput Rectangular `sm_21` SGEMM, Compute Batching & Consumer Discovery

- **`src/sgemm_rect_sm21.asm` (Extended):** Preserves `flags` bits `0` (`transB`) and `1` (`add_bias`), adds bit `2` (`0x4`: `transA` / `TN` weight-gradient GEMM `A^T * B`) and bit `3` (`0x8`: in-VRAM `beta=1` `C += A*B` accumulate).
- **`src/sgemm_rect4x4_sm21.asm` (`6,816 B`, `852` `sm_21` insns):** Brand-new `4×4` register-tiled `LDS.128` rectangular SGEMM (`Block=(16,16,1)`, `Grid=(ceil(N/64), ceil(M/64), 1)`, `Shared=8448 B`, `GPR=63`) with 100 % convergent predicated boundary loads for arbitrary `(M, N, K)` shapes and full `NN/NT/TN/TT` + `bias` + `beta=1` support.
- **`libfermi.so` v6.1 Exports (`include/fermi_v61.h`):**
  - `fermi_launch_batch()` — packs up to 24 back-to-back `0x90C0` dispatches with `MEM_BARRIER (0x1011)` into a single Ring-0 `FERMI_IOC_SUBMIT` ioctl + single fence.
  - `fermi_launch_async()`, `fermi_telem_v1()`, `fermi_set_therm_cap()`.
  - `fermi_load_builtin_kernel()` — resolves kernels via `$FERMI_SHADER_DIR` → `dladdr()` sibling directory → `~/.local/share/servigon-fermi/current/dist` with zero hardcoded paths.
  - `fermi_has_cap(csv)` & `fermi_abi_version()` (`0x00060100U`).
  - Auto-generated standalone **`dist/fermi_uapi.h`** and Pure-FASM2 **`dist/fermi_uapi.inc`** + **`~/.local/lib/pkgconfig/servigon-fermi.pc`**.
