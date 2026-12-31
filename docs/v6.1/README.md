# Unofficial Driver for NVIDIA Fermi (`fermi_driver v6.1` — Full Ring-0)

> **Release Summary:** `fermi_driver v6.1` advances the 100 % Pure FASM2 Full Ring-0 driver stack (`29` `.asm` modules in `kmod/fermi_bridge.ko`, `0` `.c` driver files, `0 % nouveau`, `0` proprietary blobs, `0` BAR3, `0` RWX, `0` AVX2, `33` native `sm_21` SASS kernels) with **tear-free hardware `NV_PDISP` VBlank MSI IRQ**, **double-buffered EVO scanout (`FB_A`/`FB_B`) + fast Ring-0 `0x9039` display FB DMA**, **`4×4` register-tiled rectangular `TN`/`beta=1` SGEMM**, **single-fence `fermi_launch_batch()`**, **per-FD `SIGKILL` boost cleanup + configurable thermal cap + safe PCIe Runtime-PM**, and **versioned `FERMI_IOC_TELEM_V1` + `fermi_has_cap()`**.

---

## Documents in This Release Folder

1. **[`01_v61_architecture_and_highlights.md`](01_v61_architecture_and_highlights.md)** — Complete `v6.1` engineering guide covering hardware `NV_PDISP` VBlank MSI IRQ, double-buffered EVO + `0x9039` display DMA, Ring-0 submit hotpath optimizations, `4×4` rectangular `TN`/`beta=1` SGEMM, `fermi_launch_batch()`, safe PCIe Runtime-PM, `FERMI_IOC_TELEM_V1`, `dist/fermi_uapi.{h,inc}`, and post-reboot verification commands.
2. **[`../v6.0/04_release_history_and_benchmarks.md`](../v6.0/04_release_history_and_benchmarks.md)** — Living version-by-version RAM footprint (`v4.2 → v6.1`) and live GF108M silicon benchmark ledger.

---

## Quick Verification & Controlled Upgrade

```bash
# 1. Build & verify 100 % offline (0 live GPU writes)
make build build-kmod
make line-check
python3 -B tests/test_v60_ring0_offline.py

# 2. Controlled system installation (installs 29-module kmod v6.1, Ch0 PDE[11..15] pre-init, 1s GRUB failsafe)
sudo ./tools/install_hw_helper.sh && ./tools/install_hw_helper.sh --verify

# 3. Install user drop-ins + version-neutral ~/.local/share/servigon-fermi/current & servigon-fermi.pc
./tools/install_dropin_user.sh

# 4. After controlled reboot, run full live verification & benchmarks:
./tools/fermi_logbook.sh && ./dist/fermi-smi
python3 -B tests/test_v61_features.py --live
python3 -B tests/test_p1_dynamic_pm_idle.py --soak
python3 -B tests/test_d8_hpd_powercycle_wake.py --live
python3 -B tools/bench_v60_vs_v51.py
```
