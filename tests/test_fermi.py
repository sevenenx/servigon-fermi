"""End-to-end verification suite for Fermi-Compute v0.1 (Step 0 + Step 1)."""
import sys
sys.dont_write_bytecode = True

import hashlib
import json
import os
import struct
import subprocess
import tempfile
from pathlib import Path

DRV_ROOT = Path(__file__).resolve().parent.parent
DIST = DRV_ROOT / 'dist'
sys.path.insert(0, str(DRV_ROOT / 'tests'))
sys.path.insert(0, str(DRV_ROOT / 'tools'))
from gf108_sim import run_sm21_thread, sim_selftest_dump, verify_sass_vectors
from fermi_build_util import verify_elf_static


def _make_mock_gf108_bar0(path: Path) -> bytes:
    buf = bytearray(0x500000)
    struct.pack_into('<I', buf, 0x000000, 0x0C1000A1)   # GF108M rev A1
    struct.pack_into('<I', buf, 0x000100, 0x00000000)   # PMC_INTR_HOST
    struct.pack_into('<I', buf, 0x000200, 0x00101101)   # PMC_ENABLE
    struct.pack_into('<I', buf, 0x001704, 0x80000100)   # PBUS_BAR1_BLOCK
    struct.pack_into('<I', buf, 0x002200, 0x00000001)   # PFIFO_EN
    struct.pack_into('<I', buf, 0x009400, 0x12345678)   # PTIMER_TIME_0
    struct.pack_into('<I', buf, 0x009410, 0x0000000A)   # PTIMER_TIME_1
    struct.pack_into('<I', buf, 0x020400, 47)           # PTHERM = 47 C
    struct.pack_into('<I', buf, 0x022430, 1)            # 1 GPC
    struct.pack_into('<I', buf, 0x022434, 2)            # 2 TPC/SM
    struct.pack_into('<I', buf, 0x022438, 2)            # 2 FBP
    struct.pack_into('<I', buf, 0x10F20C, 512)          # 512 MiB/FBP => 1024 MiB
    struct.pack_into('<I', buf, 0x137000, 0x00000001)   # GPCPLL_CFG
    struct.pack_into('<I', buf, 0x137004, 0x00022801)   # M=1 N=40 P=2
    struct.pack_into('<I', buf, 0x409100, 0x00000010)   # FECS_CPUCTL
    path.write_bytes(buf)
    return hashlib.sha256(buf).digest()


def test_probe_strict_ro() -> None:
    probe = DIST / 'fermi-probe'
    verify_elf_static(probe, want_type=2)
    with tempfile.TemporaryDirectory(prefix='fermi_probe_') as td:
        bar0 = Path(td) / 'mock_gf108_bar0.bin'
        h_before = _make_mock_gf108_bar0(bar0)
        r = subprocess.run([str(probe), str(bar0)], capture_output=True, text=True)
        assert r.returncode == 0, f'fermi-probe failed: {r.stderr}'
        h_after = hashlib.sha256(bar0.read_bytes()).digest()
        assert h_before == h_after, 'STRICT_RO violation: BAR0 image modified!'
        out = r.stdout
        for needle in (
            'fermi-probe (STRICT_RO)',
            'pmc_boot0=0x0c1000a1 chipset=0x000000c1 (GF108/Fermi sm_21) stepping=0x000000a1',
            'pmc_enable=0x00101101 pmc_intr=0x00000000',
            f'ptimer_ns={(0xA << 32) | 0x12345678} delta_ns=0',
            'vram_mib=512 (raw=0x00000200)',
            'therm_c=47 (raw=0x0000002f)',
            'ptop: gpcs=1 tpcs=2 fbps=2 total_vram_mib=1024',
            'gpcpll: cfg=0x00000001 coeff=0x00022801 M=1 N=40 P=2',
            'pfifo: en=0x00000001 bar1_base=0x00000000 fecs_cpuctl=0x00000010',
            'mmio_writes=0',
        ):
            assert needle in out, f'missing {needle!r} in:\n{out}'
        # Missing file must fail cleanly with exit code 2
        r2 = subprocess.run([str(probe), str(Path(td) / 'nope')], capture_output=True, text=True)
        assert r2.returncode == 2 and 'failed to open read-only' in r2.stderr
    print('[PASS] fermi-probe STRICT_RO GF108M mock BAR0 verified (0 writes, 0 libc, 0 RWX)')


