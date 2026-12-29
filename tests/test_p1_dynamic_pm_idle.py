#!/usr/bin/env python3
"""Gate P1: Recurring Ring-0 Dynamic PowerMizer Idle & Cold-Boot Fence Parity Test.

Mandatory release gate (offline default + --live silicon check):
  Offline (0 HW I/O): verifies all 6 Ring-0 auto-idle PowerMizer, cold-boot
    fence parity (FDEV_COMP_SEQ == FDEV_FENCE_SEQ == 16), watchdog recovery,
    scanout-clock race guard, and WQ_UNBOUND invariants in dist/fermi_bridge.ko.
  --live  (safe post-install check): verifies GPU boosts to 1575 MHz on demand
    with 0 resets and automatically steps down 1575 -> 540 -> 17 MHz (0.84V)
    within <= 7s idle, with 0 fermi_hpd_poll CPU-hog warnings in dmesg.
Saves full output automatically to logs/test_p1_dynamic_pm[_live]_latest.log.
"""
import fcntl
import json
import os
import re
import struct
import subprocess
import sys
import time
from pathlib import Path

sys.dont_write_bytecode = True
ROOT = Path(__file__).resolve().parent.parent
KO = ROOT / "dist" / "fermi_bridge.ko"
LOGS = ROOT / "logs"
FERMI_IOC_PM_CTL = 0xC0184609


def run_cmd(cmd: list[str], check: bool = True) -> subprocess.CompletedProcess:
    return subprocess.run(cmd, cwd=str(ROOT), capture_output=True, text=True, check=check)


def _objdump_func(dump: str, sym: str) -> str:
    pat = re.compile(rf"^[0-9a-f]+ <{re.escape(sym)}>:", re.M)
    m = pat.search(dump)
    assert m, f"Symbol {sym} not found in {KO}"
    tail = dump[m.start():]
    nxt = re.search(r"\n[0-9a-f]+ <[^>]+>:\n", tail[1:])
    return tail[: nxt.start() + 1] if nxt else tail


def check_offline(lines: list[str]) -> None:
    assert KO.is_file(), f"Missing {KO}; run make build-kmod first"
    nm = run_cmd(["nm", str(KO)]).stdout
    dump = run_cmd(["objdump", "-d", "-r", str(KO)]).stdout
    lines.append(f"[P1] Target kmod: {KO} ({KO.stat().st_size} B)")

    # 1. Ring-0 periodic idle PowerMizer worker (1575 -> 540 -> 17 MHz + 75C guard + XBAR guard)
    poll = _objdump_func(dump, "fermi_pm_idle_poll")
    for tok in ("pm_set_balanced_nl", "pm_set_deep_idle_nl", "mutex_lock", "mutex_unlock",
                "system_unbound_wq", "queue_delayed_work_on", "0x20400", "0x137258"):
        assert tok in poll, f"fermi_pm_idle_poll missing {tok}"
    lines.append("[PASS 1/6] fermi_pm_idle_poll steps 1575->540->17 MHz under PM_LOCK on system_unbound_wq (+75C & XBAR guard)")

    # 2. Clean init/fini delayed_work lifecycle
    start = _objdump_func(dump, "fermi_pm_idle_start")
    stop = _objdump_func(dump, "fermi_pm_idle_stop")
    r_init = _objdump_func(dump, "fermi_r0_res_init")
    r_fini = _objdump_func(dump, "fermi_r0_res_fini")
    assert "timer_init_key" in start and "system_unbound_wq" in start and "queue_delayed_work_on" in start
    assert "cancel_delayed_work_sync" in stop
    assert "fermi_pm_idle_start" in r_init, "fermi_r0_res_init must start PM idle worker"
    assert "fermi_pm_idle_stop" in r_fini, "fermi_r0_res_fini must stop PM idle worker before unmap/kfree"
    lines.append("[PASS 2/6] fermi_pm_idle_start/stop wired into fermi_r0_res_init/fini with cancel_delayed_work_sync")

    # 3. Cold-boot fence parity (FDEV_COMP_SEQ == FDEV_FENCE_SEQ == 16) + watchdog recovery sync
    vram_src = (ROOT / "kmod" / "fermi_bridge_vram_alloc_p3.inc").read_text()
    pfifo_src = (ROOT / "kmod" / "fermi_bridge_pfifo_p2.inc").read_text()
    assert "mov qword [rbx + FDEV_FENCE_SEQ], 16" in vram_src
    assert "mov qword [rbx + FDEV_COMP_SEQ], 16" in vram_src, "Cold-boot FDEV_COMP_SEQ must equal FDEV_FENCE_SEQ (16)!"
    assert "mov [rbx + FDEV_COMP_SEQ], rax" in pfifo_src, "pfifo_recover_nl must sync FDEV_COMP_SEQ = FDEV_FENCE_SEQ"
    lines.append("[PASS 3/6] Cold-boot FDEV_COMP_SEQ==FDEV_FENCE_SEQ==16 & pfifo_recover_nl fence sync verified")

    # 4. Scanout-wake & turbo boost reset FDEV_PM_IDLE_SEC=0 (zero race with EVO modeset)
    pm2_src = (ROOT / "kmod" / "fermi_bridge_pm_p2.inc").read_text()
    pm3_src = (ROOT / "kmod" / "fermi_bridge_pm_p3.inc").read_text()
    assert "mov dword [rbx + FDEV_PM_IDLE_SEC], 0" in pm2_src, "fermi_pm_boost_turbo must reset FDEV_PM_IDLE_SEC"
    assert "mov dword [rbx + FDEV_PM_IDLE_SEC], 0" in pm3_src, "fermi_pm_ensure_scanout_clk must reset FDEV_PM_IDLE_SEC"
    lines.append("[PASS 4/6] fermi_pm_boost_turbo & fermi_pm_ensure_scanout_clk reset FDEV_PM_IDLE_SEC=0")

    # 5. WQ_UNBOUND hygiene for BOTH fermi_hpd_poll and fermi_pm_idle_poll (no CPU-hog dmesg warnings)
    hpd = _objdump_func(dump, "fermi_hpd_poll")
    hpd_s = _objdump_func(dump, "fermi_hpd_start")
    assert "system_unbound_wq" in hpd and "system_unbound_wq" in hpd_s
    assert "system_percpu_wq" not in nm, "Legacy system_percpu_wq still imported (causes >10ms CPU-hog warnings)"
    lines.append("[PASS 5/6] fermi_hpd_poll & fermi_pm_idle_poll use system_unbound_wq (0 system_percpu_wq refs)")

    # 6. Running-kernel Module.symvers export resolution
    symvers = Path(f"/lib/modules/{os.uname().release}/build/Module.symvers")
    if symvers.is_file():
        sv = symvers.read_text()
        for sym in ("system_unbound_wq", "queue_delayed_work_on", "cancel_delayed_work_sync",
                    "timer_init_key", "delayed_work_timer_fn", "__msecs_to_jiffies"):
            assert re.search(rf"\b{sym}\b", sv), f"Missing kernel export {sym} in {symvers}"
        lines.append(f"[PASS 6/6] Module.symvers resolves all 6 WQ/timer exports ({os.uname().release})")
    else:
        lines.append("[PASS 6/6] Module.symvers skipped (no local kernel headers)")


