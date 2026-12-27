# Safety-First Hardware Workflow, Chaos Suite (`C1–C6`) & Failsafe Recovery

> **Core Principle ("Säkerhet först — stegvis verifiering före live-hårdvara"):** Never debug a shared Ring-0/Ring-3 hardware register race by hammering live active displays. Prove every Ring-0 ABI invariant, static binary check, and chaos edge case **100 % offline first**, then advance cleanly to controlled system installation protected by the 1-second GRUB failsafe and persistent `fermi-logbook`.

---

## 1. The Permanent 4-Step Safety-First Hardware Workflow

1. **Audit Shared Ring-0 ↔ Ring-3 Registers Before Editing:**
   - Always inspect every shared stateful hardware register (`0x001700` `NV_PBUS_BAR0_WIN`, `0x001704`, `0x700000` `PRAMIN`, `PMC_ENABLE`, `PFIFO`) across `kmod/` and `src/` before changing either side.
   - Ring-3 code must **never** issue unsynchronized writes to `0x001700` while Ring-0 KMS is active — always use `FERMI_IOC_PRAMIN_OP` (`0xC0184608`, serialized under `FDEV_DISP_LOCK`).
2. **100 % Offline / Mock + Static Verification FIRST (Zero Hardware Risk):**
   - Before touching live silicon, every change must pass:
     ```bash
     make build build-kmod
     make line-check
     python3 -B tests/test_r1_kmod_build.py
     python3 -B tests/test_fermi.py
     python3 -B tests/test_devinit.py
     python3 -B tests/test_daemon.py
     python3 -B tests/test_v06.py
     python3 -B tests/test_v51_chaos_events.py   # Mock mode (0 live GPU I/O)
     ```
3. **Zero Hot-Restart Loops or Standalone `O_RDWR` MMIO Probes Against Active Displays:**
   - Never run rapid back-to-back `fermi-daemon` restart loops or standalone `O_RDWR` `resource0` scripts while dual-monitor KMS is scanning out.
   - Never `rmmod fermi_bridge` while DisplayPort monitors are driven by `fermi_bridge`.
4. **Isolated Staging → Proven Stability → Controlled Release (`v5.0` Release Model):**
   - Develop and verify in an isolated staging tree (`Fermi-V5.1`) while the known-good installed production driver + 1-second GRUB failsafe + `fermi-logbook` stay untouched.
   - Switch the host only via the audited installer (`sudo ./tools/install_hw_helper.sh && ./tools/install_hw_helper.sh --verify`) followed by a clean controlled reboot.

---

## 2. Automated Event & Chaos Suite (`tests/test_v51_chaos_events.py`)

`tests/test_v51_chaos_events.py` (with helpers in `tests/fermi_chaos_ops.py`) runs in **both** 100 % offline mock mode (default, zero live hardware access) and live silicon mode (`--live` after controlled install):

| Scenario | Simulated Event | Pass Gate | Verified Offline (Mock) | Verified Live (GF108M) |
|---|---|---|---|---|
| **C1. Mid-IPC `SIGKILL`** | `20×` `SIGKILL` mid-`PUSH_RAW` / `WR_VRAM` / `GTT_ALLOC` / `LAUNCH_ASYNC` | `0` VRAM/GTT/FD leaks, next draw `< 5 ms` | **PASS** (`1.43 ms`, `0` leaks) | **PASS** (`0.91 ms`, `0` leaks) |
| **C2. `17 MHz DEEP_IDLE` Storm** | `50×` rapid idle-to-active wakeup bursts (`PUSH_RAW` + `0x9039` + `0x90C0`) | `50/50` wakeups, `0` timeouts, `0` DP flicker | **PASS** (`50/50`, `0.48 ms`) | **PASS** (`50/50`, `0.30 ms`) |
| **C3. Multi-Client Contention** | `12` concurrent clients mixing 3D, Compute, DMA, and GTT alloc/free | `0` deadlocks, `0` payload corruption, `0` leaks | **PASS** (`0` err, `0` leaks) | **PASS** (`0` err, `0` leaks) |
| **C4. Synthetic Fence Timeout** | Watchdog trigger & automatic Channel-0 soft-reset | Recovery `< 200 ms`, `ABI=0x0510`, next client `RC=0` | **PASS** (`0.1 ms`, `ABI=0x0510`) | **PASS** (`8.4 ms`, `ABI=0x0510`) |
| **C5. Thermal Throttle & Cooldown** | Continuous load past `76 °C` throttle and back below `72 °C` | Smooth `1575 → 540 → 1575 MHz`, `0` timeouts | **PASS** (`78 °C→540`, `70 °C→1575`) | **PASS** (`78 °C→540`, `70 °C→1575`) |
| **C6. Rapid `SIGTERM` / `--shutdown`** | `10×` clean shutdowns & restarts under active client traffic | Every shutdown `< 100 ms`, `0` zombies, `0` leaks | **PASS** (`max 1.8 ms`) | **PASS** (`max 5.0 ms`) |

---

## 3. Built-In 1-Second GRUB Failsafe & Persistent `fermi-logbook`

Every installation via `sudo ./tools/install_hw_helper.sh` automatically provisions and verifies:
- **1-Second Visible GRUB Menu (`/etc/default/grub` + `/etc/grub.d/12_fermi_failsafe`):**
  - `GRUB_TIMEOUT_STYLE=menu`, `GRUB_TIMEOUT=1` (1 second to choose without slowing normal boots).
  - **Failsafe Entry 1 (`fermi.noboot`):** Boots directly to Intel iGPU / desktop without loading `fermi_bridge.ko` or starting `fermi-daemon`.
  - **Failsafe Entry 2 (`fermi.noevo`):** Loads `fermi_bridge.ko` in compute/bridge-only mode without EVO DisplayPort KMS takeover.
- **Persistent Boot & Crash Logbook (`/usr/local/libexec/fermi-logbook` + `/var/log/fermi-logbook/`):**
  - Automatically snapshots kernel version, PCI `01:00.0` binding, `fermi_bridge.ko` SHA-256, `FERMI_IOC_INFO` capability bits (`bit 3 = PRAMIN-LOCK`), DisplayPort EDID/KMS state, and `fermi-daemon` boot telemetry on every boot so any boot anomaly can be diagnosed in seconds via `./tools/fermi_logbook.sh`.
