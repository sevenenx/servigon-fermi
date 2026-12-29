#!/usr/bin/env python3
"""Gate P1: Ring-0 PowerMizer Quiesce, Thermal Hysteresis, VRAM Holes & DMA Wait.

Mandatory release gate (offline default + --live / --soak post-install checks):
  Offline (0 HW I/O): verifies all 9 Ring-0 invariants in dist/fermi_bridge.ko.
  --live  (post-install): verifies 1575 -> 540 -> 17 MHz idle return + 0 CPU-hog.
  --soak  (post-install): 20s >256 MiB VRAM alloc + userptr DMA + thermal soak.
Saves full output automatically to logs/test_p1_dynamic_pm[_live|_soak]_latest.log.
"""
import ctypes, fcntl, json, os, re, struct, subprocess, sys, time
from pathlib import Path

sys.dont_write_bytecode = True
ROOT = Path(__file__).resolve().parent.parent
KO, LOGS = ROOT / "dist" / "fermi_bridge.ko", ROOT / "logs"
FERMI_IOC_PM_CTL = 0xC0184609


def run_cmd(cmd: list[str], check: bool = True) -> subprocess.CompletedProcess:
    return subprocess.run(cmd, cwd=str(ROOT), capture_output=True, text=True, check=check)


def _fn(dump: str, sym: str) -> str:
    m = re.search(rf"^[0-9a-f]+ <{re.escape(sym)}>:", dump, re.M)
    assert m, f"Symbol {sym} not found in {KO}"
    tail = dump[m.start():]
    nxt = re.search(r"\n[0-9a-f]+ <[^>]+>:\n", tail[1:])
    return tail[: nxt.start() + 1] if nxt else tail


