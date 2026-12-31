# `fermi_driver v6.2` — Ring-0 Self-Healing Recovery & Defense-in-Depth BAR0 Lockdown

## Motivation (Root Cause Solved in `v6.2`)
On a Full Ring-0 `v6.1` host (`/dev/fermi0`), starting a legacy `v5.x` Ring-3 `fermi-daemon` process accidentally allowed userspace to open PCI `resource0`/`resource1_wc` and re-initialize Channel 0 (`FD_VRAM_PD_PHYS = 0x00110000`), wiping `fermi_bridge.ko`'s coherent host-RAM fence PTE (`FERMI_FENCE_SPT_OFF` / `0x7FBFF000`, written once in `fermi_r0_res_init`) and unbinding Channel 0 on daemon exit. Every subsequent Ring-0 DMA/compute ioctl timed out (`-ETIMEDOUT`) until reboot with `0` `dmesg` diagnostics.

`v6.2` closes this entire fault class — plus all remaining legacy `v5.x` kernel backdoors — with **five layers of defense**:

---

## 1. Fail-Closed Ring-0 Collision Guards (`fermi-daemon` & `fermi-devinit`)
- `src/fermi_daemon_init.inc`: before calling `hal_bar0_open_rw()` or `hal_bar1_open_rw()` in `--live` mode (both daemon and `--init-only`), checks both `/dev/fermi0` (`FERMI_IOC_INFO` cap `0x20`) and `/sys/bus/pci/devices/0000:01:00.0/driver` (`== fermi_bridge`). Refuses with **`exit 78`** (`EX_CONFIG`, `< 1 ms`, `0` MMIO writes).
- `src/fermi_devinit.asm` / `src/fermi_devinit_ops.inc`: verifies `0000:01:00.0/driver != fermi_bridge` before opening BAR0 in live mode (`exit 78`), leaving cold-boot Step 2 (`uio_pci_generic`) and `--mock` tests unaffected.
- `tools/install_dropin_user.sh`: adds `ConditionPathExists=!/dev/fermi0` to `fermi-daemon.service` and guards `fermi-run` with `[[ ! -c /dev/fermi0 ]]`.

---

## 2. Legacy `v5.x` Kernel Backdoors Closed (`capable(CAP_SYS_ADMIN)` → `-EPERM`)
- **`fermi_dma_mmap` (`kmod/fermi_bridge_mmap.asm`):** Raw `BAR0` (`0xF0<<28`) and `BAR1` (`0xF1<<28`) `mmap()` now require `CAP_SYS_ADMIN` (`-EPERM` for non-root); normal host DMA-buf `handle<<28` `mmap()` stays unaffected.
- **`FERMI_IOC_PRAMIN_OP` (`kmod/fermi_bridge_pramin.asm`):** Read-only `op=0` (`RD32`) remains open for diagnostics, while all write ops (`WR32`, `WR64`, `ZERO_4K`) now require `CAP_SYS_ADMIN` (`-EPERM`), preventing non-root page-table corruption.
- **`FERMI_IOC_IRQ_CTL` (`kmod/fermi_bridge_ioctl_p2.inc`):** Requires `CAP_SYS_ADMIN` (`-EPERM` for non-root) and refuses `enable=0` (`-EBUSY`) while other clients or HW VBlank are active.

---

## 3. Self-Healing Fence-PTE & Ch0 Recovery (`pfifo_recover_nl` + `fermi_pm_resume`)
- `fermi_r0_res_init` snapshots cold-boot `NV_PFIFO_CH_BASE (0x003000)` into `FDEV_CH0_BIND`.
- `pfifo_recover_nl` -> cold helper `pfifo_heal_pte_ch0_cold` (preserving `0` fastpath BAR0 reads on `fermi_ioctl_submit`!) unconditionally rewrites `[FDEV_BAR1 + FERMI_FENCE_SPT_OFF]` + `sfence`/`lfence` + `fermi_mmu_tlb_flush_ch0()`, restores `0x003000`/`0x003004` if Channel 0 was unbound, and always logs via `_dev_warn` in `dmesg`.
- `fermi_pm_resume` (`kmod/fermi_bridge_main_p3.inc`) proactively resets `FDEV_IB_PUT = 0xFFFFFFFF` and calls `pfifo_heal_pte_ch0_cold` under `FDEV_PFIFO_LOCK` after S3 wake.

---

## 4. OS-Level PCI BAR Lockdown & Read-Only `sudoers`
- `tools/fermi_hw.sh`: `chmod_bridge_dev` calls `lock_pci_bars_root_only()` locking `resource0`/`resource1`/`resource1_wc` strictly to **`0600 root:root`** (matching kernel `resource3`).
- `tools/install_hw_helper.sh`: restricts passwordless `NOPASSWD` in `/etc/sudoers.d/fermi-hw` strictly to read-only commands (`probe`, `status`, `dmesg`, `logbook`, `dump-vbios`).

---

## 5. UAPI & Permanent Gate `V62` (`0x00060200`)
- `FERMI_BRIDGE_ABI_VER = 0x00060200U`, `FERMI_BRIDGE_CAP_SELF_HEAL = 0x100U`, `fermi_has_cap()` adds `ring0_self_heal`, `daemon_collision_guard`, `bar0_lockdown`.
- Permanent gate: **`tests/test_v62_hardening.py`** (`8/8` offline + `3/3` hostile `--live` verification).

---

## 6. Verified Live GF108M Silicon Results (`2026-12-31`)
- **Kernel boot:** `fermi_bridge v6.2` (`276,560 B`, `52.0 KiB` resident, `0` daemon processes, `0` kernel warnings/errors).
- **Gate V62 (`8/8` offline + `3/3` hostile live):** `fermi-daemon` & `fermi-devinit` blocked with `rc=78` in `0.88 ms`; `resource0`/`resource1`/`resource1_wc`/`resource3` verified `0600 root:root`; non-root `BAR0`/`BAR1` `mmap`, `PRAMIN WR32` & `IRQ_CTL` blocked with `-EPERM` (`PRAMIN RD32` OK, `Resets: 0`).
- **Gate V61 / D8 / P1 (`--live`):** ALL PASS (`PDE[11]=4K-SPT OK`, `2.40×` `256³` `4×4` SGEMM, `1.33×` `fermi_launch_batch`, `200×4 MiB` `SIGUSR1` DMA `0` corruption, `SIGKILL` instant `17 MHz` reclaim, `0` Mutter CRTC errors, `17 → 1575 → 17 MHz` idle verified).
- **Live Ring-0 benchmark:** `9.12 µs` sync submit (`1.89×` vs `v5.1`), `3.75 µs` async, `1,839.8 MB/s` H2D (`1.35×`), `1,793.5 MB/s` D2H (`1.39×`), `52.0 KiB` RAM (`6.77×` less), `bit_exact=PASS`, `627` launches / `470` DMAs / `956` MSI IRQs, **`Resets: 0`**, **`17 MHz / 52–55 °C` idle**.