def test_selftest_mmu_fifo() -> None:
    selftest = DIST / 'fermi-selftest'
    verify_elf_static(selftest, want_type=2)
    with tempfile.TemporaryDirectory(prefix='fermi_st_') as td:
        d1, d2 = Path(td) / 'd1.bin', Path(td) / 'd2.bin'
        for dst in (d1, d2):
            r = subprocess.run([str(selftest), str(dst)], capture_output=True, text=True)
            assert r.returncode == 0, f'fermi-selftest rc={r.returncode}: {r.stderr}'
            assert 'mmu_walk=7' in r.stdout
        b1, b2 = d1.read_bytes(), d2.read_bytes()
        assert b1 == b2, 'fermi-selftest output is non-deterministic!'
        info = sim_selftest_dump(b1)
    print(f"[PASS] fermi-selftest 40-bit MMU + GPFIFO + 0x9039/0x90C0 verified ({info['pb_dwords']} pb dwords)")


def test_sm21_sass_and_kernels() -> None:
    n_vec = verify_sass_vectors((DIST / 'sass_vectors.bin').read_bytes())

    # 1. Execute hello_sm21.bin across 32 threads (1 warp)
    hello = (DIST / 'hello_sm21.bin').read_bytes()
    gbase = 0x0000000140000000
    gmem = bytearray(4096)
    cb0 = struct.pack('<Q', gbase + 0x100)
    for tid in range(32):
        run_sm21_thread(hello, cb0, gmem, gbase, ctaid=0, ntid=32, tid=tid)
    got_hello = struct.unpack_from('<32I', gmem, 0x100)
    assert list(got_hello) == [0x1337BE00 + t for t in range(32)]

    # 2. Execute daxpy_sm21.bin across 4 blocks x 32 threads (n=100 -> 28 OOB threads exit cleanly!)
    daxpy = (DIST / 'daxpy_sm21.bin').read_bytes()
    gmem2 = bytearray(4096)
    x_va, y_va, a_val, n_elem = gbase + 0x000, gbase + 0x800, 2.5, 100
    xs = [float(i) * 1.25 for i in range(128)]
    ys = [float(i) * 0.5 + 1.0 for i in range(128)]
    struct.pack_into('<128d', gmem2, 0x000, *xs)
    struct.pack_into('<128d', gmem2, 0x800, *ys)
    cb0_d = struct.pack('<QQdII', x_va, y_va, a_val, n_elem, 0)
    for cta in range(4):
        for tid in range(32):
            run_sm21_thread(daxpy, cb0_d, gmem2, gbase, ctaid=cta, ntid=32, tid=tid)
    got_y = struct.unpack_from('<128d', gmem2, 0x800)
    for i in range(128):
        exp = (a_val * xs[i] + ys[i]) if i < n_elem else ys[i]
        assert got_y[i] == exp, f'DAXPY mismatch at i={i}: got={got_y[i]} exp={exp}'
    print(f'[PASS] sm_21 SASS verified: {n_vec} bit-exact vectors + hello_sm21 ({len(hello)}B) + FP64 DAXPY ({len(daxpy)}B, 100/128 bounds)')


def test_hw_helper_scripts() -> None:
    for name in ('fermi_hw.sh', 'install_hw_helper.sh', 'prepare_nouveau_free_boot.sh'):
        p = DRV_ROOT / 'tools' / name
        r = subprocess.run(['bash', '-n', str(p)], capture_output=True, text=True)
        assert r.returncode == 0, f'bash -n failed on {name}: {r.stderr}'
    # fermi_hw.sh must reject unknown subcommands and multi-arg injection attempts
    hw = DRV_ROOT / 'tools/fermi_hw.sh'
    for bad in (['badcmd'], ['probe', 'extra'], []):
        r = subprocess.run(['bash', str(hw), *bad], capture_output=True, text=True)
        assert r.returncode != 0, f'fermi_hw.sh accepted invalid args {bad}'
    print('[PASS] fermi_hw.sh + install_hw_helper.sh syntax & allowlist verified')


