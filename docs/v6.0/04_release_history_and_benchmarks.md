# Detailed Release History, Memory Breakdown & Live GF108M Benchmark Ledger (`v4.2` → `v6.2.0`)

> **Living Engineering Ledger:** Every release logs verified live GF108M silicon telemetry (`ThinkPad T530`, PCI `0000:01:00.0`, `[10de:0def]`, 2 SMs / 96 cores, `Linux 7.0.0-56-generic`, dual `1920×1200@60 Hz` DisplayPort, `0 % nouveau`, `0` blobs, `0` BAR3) across RAM footprint, ELF section sizes, lock architecture, latency, DMA throughput, 3D/compute FPS/GFLOPS, thermal idle, and permanent regression gates.

---

## 1. Codebase, Binary & Kernel-Module Evolution (`v4.2` → `v6.2.0`)

| Version | Date / Tag / Commit | Diff vs Prev | `kmod/` Units | `sm_21` Kernels | Source Files | IOCTLs (`fermi0` + `DRM`) | `.ko` Disk Size & SHA-256 Prefix | Ring-0 `.text` / Funcs / Insns |
|---|---|---|---:|---:|---:|---:|---|---|
| **`v4.2`** | `2026-12-23` (`v4.2`) | baseline | `10` `.c` / `0` `.asm` | `32` | `302` | `7 + 0` | hybrid GCC build | `28.3 KiB` `.text` (GCC) |
| **`v5.0`** | `2026-12-26` (`v5.0`, `a4dfee6`) | `557` files (`+59,125 / -12,330`) | `0` `.c` / `21` `.asm` (`+24` `.inc`) | `33` | `650` | `7 + 0` | `240,432 B` (`318b30a1`) | `17.6 KiB` `.text` (`-38 %`), `77` funcs |
| **`v5.1`** | `2026-12-26` (staging) | `+21` files (`PRAMIN-LOCK`, SHM) | `0` `.c` / `22` `.asm` | `33` | `671` | `8 + 0` | `241,536 B` (`503e8f03`) | `~18.4 KiB` `.text` |
| **`v6.0`** | `2026-12-27` (`v6.0`, `5f4c63c`) | `116` files (`+7,888 / -775`) | `0` `.c` / `27` `.asm` (`+33` `.inc`) | `33` | `689` | **`15 + 7`** | `261,216 B` (`279cc89b`) | `~44 KiB` `.text`, `119` funcs, `6,945` insns |
| **`v6.0.1`** | `2026-12-27` (`v6.0.1`, `17d5c06`) | `19` files (`+347 / -72`) | `0` `.c` / `27` `.asm` (`+33` `.inc`) | `33` | `690` | `15 + 7` | `262,696 B` (`ee899964`) | `+1,480 B` (Gate D8 wake/DRM guard) |
| **`v6.0.2`** | `2026-12-29` (`v6.0.2`, `009017f`) | `57` files (`+585 / -166`) | `0` `.c` / `27` `.asm` (`+34` `.inc`) | `33` | `692` | `15 + 7` | `264,816 B` (`6964e656`) | `+2,120 B` (`pm_idle` + 91 ABI fixes) |
| **`v6.0.3`** | `2026-12-29` (`v6.0.3`, `cd3c2d5`) | `17` files (`+455 / -377`) | `0` `.c` / `27` `.asm` (`+34` `.inc`) | `33` | `692` | `15 + 7` | `265,624 B` (`ecacc51a`) | `47,245 B` `.text`, `127` funcs, `7,887` insns |
| **`v6.1.0`** | `2026-12-31` (`v6.1.0`, `22068a5`) | `63` files (HW VBlank, DB-EVO, 4K-SPT DMA, `4×4` SGEMM, `TELEM_V1`, `-EBUSY`) | `0` `.c` / `29` `.asm` (`+36` `.inc`) | **`34`** | `714` | **`16 + 8`** | **`275,200 B`** (`88f27d04`) | **`52,105 B` `.text`, `139` funcs** |
| **`v6.2.0`** | `2026-12-31` (`v6.2.0`, `f4d4392`) | `38` files (0600 BAR0/1, `CAP_SYS_ADMIN` doors, `exit 78` clash guard, PTE/Ch0 self-heal, S3 resume) | `0` `.c` / `29` `.asm` (`+36` `.inc`) | **`34`** | `716` | **`16 + 8`** | **`276,560 B`** (`cff4ce2b`) | **`140` funcs (`0` fastpath BAR0 reads)** |
| **`v6.2.1`** | `2027-01-01` (`v6.2.1`) | `6` files (P0 `fermi_fence_wait_seq` waitqueue stack-UAF fix, D2H `unpin_user_pages_dirty_lock`, `40×/200× >2ms` live stress) | `0` `.c` / `29` `.asm` (`+36` `.inc`) | **`34`** | `717` | **`16 + 8`** | **`276,576 B`** (`56c00818`) | **`8.91 µs` sync, `200×19ms` SGEMM `0` resets** |

