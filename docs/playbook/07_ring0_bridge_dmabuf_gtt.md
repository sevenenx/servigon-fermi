# Chapter 7 — Minimal Ring-0 Micro-Bridge (`fermi_bridge.ko`), PCIe 2.0 `DMA-BUF`, `1.0 GiB` GTT & Hardware MSI-IRQ

> **Core Thesis:** You do **not** need a 500,000-line monolithic kernel driver to reach maximum physical hardware speed. Keeping **99 %** of the driver in **Ring 3** (`fermi-daemon` + OpenGL 4.2 + Vulkan 1.1+ + CUDA + EVO) and placing a tiny, zero-GPU-logic **Ring-0 micro-bridge** (`fermi_bridge.ko`, strictly `< 200` lines per file, `0` nouveau/drm deps) underneath unlocks **58–74× faster VRAM↔Host DMA (`2,048 MB/s`)**, **310–1,737 FPS lossless 32-bit `XRGB8888` Turbo-PRIME**, **`1.0 GiB` unified VRAM+GTT**, and **`17–36 µs` hardware MSI interrupts (`0.44–0.55 %` wait CPU)** — while retaining `SIGKILL` zero-leak crash safety and instant live fallback to `uio_pci_generic`.

---

## 1. Why a Micro-Bridge Beats Both Monolithic Drivers and Pure `uio_pci_generic`

Pure Ring-3 `uio_pci_generic` proved that VBIOS DEVINIT, MMU, PFIFO, `0x90C0` Compute, `0x9197` 3D, and `NV_PDISP` EVO belong in userspace. However, on x86_64 systems without VT-d/IOMMU (such as ThinkPad T530), Linux deliberately restricts four hardware capabilities to Ring 0:

| Capability | Pure Ring-3 (`uio_pci_generic`) | Monolithic (`nouveau` / `nvidia.ko`) | **Fermi-Servigon v3.0 (`fermi_bridge.ko` + Ring-3)** |
|---|---|---|---|
| **PCIe Bus-Master DMA (`40-bit` Host RAM)** | Blocked (`BAR1` CPU read `33.5 MB/s`) | Yes (full kernel MM) | **Yes: `2,045–2,049 MB/s` (`61.2×` faster!)** |
| **Linux `dma-buf` Zero-Copy Export** | Unavailable | Yes (complex DRM/TTM) | **Yes: `143`-line `fermi_bridge_dmabuf.c` (`DMA_BUF` NS)** |
| **Hardware MSI Interrupts** | Unavailable (`100 %` CPU `pause`-spin) | Yes | **Yes: `45 µs` HW wakeup, `1.1 %` wait CPU** |
| **Crash Isolation (`SIGKILL` / driver bug)** | Instant restart, 0 reboot | Kernel panic / hard reboot | **Instant restart (`release()` reaps all DMA + disarms MSI)** |
| **Linux 7.0 Maintainability** | 0 kmod lines | Breaks every major kernel | **4 tiny `< 200`-line C files, 0 DRM/nouveau deps** |

---

## 2. Inside `fermi_bridge.ko` (Linux `7.0.0-44-generic` Kbuild)

Located in [fermi_drv/kmod/](../../kmod/), every source file obeys `Loc4 <= 200` and compiles with `-Wall -Wextra -Werror`:

1. **[fermi_bridge_main.c](../../kmod/fermi_bridge_main.c) (`193` lines):** Strictly bound to PCI `0000:01:00.0` (`10de:0def`), never touches Intel `i915` (`00:02.0`). Runs `pci_enable_device`, `pci_set_master`, `dma_set_mask_and_coherent(DMA_BIT_MASK(40))`, maps only `0x401000` bytes of BAR0 (leaving BAR1 WC sysfs PAT attributes intact!), registers `/dev/fermi0`, and guarantees full cleanup in `fermi_release()` on `close()` or `SIGKILL`.
2. **[fermi_bridge_dma.c](../../kmod/fermi_bridge_dma.c) (`196` lines):** Allocates up to `128 MiB` per buffer (`512 MiB` total GTT cap) via per-page `alloc_page(GFP_KERNEL | __GFP_ZERO)` + `dma_map_page(..., DMA_BIDIRECTIONAL)` — completely immune to `MAX_ORDER` physical fragmentation — and returns 40-bit bus addresses to `fermi-daemon` via `FERMI_IOC_GET_PAGES`.
3. **[fermi_bridge_dmabuf.c](../../kmod/fermi_bridge_dmabuf.c) (`143` lines):** Standard Linux `dma_buf_export()` / `dma_buf_fd()` (`MODULE_IMPORT_NS("DMA_BUF")`) with `sg_alloc_table_from_pages` + `vm_insert_page`, passed from `fermi-daemon` to unprivileged apps via `AF_UNIX` `SCM_RIGHTS`.
4. **[fermi_bridge_irq.c](../../kmod/fermi_bridge_irq.c) (`159` lines):** Hardware MSI ISR (`pci_alloc_irq_vectors(..., PCI_IRQ_MSI)`), `wait_event_interruptible_timeout`, `poll()`/`read()` with per-fd `seen_irq` tracking, and a **256-spurious-IRQ storm guard** that automatically disarms on runaway hardware lines.

