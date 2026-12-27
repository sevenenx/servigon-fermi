# Ring-0 Lock Hierarchy, Kernel Hygiene & 100 % Offline Verification

> Every Ring-0 module in `6.0` is built and statically verified **100 % offline** before ever touching live silicon, enforcing stricter guarantees than typical C kernel modules.

---

## 1. Strict 5-Level Ring-0 Lock Hierarchy (Provably Acyclic)

To make AB-BA kernel deadlocks structurally impossible across `27` pure FASM2 Ring-0 modules, all kernel mutexes follow one strict ascending acquisition order:

1. **Level 1 — `FDEV_PFIFO_LOCK`:** Serializes Ring-0 GPFIFO submit, `0x9039` M2MF userptr DMA, per-FD `480 MiB` VRAM heap slots, and watchdog channel recovery.
2. **Level 2 — `FDEV_PM_LOCK`:** Serializes PowerMizer PLL/Vcore transitions (`17 ↔ 540 ↔ 1575 MHz`) and `75 °C` thermal throttling.
3. **Level 3 — `FDEV_DISP_LOCK`:** Serializes `NV_PBUS_BAR0_WIN (0x001700)` PRAMIN window access between dual `1920×1200@60 Hz` DisplayPort KMS scanout and `FERMI_IOC_PRAMIN_OP` (with strict `< 0x20000000` display-VRAM fence).
4. **Level 4 — `FDEV_GTT_LOCK`:** Serializes 40-bit PCIe GTT accounting (`FDEV_GTT_USED`, `FDEV_ACT_BUFS`).
5. **Level 5 — `FCTX_LOCK`:** Serializes per-FD DMA handle tables (`FCTX_BUFS[64]`).

**Atomic/IRQ Context Invariant:** Neither `fermi_bridge_isr` (hardware MSI handler) nor `fermi_vbl_tick` (`hrtimer` vblank callback) ever acquires any sleeping mutex or calls any sleeping kernel API (`0` sleep-in-atomic paths, `0` unbalanced lock exits, `0` AB-BA cycles).

---

## 2. Hard Kernel Machine-Code & UAPI Safety Invariants

Every build of `dist/fermi_bridge.ko` (`259,776 B`, `27` `.asm` modules, `119` functions, `6,945` x86-64 instructions) is verified offline for:

- **Zero `.c` Driver Files:** `0` C files in `kmod/` and `src/` (`100 %` Pure FASM2).
- **Zero BAR3 Hardware Access:** Hard static ban on `BAR3` / `resource3` / `0x1714` / `0x100c80` / `0x80000006` in both source and linked `.ko` strings. (Ring-0 maps only BAR0 `8 MiB` UC- and BAR1 `4 MiB` WC.)
- **Zero SSE/MMX/XMM/x87 & Zero Red-Zone in Ring-0:** `0` SIMD/FPU instructions outside `kernel_fpu_begin..end` and `0` `[rsp - imm]` accesses.
- **Strict Kernel Stack Discipline:** Maximum per-function stack frame is `200 B` (well under the `1,024 B` Linux kernel frame limit), total call-chain depth `<= 4,096 B`, `0` unbalanced `rsp` exits, and `0` `objtool` retpoline/SLS/stackval warnings.
- **100 % Linux `7.x` `Module.symvers` Export Resolution:** Every imported kernel symbol (`pin_user_pages_fast`, `unpin_user_pages`, `pci_iomap_wc_range`, `dma_map_page_attrs`, `drm_dev_register`, etc.) resolves cleanly against `/usr/src/linux-headers-$(uname -r)/Module.symvers` (`0` missing exports) and auto-rebuilds across kernel upgrades via `/etc/kernel/postinst.d/zz-fermi-bridge`.
- **Zero SMAP Violations & Exact UAPI Size Parity:** All `15` `/dev/fermi0` ioctls + `7` `/dev/dri/renderD*` ioctls (`26` checked handler paths) pass `_copy_from_user`/`_copy_to_user` return checking, SMAP user-pointer isolation, and exact `_IOC_SIZE(cmd)` matching (`ABI_VER = 0x00060000`).
- **Zero Cross-Ring MMIO Overlaps:** All `13` Ring-3 production libraries and tools (`libfermi.so`, `fermi-smi`, `libvulkan_fermi.so`, `libGL.so.1`, `libEGL.so.1`, `libGLESv2.so.2`, `libwayland-egl.so.1`, `libcuda.so.1`, `fermi_drv_video.so`, `libvdpau_fermi.so.1`, `fermi-display`, `fermi-viewer`, `fermi-client`) have **zero** BAR0/BAR1 MMIO overlaps with `fermi_bridge.ko`.
- **Line-Count Hygiene (`<= 200` lines/file):** All source files pass `make line-check` with `0` violations.