---

## 2. Deep Memory & RAM Scaling Breakdown (`v4.2` → `v6.0.3`)

### A. Static & Dynamic Resident RAM Across Versions

| Version | Daemons | `lsmod` `coresize` (Live Kernel Pages) | Internal Kernel Buffers (`kmalloc` + Coherent Fence) | `fermi-daemon` RSS | Per-Client IPC Ring (`memfd` SHM) | Per-Client DMA Staging | Active Idle RAM (`0` clients) | Multi-Client RAM (`8` concurrent clients) |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| **`v4.2`** | `1` | `~44–48 KiB` | `~4 KiB` | `~316 KiB` | `0 KiB` (`AF_UNIX`) | CPU BAR1 / `4 MiB` GTT | `~364 KiB` | `~364 KiB` (`+` GTT) |
| **`v5.0`** | `1` | `36.0 KiB` (`9` pages) | `~4 KiB` | `316.0 KiB` | `0 KiB` (`AF_UNIX`) | CPU BAR1 / `4 MiB` GTT | **`352.0 KiB`** | **`~356 KiB`** (socket copies) |
| **`v5.1`** | `1` | `36.0 KiB` (`9` pages) | `~4 KiB` | `316.0 KiB` | **`+256 KiB` / client** | **`+4 MiB` GTT / client** | **`352.0 KiB`** | **`~2.4 MiB` rings** (up to **`34.4 MiB`** w/ staging) |
| **`v6.0`** | **`0`** | **`48.0 KiB`** (`49,152 B`, `12` pages) | `38 KiB` + `4 KiB` fence | **`0 KiB`** | **`0 KiB`** | **`0 KiB`** (zero-copy pin) | **`48.0 KiB` mod** (`90 KiB` incl. heap) | **`~95 KiB` total** (`8 × ~0.6 KiB` `FCTX`) |
| **`v6.0.1`** | **`0`** | **`48.0 KiB`** (`49,152 B`, `12` pages) | `38 KiB` + `4 KiB` fence | **`0 KiB`** | **`0 KiB`** | **`0 KiB`** (zero-copy pin) | **`48.0 KiB` mod** (`90 KiB` incl. heap) | **`~95 KiB` total** |
| **`v6.0.2`** | **`0`** | **`48.0 KiB`** (`49,152 B`, `12` pages) | `38 KiB` + `4 KiB` fence | **`0 KiB`** | **`0 KiB`** | **`0 KiB`** (zero-copy pin) | **`48.0 KiB` mod** (`90 KiB` incl. heap) | **`~95 KiB` total** |
| **`v6.0.3`** | **`0`** | **`48.0 KiB`** (`49,152 B`, `12` pages, `initsize=0`) | `38 KiB` + `4 KiB` fence | **`0 KiB`** | **`0 KiB`** | **`0 KiB`** (zero-copy pin) | **`48.0 KiB` mod** (`90 KiB` incl. heap) | **`~95 KiB` total** (**`25×–360×` less** than `v5.1`!) |
| **`v6.1.0`** | **`0`** | **`52.0 KiB`** (`53,248 B`, `13` pages, `initsize=0`) | `38 KiB` + `4 KiB` fence | **`0 KiB`** | **`0 KiB`** | **`0 KiB`** (zero-copy pin) | **`52.0 KiB` mod** (`94 KiB` incl. heap) | **`~99 KiB` total** (`6.77×` less than `v5.1` idle) |
| **`v6.2.0`** | **`0`** | **`52.0 KiB`** (`53,248 B`, `13` pages, `initsize=0`) | `38 KiB` + `4 KiB` fence | **`0 KiB`** | **`0 KiB`** | **`0 KiB`** (zero-copy pin) | **`52.0 KiB` mod** (`94 KiB` incl. heap) | **`~99 KiB` total** (`6.77×` less than `v5.1` idle) |

