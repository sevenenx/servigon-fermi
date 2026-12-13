# Chapter 9 — Live Dual-Monitor DisplayPort (`1920×1200@60 Hz`), Pure-`PRAMIN` 60 FPS Engine, `BAR3` Post-Mortem & `17 MHz` Dynamic PowerMizer (`v4.2`)

> **Silicon Verified Live:** ThinkPad T530 / NVIDIA GF108M (`0000:01:00.0`, Linux `7.0.0-44-generic`, GNOME Wayland) driving **two physical Samsung `S24E650` (`1920×1200@59.95 Hz`) monitors simultaneously** over `DP-2` (`SOR2`/`HEAD 0`) and `DP-3` (`SOR3`/`HEAD 1`) with **0 % `nouveau`**, **0 NVIDIA blobs**, **0 `BAR3`**, and **0 GPU-MMU writes in the display path** (`54–57 °C`).

---

## 1. Hardware Map (ThinkPad T530 GF108M External Outputs)

| DRM Connector | VBIOS `SOR` | DP-AUX Channel | Hybrid I2C Reg | HPD GPIO | Verified Live Monitor |
|---|---|---|---|---|---|
| `DP-1` | `SOR1 (0x61C800)` | `AUX0 (0x00E4C0)` | `0x00E764` | `GPIO 1` | Dock / MiniDP |
| `DP-2` | `SOR2 (0x61D000)` | `AUX1 (0x00E510)` | `0x00E780` | `GPIO 19` | **Samsung `S24E650` (`DP-2 #1`) — `4× 1.62G` OK** |
| `DP-3` | `SOR3 (0x61D800)` | `AUX2 (0x00E560)` | `0x00E79C` | `GPIO 15` | **Samsung `S24E650` (`DP-3 #2`) — `4× 1.62G` OK** |

*Rule:* **`SOR0` (`LVDS-1`)** and **`DAC0/1` (`VGA-1`)** belong to Intel `i915` on Optimus laptops — **NEVER touch them.**

---

## 2. Critical Silicon Post-Mortems & Permanent Defenses

