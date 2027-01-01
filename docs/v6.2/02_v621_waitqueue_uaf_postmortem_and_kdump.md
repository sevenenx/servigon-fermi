# `fermi_driver v6.2.1` — Postmortem: `fermi_fence_wait_seq` Waitqueue Stack-UAF & Host Crash Capture

- **Incident Date:** `2027-01-01 ~04:48 CET` (ThinkPad T530, `Linux 7.0.0-56-generic`, `CONFIG_HZ=1000`)
- **Affected Build:** `fermi_bridge.ko` `v6.2.0` (`sha256=cff4ce2baa55...`)
- **Fixed Build:** `fermi_bridge.ko` `v6.2.1` (`276,576 B`, `sha256=56c00818bb790c347c111a498fc17072ab217fb43debe12515a2e1c953a0fe27`)

---

## 1. Incident Summary & Evidence
After `10 h 48 min` of clean uptime on `v6.2.0`, three parallel `d=384` training workers started at `04:48:06 CET` (`CPU`, `NVIDIA GF108M /dev/fermi0`, and `Intel HD 4000 hasvk`). Within `~5 s`, the host hit a hard-IRQ **Kernel Panic** displayed via Linux 7.0 `drm_panic`:

```text
KERNEL PANIC!
Please reboot your computer.
Fatal exception in interrupt
```

Because Ubuntu defaults to `drm.panic_screen=user` (hiding the stack trace) and had no active `kdump` or `pstore` backend (`pstore/backend=(null)`), `journald`, `/var/log/kern.log`, and `/var/log/fermi-logbook.log` stopped abruptly at `04:46:17` before any panic text reached disk.

---

## 2. Verified Root Cause (`kmod/fermi_bridge_pfifo.asm`)
In `fermi_fence_wait_seq`, a stack-allocated `wait_queue_entry_t` (`[rsp]`) was initialized via `init_wait_entry` and linked into the shared `fdev->irq_wq` via `prepare_to_wait_event`.

1. Heavy `d=384` SGEMM launches (`384×1536`) exceeded both the `~100 µs` L1 spin and `schedule_timeout(2)` (`2 ms` at `CONFIG_HZ=1000`).
2. On timer expiry (before MSI wakeup), `autoremove_wake_function` had not run, leaving `[rsp]` still linked in `fdev->irq_wq.head`.
3. The loop jumped back to `.wait_lp` without calling `finish_wait`. When the GPU fence completed in that window, `jns .ok_nowait` **bypassed `finish_wait()`** and popped the kernel stack frame while `&wq` remained linked in `fdev->irq_wq.head`.
4. The very next MSI (`irq=32`) ran `fermi_bridge_isr -> __wake_up(&fdev->irq_wq)` in hard-IRQ context, dereferencing overwritten stack memory → immediate **`Fatal exception in interrupt`**.

---

## 3. Fixes Applied in `v6.2.1`
1. **P0 Waitqueue Stack-UAF Fix (`kmod/fermi_bridge_pfifo.asm`):**
   - Changed `jns .ok_nowait` → **`jns .fin_ok`** and deleted `.ok_nowait`. **100 %** of all exit paths after `init_wait_entry` now pass through `finish_wait(&fdev->irq_wq, &wq)`.
   - Zero hotpath regression: sub-`100 µs` completions still exit directly from the pre-wait `.fast` L1 spin loop.
   - Cleaned `lea eax, [r13d - 1]` → `lea eax, [r13 - 1]` (removes unnecessary `0x67` address-size override prefix).
2. **D2H GUP Dirty-Unpin Hardening (`kmod/fermi_bridge_userptr.asm`, `kmod/fermi_bridge_userptr_p2.inc`):**
   - Switched `uptr_unmap_unpin` from `unpin_user_pages()` to **`unpin_user_pages_dirty_lock(pages, nr, dma_dir == DMA_FROM_DEVICE)`**, satisfying Linux's GUP contract for `FOLL_WRITE` D2H DMA pages.
3. **Permanent Regression Gate (`tests/test_v62_hardening.py`):**
   - Offline check asserts zero `.ok_nowait` / bypass exits after `init_wait_entry` and verifies `unpin_user_pages_dirty_lock` in `uptr_unmap_unpin`.
   - Live check runs **`40×` synchronous `> 2 ms` `512³` SGEMMs** crossing `schedule_timeout(2)` with `0` panics and `0` resets.

---

## 4. Host Kernel Crash-Capture Hardening (Installed `2027-01-01`)
To guarantee every future kernel panic is both readable on-screen and archived to disk with full stack trace:
- **`kdump-tools`** (`kdump-tools`, `kexec-tools`, `makedumpfile`, `crash`) installed and enabled (`kdump-tools.service` + `/etc/default/grub.d/kdump-tools.cfg`) → automatically captures crash `dmesg` + dump into `/var/crash/`.
- **GRUB kernel cmdline updated:** `GRUB_CMDLINE_LINUX_DEFAULT="quiet splash drm.panic_screen=kmsg"` (`GRUB_TIMEOUT_STYLE=menu`, `GRUB_TIMEOUT=1`) → renders full kernel panic log (`RIP`, `Call Trace`, modules) directly on the `drm_panic` framebuffer.
- **Installed module verified:** `/usr/local/libexec/fermi_bridge.ko` (`276,576 B`, `sha256=56c00818bb790c347c111a498fc17072ab217fb43debe12515a2e1c953a0fe27`, `vermagic=7.0.0-56-generic`).

---

## 5. Live GF108M Silicon Verification (`2027-01-01`)
- **Crash capture verified live:** `kdump-tools.service = active` (`USE_KDUMP=1`, `KDUMP_COREDIR=/var/crash`), `/sys/module/drm/parameters/panic_screen = kmsg`.
- **Gate V62 / V61 / D8 / P1 (`--live`):** ALL PASS (incl. `40×` `> 2 ms` `512³` SGEMM + hostile `rc=78` / `-EPERM` / `0600` BAR checks).
- **Exact `04:48` Reproducer (`200×` sync `384×1536×384` SGEMM + `10×` H2D/D2H):** `200/200` launches `19.02–19.40 ms` (`~10×` `schedule_timeout(2)` per launch!), `wall=3.87 s`, exact parity `48.0`, **`Resets: 0`**, `therm=65 °C`.
- **Live Ring-0 benchmark:** `8.91 µs` sync (`1.93×` vs `v5.1`), `3.44 µs` async, `1,819.6 / 1,737.0 MB/s` H2D/D2H (`bit_exact=PASS`), `52.0 KiB` RAM, `867` launches / `494` DMAs / `11,742` MSI IRQs, **`Resets: 0`**, idle **`17 MHz (0.84 V)`**.
