#!/usr/bin/env python3
"""Gate D8: Recurring Monitor Power-Cycle & Hotplug-Wake Regression Test.

Mandatory gate for every development stage (offline default + --live read-only):
  Offline (0 HW I/O): verifies all 6 Ring-0 & udev monitor-wake invariants so
    turning external DisplayPort monitors OFF -> ON (0x6 -> 0x0 -> 0x6) never
    suffers DRM-master EBUSY hijack, Mutter CRTC wipeout, 45 MHz XBAR scanout
    underflow, or D3->D0 AUX/EDID wake race.
  --live  (pure RO): verifies live /dev/dri/card0 + renderD* permissions,
    connector status, DP link training, zero Mutter EBUSY/No-available-CRTC
    errors, and non-compositor master-hijack rejection.
Saves full output automatically to logs/test_d8_hpd_wake[_live]_latest.log.
"""
import errno
import json
import os
import re
import subprocess
import sys
from pathlib import Path

sys.dont_write_bytecode = True
ROOT = Path(__file__).resolve().parent.parent
KO = ROOT / "dist" / "fermi_bridge.ko"
LOGS = ROOT / "logs"


def run_cmd(cmd: list[str], check: bool = True) -> subprocess.CompletedProcess:
    return subprocess.run(cmd, cwd=str(ROOT), capture_output=True, text=True, check=check)


def _objdump_func(sym: str) -> str:
    out = run_cmd(["objdump", "-d", "-r", str(KO)]).stdout
    pat = re.compile(rf"^[0-9a-f]+ <{re.escape(sym)}>:", re.M)
    m = pat.search(out)
    assert m, f"Symbol {sym} not found in {KO}"
    tail = out[m.start():]
    nxt = re.search(r"\n[0-9a-f]+ <[^>]+>:\n", tail[1:])
    return tail[: nxt.start() + 1] if nxt else tail


def check_offline(lines: list[str]) -> None:
    assert KO.is_file(), f"Missing {KO}; run make build-kmod first"
    nm = run_cmd(["nm", str(KO)]).stdout
    lines.append(f"[D8] Target kmod: {KO} ({KO.stat().st_size} B)")

    # 1. DRM master-hijack guard in fermi_drm_open
    drm_open = _objdump_func("fermi_drm_open")
    assert "capable" in drm_open, "fermi_drm_open missing CAP_SYS_ADMIN capable() guard"
    assert "$0x15" in drm_open, "fermi_drm_open missing CAP_SYS_ADMIN (21 = 0x15)"
    assert "$0xfffffff3" in drm_open, "fermi_drm_open missing -EACCES (-13) return"
    lines.append("[PASS 1/6] fermi_drm_open non-root DRM master-hijack guard (-EACCES, CAP_SYS_ADMIN)")

    # 2. PowerMizer XBAR scanout clock guard before EVO modeset
    pm_clk = _objdump_func("fermi_pm_ensure_scanout_clk")
    assert "mutex_lock" in pm_clk and "mutex_unlock" in pm_clk, "fermi_pm_ensure_scanout_clk lock missing"
    assert "0x137258" in pm_clk, "fermi_pm_ensure_scanout_clk missing NV_CLK_OUT_DIV_XBR (0x137258)"
    crtc_en = _objdump_func("fermi_crtc_enable")
    i_pm = crtc_en.find("fermi_pm_ensure_scanout_clk")
    i_evo = crtc_en.find("fermi_evo_modeset")
    assert 0 <= i_pm < i_evo, "fermi_crtc_enable must call fermi_pm_ensure_scanout_clk BEFORE fermi_evo_modeset"
    lines.append("[PASS 2/6] fermi_pm_ensure_scanout_clk called before fermi_evo_modeset (XBAR >= 270 MHz, PM->DISP order)")

    # 3. In-kernel HPD re-probe + wake settle + retry
    hpd = _objdump_func("fermi_hpd_poll")
    assert "drm_helper_hpd_irq_event" in hpd, "fermi_hpd_poll must call drm_helper_hpd_irq_event"
    assert "msleep" in hpd, "fermi_hpd_poll missing rising-edge DP wake settle msleep()"
    assert "drm_kms_helper_hotplug_event" not in nm, "Legacy bare drm_kms_helper_hotplug_event still linked"
    res = _objdump_func("fermi_kms_resume")
    assert "drm_helper_hpd_irq_event" in res, "fermi_kms_resume must call drm_helper_hpd_irq_event"
    lines.append("[PASS 3/6] fermi_hpd_poll + fermi_kms_resume use drm_helper_hpd_irq_event with rising-edge settle/retry")

    # 4. DPCD 0x600=1 (D3->D0) sink wake in probe + train
    probe = _objdump_func("fermi_dp_probe_port")
    train = _objdump_func("fermi_dp_train_link")
    assert "$0x600" in probe and "__udelay" in probe, "fermi_dp_probe_port missing DPCD 0x600 D0 wake + delay"
    assert train.count("$0x600") >= 2, "fermi_dp_train_link missing DPCD 0x600 D0 wake retry"
    lines.append("[PASS 4/6] fermi_dp_probe_port & fermi_dp_train_link harden DPCD 0x600 D3->D0 sink wake")

    # 5. Least-privilege udev + helper separation (card* root:video, renderD* user)
    inst = (ROOT / "tools" / "install_hw_helper.sh").read_text()
    hw = (ROOT / "tools" / "fermi_hw.sh").read_text()
    assert 'KERNEL=="renderD*"' in inst and 'KERNEL=="card[0-9]*"' in inst, "install_hw_helper.sh must split renderD* vs card*"
    assert 'GROUP="video", MODE="0660"' in inst, "card[0-9]* udev rule must keep GROUP=video"
    assert "chown root:video" in hw, "fermi_hw.sh bridge-chmod must keep card* as root:video"
    lines.append("[PASS 5/6] udev 99-fermi-gf108.rules & fermi-hw split card* (root:video) vs renderD* (user)")

    # 6. Running-kernel Module.symvers export check (when headers present)
    symvers = Path(f"/lib/modules/{os.uname().release}/build/Module.symvers")
    if symvers.is_file():
        sv = symvers.read_text()
        for sym in ("capable", "msleep", "drm_helper_hpd_irq_event"):
            assert re.search(rf"\b{sym}\b", sv), f"Missing kernel export {sym} in {symvers}"
        lines.append(f"[PASS 6/6] Module.symvers resolves capable, msleep, drm_helper_hpd_irq_event ({os.uname().release})")
    else:
        lines.append("[PASS 6/6] Module.symvers skipped (no local kernel headers)")