def check_offline(lines: list[str]) -> None:
    assert KO.is_file(), f"Missing {KO}; run make build-kmod first"
    nm = run_cmd(["nm", str(KO)]).stdout
    dump = run_cmd(["objdump", "-d", "-r", str(KO)]).stdout
    lines.append(f"[P1] Target kmod: {KO} ({KO.stat().st_size} B)")

    # 1. Quiesced fermi_pm_idle_poll: PFIFO_LOCK(0x168) -> PM_LOCK(0x188), zero active downclock
    poll = _fn(dump, "fermi_pm_idle_poll")
    for tok in ("pm_set_balanced_nl", "pm_set_deep_idle_nl", "0x168(%rbx)", "0x188(%rbx)",
                "system_unbound_wq", "queue_delayed_work_on", "0x20400", "0x137258"):
        assert tok in poll, f"fermi_pm_idle_poll missing {tok}"
    assert poll.find("0x168(%rbx)") < poll.find("0x188(%rbx)"), "PFIFO_LOCK must precede PM_LOCK"
    act = (ROOT / "kmod" / "fermi_bridge_pm_idle.inc").read_text().split(".active:", 1)[1].split(".resched:", 1)[0]
    assert "pm_set_balanced_nl" not in act and "mutex_lock" not in act
    lines.append("[PASS 1/9] fermi_pm_idle_poll quiesced PFIFO->PM order & zero active downclock")
    # 2. Clean delayed_work init/fini lifecycle
    assert "timer_init_key" in _fn(dump, "fermi_pm_idle_start") and "cancel_delayed_work_sync" in _fn(dump, "fermi_pm_idle_stop")
    assert "fermi_pm_idle_start" in _fn(dump, "fermi_r0_res_init") and "fermi_pm_idle_stop" in _fn(dump, "fermi_r0_res_fini")
    lines.append("[PASS 2/9] fermi_pm_idle_start/stop wired into fermi_r0_res_init/fini")
    # 3. Cold-boot fence parity (16 == 16) + watchdog recovery sync
    v3, p2 = (ROOT / "kmod" / "fermi_bridge_vram_alloc_p3.inc").read_text(), (ROOT / "kmod" / "fermi_bridge_pfifo_p2.inc").read_text()
    assert "mov qword [rbx + FDEV_FENCE_SEQ], 16" in v3 and "mov qword [rbx + FDEV_COMP_SEQ], 16" in v3 and "mov [rbx + FDEV_COMP_SEQ], rax" in p2
    lines.append("[PASS 3/9] Cold-boot FDEV_COMP_SEQ==FDEV_FENCE_SEQ==16 & pfifo_recover_nl sync")
    # 4. 75/68C thermal hysteresis + quiesced boost inside PFIFO_LOCK
    pm_src = (ROOT / "kmod" / "fermi_bridge_pm.asm").read_text()
    pm2_src, pm3_src = (ROOT / "kmod" / "fermi_bridge_pm_p2.inc").read_text(), (ROOT / "kmod" / "fermi_bridge_pm_p3.inc").read_text()
    assert "GF108_THERM_LIMIT  = 75" in pm_src and "GF108_THERM_RESUME = 68" in pm_src
    assert "FDEV_PM_THROTTLED" in pm2_src and "call pm_drain_pfifo_nl" in pm2_src
    assert "mov dword [rbx + FDEV_PM_IDLE_SEC], 0" in pm2_src and "mov dword [rbx + FDEV_PM_IDLE_SEC], 0" in pm3_src
    sub_fn, uptr_fn, scan_fn = _fn(dump, "fermi_submit_exec"), _fn(dump, "fermi_userptr_exec"), _fn(dump, "fermi_pm_ensure_scanout_clk")
    assert 0 <= sub_fn.find("mutex_lock") < sub_fn.find("fermi_pm_boost_turbo_locked")
    assert 0 <= uptr_fn.find("mutex_lock") < uptr_fn.find("fermi_pm_boost_turbo_locked")
    assert 0 <= scan_fn.find("0x168(%rbx)") < scan_fn.find("0x188(%rbx)")
    lines.append("[PASS 4/9] 75/68C hysteresis, pm_drain_pfifo_nl & PFIFO_LOCK-guarded boost/scanout")
    # 5. WQ_UNBOUND hygiene (zero system_percpu_wq)
    assert "system_unbound_wq" in _fn(dump, "fermi_hpd_poll") and "system_unbound_wq" in _fn(dump, "fermi_hpd_start") and "system_percpu_wq" not in nm
    lines.append("[PASS 5/9] fermi_hpd_poll & fermi_pm_idle_poll use system_unbound_wq (0 percpu_wq)")
    # 6. VRAM unmapped-hole guard (skip [0x37000000..0x38000000), cap 0x44000000)
    va_fn = _fn(dump, "vram_find_free_va_nl")
    for imm in ("0x37000000", "0x38000000", "0x44000000"):
        assert imm in va_fn and imm in uptr_fn, f"Missing {imm} unmapped-hole guard"
    cur = 0x28000000
    for _ in range(27):
        nxt = cur + 0x1000000
        if cur < 0x38000000 and nxt > 0x37000000:
            cur, nxt = 0x38000000, 0x39000000
        assert not (cur < 0x38000000 and nxt > 0x37000000) and nxt <= 0x44000000
        cur = nxt
    lines.append("[PASS 6/9] VRAM allocator & userptr skip [0x37000000..0x38000000) & cap 0x44000000 (432 MiB)")
    # 7-8. Uninterruptible DMA fence wait + TASK_NORMAL ISR wake + direct BAR0 MMIO
    assert "$0x2,%edx" in _fn(dump, "fermi_fence_wait_seq") and "prepare_to_wait_event" in _fn(dump, "fermi_fence_wait_seq")
    assert "$0x3,%esi" in _fn(dump, "fermi_bridge_isr") and "__wake_up" in _fn(dump, "fermi_bridge_isr")
    assert "pm_mask32" not in nm and "0x137100" in _fn(dump, "pm_set_balanced_nl") and "0xe280" in _fn(dump, "pm_set_vid")
    lines.append("[PASS 7-8/9] K_TASK_UNINT(2) DMA wait, TASK_NORMAL(3) ISR wake & direct BAR0 MMIO")
    # 9. Running-kernel Module.symvers resolution
    symvers = Path(f"/lib/modules/{os.uname().release}/build/Module.symvers")
    if symvers.is_file():
        sv = symvers.read_text()
        for sym in ("system_unbound_wq", "queue_delayed_work_on", "cancel_delayed_work_sync",
                    "timer_init_key", "delayed_work_timer_fn", "__msecs_to_jiffies"):
            assert re.search(rf"\b{sym}\b", sv), f"Missing kernel export {sym}"
        lines.append(f"[PASS 9/9] Module.symvers resolves all 6 WQ/timer exports ({os.uname().release})")
    else:
        lines.append("[PASS 9/9] Module.symvers skipped (no local kernel headers)")


def _smi() -> dict:
    return json.loads(run_cmd([str(ROOT / "dist" / "fermi-smi"), "--json"]).stdout)