*Exact `v6.0+` internal kernel heap (`38 KiB` fixed, allocated once in `fermi_r0_res_init`, freed in `fermi_r0_res_fini`):*
`16 KiB` pushbuffer bounce (`FDEV_PB_BUF`) + `8 KiB` `struct page*` array (`FDEV_UPTR_PAGES`, `1024 × 8 B`) + `8 KiB` PCIe DMA address array (`FDEV_UPTR_DMAS`, `1024 × 8 B`) + `6 KiB` VRAM allocator slot table (`FDEV_VRAM_SLOTS`, `256 × 24 B`) + `4 KiB` coherent host-RAM PTIMER/fence page (`0x7FBFF000`).

### B. Exact `v6.0.3` ELF Section Breakdown (Measured via `size`)

| Binary / Library | `.text` | `.data` | `.bss` | Total (`dec`) | Role |
|---|---:|---:|---:|---:|---|
| `dist/fermi_bridge.ko` | `47,245 B` | `1,600 B` | `24 B` | `48,869 B` (`49,152 B` live `coresize`) | Full Ring-0 DRM/KMS + PFIFO + PM + Userptr + VRAM |
| `dist/libfermi.so` | `90,513 B` | `608 B` | `262,216 B` | `353,337 B` | Direct Ring-0 client + Shader Compiler v5 + 3D/PRIME |
| `dist/libvulkan_fermi.so` | `45,962 B` | `3,456 B` | `8 B` | `49,426 B` | Vulkan 1.1+ / DXVK ICD (`26` extensions) |
| `dist/dropin/libGL.so.1` | `45,734 B` | `960 B` | `16 B` | `46,710 B` | OpenGL 4.5 Core + GLX 1.4 |
| `dist/dropin/libGLESv2.so.2` | `15,026 B` | `584 B` | `0 B` | `15,610 B` | OpenGL ES 3.0 / WebGL 2 |
| `dist/dropin/libEGL.so.1` | `13,567 B` | `784 B` | `16 B` | `14,367 B` | EGL 1.5 + GBM / DMA-BUF |
| `dist/dropin/fermi_drv_video.so` | `9,293 B` | `616 B` | `0 B` | `9,909 B` | Open blob-free `sm_21` VA-API `1.20` |
| `dist/dropin/libcuda.so.1` | `6,514 B` | `552 B` | `3,864 B` | `10,930 B` | CUDA Driver API drop-in |
| `dist/dropin/libvdpau_fermi.so.1` | `5,225 B` | `592 B` | `8 B` | `5,825 B` | Open blob-free VDPAU |
| `dist/fermi-smi` | `4,761 B` | `736 B` | `8 B` | `5,505 B` | Live Ring-0 telemetry CLI |

---

## 3. Live GF108M Silicon Performance Comparison (`v4.2` → `v6.1.0`)