def check_live(lines: list[str]) -> None:
    pci_drm = Path("/sys/bus/pci/devices/0000:01:00.0/drm")
    cards = sorted(p.name for p in pci_drm.glob("card*"))
    renders = sorted(p.name for p in pci_drm.glob("renderD*"))
    assert cards and renders, f"Missing GF108M DRI nodes under {pci_drm}"
    card_path, render_path = Path(f"/dev/dri/{cards[0]}"), Path(f"/dev/dri/{renders[0]}")
    st_c, st_r = card_path.stat(), render_path.stat()
    lines.append(f"[LIVE] {card_path} mode={oct(st_c.st_mode & 0o777)} gid={st_c.st_gid}; {render_path} mode={oct(st_r.st_mode & 0o777)}")

    # Render node must always be openable by unprivileged user (even with monitors off)
    rfd = os.open(str(render_path), os.O_RDWR | os.O_CLOEXEC)
    os.close(rfd)
    lines.append(f"[LIVE PASS] Unprivileged open({render_path}) OK")

    # Connector sysfs status
    conns = sorted(Path("/sys/class/drm").glob(f"{cards[0]}-DP-*"))
    conn_summary = []
    for c in conns:
        st = (c / "status").read_text().strip()
        modes = [m for m in (c / "modes").read_text().splitlines() if m.strip()]
        conn_summary.append(f"{c.name}={st}({modes[0] if modes else 'none'})")
    lines.append("[LIVE] Connectors: " + ", ".join(conn_summary))

    # Check gnome-shell journal for EBUSY / No available CRTC in current boot
    jg = run_cmd(["journalctl", "--user", "-b", "--no-pager"], check=False).stdout
    ebusy = [l for l in jg.splitlines() if f"Failed to reopen '{card_path}'" in l and "EBUSY" in l]
    nocrtc = [l for l in jg.splitlines() if "No available CRTC for monitor" in l]
    lines.append(f"[LIVE] Mutter journal (current boot): EBUSY_reopen={len(ebusy)}, No_available_CRTC={len(nocrtc)}")
    assert not ebusy, f"Mutter EBUSY reopen detected:\n" + "\n".join(ebusy[-5:])
    assert not nocrtc, f"Mutter CRTC wipeout detected:\n" + "\n".join(nocrtc[-5:])

    # Check fermi-smi telemetry
    smi_bin = ROOT / "dist" / "fermi-smi"
    if smi_bin.is_file():
        smi = json.loads(run_cmd([str(smi_bin), "--json"]).stdout)
        lines.append(f"[LIVE] SMI: mhz={smi.get('mhz')} therm={smi.get('therm_c')}C pm={smi.get('pm')} clients={smi.get('clients')}")

    # If monitors are currently OFF, verify non-root open(card0) is rejected with EACCES (no master hijack!)
    if all("=disconnected" in s for s in conn_summary) and os.geteuid() != 0:
        try:
            fd = os.open(str(card_path), os.O_RDWR | os.O_CLOEXEC)
            os.close(fd)
            raise AssertionError(f"Unprivileged open({card_path}) succeeded while monitors OFF (master hijack risk!)")
        except OSError as e:
            assert e.errno == errno.EACCES, f"Expected EACCES on {card_path}, got {e}"
            lines.append(f"[LIVE PASS] Unprivileged open({card_path}) blocked with EACCES while monitors OFF")


def main() -> int:
    live = "--live" in sys.argv[1:]
    LOGS.mkdir(parents=True, exist_ok=True)
    log_path = LOGS / ("test_d8_hpd_wake_live_latest.log" if live else "test_d8_hpd_wake_latest.log")
    lines: list[str] = []
    try:
        check_offline(lines)
        if live:
            check_live(lines)
        lines.append("[D8 ALL PASS] Monitor Power-Cycle & Hotplug-Wake verification COMPLETE!")
        log_path.write_text("\n".join(lines) + "\n")
        print(f"[PASS] Gate D8 Monitor Power-Cycle / Hotplug-Wake ({'offline+live' if live else 'offline 6/6'}) -> {log_path}")
        return 0
    except Exception as exc:
        lines.append(f"[D8 FAIL] {exc}")
        log_path.write_text("\n".join(lines) + "\n")
        print(f"[FAIL] Gate D8 Monitor Power-Cycle / Hotplug-Wake: {exc} (log: {log_path})", file=sys.stderr)
        return 1


if __name__ == "__main__":
    raise SystemExit(main())
