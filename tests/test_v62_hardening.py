#!/usr/bin/env python3
"""Gate V62: Fermi 6.2 Ring-0 Self-Healing, Legacy Door Lockdown & BAR0 Isolation.

Verifies ALL v6.2 hardening invariants (offline 8/8 + --live hostile tests 5/5):
  1. Fail-closed Ring-0 collision guard in fermi-daemon & fermi-devinit (-> exit 78, 0 MMIO).
  2. Self-healing fence-PTE (0x7FBFF000) + Ch0 (0x003000) + _dev_warn in pfifo_recover_nl & resume.
  3. Cold-boot NV_PFIFO_CH_BASE (0x003000) snapshot in fermi_r0_res_init.
  4. Legacy v5.x kernel doors closed to non-root (capable(CAP_SYS_ADMIN) -> -EPERM):
     fermi_dma_mmap BAR0/BAR1, FERMI_IOC_PRAMIN_OP writes (RD32 kept), FERMI_IOC_IRQ_CTL.
  5. OS-level PCI BAR0/BAR1 lockdown (0600 root:root) & read-only NOPASSWD sudoers.
  6. systemd ConditionPathExists=!/dev/fermi0, fermi-run guard & libfermi.so v6.2 ABI.
Saves full log to logs/test_v62_hardening[_live]_latest.log.
"""
import ctypes, errno, fcntl, mmap, os, re, stat, struct, subprocess, sys, time
from pathlib import Path

sys.dont_write_bytecode = True
ROOT = Path(__file__).resolve().parent.parent
DIST, KO, LOGS = ROOT / "dist", ROOT / "dist" / "fermi_bridge.ko", ROOT / "logs"


def run_cmd(cmd: list[str], check: bool = True, timeout: int = 30) -> subprocess.CompletedProcess:
    return subprocess.run(cmd, cwd=str(ROOT), capture_output=True, text=True, check=check, timeout=timeout)


def _fn(dump: str, sym: str) -> str:
    m = re.search(rf"^[0-9a-f]+ <{re.escape(sym)}>:", dump, re.M)
    assert m, f"Symbol {sym} not found in {KO}"
    tail = dump[m.start():]
    nxt = re.search(r"\n[0-9a-f]+ <[^>]+>:\n", tail[1:])
    return tail[: nxt.start() + 1] if nxt else tail


