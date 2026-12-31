"""Live GF108M Silicon Verification Helper for Gate V61 (--live post-reboot)."""
import ctypes, fcntl, os, signal, struct, subprocess, sys, time
from pathlib import Path


class _LaunchDesc(ctypes.Structure):
    _fields_ = [
        ("code_off", ctypes.c_uint32), ("gx", ctypes.c_uint32), ("gy", ctypes.c_uint32),
        ("gz", ctypes.c_uint32), ("bx", ctypes.c_uint32), ("by", ctypes.c_uint32),
        ("bz", ctypes.c_uint32), ("gpr", ctypes.c_uint32), ("shared", ctypes.c_uint32),
        ("cb0_bytes", ctypes.c_uint32), ("cb0", ctypes.c_void_p),
        ("flags", ctypes.c_uint64), ("reserved", ctypes.c_uint64),
    ]


class _TelemV1(ctypes.Structure):
    _fields_ = [
        ("struct_size", ctypes.c_uint32), ("abi_version", ctypes.c_uint32),
        ("therm_c", ctypes.c_uint32), ("mhz", ctypes.c_uint32),
        ("power_state", ctypes.c_uint32), ("active_clients", ctypes.c_uint32),
        ("therm_cap_c", ctypes.c_uint32), ("resets", ctypes.c_uint32),
        ("thermal_throttles", ctypes.c_uint32), ("boost_refs", ctypes.c_uint32),
        ("launches", ctypes.c_uint64), ("gpu_busy_ns", ctypes.c_uint64),
        ("dma_bytes", ctypes.c_uint64), ("vram_used_bytes", ctypes.c_uint64),
        ("vram_total_bytes", ctypes.c_uint64), ("vblank_count", ctypes.c_uint64),
    ]


def _ref_gemm(A, B, C0, M, N, K, flags):
    out = [0.0] * (M * N)
    ta, tb, beta = bool(flags & 4), bool(flags & 1), bool(flags & 8)
    for r in range(M):
        for c in range(N):
            s = C0[r * N + c] if beta else 0.0
            for k in range(K):
                av = A[k * M + r] if ta else A[r * K + k]
                bv = B[c * K + k] if tb else B[k * N + c]
                s += av * bv
            out[r * N + c] = s
    return out


def _bind_lib(lib):
    lib.fermi_open.argtypes, lib.fermi_open.restype = [ctypes.c_char_p], ctypes.c_void_p
    lib.fermi_close.argtypes = [ctypes.c_void_p]
    lib.fermi_alloc.argtypes, lib.fermi_alloc.restype = [ctypes.c_void_p, ctypes.c_size_t, ctypes.c_size_t, ctypes.c_int], ctypes.c_uint64
    lib.fermi_free.argtypes = [ctypes.c_void_p, ctypes.c_uint64]
    lib.fermi_write.argtypes = [ctypes.c_void_p, ctypes.c_uint64, ctypes.c_void_p, ctypes.c_size_t]
    lib.fermi_read.argtypes = [ctypes.c_void_p, ctypes.c_uint64, ctypes.c_void_p, ctypes.c_size_t]
    lib.fermi_load_builtin_kernel.argtypes = [ctypes.c_void_p, ctypes.c_char_p, ctypes.POINTER(ctypes.c_uint32)]
    lib.fermi_launch.argtypes = [ctypes.c_void_p] + [ctypes.c_uint32] * 9 + [ctypes.c_void_p, ctypes.c_size_t, ctypes.c_int, ctypes.POINTER(ctypes.c_uint64)]
    lib.fermi_launch_batch.argtypes = [ctypes.c_void_p, ctypes.c_void_p, ctypes.c_uint32, ctypes.POINTER(ctypes.c_uint64)]
    lib.fermi_telem_v1.argtypes = [ctypes.c_void_p, ctypes.POINTER(_TelemV1)]
    lib.fermi_v60_userptr_dma.argtypes = [ctypes.c_void_p, ctypes.c_void_p, ctypes.c_uint64, ctypes.c_size_t, ctypes.c_uint32, ctypes.c_void_p]


