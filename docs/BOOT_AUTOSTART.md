# Automatic Cold-Boot Initialization (`fermi-bridge-boot.service`)

This guide documents how **`fermi_drv`** automatically initializes the NVIDIA GF108M (`NVS 5400M`, PCI `0000:01:00.0`) discrete GPU and brings up both external DisplayPort monitors (`DP-2` / `DP-3`) on **Linux 7.x** at every system boot, with **zero `nouveau`**, **zero proprietary NVIDIA blobs**, and **zero `BAR3`/GPU-MMU exposure**.

---

## 1. Why a Boot Service Is Required

On Optimus laptops (such as the ThinkPad T530 with Intel `i915` driving the internal `LVDS-1` panel) where `nouveau` is blacklisted:

1. After power-on, the secondary GF108M PCIe device (`0000:01:00.0`) has **not** been posted by the x86 BIOS. Its DDR3 memory controller (`PFB`) is uninitialized (`NV_PBFB_MEM_AMOUNT == 0`), `PTIMER` is disabled, and `PMC_ENABLE` is `0xc0000020`.
2. Before `fermi_bridge.ko` enables the `NV_PDISP EVO 0x857D` display engine and its 32 MiB pure-`PRAMIN` VRAM display partition (`0x20000000..0x21FFFFFF`), **`fermi-devinit`** must run the VBIOS BIT `'I'`/`'M'` tables once to train the 1024 MiB DDR3 SDRAM and bring up `PTIMER`/`PMC_ENABLE` (`0xf813b1ff`).
3. **`fermi-bridge-boot.service`** automates this exact sequence cleanly **before** `display-manager.service` (`gdm`/`gnome-shell`) starts, so Wayland/X11 sees `/dev/dri/card0` (`fermi_bridge`) and all connected external monitors immediately at login.

---

## 2. Boot Sequence & Installed Components

| Installed Path | Owner / Mode | Purpose |
|---|---|---|
| `/etc/systemd/system/fermi-bridge-boot.service` | `root:root 0644` | `Type=oneshot` unit ordered `After=systemd-udev-settle.service` and `Before=display-manager.service` |
| `/usr/local/libexec/fermi-boot` | `root:root 0755` | Immutable boot orchestrator (source: [`tools/fermi_boot.sh`](../tools/fermi_boot.sh)) |
| `/usr/local/libexec/fermi-hw` | `root:root 0755` | Least-privilege PCI/driver helper (source: [`tools/fermi_hw.sh`](../tools/fermi_hw.sh)) |
| `/usr/local/libexec/fermi-devinit` | `root:root 0755` | Zero-libc VBIOS DEVINIT binary, SHA-256 verified against `dist/SHA256SUMS` |
| `/usr/local/libexec/fermi_bridge.ko` | `root:root 0644` | Linux 7.0 Ring-0 micro-bridge (`v4.2`: pure `PRAMIN` 60 FPS dirty-span `writeq()`, `watermark=15`, `saw_sv`, `0 BAR3`) |
| `/var/lib/fermi-drv/gf108m_vbios.rom` | `root:sr 0640` | Clean ACPI/sysfs VBIOS ROM dump used by `fermi-devinit` |
| `/var/log/fermi-hw.log` | `root:root 0644` | `sync`-flushed persistent log of every boot and hardware helper action |

### Execution Order at Boot

1. **Escape-Hatch & Identity Check:** Exits cleanly (`rc=0`) if `fermi.noboot` is present on `/proc/cmdline`. Verifies PCI `0000:01:00.0` is strictly `10de:0def` and aborts if `nouveau` is bound.
2. **Step 1/3 — `fermi-hw uio-bind`:** Enables PCI `0000:01:00.0` via `uio_pci_generic` and grants `0660` only on `resource0` / `resource1` (`resource3`/`BAR3` stays locked `0600 root:root`).
3. **Step 2/3 — `fermi-devinit`:** Runs idempotent cold-boot VBIOS DEVINIT (`0x2240C & 2` check ensures PLLs are never re-initialized if already posted) to bring up DDR3 VRAM and `PTIMER`.
4. **Step 3/3 — `fermi-hw bridge-load`:** Unbinds `uio_pci_generic`, loads `/usr/local/libexec/fermi_bridge.ko` (`EVO=1`, `no_evo=0`), and publishes `/dev/fermi0` + `/dev/dri/card0` (`DP-1`, `DP-2`, `DP-3`) before GNOME/Mutter starts.

---

## 3. Installation, Verification & Daily Management

### Install and Enable Automatic Boot Bring-Up (One-Time Command)
```bash
sudo ./tools/install_hw_helper.sh
```

### Verify Installation Without `sudo`
```bash
./tools/install_hw_helper.sh --verify
```

### Inspect Boot Service Status and Logs
```bash
systemctl status fermi-bridge-boot.service
journalctl -b 0 -u fermi-bridge-boot.service
tail -n 30 /var/log/fermi-hw.log
```

### Install Without Enabling Autostart
```bash
sudo ./tools/install_hw_helper.sh --no-autostart
```

### Temporarily Disable or Re-Enable Autostart
```bash
sudo systemctl disable fermi-bridge-boot.service   # disable on next boot
sudo systemctl enable  fermi-bridge-boot.service   # re-enable on next boot
```

### Complete Removal
```bash
sudo ./tools/install_hw_helper.sh --uninstall
```

---

## 4. Built-In Safety Layers & Emergency Recovery

1. **GRUB One-Boot Escape Hatch (`fermi.noboot`):**
   If you ever want to boot with Intel `i915` only (skipping GF108M initialization completely for one boot), press `e` at the GRUB menu and append `fermi.noboot` to the `linux` line. `fermi-boot` immediately logs `SKIPPED via kernel cmdline flag fermi.noboot` and exits `0`.
2. **GNOME/Mutter Isolation Switch (`--ignore-mutter`):**
   If you want `fermi_bridge` active for compute/3D (`/dev/fermi0`) while telling GNOME Wayland to ignore `/dev/dri/card0`:
   ```bash
   sudo ./tools/install_hw_helper.sh --ignore-mutter
   ```
3. **Cold-Boot DDR3 Safety Guard (`NV_PBFB_MEM_AMOUNT`):**
   Even if `fermi_bridge.ko` is loaded manually before `fermi-devinit`, `fermi_vram_probe()` checks `0x10F20C` and safely skips `PRAMIN`/`EVO` (`-EAGAIN`) rather than accessing uninitialized VRAM.
4. **Hard `BAR3` Ban & Synchronous `fsync` Tracing:**
   - All `BAR3` / GPU-MMU TLB code is forbidden at compile time and binary inspection (`tests/test_r1_kmod_build.py`), and `resource3`/`resource3_wc` remain `0600 root:root`.
   - Every boot step is written and `sync`-flushed to `/var/log/fermi-hw.log` **before** executing; manual test steps use `tools/hw_trace.py` (`os.fsync()` to `fermi_drv/logs/hw_trace.log`).
5. **Strict Kernel Compatibility Note:**
   Because `/usr/local/libexec/fermi_bridge.ko` is compiled against the active kernel headers (`uname -r`), after any future Linux kernel upgrade rebuild and reinstall once:
   ```bash
   make build-kmod
   sudo ./tools/install_hw_helper.sh
   ```