def test_bare_metal_pfifo_and_compute() -> None:
    bare, bcomp = DIST / 'fermi-bare-fence', DIST / 'fermi-bare-compute'
    verify_elf_static(bare, want_type=2)
    verify_elf_static(bcomp, want_type=2)
    with tempfile.TemporaryDirectory(prefix='fermi_bare_') as td:
        bar0, bar1 = Path(td) / 'mock_bar0.bin', Path(td) / 'mock_bar1.bin'
        # 1. Wrong chipset must be rejected with exit code 3
        with open(bar0, 'wb') as f:
            f.truncate(0x01000000); f.seek(0); f.write(struct.pack('<I', 0x0D9000A1))
        bar1.write_bytes(bytes(0x10000))
        assert subprocess.run([str(bare), str(bar0), str(bar1)], capture_output=True).returncode == 3
        # 2. Valid GF108M -> verify fermi-bare-fence (BAR1 doorbell + PFIFO + TLB flush)
        with open(bar0, 'r+b') as f:
            f.seek(0); f.write(struct.pack('<I', 0x0C1780A1))
        r = subprocess.run([str(bare), str(bar0), str(bar1)], capture_output=True, text=True)
        assert r.returncode == 0 and 'BAR1_DOORBELL' in r.stdout, r.stderr
        raw0, raw1 = bar0.read_bytes(), bar1.read_bytes()
        rd0 = lambda off: struct.unpack_from('<I', raw0, off)[0]
        assert rd0(0x001704) == 0x80000103 and rd0(0x100CBC) == 0x80000001
        assert rd0(0x002254) == 0x10000000 and rd0(0x003000) == 0xC0000100
        assert rd0(0x002274) == 0x01F00001
        assert struct.unpack_from('<I', raw1, 0x8C)[0] == 1  # REAL BAR1+0x8C DOORBELL!
        # 3. Verify fermi-bare-compute (MIT FECS/GPCCS + PGRAPH ctx + 0x90C0 + BAR1 doorbell)
        bar1.write_bytes(bytes(0x10000))
        rc = subprocess.run([str(bcomp), str(bar0), str(bar1)], capture_output=True, text=True)
        assert rc.returncode == 0 and 'FECS+GPCCS+0x90C0+hello_sm21' in rc.stdout, rc.stderr
        raw0, raw1 = bar0.read_bytes(), bar1.read_bytes()
        assert rd0(0x400500) == 0x10001 and rd0(0x409C24) == 0xE0001
        assert rd0(0x409100) == 2 and rd0(0x409500) == 0x80000100 and rd0(0x409504) == 1
        assert rd0(0x409000) == 0x100 and rd0(0x41A180) == 0x01000000  # FECS/GPCCS+ctx unload
        assert struct.unpack_from('<I', raw1, 0x8C)[0] == 1  # REAL BAR1+0x8C DOORBELL!
        # 4. Verify fermi-bare-gemm (boot + --boost DVFS + thermal guard >= 75 C!)
        bgemm = DIST / 'fermi-bare-gemm'
        verify_elf_static(bgemm, want_type=2)
        with open(bar1, 'wb') as f: f.truncate(0x600000)
        rg = subprocess.run([str(bgemm), str(bar0), str(bar1), '--boost'], capture_output=True, text=True)
        assert rg.returncode == 0 and rg.stdout.count('sim=PASS') == 5 and 'VBIOS_TURBO' in rg.stdout
        raw0 = bar0.read_bytes()
        assert rd0(0x137004) == 0x00012309 and rd0(0x137044) == 0x00023D0D and rd0(0x137100) == 0
        assert struct.unpack_from('<I', bar1.read_bytes(), 0x8C)[0] == 16
        with open(bar0, 'r+b') as f: f.seek(0x20400); f.write(struct.pack('<I', 80))
        rt = subprocess.run([str(bgemm), str(bar0), str(bar1), '--boost'], capture_output=True, text=True)
        assert rt.returncode == 31, f'Thermal guard failed to block 80 C: rc={rt.returncode}'
    print('[PASS] fermi-bare-fence + fermi-bare-compute + fermi-bare-gemm (+DVFS/therm) verified')


def test_silicon_runner_elf_and_live() -> None:
    runner, gemm = DIST / 'fermi-run-sm21', DIST / 'fermi-gemm'
    verify_elf_static(runner, want_type=2); verify_elf_static(gemm, want_type=2)
    drv_link = Path('/sys/bus/pci/devices/0000:01:00.0/driver')
    node = Path('/dev/dri/renderD128')
    if drv_link.is_symlink() and drv_link.resolve().name == 'nouveau' and os.access(node, os.R_OK | os.W_OK):
        r = subprocess.run([str(runner), str(node)], capture_output=True, text=True)
        assert r.returncode == 0 and 'SILICON PASS' in r.stdout
        g = subprocess.run([str(gemm), str(node)], capture_output=True, text=True)
        assert g.returncode == 0 and g.stdout.count('bit_exact=PASS') == 5
        print('[PASS] LIVE GF108M GEMM:\n' + g.stdout.strip())
    else: print('[SKIP] 01:00.0 is nouveau-free (bare-metal mode); DRM ELF static checks passed')


def main() -> int:
    manifest = json.loads((DIST / 'MANIFEST.json').read_text())
    assert manifest['zero_libc'] and manifest['zero_rwx'] and manifest['deterministic_2x']
    test_probe_strict_ro(); test_selftest_mmu_fifo(); test_sm21_sass_and_kernels()
    test_hw_helper_scripts(); test_bare_metal_pfifo_and_compute(); test_silicon_runner_elf_and_live()
    print('[PASS] ALL Fermi-Compute v0.4 tests PASSED!'); return 0
if __name__ == '__main__': raise SystemExit(main())