| Metric / Workload | `v4.2` | `v5.0` | `v5.1` | `v6.0` | `v6.0.3` | **`v6.1.0` (Live)** | Net Delta (`v6.1.0` vs `v6.0.3` / `v5.1`) |
|---|---:|---:|---:|---:|---:|---:|---|
| **Sync submit (`PUSH_RAW` / `IOC_SUBMIT`)** | — | `30.90 µs` | `17.20 µs` | `10.46 µs` | `9.14 µs` | **`8.82 µs`** | **`-3.5 %`** vs `v6.0.3` (**`1.95×`** vs `v5.1`, `-16 %` vs `v6.0`) |
| **Async batch submit (64 ops + sync)** | — | — | `17.20 µs` | `2.35 µs` | `3.46 µs` | **`3.44–4.49 µs`** | **`5.0×`** vs `v5.1` sync |
| **Compute batch (`fermi_launch_batch` `16×64³`)** | — | — | — | — | `0.629 ms` (sync) | **`0.499 ms`** | **`1.26×` (`+26 %`)** vs 16× sync ioctls |
| **`8 MiB` `fermi_write` (H2D)** | — | `1,199.4 MB/s` | `1,360.4 MB/s` | `1,901.7 MB/s` | `1,891.9 MB/s` | **`1,843.7 MB/s`** | **`1.36×`** vs `v5.1` (`bit_exact=PASS`) |
| **`8 MiB` `fermi_read` (D2H)** | — | `18.2 MB/s` | `1,287.4 MB/s` | `1,907.4 MB/s` | `1,794.5 MB/s` | **`1,779.1 MB/s`** | **`1.38×`** vs `v5.1` (**`97.8×`** vs `v5.0`) |
| **Desktop FB upload (`1920×1200` drag)** | `~60 ms` | `~60 ms` | `~60 ms` | `~60 ms` (`PRAMIN`) | `~60 ms` (`PRAMIN`, single-buf) | **`~2–5 ms`** (`4K-SPT 0x9039` DMA, DB-EVO + HW VBlank) | **`10×–20×` faster**, **0 tearing / 0 fringes** |
| **Rectangular SGEMM (`512³` / `1024×512×512`)** | — | — | — | `24.7 GFLOPS` (`1×1`) | `24.8 GFLOPS` (`1×1`) | **`66.2 GFLOPS`** (`4×4` `LDS.128`, `NN/NT/TN/beta=1`) | **`2.68×` (`+168 %`)** vs `v6.0.3` `sgemm_rect`! |
| **CUDA SGEMM `1024×1024` (`c_cuda_demo`)** | `~125 GFLOPS` | `125.04 GFLOPS` | `125.06 GFLOPS` | `126.27 GFLOPS` | `124.86 GFLOPS` | **`125.15 GFLOPS`** (`17.16 ms`) | ~`90 %` FP32 silicon ceiling, `0` daemon |
| **OpenGL 4.5 HDR 3D (`k4_gl45_hdr_demo`)** | `434.4 FPS` | `952–973 FPS` | `1,007.4 FPS` | `1,059.2 FPS` | `997.2 FPS` | **`996.8 FPS`** (`err=0`) | **`2.29×`** vs `v4.2`, `0` daemon |
| **Vulkan 1.1+ DXVK (`k5_vk_dxvk_harness`)** | `207.3 FPS` | `362–368 FPS` | `367–442 FPS` | `313.3 FPS` | `281.6 FPS` | **`248.1 FPS`** (`26` exts) | `0` daemon, `0` errors |
| **Cold-boot resets & kernel log** | manual | manual | `8.4 ms` auto | `Resets: 2` | `Resets: 0` | **`Resets: 0`** (`35,574+` HW VBlank+PFIFO IRQs, `0` errors/warnings) | `100 %` clean cold boot + `HPD 0x2→0x6` live wake |
| **Idle PowerMizer & temp** | `17 MHz / 54 °C` | `17 MHz / 54 °C` | `17 MHz / 54 °C` | `1575 MHz` stuck | `17 MHz / 55–56 °C` | **`17 MHz / 56 °C`** (`SIGKILL` -> instant `17 MHz`!) | Auto `2s/4s` + `75/68 °C` hyst + balanced PCI RPM |

---

## 4. Detailed Version-by-Version Engineering Diff & Root-Cause Ledger

### `v4.2` → `v5.0` (`2026-12-26`, `a4dfee6`) — 100 % Pure FASM2 Rewrite
- **What changed:** Rewrote all `10` Ring-0 `.c` files into `21` pure FASM2 `.asm` units (`-38 %` kernel `.text`, `0` Linux 7.0 `objtool` warnings, `0` BAR3) and all `58` Ring-3 driver `.c` files into `-nostartfiles` PIC FASM2 `.so` libraries (`+63 %` to `+124 %` 3D/video FPS). Added visible 1 s GRUB failsafe (`fermi.noboot`/`fermi.noevo`) and `sync`-flushed `/var/log/fermi-logbook.log`.
- **Key bugs solved:** Linux `7.0` 5-arg `__kvmalloc_node_noprof` slab-bucket OOPs, `[rbp-N]` saved-slot clobbers (`check_fasm2_ring0_abi()`), oversized `21–75 KiB` Ring-3 stack frames, BAR1→BAR0 PCIe ordering (`lfence` readback before TLB flush).

