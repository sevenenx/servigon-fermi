# Ring-0 Locked PRAMIN (`0x001700` Race Cure) & `v5.1` Engineering Post-Mortems

> Every severe bug encountered during `v5.0` field use and `v5.1` development is documented here with exact register addresses, root causes, permanent fixes, and structural invariants so it can never recur.

---

## 1. Critical Post-Mortem: Ring-0 KMS ↔ Ring-3 `0x001700` PRAMIN Window Race

### Symptom
During intensive daemon hot-restart loops while dual `1920×1200@60 Hz` DisplayPort monitors were repainting desktop windows under GNOME Wayland:
1. First, `fermi-daemon` logged `FAULT eng=0 inst=0x100 va=0x20040000` (Channel-0 page fault during BAR1/PRAMIN page-table setup).
2. Under repeated daemon restarts + standalone `O_RDWR` MMIO diagnostics, the host suffered an instant hard freeze with zero `journalctl` / `dmesg` flush.

### Forensic Root Cause (100 % Proven)
NVIDIA Fermi shares a **single stateful hardware window register** (`NV_PBUS_BAR0_WIN = 0x001700`) controlling where the `1 MiB` `PRAMIN` aperture (`0x700000..0x7FFFFF`) points in physical VRAM:
- **Ring-0 (`kmod/fermi_bridge_vram.asm`, `fermi_pramin_write_span`):** Streamed dual `1920×1200@60 Hz` display dirty spans (`0x20000000+` display VRAM) through `PRAMIN` while holding `FDEV_DISP_LOCK`, caching the last `0x001700` value in RAM (`cmp eax, [rsi]; je .same_win`) to skip redundant BAR0 writes.
- **Ring-3 (`src/fermi_pramin.inc`, `pramin_select_vram` / `pramin_wr32`):** Wrote `0x001700 = 0x10..0x12` (`FD_VRAM_INST`, `FD_VRAM_PD`, `FD_VRAM_SPT`) directly via `mmap(resource0)` **without holding `FDEV_DISP_LOCK`**.
- **The Fatal Interleaving:**
  1. Ring-0 KMS wrote `0x001700 = 0x2000` (display framebuffer) and cached `0x2000` in `[rsi]`.
  2. Ring-3 `fermi-daemon` concurrently overwrote `0x001700 = 0x10` (Channel-0 page directory / page tables).
  3. On the very next scanout span, Ring-0 KMS checked `[rsi] == 0x2000`, saw a cache hit, skipped reprogramming `0x001700`, and streamed desktop ARGB pixels straight into `FD_VRAM_INST` / `FD_VRAM_PD` / `FD_VRAM_SPT`.
  4. Arbitrary pixel values landed on 64-bit Fermi PTEs (`PRESENT=1` + `TARGET=SYS_SNOOP`), causing GF108M to emit rogue PCIe DMA writes to arbitrary host RAM → immediate PCIe/memory controller lockup.

### Permanent Hardware Fix in `v5.1` (`kmod/fermi_bridge_pramin.asm`)
All Ring-0 PRAMIN callers (`fermi_pramin_write_span`, cursor upload, display clear) **already hold `FDEV_DISP_LOCK`**. `v5.1` turns Ring-0 into the sole owner of `0x001700`:

1. **New Ring-0 Ioctl (`FERMI_IOC_PRAMIN_OP = 0xC0184608`):**
   - Defined in `kmod/fermi_bridge_abi.h`, `kmod/kmod_abi.inc`, `kmod/fermi_bridge_defs.inc`, and implemented in pure FASM2 in **`kmod/fermi_bridge_pramin.asm`** (`22nd` Ring-0 module).
   - Accepts a 24-byte `struct fermi_pramin_op { u64 vram_addr; u64 val; u32 op; u32 count; }`:
     - `OP=0` (`RD32`), `OP=1` (`WR32`), `OP=2` (`WR64`), `OP=3` (`ZERO4K`).
   - Acquires **`FDEV_DISP_LOCK` (`mutex_lock`)**, verifies strict **display-VRAM isolation (`vram_addr < 0x20000000`, `4 KiB`-aligned bounds for `ZERO4K` → `-EACCES` otherwise)**, programs `0x001700` + PCIe posting readback (`mov eax, [bar0 + 0x1700]`), updates `FDEV_PRAMIN_WIN`, executes the `PRAMIN` op, and releases `FDEV_DISP_LOCK`.
2. **Ring-0 Cache Ordering Hardening (`kmod/fermi_bridge_vram.asm`):**
   - Added PCIe posting readback immediately after every Ring-0 `0x001700` update so window switches are strictly ordered before `PRAMIN` writes.