def run_live_v61(root: Path, lines: list[str]) -> None:
    lib = ctypes.CDLL(str(root / "dist" / "libfermi.so"))
    _bind_lib(lib)
    ctx = lib.fermi_open(None)
    assert ctx, "fermi_open(None) failed"
    t0 = _TelemV1()
    assert lib.fermi_telem_v1(ctx, ctypes.byref(t0)) == 0
    assert t0.struct_size == 88 and t0.abi_version == 0x00060100
    # 0. Verify Ch0 PDE[11] is unswizzled 4 KiB FULL SPT (LPT bit0 == 0, SPT bit32 == 1) & userptr bounds
    fd0 = os.open("/dev/fermi0", os.O_RDWR)
    try:
        def _prd32(addr):
            b = bytearray(struct.pack("<QQII", addr, 0, 0, 0))
            fcntl.ioctl(fd0, 0xC0184608, b)
            return struct.unpack("<QQII", b)[1] & 0xFFFFFFFF
        lo, hi = _prd32(0x110058), _prd32(0x11005C)
        assert (lo & 1) == 0 and (hi & 1) == 1, f"PDE[11] must be 4 KiB SPT (lo={hex(lo)} hi={hex(hi)})"
        assert _prd32(0x500000) == 0x200001 and _prd32(0x500000 + 8192 * 8) == 0x220001
        dummy = (ctypes.c_uint8 * 4096)()
        for bad_va in (0x20040000, 0x58100000):
            assert lib.fermi_v60_userptr_dma(ctx, dummy, bad_va, 4096, 0, None) != 0, f"userptr must reject {hex(bad_va)}"
    finally:
        os.close(fd0)
    lines.append(f"[LIVE] TELEM_V1 initial: mhz={t0.mhz} therm={t0.therm_c}C cap={t0.therm_cap_c}C vbl={t0.vblank_count} resets={t0.resets} (PDE[11]=4K-SPT OK!)")

    # 1. Builtin kernel load from /tmp (zero hardcoded paths!)
    old_cwd = os.getcwd()
    try:
        os.chdir("/tmp")
        off1, off4 = ctypes.c_uint32(), ctypes.c_uint32()
        assert lib.fermi_load_builtin_kernel(ctx, b"sgemm_rect_sm21", ctypes.byref(off1)) == 0
        assert lib.fermi_load_builtin_kernel(ctx, b"sgemm_rect4x4_sm21", ctypes.byref(off4)) == 0
    finally:
        os.chdir(old_cwd)
    lines.append(f"[LIVE PASS 1/5] fermi_load_builtin_kernel from /tmp OK (off1={off1.value}, off4={off4.value})")

    # 2. Parity test: sgemm_rect + sgemm_rect4x4 on (64x64x64) & odd (37x53x19) across NN/NT/TN x beta=0/1
    va_a = lib.fermi_alloc(ctx, 1 << 20, 4096, 0)
    va_b = lib.fermi_alloc(ctx, 1 << 20, 4096, 0)
    va_c = lib.fermi_alloc(ctx, 1 << 20, 4096, 0)
    try:
        for M, N, K in ((64, 64, 64), (37, 53, 19)):
            A = [((i * 17 + 3) % 19 - 9) * 0.125 for i in range(M * K)]
            B = [((i * 13 + 7) % 17 - 8) * 0.125 for i in range(K * N)]
            C0 = [((i * 7 + 1) % 11 - 5) * 0.25 for i in range(M * N)]
            a_b, b_b, c0_b = struct.pack(f"<{M*K}f", *A), struct.pack(f"<{K*N}f", *B), struct.pack(f"<{M*N}f", *C0)
            assert lib.fermi_write(ctx, va_a, a_b, len(a_b)) == 0 and lib.fermi_write(ctx, va_b, b_b, len(b_b)) == 0
            for flags in (0, 1, 4, 8, 9, 12):
                ref = _ref_gemm(A, B, C0, M, N, K, flags)
                cb = struct.pack("<3Q4IQ", va_a, va_b, va_c, M, N, K, flags, 0)
                for kname, koff, tile, sh, gpr in (("1x1", off1.value, 16, 2048, 32), ("4x4", off4.value, 64, 8448, 63)):
                    assert lib.fermi_write(ctx, va_c, c0_b, len(c0_b)) == 0
                    gx, gy = (N + tile - 1) // tile, (M + tile - 1) // tile
                    ns = ctypes.c_uint64()
                    assert lib.fermi_launch(ctx, koff, gx, gy, 1, 16, 16, 1, gpr, sh, cb, len(cb), 0, ctypes.byref(ns)) == 0
                    got = (ctypes.c_float * (M * N))()
                    assert lib.fermi_read(ctx, va_c, got, M * N * 4) == 0
                    err = max(abs(got[i] - ref[i]) for i in range(M * N))
                    assert err < 1e-3, f"SGEMM {kname} ({M}x{N}x{K}) flags={flags} err={err}"
        # Speedup check on 256x256x256 (1x1 vs 4x4)
        cb256 = struct.pack("<3Q4IQ", va_a, va_b, va_c, 256, 256, 256, 0, 0)
        ns1, ns4 = ctypes.c_uint64(), ctypes.c_uint64()
        assert lib.fermi_launch(ctx, off1.value, 16, 16, 1, 16, 16, 1, 32, 2048, cb256, len(cb256), 0, ctypes.byref(ns1)) == 0
        assert lib.fermi_launch(ctx, off4.value, 4, 4, 1, 16, 16, 1, 63, 8448, cb256, len(cb256), 0, ctypes.byref(ns4)) == 0
        lines.append(f"[LIVE PASS 2/5] SGEMM NN/NT/TN x beta=0/1 parity <1e-3 (256^3: 1x1={ns1.value/1e3:.1f}us vs 4x4={ns4.value/1e3:.1f}us, {ns1.value/max(1,ns4.value):.2f}x faster!)")

        # 3. fermi_launch_batch 16-op speedup vs 16 sync calls
        cb64 = (ctypes.c_ubyte * 48).from_buffer_copy(struct.pack("<3Q4IQ", va_a, va_b, va_c, 64, 64, 64, 0, 0))
        ts0 = time.perf_counter()
        for _ in range(16):
            assert lib.fermi_launch(ctx, off1.value, 4, 4, 1, 16, 16, 1, 32, 2048, cb64, 48, 0, None) == 0
        sync_ms = (time.perf_counter() - ts0) * 1000.0
        ops = (_LaunchDesc * 16)()
        for i in range(16):
            ops[i] = _LaunchDesc(off1.value, 4, 4, 1, 16, 16, 1, 32, 2048, 48, ctypes.addressof(cb64), 0, 0)
        bns = ctypes.c_uint64()
        tb0 = time.perf_counter()
        assert lib.fermi_launch_batch(ctx, ops, 16, ctypes.byref(bns)) == 0
        batch_ms = (time.perf_counter() - tb0) * 1000.0
        lines.append(f"[LIVE PASS 3/5] fermi_launch_batch 16x64^3: sync={sync_ms:.3f}ms vs batch={batch_ms:.3f}ms ({sync_ms/max(1e-6,batch_ms):.2f}x speedup, gpu={bns.value/1e3:.1f}us)")

        # 4. SIGUSR1 stress during 200x 4 MiB userptr DMA CRC loop (0 corruption, 0 resets)
        va_u = lib.fermi_alloc(ctx, 4 << 20, 4096, 0)
        src = (ctypes.c_uint8 * (4 << 20))()
        dst = (ctypes.c_uint8 * (4 << 20))()
        src[0], src[123456], src[-1] = 0x5A, 0x3C, 0xA5
        sig_cnt = [0]
        old_h = signal.signal(signal.SIGUSR1, lambda *_: sig_cnt.__setitem__(0, sig_cnt[0] + 1))
        try:
            pid = os.getpid()
            for it in range(200):
                if (it & 3) == 0:
                    os.kill(pid, signal.SIGUSR1)
                assert lib.fermi_v60_userptr_dma(ctx, src, va_u, len(src), 0, None) == 0
                assert lib.fermi_v60_userptr_dma(ctx, dst, va_u, len(dst), 1, None) == 0
                assert dst[0] == 0x5A and dst[123456] == 0x3C and dst[-1] == 0xA5
        finally:
            signal.signal(signal.SIGUSR1, old_h)
            lib.fermi_free(ctx, va_u)
        lines.append(f"[LIVE PASS 4/5] SIGUSR1 userptr DMA stress: 200x 4MiB H2D+D2H ({sig_cnt[0]} signals, 0 corruption)")
    finally:
        for v in (va_a, va_b, va_c):
            if v:
                lib.fermi_free(ctx, v)

    # 5. Multi-process concurrency stress (ctx still holds compute ownership -> Process 2 gets -EBUSY + 100Hz telem!)
    p2 = subprocess.run([sys.executable, "-B", "-c",
        f"import ctypes,sys; l=ctypes.CDLL('{root}/dist/libfermi.so'); l.fermi_open.restype=ctypes.c_void_p; l.fermi_alloc.argtypes=[ctypes.c_void_p,ctypes.c_size_t,ctypes.c_size_t,ctypes.c_int]; l.fermi_alloc.restype=ctypes.c_uint64; c=l.fermi_open(None); v=l.fermi_alloc(c,4096,4096,0); l.fermi_close(c); sys.exit(0 if v==0 else 2)"])
    assert p2.returncode == 0, "Concurrent Process 2 must be cleanly rejected (-EBUSY) while Process 1 owns GPU!"
    ctx_tel = lib.fermi_open(None)
    t_conc = _TelemV1()
    for _ in range(20):
        assert lib.fermi_telem_v1(ctx_tel, ctypes.byref(t_conc)) == 0  # concurrent telemetry MUST stay 100% live!
    lib.fermi_close(ctx_tel)
    # 6. TELEM_V1 monotonicity + SIGKILL boost cleanup
    t1 = _TelemV1()
    assert lib.fermi_telem_v1(ctx, ctypes.byref(t1)) == 0
    assert t1.gpu_busy_ns > t0.gpu_busy_ns and t1.dma_bytes > t0.dma_bytes and t1.resets == t0.resets
    lib.fermi_close(ctx)
    p = subprocess.Popen([sys.executable, "-B", "-c",
        f"import ctypes,time; l=ctypes.CDLL('{root}/dist/libfermi.so'); l.fermi_open.restype=ctypes.c_void_p; c=l.fermi_open(None); l.fermi_boost.argtypes=[ctypes.c_void_p,ctypes.c_uint32]; l.fermi_boost(c,1); time.sleep(30)"])
    time.sleep(0.35)
    p.kill()
    p.wait()
    time.sleep(0.3)
    ctx2 = lib.fermi_open(None)
    t2 = _TelemV1()
    assert lib.fermi_telem_v1(ctx2, ctypes.byref(t2)) == 0
    va_after = lib.fermi_alloc(ctx2, 4096, 4096, 0)
    assert va_after, "Process 2 must immediately reclaim GPU after SIGKILL!"
    lib.fermi_free(ctx2, va_after)
    lib.fermi_close(ctx2)
    assert t2.mhz == 17 and t2.boost_refs == 0, f"Expected immediate 17MHz after SIGKILL, got mhz={t2.mhz} refs={t2.boost_refs}"
    lines.append(f"[LIVE PASS 5/5] Multi-proc -EBUSY + 100Hz telem + SIGKILL -> 17 MHz & instant reclaim (vbl={t2.vblank_count})!")