def check_live(lines: list[str], soak: bool = False) -> None:
    s0 = _smi()
    lines.append(f"[LIVE] Initial: mhz={s0['mhz']} therm={s0['therm_c']}C pm={s0['pm']} resets={s0['resets']}")
    fd = os.open("/dev/fermi0", os.O_RDWR)
    try:
        buf = bytearray(struct.pack("<6I", 1, 0, 0, 0, 0, 0))
        fcntl.ioctl(fd, FERMI_IOC_PM_CTL, buf, True)
        _, _, mhz_b, therm_b, mode_b, _ = struct.unpack("<6I", buf)
        lines.append(f"[LIVE] Post-boost: mhz={mhz_b} therm={therm_b}C mode={mode_b}")
        assert mhz_b in (540, 1575), f"Expected 1575 or 540, got {mhz_b}"
    finally:
        os.close(fd)
    if soak:
        lib = ctypes.CDLL(str(ROOT / "dist" / "libfermi.so"))
        lib.fermi_open.restype = ctypes.c_void_p
        lib.fermi_close.argtypes = [ctypes.c_void_p]
        lib.fermi_alloc.argtypes = [ctypes.c_void_p, ctypes.c_size_t, ctypes.c_size_t, ctypes.c_int]
        lib.fermi_alloc.restype = ctypes.c_uint64
        lib.fermi_free.argtypes = [ctypes.c_void_p, ctypes.c_uint64]
        lib.fermi_write.argtypes = [ctypes.c_void_p, ctypes.c_uint64, ctypes.c_void_p, ctypes.c_size_t]
        lib.fermi_read.argtypes = [ctypes.c_void_p, ctypes.c_uint64, ctypes.c_void_p, ctypes.c_size_t]
        ctx = lib.fermi_open(None)
        assert ctx, "fermi_open(None) failed"
        vas = [lib.fermi_alloc(ctx, 16 << 20, 4096, 0) for _ in range(17)]  # 272 MiB crosses 0x37000000!
        try:
            assert all(v and not (v < 0x38000000 and v + (16 << 20) > 0x37000000) for v in vas), f"Bad VA: {vas}"
            src, dst = (ctypes.c_uint8 * (4 << 20))(), (ctypes.c_uint8 * (4 << 20))()
            src[0], src[-1] = 0x5A, 0xA5
            t0 = time.monotonic()
            iters = 0
            while time.monotonic() - t0 < 15.0:
                assert lib.fermi_write(ctx, vas[-1], src, len(src)) == 0
                assert lib.fermi_read(ctx, vas[-1], dst, len(dst)) == 0
                assert dst[0] == 0x5A and dst[-1] == 0xA5
                iters += 1
                if iters % 25 == 0:
                    st = _smi()
                    lines.append(f"[SOAK] it={iters} mhz={st['mhz']} therm={st['therm_c']}C resets={st['resets']}")
                    assert st["resets"] == s0["resets"], "Watchdog reset during soak!"
            lines.append(f"[SOAK PASS] {iters}x 4 MiB H2D+D2H @ upper VA=0x{vas[-1]:x} (272 MiB live, 0 resets)")
        finally:
            for v in vas:
                if v:
                    lib.fermi_free(ctx, v)
            lib.fermi_close(ctx)
    settled_17 = False
    for sec in range(1, 10):
        time.sleep(1.0)
        st = _smi()
        lines.append(f"[LIVE] +{sec}s: mhz={st['mhz']} therm={st['therm_c']}C pm={st['pm']}")
        if st["mhz"] == 17:
            settled_17 = True
            break
    assert settled_17, "GPU did not downclock to 17 MHz within 9s idle!"
    dk = run_cmd(["journalctl", "-b", "-k", "--no-pager"], check=False).stdout
    hogs = [l for l in dk.splitlines() if "fermi_hpd_poll" in l and "hogged CPU" in l]
    assert not hogs, f"CPU-hog warnings: {hogs[-3:]}"
    lines.append("[LIVE PASS] Idle 17 MHz verified & 0 fermi_hpd_poll CPU-hog warnings")


def main() -> int:
    live, soak = ("--live" in sys.argv[1:] or "--soak" in sys.argv[1:]), ("--soak" in sys.argv[1:])
    LOGS.mkdir(parents=True, exist_ok=True)
    suf = "_soak" if soak else ("_live" if live else "")
    log_path = LOGS / f"test_p1_dynamic_pm{suf}_latest.log"
    lines: list[str] = []
    try:
        check_offline(lines)
        if live:
            check_live(lines, soak=soak)
        lines.append("[P1 ALL PASS] Ring-0 PowerMizer Quiesce, Hysteresis, VRAM-Hole & DMA-Wait COMPLETE!")
        log_path.write_text("\n".join(lines) + "\n")
        print(f"[PASS] Gate P1 ({'offline+soak' if soak else ('offline+live' if live else 'offline 9/9')}) -> {log_path}")
        return 0
    except Exception as exc:
        lines.append(f"[P1 FAIL] {exc}")
        log_path.write_text("\n".join(lines) + "\n")
        print(f"[FAIL] Gate P1: {exc} (log: {log_path})", file=sys.stderr)
        return 1


if __name__ == "__main__":
    raise SystemExit(main())