3. **Capability Bit & Early Ring-3 Probe (`src/fermi_daemon_init.inc`, `src/fermi_pramin.inc`, `src/fermi_pramin_bulk.inc`):**
   - `FERMI_IOC_INFO` sets capability bit 3 (`FERMI_BRIDGE_CAP_PRAMIN_LOCK = 0x08`).
   - `fd_bridge_probe_early()` opens `/dev/fermi0` **before** `fd_map_240m()` and stores the FD in `HAL_PRAMIN_FD`.
   - `pramin_rd32`, `pramin_wr32`, `pramin_wr64`, and `pramin_zero_4k` automatically dispatch through `FERMI_IOC_PRAMIN_OP` whenever `HAL_PRAMIN_FD >= 0` — achieving **ZERO direct Ring-3 `0x001700` writes** when `fermi_bridge.ko v5.1+` is loaded (while keeping mock-MMIO offline tests working transparently when `/dev/fermi0` is absent).

---

## 2. Field Bugs Fixed From `v5.0` Production Use (`BUG-1`, `BUG-2`, `BUG-3`)

| Bug ID | Root Cause in `v5.0` | Permanent Fix in `v5.1` |
|---|---|---|
| **BUG-1 (High): Permanent `-ETIMEDOUT` Channel Lockup** | After a mid-draw client crash or `17 MHz DEEP_IDLE` edge race, `fd_wait_fence` returned `-110` without resetting Channel 0 or resyncing `fd_msi_seen` / `0x088068`, leaving every subsequent GPU request permanently timed out. | Implemented `src/fermi_daemon_heal.inc` (`fd_recover_channel`): logs `PGRAPH_STATUS`, `PFIFO_INTR`, `IB_GET/PUT`, `PTIMER`, drains/resets Channel 0 (`PFIFO+PGRAPH 0x1100` clean bind), resyncs `fd_msi_seen` from `FERMI_IOC_INFO`, re-arms GF108M MSI edge latch (`0x088068 = 0xFF`), and increments `fd_reset_cnt`. Verified **`8.4 ms`** automatic live recovery (`< 200 ms` target). |
| **BUG-2 (High): `ExecStop` Ran Full Benchmarks Before Shutdown** | `fermi-client --shutdown` uploaded 3 SASS kernels and executed `SGEMM`/`DGEMM` before checking `cli_shutdn`, taking `~1 s` when healthy or failing with `code=21` after `5 s` when a channel was stuck. | `fermi-client --shutdown` now sends `FIPC_OP_SHUTDN` immediately with `0` GPU launches; `fermi-daemon` also handles `SIGTERM`/`SIGINT` natively via `signalfd4` inside `fd_poll_loop`, parking the GPU cleanly at `17 MHz DEEP_IDLE` in **`<= 5.0 ms`**. |
| **BUG-3 (Medium): Stale `(deleted)` Daemon After Rebuild** | Rebuilding `dist/fermi-daemon` left the older binary executing in memory (`/proc/<pid>/exe -> ... (deleted)`), causing subtle IPC/ABI drift. | `FIPC_OP_INFO` now reports daemon PID, ABI version (`0x0510`), and `reset_cnt`; `fermi-smi` reads `/proc/<pid>/exe` and displays an explicit `(deleted)` mismatch warning; added `make reload-daemon`. |

---

## 3. Additional `v5.1` Engineering Traps Caught & Fixed Before Release

1. **Static Call-Graph Cycle in Watchdog Recovery:**
   - Initial implementation had `fd_wait_fence -> fd_recover_channel -> fd_setup_chan0 -> fd_wait_fence` — an unbounded recursion risk if recovery itself timed out.
   - **Fix:** Split `fd_wait_fence_raw` and `fd_submit_raw_buf_norec` so recovery runs on a strictly acyclic call graph (**`0` cycles**, `max stack <= 4096 B`).
2. **MSI Spin-Wait Over-Tuning Regression:**
   - Setting spin thresholds too aggressively (`8192/4096/32768`) increased live wakeup latency under desktop load; tuning to `3072/1024/2048` restored crisp **`68 µs`** desktop wakeups (`2.66×` faster than `v5.0`'s `181 µs` under active dual-DP Wayland).
3. **Aggressive Fallback Retries Aggravating Contention:**
   - Raising fallback readback retries to `65536` amplified BAR0 traffic during recovery; reverted to polite `16384`/`256` bounds once Ring-0 `FERMI_IOC_PRAMIN_OP` eliminated the underlying race.