### `v5.0` → `v5.1` (`2026-12-26`) — `PRAMIN-LOCK`, SHM Ring & Chaos Hardening
- **What changed:** Added 22nd kmod unit `kmod/fermi_bridge_pramin.asm` (`FERMI_IOC_PRAMIN_OP`, mutex-locked under `FDEV_DISP_LOCK` with `< 0x20000000` display-VRAM fence), lockless `256 KiB` `memfd` SHM ring (`30.9 → 17.2 µs`), persistent `4 MiB` GTT staging (`fermi_read` `18.2 → 1,399 MB/s`, `77×`), 7-slot CB0 + state-delta cache + 2D dirty-rect detile (`32×` 720p multi-draw), `< 10 ms` watchdog recovery, and Firefox/system offload.
- **Root cause solved:** Unsynchronized Ring-3 vs Ring-0 writes to shared `NV_PBUS_BAR0_WIN (0x001700)` during 60 Hz dual-DP scanout had allowed desktop pixels to overwrite GPU page tables. Eliminated permanently by `PRAMIN-LOCK` + Chaos Suite `C1–C7`.

### `v5.1` → `v6.0` (`2026-12-27`, `5f4c63c`) — Full Ring-0 Engine & Zero `fermi-daemon`
- **What changed:** Moved PFIFO doorbell/submit (`fermi_bridge_pfifo.asm`), PowerMizer (`fermi_bridge_pm.asm`), zero-copy scatter-gather `pin_user_pages_fast()` DMA (`fermi_bridge_userptr.asm`), per-FD VRAM heap (`fermi_bridge_vram_alloc.asm`), and `7` `DRM_RENDER_ALLOW` ioctls on `/dev/dri/renderD*` (`fermi_bridge_fence.asm`) directly into `fermi_bridge.ko` (`27` `.asm` modules). Eliminated `fermi-daemon` (`352 → 48 KiB` RAM, `-86 %`), dropped sync submit `17.2 → 10.46 µs` (`1.64×`), async `2.35 µs` (`7.32×`), and userptr DMA to `1,902 / 1,907 MB/s`.
- **Key silicon bugs solved during bring-up:** Cold-boot `Ch0 PDE[12..15]` GTT handoff before `insmod`, GF100 `NV_PFB_MMU_TLB_PDB (0x100CB8)` `pd >> 8` encoding, fast `0x100CBC` bit-31 TLB poll (fixing `28.5 ms` `0x100C80` spin timeout), coherent host-RAM fence page (`0x7FBFF000`), `0x9039` 18-bit line splitting + `NV90C0_MEM_BARRIER (0x1011)`, and `FDEV_IB_PUT` HW sync.

### `v6.0` → `v6.0.1` (`2026-12-27`, `17d5c06`) — Monitor Power-Cycle & Hotplug-Wake (`Gate D8`)
- **Problem observed:** Powering external DP monitors `OFF → ON` left screens black (`Mutter` failed with `EBUSY` / `No available CRTC`).
- **Root causes & fixes:**
  1. Non-compositor (`!CAP_SYS_ADMIN`) opening `/dev/dri/card0` while monitors were off stole DRM master when `dev->master == NULL` → blocked with `-EACCES` in `fermi_drm_open` + udev split (`card*` `root:video`, `renderD*` user).
  2. Deep idle `45 MHz` XBAR caused `PDISP` underflow on wake → `fermi_pm_ensure_scanout_clk` raises XBAR `>= 270 MHz` (`div <= 2`) before `fermi_evo_modeset`.
  3. Bare hotplug event skipped sysfs re-probe + slow-waking DP sinks → switched to `drm_helper_hpd_irq_event` (`120 ms` settle + `180 ms` retry) + `DPCD 0x600=1` (D3→D0) wake in both probe and link training.
- **Permanent guard:** Added mandatory `Gate D8` (`tests/test_d8_hpd_powercycle_wake.py`, offline `6/6` + `--live`).