---

## 3. Mandatory Pre-Reboot Cold-Boot Handoff Checklist

Before approving any live reboot into a new Ring-0 driver release, always verify all five items:

1. **Installed Boot Binaries & Checksums:** Confirm every file in `/usr/local/libexec/` (`fermi_bridge.ko`, `fermi-boot`, `fermi-devinit`, `fermi-engine-init`, `fermi-logbook`) is freshly installed with expected size, permissions (`755`/`644`), and SHA-256 hash.
2. **Cold-Boot MMU/GTT Page-Table Handoff:** Confirm that pre-`insmod` initialization (`fermi-engine-init --init-only`) programs every GPU page directory expected by Ring-0 (including `Ch0 PDE[12..15]` for the `512 MiB` PCIe GTT / Userptr DMA window and the GF108 PCIe `No-Snoop` fix) even when `/dev/fermi0` does not exist yet.
3. **Hardware Pointer & Fence Sequence Sync:** Confirm Ring-0 reads the live hardware `NV_USERD_IB_PUT` register from BAR1 (never assuming software `0` after cold-boot channel init) and starts `FDEV_FENCE_SEQ` above the cold-boot init fence sequence.
4. **Zero Autostart Collisions (`systemd --user`):** Inspect `~/.config/systemd/user/default.target.wants/` and disable any legacy `fermi-daemon.service` **before** rebooting so an older Ring-3 daemon cannot auto-launch alongside the Full Ring-0 kernel driver on desktop login.
5. **Failsafe & Logbook Active:** Verify `GRUB_TIMEOUT_STYLE=menu`, `GRUB_TIMEOUT=1`, `/etc/grub.d/12_fermi_failsafe` (`fermi.noboot` / `fermi.noevo`), and `/usr/local/libexec/fermi-logbook` via `./tools/install_hw_helper.sh --verify`.
6. **File-Backed Diagnostics & Benchmarks (`logs/`):** Diagnostic, logbook, and benchmark scripts write full output automatically to `logs/<tool>_latest.log` (e.g., `logs/bench_v60_vs_v51.log`) and print only a compact summary plus the saved file path, eliminating manual copy-paste of long terminal logs.
7. **Fermi `0x9039` M2MF, GF100 TLB PDB & Coherent Fence Invariants:**
   - Always verify transient GTT BAR1 offsets mathematically (`0x200000 + ((va - 0x60000000) >> 12) * 8`: `0x7FC00000 -> 0x002FE000`, coherent host-RAM fence page `0x7FBFF000 -> 0x002FDFF8`).
   - Always encode GF100 `NV_PFB_MMU_TLB_PDB (0x100CB8)` as `((pd_vram >> 12) << 4) | target(0)` = `pd_vram >> 8` (`0x1100` for `PD = 0x110000`, **never** `pd_vram >> 12` = `0x110`!), preceded by an `NV_PBFB_FLUSH (0x070000)` busy poll (`& 3 == 0`) and followed by polling `NV_PFB_MMU_TLB_TRIG (0x100CBC)` bit 31 (`& 0x80000000 == 0`, which GF108 self-clears on completion — never poll `0x100C80 & 0x8000 == 0`, as `0x100C80` reads `0x00208000` at idle and causes a 28.5 ms spin timeout!).
   - Keep `0x9039` `LINE_LENGTH_IN <= 65536` (18-bit hardware field, tiling larger transfers across `LINE_COUNT`), emit `NV90C0_MEM_BARRIER (0x021C) = 0x1011` before the end fence for 100 % D2H PCIe coherence, enforce Ring-0 + Ring-3 backpressure draining before reusing any in-flight slot of the 8-slot `3D_PB` ring (`FDEV_FENCE_SEQ - FDEV_COMP_SEQ >= 12`), and never emit `0x80000000` (`SET_OBJECT = 0` illegal class) as a NOP (valid Fermi NOP is `0x80000040`).