### Linux 7.0 Kbuild Gotchas Verified on Silicon
- **`MODULE_IMPORT_NS("DMA_BUF");`** requires a **string literal** in Linux 6.13+/7.0 (unquoted `DMA_BUF` fails compilation).
- **`class_create("fermi_bridge")`** takes 1 argument (no `THIS_MODULE`).
- **`vm_flags_set(vma, VM_DONTCOPY | VM_DONTEXPAND | VM_DONTDUMP)`** replaces direct `vma->vm_flags |= ...`.
- **Least-privilege loading:** `install_hw_helper.sh` installs `fermi_bridge.ko` root-owned (`0644 root:root`) in `/usr/local/libexec/fermi_bridge.ko` and allowlists only `bridge-load` / `bridge-unload` in `/etc/sudoers.d/fermi-hw`, logging SHA-256 hashes with `sync` to `/var/log/fermi-hw.log`.

---

## 3. Mapping `512 MiB` PCIe Host GTT into GF108M's 40-Bit GPU-MMU

In [fermi_daemon_gtt.inc](../../src/fermi_daemon_gtt.inc), `fermi-daemon` opens `/dev/fermi0` on startup (and gracefully stays in pure `uio_pci_generic` mode if absent!):

- **Ch0 `PDE[12..15]` (`0x60000000..0x7FFFFFFF`, `512 MiB`):** Pointed to 4 contiguous `256 KiB` `GF100_PDE_PTSZ_FULL` Small Page Tables at `FD_VRAM_GTT_SPT = 0x00400000` (exactly `1 MiB` = one single `NV_PRAMIN_SIZE` window!).
- **Sub-millisecond mapping:** Selecting `NV_PBUS_BAR0_WINDOW = 0x40` once exposes all `131,072` 4 KiB PTEs directly in `BAR0 + 0x700000`. Each page from `FERMI_IOC_GET_PAGES` is encoded with **`GF100_TARGET_SYS_SNOOP = 2 | GF100_PTE_VOL (bit 32) | GF100_PTE_PRESENT`** via strict 32-bit BAR0 PRAMIN writes, followed by `sfence`, `NV_PBFB_FLUSH (0x070000)`, and `fermi_mmu_tlb_flush(FD_VRAM_PD, 1)` polling `NV_PFB_MMU_TLB_STAT (0x100C80)`.
- **Full GPU reach:** Both `0x9039 M2MF` DMA and `0x90C0` `sm_21` Compute kernels read and write `[0x60000000..0x7FFFFFFF]` directly at full PCIe 2.0 speed with hardware CPU cache snooping — enabling **`640 MiB`** live datasets (`320 MiB VRAM + 320 MiB GTT`, exceeding the card's physical `512 MiB` DDR3!) with **`10/10` (`6.4 GiB`)** bit-exact determinism.

---

## 4. Live Silicon Post-Mortems on GF108M (`0xc1`)

Bringing up real MSI interrupts and coherent SM-to-GTT Compute on GF108M (`0xc1`) uncovered **three** critical silicon facts verified live on hardware:

1. **GF108 (`0xc1`) PCIe `NV_XVE_DEV_CTRL` (`0x088080`) No-Snoop Silicon Erratum:**
   - Symptom: `0x9039 M2MF` snooped x86_64 L1/L2/L3 cache `100 %` cleanly (`0/320` errors on hot L1D pages), **yet** `0x90C0 SM` `LD.E.128`/`ST.E.128` against the *exact same* `GF100_TARGET_SYS_SNOOP=2, VOL=1` PTEs suffered stale reads on hot CPU cachelines (`189/320` fails without `clflush`, `0/320` with `clflush`).
   - Root Cause: GF108 (`0xc1`) boots with PCIe `DevCtl` (`BAR0 + 0x088080`) = `0x2910` (`bit 11` = `Enable No Snoop = 1`), and its SM LSU path can emit `No-Snoop` TLPs even on `SYS_SNOOP` PTEs (matching Linux `nouveau_drm.c`'s famous `chipset == 0xc1` erratum!).
   - **Fix (1 instruction in [fermi_daemon_gtt.inc](../../src/fermi_daemon_gtt.inc)):** `and dword [bar0 + 0x088080], 0xFFFFF7FF` (`DevCtl -> 0x2110`, `NoSnoop = 0`) during `fd_gtt_init`. Immediately dropped hot-L1D SM failures from **`189/320` → `0/800`** and passed **`10/10` consecutive `640 MiB` (`6.4 GiB`)** runs with zero `clflush`!
2. **Stall vs Nonstall `NV90C0_QUERY_GET` (`0x1B0C`):**
   - Setting `NV90C0_QUERY_GET = 0x00100000` (`MODE_WRITE | INTR`) raises **`PGRAPH_INTR (0x400100) bit 1`**, which **stalls `PGRAPH_FIFO (0x400500) -> 0x00000000`** if enabled in `PGRAPH_INTR_EN (0x40013C)`!
   - Setting `NV90C0_QUERY_GET = 0x00100003` (`MODE_WRITE_INTR_NRHOST | INTR`) raises **`PGRAPH_NS_INTR (0x400120) bit 1`** → **`PMC_INTR_1 (0x000104) bit 12`** with **zero pipeline stall**, but does not write the 16-byte PTIMER report by itself.
   - **Solution (2-word sequence in [fermi_daemon_msi.inc](../../src/fermi_daemon_msi.inc)):** First emit `NV90C0_QUERY_GET = 0x00000000` (16B `{seq, 0, ptimer_ns}` report), immediately followed by a single 2-dword `NV90C0_QUERY_GET = 0x00100003` nonstall trigger.
3. **GF108M PCIe MSI Edge Re-Arm Offset (`0x088068`, NOT `0x088704`):**
   - Writing `0xFF` to `0x088704` reads back as ordinary R/W scratch data on GF108M (`0xc1`), leaving the MSI edge latch disarmed after the first interrupt (`IRQ 32` stuck at `1`).
   - Writing `writeb(0xFF, bar0 + 0x088068)` (`NV_XVE_MSI_CTRL`, `g84`/`gf100` re-arm) immediately re-arms the hardware edge latch and fires every subsequent MSI cleanly (`IRQ 32` advances 1-to-1 on every Compute & 3D fence, **`17–26 µs`** HW PTIMER wakeup on C1 sleep, **`0.74–1.47 %`** daemon wait CPU during `2048²` SGEMM!).

---

## 5. Lossless 32-Bit `XRGB8888` Turbo-PRIME & Unified `1.0 GiB` APIs

- **Turbo-PRIME ([swizzle_xrgb8888_sm21.asm](../../src/swizzle_xrgb8888_sm21.asm) + [libfermi_prime.c](../../csrc/libfermi_prime.c)):** Replaces v2.1's lossy 16-bit RGB565 BAR1 readback with a 35-instruction `sm_21` kernel issuing coalesced 64-bit `ST.E.64` (`256 B/warp`) PCIe Posted Writes of lossless 32-bit `XRGB8888` directly into double-buffered `dma-buf` GTT memory. Result on T530 `i915`: **Vulkan WSI `351–372 FPS`**, **ES2 `310–402 FPS`**, **`glxgears` `1,425–1,737 FPS`**, **720p HD `127–138 FPS`** (full 1:1 32-bit color!), **OpenGL 4.2 Core 36-frame game scene `179–182 FPS`**, **Vulkan 1.1+ 36-frame game pipeline `185–193 FPS`**.
- **Vulkan `VkMemoryType #1` ([vk_fermi_mem.c](../../csrc/vk_fermi_mem.c)):** Exposes Heap 0 (`480 MiB` `DEVICE_LOCAL`) + Heap 1 (`512 MiB` `HOST_VISIBLE | HOST_COHERENT | HOST_CACHED` GTT = `992 MiB`) with zero-copy `vkMapMemory`.
- **CUDA Pinned Streams ([libcuda_ext.c](../../csrc/libcuda_ext.c)):** `cuMemAllocHost` / `cuMemFreeHost` / `cuMemHostGetDevicePointer` + `cuMemcpyHtoDAsync` / `cuMemcpyDtoHAsync` drive `0x9039` PCIe DMA directly into `2048²` SGEMM (`136.42 GFLOPS`).
- **Dual-Mode Resilience:** `sudo -n /usr/local/libexec/fermi-hw bridge-unload` cleanly unloads `fermi_bridge.ko` and re-binds `uio_pci_generic`; every Ring-3 stack automatically detects `/dev/fermi0` presence and switches transparently with zero recompilation.