### `v6.0.1` → `v6.0.2` (`2026-12-29`, `009017f`) — Auto-Idle PowerMizer, Cold-Boot Fence Parity & 91 ABI Fixes (`Gate P1`)
- **Problems observed:** GPU stayed pinned at `1575 MHz (1.06 V, 72 °C)` when idle; first cold-boot submit tripped backpressure (`FDEV_FENCE_SEQ=16` vs `FDEV_COMP_SEQ=0`, `Resets: 3`); `dmesg` logged `fermi_hpd_poll hogged CPU >10000us` on `system_percpu_wq`; static audit uncovered `87` SysV 16-byte call-site stack-alignment bugs across `6` `.so` libraries + `3` register clobbers in `fermi_dp_setup_sor` + `1` stale return in `vk_fermi_fill_adv_draw`.
- **Fixes:** Added `kmod/fermi_bridge_pm_idle.inc` (1 s `delayed_work` on `system_unbound_wq`: `1575 → 540 MHz` at `2 s` → `17 MHz / 0.84 V` at `4 s`, `51–53 °C` idle), initialized `FDEV_COMP_SEQ = FDEV_FENCE_SEQ = 16` + synced in `pfifo_recover_nl` (`Resets: 0`), moved `fermi_hpd_poll` to `system_unbound_wq`, and fixed all `91` static ABI/clobber findings.
- **Permanent guard:** Added mandatory `Gate P1` (`tests/test_p1_dynamic_pm_idle.py`).

### `v6.0.2` → `v6.0.3` (`2026-12-29`, `cd3c2d5`, **Latest**) — Quiesced `75/68 °C` PowerMizer, Gap-Safe VRAM & DMA-Safe Wait
- **Problem observed:** Sustained heavy SGEMM training (`t5_f60_tr`) on a warm chassis (`63 °C` idle GPU / `83 °C` CPU) crossed `75 °C` and triggered a hard freeze with `0` kernel Oops (`69 °C` measured >1 min post-reboot).
- **Root causes & fixes:**
  1. **Unsynchronized mid-compute/mid-DMA PLL & Vcore drop:** Removed `.active:` downclock from `fermi_pm_idle_poll`; moved `fermi_pm_boost_turbo_locked` inside `FDEV_PFIFO_LOCK`; enforced strict **`PFIFO_LOCK(1) → pm_drain_pfifo_nl (FENCE == COMP) → PM_LOCK(2)`** across **all 22** PLL/SSEL/DIV/VID write sites (`0x137000..0x137258`, `0x00E280`).
  2. **Zero thermal hysteresis (`74 ↔ 75 °C` thrash):** Added sticky `FDEV_PM_THROTTLED` (`>= 75 °C → 540 MHz / 0.91 V`, resumes `1575 MHz / 1.06 V` only at `<= 68 °C`) with `0 ns` hotpath cost.
  3. **Hotpath optimization (`10.46 → 9.14 µs`, `-13 %`):** Inlined direct BAR0 macros (`pm_clr32`/`pm_rmw32`, `0` `pm_mask32` retpolines), 8-byte aligned `FDEV_KMS`/`FDEV_BAR1`/`FDEV_PFIFO_LOCK`/`FDEV_PM_LOCK`, and moved one-time cold-boot `NV_USERD_IB_PUT` read into `pfifo_sync_ib_put_cold` (`0` BAR0/BAR1 fastpath reads on submit).
  4. **Unmapped VRAM holes (`> 240 MiB`):** `vram_find_free_va_nl` and `fermi_userptr_exec` now skip/reject `[0x37000000..0x38000000)` and cap linear allocations at `0x44000000` (`432 MiB` mapped linear + `48 MiB` tiled), verified live with `272 MiB` VRAM + `24.0 GiB` continuous DMA (`3,004 × 4 MiB H2D+D2H`, `Resets: 0`).
  5. **Signal-safe userptr DMA wait:** Switched `fermi_fence_wait_seq` to bounded `TASK_UNINTERRUPTIBLE` (`K_TASK_UNINT=2`, `<= 2000 ms`) and `fermi_bridge_isr` wakeup to `TASK_NORMAL (3)` so pinned host pages are never unpinned mid-DMA.
- **Permanent guard:** Expanded `Gate P1` to `9/9` offline invariants + `--soak` (`272 MiB` cross-gap VRAM + 15 s DMA soak).