### Post-Mortem A — `BAR3` (`0x001714` / `resource3_wc`) PCIe Root-Complex Lockups (2/2 Repro → Permanently Banned)
- **Symptom:** Instant (`< 1 s`) hard system freeze or `16 s` PCIe completion timeout (`clocksource: Long readout interval`, `watchdog: hard LOCKUP`, `iwlwifi ADVANCED_SYSASSERT`) when touching `BAR3` (`resource3_wc`) or misprogramming GF100 MMU TLB registers (`0x100C80` bit 15 = `1` means **DONE**, NOT `0`; `0x100CB8` is PDB; `0x100CBC` is TRIG).
- **Evidence:** `journald` lost the last `15 s` before Freeze #2, but our `sync`-flushed `/var/log/fermi-hw.log` caught the exact `uio-bind` → `BAR3` write timestamp.
- **Permanent 3-Layer Fix:**
  1. **Zero `BAR3`, Zero GPU-MMU in Display:** Deleted `fermi_bridge_bar3.c` completely; replaced with pure **`PRAMIN`** (`NV_PBUS_BAR0_WIN 0x001700` + `BAR0+0x700000` + `NV_PBFB_FLUSH 0x070000`) in [`fermi_bridge_vram.c`](../../kmod/fermi_bridge_vram.c), using isolated VRAM `0x20000000..0x21FFFFFF` (`32 MiB`, well above `fermi-daemon`'s `0..496 MiB`).
  2. **Hard Compile-Time & Binary Ban:** [`test_r1_kmod_build.py`](../../tests/test_r1_kmod_build.py) rejects any `bar3`/`resource3`/`pci_iomap_wc_range`/`0x1714`/`0x100c80/b8/bc` token in both source (`kmod/*.{c,h}`) and compiled `fermi_bridge.ko` (`nm` + `strings`).
  3. **OS-Level DAC Lock:** [`fermi_hw.sh`](../../tools/fermi_hw.sh) removed `resource3`/`resource3_wc` from `chmod_pci_bars()` so Ring-3 receives `EACCES` (`0600 root:root`).
  4. **Synchronous SSD Tracing:** [`tools/hw_trace.py`](../../tools/hw_trace.py) writes and `os.fsync()`s every hardware step (file + directory) to `logs/hw_trace.log` **before** executing it.

### Post-Mortem B — Cold-Boot Uninitialized DDR3 (`vram_mib = 0`)
- **Symptom:** On a fresh boot with `nouveau` blacklisted, `0000:01:00.0` has not run VBIOS `DEVINIT`: `NV_PBFB_MEM_AMOUNT (0x10F20C) == 0`, `pmc_enable = 0xc0000020`, `ptimer = 0xffffffffffffffff`.
- **Fix:** Always run `fermi-devinit` on cold boot (`< 0.2 s`, trains DDR3 → `512 MiB`/FBP, `pmc_enable = 0xf813b1ff`), **plus** a hard guard in `fermi_vram_probe()` that returns `-EAGAIN` without touching `PRAMIN` if `rd(0x10F20C) == 0`, **plus** `bridge-load-safe` (`no_evo=1`) for safe step-by-step bring-up.

### Post-Mortem C — Sticky Write-1-to-Clear `AUX_STAT (0x00E4E8 + ch*0x50)`
- **Symptom:** After a single AUX NACK/timeout, subsequent DPCD/EDID reads failed permanently.
- **Fix:** Write read status back (`wr(0x00E4E8 + b, st)`) before and after every AUX transaction (`fermi_bridge_aux.c`, `fermi_disp_aux.c`) to clear sticky W1C bits `0x00000F00`.

### Post-Mortem D — 43 Vertical Pink/Cyan Stripes & Flicker (`DP Watermark > VTUi`)
- **Symptom:** Real `1920×1200` GNOME desktop wallpaper appeared on both Samsung `S24E650` monitors, overlaid with **~42–43 periodic vertical cyan/magenta stripes** and flicker (while white clouds stayed white!).
- **Root Cause:** `1920 / 45 = 42.67` — every stripe matched one DisplayPort Transfer Unit (`TU = 45`). VRAM pixels were spotless (`0xff47788f`), but `watermark` had been set to `VTUi + 2 = 34` (`> VTUi = 32`), stalling the DP packer FIFO every `TU` and rotating RGB bytes (`(R,G,B)` → cyan/magenta; `(255,255,255)` unchanged!). Also `vblank_sym` had used `vtotal - vactive` (`10`) instead of `vactive - 25` (`1222`).
- **Fix:** Implemented the exact `nv50_disp_super_2_2_dp` formula in [`fermi_bridge_dp.c`](../../kmod/fermi_bridge_dp.c) and [`fermi_disp_dp.c`](../../csrc/fermi_disp_dp.c):
  - `wm = ((100000 - ratio) * bestTU * ratio) / 10^10 + 6` → **`15` (`0x0F`)** (`dp_cfg = 0x940c200f`).
  - `hblank_sym = 154 (0x009A)`, `vblank_sym = 1222 (0x04C6)`.
  - Stripes and flicker vanished **immediately** upon writing `0x940c200f`.

### Post-Mortem E — EVO Supervisor `SV1 → SV2 → SV3` Early-Break Race (`HEAD 1` Dark on Hotplug)
- **Symptom:** `HEAD 1` (`DP-3`/`SOR3`) stayed dark (`SOR3_PWR = 0x10000001` `SAFE_STATE`, `0x610f7c = 0`) after hotplug power-cycles while `INTR1` had pending `SV1 (0x10)` / `SV3 (0x40)`.
- **Root Cause:** `evo_push_kick()` broke early when `GET == PUT` even after `SV1`/`SV2` had started, abandoning `SV3 (0x40)` (which waits up to one VBlank to power on `SOR` and arm `EVO`).
- **Fix:** Track `saw_sv |= intr1` in [`fermi_bridge_evo.c`](../../kmod/fermi_bridge_evo.c); once any supervisor interrupt fires, never break on `GET == PUT` until `SV3 (0x40)` completes (`fermi_dp_sor_power` + `0x610030 = 0x80000000`). Result: `H0 ISO = 1/1`, `H1 ISO = 1/1`, `SOR2/SOR3 pwr = 0x1`, both scanning at `60.0 Hz`.

### Post-Mortem F — 5 FPS Mouse Lag on Pure-`PRAMIN` → 60 FPS Dirty-Span `writeq()` Engine
- **Symptom:** Clean `1920×1200` picture, but moving the mouse lagged (~4–5 FPS) because every cursor redraw copied all `9.2 MiB` via 32-bit `PRAMIN` `writel()` (~200 ms).
- **Fix:** Upgraded [`fermi_bridge_vram.c`](../../kmod/fermi_bridge_vram.c) with a per-head `vzalloc` RAM shadow buffer, `memcmp` row skip, `u64` horizontal dirty-span detection `[x0..x1]`, **64-bit `writeq()`** `PRAMIN` bursts, single saved `BAR0_WIN` per frame, and `drm_plane_enable_fb_damage_clips()`. A `64×64` cursor move now writes only `~16 KiB` (`< 0.8 ms` → **> 200× speedup**, smooth **60 FPS**!) with zero `BAR3` and zero GPU-MMU.

---

## 3. Dynamic 3-Stage PowerMizer (`17 MHz ↔ 540 MHz ↔ 1575 MHz`)

- Implemented in [`src/fermi_clk_low.inc`](../../src/fermi_clk_low.inc):
  - **Ultra-Low Idle (`17 MHz` GPC2 @ `0.8375 V`, `VID 26`):** Scales down automatically after idle; keeps **`XBAR` at `270 MHz`** whenever `SOR1..3` active scanout is detected (preventing display FIFO underflows) and drops `XBAR` to **`45 MHz`** when displays are off.
  - **Normal (`540 MHz`) ↔ Boost (`1575 MHz`):** Instant scale-up on compute/3D load with thermal ceiling guard (`< 82 °C`).

---

## 4. Automatic Cold-Boot Bring-Up (`systemd`)

- Automated via [`tools/fermi-bridge-boot.service`](../../tools/fermi-bridge-boot.service) and [`tools/fermi_boot.sh`](../../tools/fermi_boot.sh) (`After=systemd-udev-settle.service`, `Before=display-manager.service`, GRUB `fermi.noboot` escape hatch).
- Full English setup, verification, and recovery guide: **[BOOT_AUTOSTART.md](../BOOT_AUTOSTART.md)**.