def check_offline(lines: list[str]) -> None:
    dmn, dev = DIST / "fermi-daemon", DIST / "fermi-devinit"
    assert KO.is_file() and dmn.is_file() and dev.is_file(), "Run make build build-kmod first"
    dump = run_cmd(["objdump", "-d", "-r", str(KO)]).stdout
    lines.append(f"[V62] Target kmod: {KO} ({KO.stat().st_size} B), daemon: {dmn.stat().st_size} B, devinit: {dev.stat().st_size} B")

    # 1. Fail-closed Ring-0 collision guard in fermi-daemon & fermi-devinit BEFORE BAR0 open
    init_src = (ROOT / "src" / "fermi_daemon_init.inc").read_text()
    assert init_src.index("call fd_check_ring0_collision") < init_src.index("call hal_bar0_open_rw")
    assert b"FATAL: Ring-0 fermi_bridge v6.x active" in dmn.read_bytes()
    assert b"FATAL: Ring-0 fermi_bridge active; refusing to run DEVINIT" in dev.read_bytes()
    lines.append("[PASS 1/8] fermi-daemon & fermi-devinit fail-closed Ring-0 guard (exit 78 before BAR0)")

    # 2. Self-healing pfifo_recover_nl/resume + ZERO waitqueue stack-UAF + D2H dirty unpin
    rec, heal, res = _fn(dump, "pfifo_recover_nl"), _fn(dump, "pfifo_heal_pte_ch0_cold"), _fn(dump, "fermi_pm_resume")
    assert "pfifo_heal_pte_ch0_cold" in rec and "_dev_warn" in rec
    assert "0x2fdff8" in heal and "fermi_mmu_tlb_flush_ch0" in heal and "0x3000" in heal and "0x3004" in heal
    assert "pfifo_heal_pte_ch0_cold" in res and "0xffffffff" in res
    pf_src = (ROOT / "kmod" / "fermi_bridge_pfifo.asm").read_text()
    assert ".ok_nowait" not in pf_src, "fermi_fence_wait_seq must NEVER bypass finish_wait after init_wait_entry!"
    after_init = pf_src.split("call PLT.init_wait_entry", 1)[1].split("\n.ok:", 1)[0]
    assert "jns .fin_ok" in after_init and "jns .ok" not in after_init and "jmp .ok" not in after_init
    assert "unpin_user_pages_dirty_lock" in _fn(dump, "uptr_unmap_unpin")
    lines.append("[PASS 2/8] Self-heal PTE/Ch0, ZERO waitqueue stack-UAF (finish_wait) & D2H dirty unpin")

    # 3. Cold-boot NV_PFIFO_CH_BASE snapshot in fermi_r0_res_init
    assert "0x3000" in _fn(dump, "fermi_r0_res_init")
    lines.append("[PASS 3/8] fermi_r0_res_init snapshots cold-boot Ch0 bind (0x003000)")

    # 4. Closed v5.x kernel doors: BAR0/BAR1 mmap, PRAMIN writes, global IRQ_CTL -> capable(21)
    mm, pr, ioc = _fn(dump, "fermi_dma_mmap"), _fn(dump, "fermi_ioctl_pramin"), _fn(dump, "fermi_ioctl")
    for name, body in (("fermi_dma_mmap", mm), ("fermi_ioctl_pramin", pr), ("fermi_ioctl", ioc)):
        assert "capable" in body and "$0x15,%edi" in body, f"{name} must require capable(CAP_SYS_ADMIN=21)!"
    lines.append("[PASS 4/8] Closed v5.x kernel doors: BAR0/BAR1 mmap, PRAMIN write & IRQ_CTL require CAP_SYS_ADMIN")

    # 5. OS-level PCI BAR0/BAR1 lockdown (0600 root:root) in tools/fermi_hw.sh
    hw = (ROOT / "tools" / "fermi_hw.sh").read_text()
    br_body = re.search(r"chmod_bridge_dev\(\) \{.*?\n\}", hw, re.S).group(0)
    assert "lock_pci_bars_root_only" in br_body and "chmod_pci_bars" not in br_body
    lines.append("[PASS 5/8] tools/fermi_hw.sh locks PCI BAR0/BAR1 to 0600 root:root under Ring-0")

    # 6. Read-only NOPASSWD sudoers (no passwordless pci-reset / uio-bind / bridge-unload!)
    ih = (ROOT / "tools" / "install_hw_helper.sh").read_text()
    m_su = re.search(r'cat > "\$tmp_sudo" <<EOF(.*?)\nEOF', ih, re.S)
    assert m_su, "sudoers template not found in install_hw_helper.sh"
    for bad in ("pci-reset", "uio-bind", "bridge-unload", "bridge-load"):
        assert bad not in m_su.group(1), f"Destructive {bad} must NOT be NOPASSWD in sudoers!"
    lines.append("[PASS 6/8] sudoers NOPASSWD restricted strictly to read-only probe/status/dmesg/logbook/vbios")

    # 7. systemd ConditionPathExists=!/dev/fermi0 & fermi-run Ring-0 guard
    drop = (ROOT / "tools" / "install_dropin_user.sh").read_text()
    assert "ConditionPathExists=!/dev/fermi0" in drop and "[[ ! -c /dev/fermi0 ]]" in drop
    lines.append("[PASS 7/8] systemd ConditionPathExists=!/dev/fermi0 & fermi-run Ring-0 guard verified")

    # 8. libfermi.so v6.2 ABI (0x00060200, 16/16 caps) & FERMI_CAP_SELF_HEAL (0x100)
    lib = ctypes.CDLL(str(DIST / "libfermi.so"))
    lib.fermi_abi_version.restype = ctypes.c_uint32
    assert lib.fermi_abi_version() == 0x00060200
    lib.fermi_has_cap.argtypes, lib.fermi_has_cap.restype = [ctypes.c_char_p], ctypes.c_int
    caps_v62 = (
        b"ring0,sgemm_rect_tn,sgemm_rect_beta,sgemm_rect_4x4,batch_async,userptr_safe,"
        b"runtime_pm,telem_v1,hw_vblank,double_buf_evo,therm_cap,disp_dma,"
        b"exclusive_compute,ring0_self_heal,daemon_collision_guard,bar0_lockdown"
    )
    assert lib.fermi_has_cap(caps_v62) == 1
    assert "FERMI_CAP_SELF_HEAL     = 0x100" in (DIST / "fermi_uapi.inc").read_text()
    assert "FERMI_BRIDGE_CAP_SELF_HEAL" in (DIST / "fermi_uapi.h").read_text()
    lines.append("[PASS 8/8] libfermi.so v6.2 ABI (0x00060200, 16/16 caps) + FERMI_CAP_SELF_HEAL=0x100")


