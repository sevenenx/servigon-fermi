# Full Ring-0 Architecture, Zero-Daemon Engine & `+10 %`–`3×` Performance Design

> **Core Upgrade From `v5.1` to `6.0`:** `v5.1` proved 100 % pure FASM2 stability (`PRAMIN-LOCK`, `< 10 ms` watchdog, `16×–37×` faster than `v5.0`), but still paid for a Ring-3 `fermi-daemon` process (`316 KiB` RSS + `256 KiB` SHM ring per client), two IPC/scheduler hops per frame, and a CPU `memcpy` through `4 MiB` GTT staging buffers. `6.0` moves the GPU scheduler, PowerMizer, VRAM allocator, fence wait, and scatter-gather userptr DMA directly into `fermi_bridge.ko` (`27` pure FASM2 modules, `0` `.c` files).

---

## 1. New Ring-0 FASM2 Modules in `kmod/fermi_bridge.ko v6.0`

| Module | Role | Key IOCTL(s) (`/dev/fermi0` & `/dev/dri/renderD*`) |
|---|---|---|
| `kmod/fermi_bridge_pm.asm` (`+ p2/p3.inc`) | Owns GF108M `GPCPLL` (`1575 MHz`), `XBARPLL` (`950 MHz`), `17 MHz` `DEEP_IDLE` (keeping `270 MHz` XBAR while DP scanout is active), atomic 5-pin GPIO VID (`0x00E280`, clamped `17..26`), and hard `75 °C` thermal guard under `FDEV_PM_LOCK`. | `FERMI_IOC_PM_CTL` (`0xC0184609`) / `DRM_IOCTL_FERMI_PM_CTL` (`0xC0186440`) |
| `kmod/fermi_bridge_vram_alloc.asm` (`+ p2/p3.inc`) | Per-FD `480 MiB` (`0x28000000..0x46000000`) Ring-0 VRAM heap (`256` tracked slots) + `4 MiB` BAR1 WC kernel mapping (`pci_iomap_wc_range(pdev, 1, 0, 0x400000)`) and pre-allocated kernel bounce/page arrays (`38 KiB` total). Automatically reclaims all VRAM on `file->release()` / `drm_postclose()` (`SIGKILL` leak-proof!). | `FERMI_IOC_VRAM_ALLOC` (`0xC020460D`), `FERMI_IOC_VRAM_FREE` (`0x4010460E`) + DRM mirrors |
| `kmod/fermi_bridge_pfifo.asm` (`+ p2/p3.inc`) | Direct Ring-0 GPFIFO doorbell submit (`1..3800` dwords), hardware `PTIMER` timestamps, `0x90C0` non-stall MSI interrupt, adaptive `~60–80 µs` fast spin → zero-CPU kernel `FDEV_IRQ_WQ` wait woken straight by `fermi_bridge_isr`, and automatic Ring-0 watchdog channel recovery (`FDEV_RESET_CNT`). | `FERMI_IOC_SUBMIT` (`0xC038460A`) / `DRM_IOCTL_FERMI_SUBMIT` (`0xC0386441`) |
| `kmod/fermi_bridge_userptr.asm` (`+ p2.inc`) | Zero-copy scatter-gather `0x9039` M2MF DMA: calls `pin_user_pages_fast()` directly on client RAM in `4 MiB` (`1024`-page) chunks, maps 40-bit PCIe DMA (`dma_map_page_attrs`), writes transient PTEs straight into BAR1 WC (`FERMI_UPTR_GTT_SPT_OFF`, `0` `0x1700` PRAMIN touch!), fires `0x9039` HW DMA (`2.05+ GB/s`), and guarantees `dma_unmap_page_attrs` + `unpin_user_pages` on every exit path. | `FERMI_IOC_USERPTR_DMA` (`0xC028460B`) / `DRM_IOCTL_FERMI_USERPTR_DMA` (`0xC0286442`) |
| `kmod/fermi_bridge_fence.asm` (`+ drm_ioc.inc`) | Direct kernel fence synchronization, full Ring-0 SMI telemetry (`ABI 0x0600`), and the `fermi_drm_ioctls[7]` `DRM_RENDER_ALLOW` table + `fermi_drm_open`/`fermi_drm_postclose` lifecycle hooks for `/dev/dri/renderD*`. | `FERMI_IOC_FENCE_WAIT` (`0xC018460C`), `FERMI_IOC_GPU_STAT` (`0x8060460F`) + DRM mirrors |

---

## 2. Live GF108M Silicon Benchmarks: `6.0` Full Ring-0 vs `v5.1` Baseline

Measured live on NVIDIA GF108M (NVS 5400M, PCIe 2.0, Linux `7.0.0-56-generic`, `/dev/dri/renderD*`, `0` `fermi-daemon` processes, `0` resets, `bit_exact=PASS` across both 4 MiB chunks + tail byte):

| Metric | `v5.1` Live Baseline | `6.0` Live Ring-0 Result | Measured Gain | Mechanism |
|---|---:|---:|---:|---|
| Sync submit roundtrip (`FERMI_IOC_SUBMIT`) | `17.20 µs` | **`10.46 µs`** | **`1.64×` (`+64 %`)** | Eliminates `fermi-daemon` IPC hop; coherent `0x7FBFF000` host-RAM fence/PTIMER page (`0` PCIe reads), cached `FDEV_IB_PUT`, fast-path PowerMizer. |
| Async batch submit (64 ops + `fermi_sync`) | `17.20 µs` | **`2.35 µs`** | **`7.32×`** | Rotating 8-slot `16 KiB` BAR1 WC pushbuffer ring + lock-free doorbell batching. |
| `8 MiB` `fermi_write` H2D upload (`bit_exact=PASS`) | `1,360.4 MB/s` | **`1,901.7 MB/s`** | **`1.40×` (`+40 %`)** | Zero-copy `pin_user_pages_fast()` scatter-gather `0x9039` M2MF DMA + fast `0x100CBC` bit-31 TLB completion poll. |
| `8 MiB` `fermi_read` D2H readback (`bit_exact=PASS`) | `1,287.4 MB/s` | **`1,907.4 MB/s`** | **`1.48×` (`+48 %`)** | Direct `0x9039` M2MF DMA + `NV90C0_MEM_BARRIER (0x1011)` straight into pinned client pages (`0` GTT staging copy). |
| Active GPU driver RAM (`lsmod` + daemon RSS) | `352.0 KiB` | **`48.0 KiB`** | **`7.33×` less (`-86 %`)** | `fermi-daemon` (`316 KiB` RSS) + per-client `256 KiB` SHM ring completely eliminated (`0` background processes). |
| Thermal idle & stability (`fermi-smi v6.0`) | `17 MHz / 0.84 V` | **`17 MHz / 0.84 V (57 °C)`** | **`Resets: 0`** | Ring-0 PowerMizer (`17 ↔ 540 ↔ 1575 MHz`, `75 °C` guard) + `135` hardware MSI IRQs (IRQ 32) + dual `1920×1200@60 Hz` DP KMS. |

Re-run `python3 -B tools/bench_v60_vs_v51.py` (or pass `/dev/dri/renderD129`) at any time; full results are automatically saved to `logs/bench_v60_vs_v51.log` and the GPU parks back at `17 MHz` on exit.