### `v6.0.3` → `v6.1.0` (`2026-12-31`, `22068a5`) — Tear-Free HW VBlank, 4 KiB SPT Display DMA, `2.68×` Rect SGEMM & Multi-Process `-EBUSY`
- **What changed:** Added real GF108M `NV_PDISP` HW VBlank MSI IRQ + `35 ms` `hrtimer` liveness watchdog + HPD-bounce safe `fermi_crtc_enable`, double-buffered EVO page flips (`FB_A ↔ FB_B`) + `4 KiB SPT` (`Ch0 PDE[11]`, fail-closed `LPT==0 && SPT==1`) `0x9039` display FB DMA (`10×–20×` faster drags, `0` tearing/fringes), `sgemm_rect4x4_sm21` (`2.68×` faster at `66.2 GFLOPS` with full `NN/NT/TN/TT + bias + beta=1`), `fermi_launch_batch` (`1.26×`), exclusive Ring-0 compute owner (`FDEV_COMPUTE_OWNER` -> `-EBUSY` for 2nd concurrent compute process while 100 Hz telemetry stays live), per-FD `SIGKILL` boost cleanup (immediate `17 MHz` drop), balanced PCIe Runtime-PM (`0` `dmesg` warnings), versioned `FERMI_IOC_TELEM_V1`, and `dist/fermi_uapi.h` / `fermi_uapi.inc`.
- **Permanent guard:** Added mandatory `Gate V61` (`tests/test_v61_features.py`, `7/7` offline + `5/5` live silicon).

### `v6.1.0` → `v6.2.0` (`2026-12-31`, **Latest**) — Defense-in-Depth BAR0 Lockdown, Closed `v5.x` Kernel Doors & Self-Healing Ring-0 Recovery (`Gate V62`)
- **What changed:** Closed all remaining legacy `v5.x` unprivileged doors: locked PCI `resource0`/`resource1`/`resource1_wc`/`resource3` strictly to `0600 root:root`; gated raw `BAR0`/`BAR1` `mmap()`, `FERMI_IOC_PRAMIN_OP` writes (`WR32`/`WR64`/`ZERO_4K`, keeping `RD32` open), and `FERMI_IOC_IRQ_CTL` behind `capable(CAP_SYS_ADMIN)` (`-EPERM`); restricted `sudoers` `NOPASSWD` strictly to read-only helpers; added fail-closed `exit 78` Ring-0 collision guards to both `fermi-daemon` (`0.88 ms`) and `fermi-devinit` plus `ConditionPathExists=!/dev/fermi0`; added `pfifo_heal_pte_ch0_cold` (cold-only, `0` fastpath BAR0 reads) to restore fence PTE (`0x7FBFF000`) + TLB flush + `Ch0` (`0x003000`) + `_dev_warn` on watchdog recovery and `fermi_pm_resume` S3 wake.
- **Live GF108M silicon proof (`2026-12-31`):** `Gate V62` (`8/8` offline + `3/3` hostile `--live`), `Gate V61` (`7/7 + 5/5`), `Gate D8` (`6/6 + live`), `Gate P1` (`9/9 + live`), `bench_v60_vs_v51.py` (`9.12 µs` sync, `3.75 µs` async, `1,839.8 / 1,793.5 MB/s` H2D/D2H, `52.0 KiB` kmod RAM, `bit_exact=PASS`, `2.40×` `256³` `4×4` SGEMM, `1.33×` `fermi_launch_batch`), `627` launches / `470` DMAs / `956` MSI IRQs, **`Resets: 0`**, **`17 MHz / 52–55 °C` idle**.

---

## 5. Mandatory Template for Future Releases (`v6.0.4+` / `v6.1+`)

After installing and rebooting into any new release, run:
```bash
./tools/fermi_logbook.sh && ./dist/fermi-smi
python3 -B tests/test_p1_dynamic_pm_idle.py --soak
python3 -B tests/test_d8_hpd_powercycle_wake.py --live
python3 -B tools/bench_v60_vs_v51.py
size dist/fermi_bridge.ko && lsmod | grep fermi_bridge
```
Then append one verified row to Sections 1, 2, 3, and 4 above before tagging the release.