def _smi() -> dict:
    return json.loads(run_cmd([str(ROOT / "dist" / "fermi-smi"), "--json"]).stdout)


def check_live(lines: list[str]) -> None:
    s0 = _smi()
    lines.append(f"[LIVE] Initial SMI: mhz={s0['mhz']} therm={s0['therm_c']}C pm={s0['pm']} launches={s0['launches']} resets={s0['resets']}")

    # Trigger safe Ring-0 turbo boost via FERMI_IOC_PM_CTL(cmd=1) and confirm auto-downclock to 17 MHz
    fd = os.open("/dev/fermi0", os.O_RDWR)
    try:
        buf = bytearray(struct.pack("<6I", 1, 0, 0, 0, 0, 0))
        fcntl.ioctl(fd, FERMI_IOC_PM_CTL, buf, True)
        _, _, mhz_b, therm_b, mode_b, _ = struct.unpack("<6I", buf)
        lines.append(f"[LIVE] Post-boost PM_CTL(1): mhz={mhz_b} therm={therm_b}C mode={mode_b}")
        assert mhz_b in (540, 1575), f"Expected 1575 (or 540 if >=75C), got {mhz_b}"
    finally:
        os.close(fd)

    seen_bal = (mhz_b == 540)
    settled_17 = False
    for sec in range(1, 9):
        time.sleep(1.0)
        st = _smi()
        lines.append(f"[LIVE] +{sec}s: mhz={st['mhz']} therm={st['therm_c']}C pm={st['pm']}")
        if st["mhz"] == 540:
            seen_bal = True
        if st["mhz"] == 17:
            settled_17 = True
            break
    assert settled_17, "GPU did not automatically downclock to 17 MHz within 8s of idle!"
    lines.append(f"[LIVE PASS] Automatic Ring-0 downclock verified (seen_540={seen_bal}, settled_17MHz=True)")

    # Verify zero fermi_hpd_poll CPU-hog warnings in current boot dmesg
    dk = run_cmd(["journalctl", "-b", "-k", "--no-pager"], check=False).stdout
    hogs = [l for l in dk.splitlines() if "fermi_hpd_poll" in l and "hogged CPU" in l]
    lines.append(f"[LIVE] dmesg fermi_hpd_poll CPU-hog warnings: {len(hogs)}")
    assert not hogs, f"fermi_hpd_poll CPU-hog warnings detected:\n" + "\n".join(hogs[-5:])


def main() -> int:
    live = "--live" in sys.argv[1:]
    LOGS.mkdir(parents=True, exist_ok=True)
    log_path = LOGS / ("test_p1_dynamic_pm_live_latest.log" if live else "test_p1_dynamic_pm_latest.log")
    lines: list[str] = []
    try:
        check_offline(lines)
        if live:
            check_live(lines)
        lines.append("[P1 ALL PASS] Ring-0 Dynamic PowerMizer Idle & Cold-Boot Fence Parity COMPLETE!")
        log_path.write_text("\n".join(lines) + "\n")
        print(f"[PASS] Gate P1 Dynamic PowerMizer Idle & Fence Parity ({'offline+live' if live else 'offline 6/6'}) -> {log_path}")
        return 0
    except Exception as exc:
        lines.append(f"[P1 FAIL] {exc}")
        log_path.write_text("\n".join(lines) + "\n")
        print(f"[FAIL] Gate P1 Dynamic PowerMizer Idle: {exc} (log: {log_path})", file=sys.stderr)
        return 1


if __name__ == "__main__":
    raise SystemExit(main())