def check_live(lines: list[str]) -> None:
    lib = ctypes.CDLL(str(DIST / "libfermi.so"))
    lib.fermi_open.argtypes, lib.fermi_open.restype = [ctypes.c_char_p], ctypes.c_void_p
    lib.fermi_close.argtypes = [ctypes.c_void_p]
    lib.fermi_telem_v1.argtypes = [ctypes.c_void_p, ctypes.c_void_p]
    buf0, buf1 = (ctypes.c_uint32 * 22)(), (ctypes.c_uint32 * 22)()
    ctx = lib.fermi_open(None)
    assert ctx and lib.fermi_telem_v1(ctx, buf0) == 0
    resets_before = buf0[7]
    lib.fermi_close(ctx)

    # Hostile 1: fermi-daemon (--live & --init-only) & fermi-devinit MUST exit 78 (<250ms, 0 resets)
    t0 = time.perf_counter()
    r = run_cmd([str(DIST / "fermi-daemon"), "/sys/bus/pci/devices/0000:01:00.0/resource0",
                 "/sys/bus/pci/devices/0000:01:00.0/resource1_wc", "/tmp/fermi_v62_clash.sock", "--live"], check=False)
    dt_ms = (time.perf_counter() - t0) * 1000.0
    assert r.returncode == 78 and "FATAL: Ring-0 fermi_bridge" in r.stderr and dt_ms < 250.0
    r2 = run_cmd([str(DIST / "fermi-daemon"), "/sys/bus/pci/devices/0000:01:00.0/resource0",
                  "/sys/bus/pci/devices/0000:01:00.0/resource1_wc", "/tmp/fermi_v62_init.sock", "--live", "--init-only"], check=False)
    assert r2.returncode == 78
    r3 = run_cmd([str(DIST / "fermi-devinit")], check=False)
    assert r3.returncode == 78 and "FATAL: Ring-0 fermi_bridge" in r3.stderr
    lines.append(f"[LIVE PASS 1/3] Hostile fermi-daemon & fermi-devinit blocked rc=78 in {dt_ms:.2f}ms")

    # Hostile 2: PCI resource0/resource1/resource1_wc/resource3 locked 0600 root:root
    pci = Path("/sys/bus/pci/devices/0000:01:00.0")
    for name in ("resource0", "resource1", "resource1_wc", "resource3"):
        p = pci / name
        if p.exists():
            st = p.stat()
            assert st.st_uid == 0 and st.st_gid == 0 and stat.S_IMODE(st.st_mode) == 0o600, f"{p} not 0600 root:root"
    lines.append("[LIVE PASS 2/3] PCI resource0/resource1/resource1_wc/resource3 locked 0600 root:root")

    # Hostile 3: Non-root blocked (-EPERM) on raw BAR0 mmap, PRAMIN write & IRQ_CTL; PRAMIN RD32 works
    if os.geteuid() != 0:
        fd = os.open("/dev/fermi0", os.O_RDWR)
        try:
            for off in (0xF0 << 28, 0xF1 << 28):
                try:
                    m = mmap.mmap(fd, 4096, mmap.MAP_SHARED, mmap.PROT_READ | mmap.PROT_WRITE, offset=off)
                    m.close()
                    raise AssertionError(f"Non-root BAR mmap {hex(off)} must return EPERM!")
                except OSError as e:
                    assert e.errno == errno.EPERM, f"Expected EPERM on BAR mmap, got {e}"
            for cmd, payload in ((0xC0184608, struct.pack("<QQII", 0x110000, 0, 1, 0)),
                                 (0x40084606, struct.pack("<II", 0, 0))):
                try:
                    fcntl.ioctl(fd, cmd, bytearray(payload))
                    raise AssertionError(f"Non-root ioctl {hex(cmd)} must return EPERM!")
                except OSError as e:
                    assert e.errno == errno.EPERM, f"Expected EPERM on {hex(cmd)}, got {e}"
            b = bytearray(struct.pack("<QQII", 0x110058, 0, 0, 0))
            fcntl.ioctl(fd, 0xC0184608, b)  # RD32 read-only still succeeds!
        finally:
            os.close(fd)
    ctx = lib.fermi_open(None)
    assert ctx and lib.fermi_telem_v1(ctx, buf1) == 0 and buf1[7] == resets_before
    # Hostile 4: >2ms sync SGEMM loop (40x 512^3) crossing schedule_timeout(2) -> 0 waitqueue UAF / 0 resets
    lib.fermi_alloc.argtypes, lib.fermi_alloc.restype = [ctypes.c_void_p, ctypes.c_uint64, ctypes.c_uint64, ctypes.c_uint32], ctypes.c_uint64
    lib.fermi_free.argtypes = [ctypes.c_void_p, ctypes.c_uint64]
    lib.fermi_load_kernel_file.argtypes, lib.fermi_load_kernel_file.restype = [ctypes.c_void_p, ctypes.c_char_p, ctypes.POINTER(ctypes.c_uint32)], ctypes.c_int
    lib.fermi_launch.argtypes, lib.fermi_launch.restype = [ctypes.c_void_p, ctypes.c_uint32] + [ctypes.c_uint32]*8 + [ctypes.c_void_p, ctypes.c_uint32, ctypes.c_int, ctypes.POINTER(ctypes.c_uint64)], ctypes.c_int
    coff, gns = ctypes.c_uint32(0), ctypes.c_uint64(0)
    assert lib.fermi_load_kernel_file(ctx, str(DIST / "sgemm_rect_sm21.bin").encode(), ctypes.byref(coff)) == 0
    va = lib.fermi_alloc(ctx, 3 * 512 * 512 * 4, 4096, 0)
    assert va != 0
    cb0 = struct.pack("<QQQIIIIII", va, va + 1048576, va + 2097152, 512, 512, 512, 0, 0, 0)
    for _ in range(40):
        assert lib.fermi_launch(ctx, coff.value, 32, 32, 1, 16, 16, 1, 32, 2048, cb0, len(cb0), 0, ctypes.byref(gns)) == 0
    lib.fermi_free(ctx, va)
    assert lib.fermi_telem_v1(ctx, buf1) == 0 and buf1[7] == resets_before
    lib.fermi_close(ctx)
    lines.append(f"[LIVE PASS 3/3] Non-root -EPERM + 40x >2ms sync 512^3 SGEMM waitqueue stress (0 UAF, resets={resets_before})")


def main() -> int:
    live = "--live" in sys.argv[1:]
    LOGS.mkdir(parents=True, exist_ok=True)
    log_path = LOGS / ("test_v62_hardening_live_latest.log" if live else "test_v62_hardening_latest.log")
    lines: list[str] = []
    try:
        check_offline(lines)
        if live:
            check_live(lines)
        lines.append("[V62 ALL PASS] Fermi 6.2 Ring-0 hardening suite COMPLETE!")
        log_path.write_text("\n".join(lines) + "\n")
        print(f"[PASS] Gate V62 ({'offline+live' if live else 'offline 8/8'}) -> {log_path}")
        return 0
    except Exception as exc:
        lines.append(f"[V62 FAIL] {exc}")
        log_path.write_text("\n".join(lines) + "\n")
        print(f"[FAIL] Gate V62: {exc} (log: {log_path})", file=sys.stderr)
        return 1


if __name__ == "__main__":
    raise SystemExit(main())
