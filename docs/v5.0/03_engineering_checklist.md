# Engineering Checklist — What to Think About for Pure-Assembly GPU Drivers

> **Purpose:** Actionable Day-1 checklist distilled from `v4.2` and `v5.0` so future upgrades (or a brand-new GPU driver on another architecture) avoid every single trap we hit.

---

## 1. Safety Net BEFORE Your First Ring-0 `insmod` or Reboot

- [ ] **Install a Visible 1-Second GRUB Failsafe Menu First:**
  Always configure `GRUB_TIMEOUT_STYLE=menu`, `GRUB_TIMEOUT=1`, `GRUB_RECORDFAIL_TIMEOUT=3`, and top-level recovery entries (`fermi.noboot` without `quiet splash` so kernel console text is visible, plus `fermi.noevo` for compute-only mode) via [`tools/install_grub_failsafe.sh`](../../tools/install_grub_failsafe.sh). Never rely on SSH rescue alone.
- [ ] **Enable a Persistent `sync`-Flushed Boot & Crash Logbook:**
  Use [`tools/fermi_logbook.sh`](../../tools/fermi_logbook.sh) (`/var/log/fermi-logbook.log`) so every cold-boot phase (`uio-bind` → `devinit` → `insmod` → `DRM/EDID/dmesg`) is flushed to SSD with `sync`, and any previous-boot kernel `Oops`/`GPF`/`Call Trace` is automatically harvested from `journalctl -b -1 -k` even when recovering via Failsafe mode.
- [ ] **Never Unload an Active Display Bridge Live:**
  Never run `rmmod fermi_bridge` while a Wayland/X11 compositor actively holds DRM master on connected DisplayPort monitors — install the updated `.ko` and perform a clean reboot.
- [ ] **Enforce Hardware Bans in Code, Binary, and OS Permissions:**
  Keep `BAR3` (`0x001714` / `resource3_wc`) banned in source scans, compiled `.ko` `nm`/`strings` checks, and `0600 root:root` permissions, and never touch integrated-GPU outputs (`SOR0`/`DAC0/1`).

---

## 2. Pure-Assembly Linux Kernel Module (`kmod/`) Rules

- [ ] **Verify Every Kernel Function Call Against Real Kbuild `gcc -S` Output:**
  Linux kernel internal symbols (`__kvmalloc_node_noprof`, `request_threaded_irq`, `__vma_start_write`, `hrtimer_setup`, `drm_universal_plane_init`) change argument counts and inline wrappers between `6.x` and `7.x`! Never assume a prototype from memory — compile a 5-line C probe through Kbuild `make probe.s` and inspect exact argument registers (`rdi, rsi, rdx, rcx, r8, r9`, stack args).
- [ ] **Verify Every Kernel Struct Field BOTH for Offset AND Width (`sizeof`):**
  Auto-extract offsets via Kbuild (`gen_kmod_offsets.py`) AND cross-check `sizeof(((struct *)0)->field)` against every `[reg + OFF_*]` operand width (`byte` / `word` / `dword` / `qword`) — especially `u16` structs like `struct drm_display_mode` and `u64` fields like `vm_pgoff`.
- [ ] **Guard Callee-Saved Stack Slots Statically:**
  Every function using `push rbx..r15` (`N * 8` bytes at `[rbp - 8 .. rbp - 8*N]`) MUST place all local buffers strictly below `[rbp - 8*N]` and never below `[rbp - (8*N + sub_rsp)]` (`-mno-red-zone` in Ring-0!). Run `check_fasm2_ring0_abi()` in CI on every build.
- [ ] **NEVER Use `rb` Inside `.data` or `.rodata`:**
  Always pad initialized kernel structs with explicit zeros (`db pad dup 0`) so FASM2 emits `SHT_PROGBITS` rather than `SHT_NOBITS`, and assert **`0` `R_X86_64_NONE`** in `readelf -rW dist/fermi_bridge.ko`.
- [ ] **Respect `objtool`, IBT, and Retpoline From Line 1:**
  Every Ring-0 function starts with `endbr64; push rbp; mov rbp, rsp`, exits via `jmp PLT.__x86_return_thunk`, routes indirect calls through `__x86_indirect_thunk_*`, pads `.text` with `0xCC`, and emits `.note.GNU-stack` non-exec.
- [ ] **Test Both Small (`< 4 KiB` Metadata) AND Large (`>= 32 MiB`) Allocations:**
  Large allocations bypass `kmalloc` slab fast-paths into `vmalloc` (masking slab-bucket ABI bugs); always test both tiny framebuffers (`1–2 MiB`) and huge buffers (`32–320 MiB`).

---

## 3. GPU Hardware, Memory Ordering & Performance Rules

- [ ] **Never Share a Windowed Aperture Across Rings:**
  Do not share `PRAMIN` (`0x001700`) between Ring-0 60 FPS display scanout and Ring-3 runtime page-table updates. Map runtime page tables via `BAR1` WC, and wrap cold-boot `PRAMIN` writes in window-verify + retry loops.
- [ ] **Enforce Cross-BAR PCIe Ordering Before MMU TLB Flushes:**
  `sfence` does NOT order posted `BAR1` WC writes against `BAR0` MMIO writes. Always perform a **non-posted `BAR1` read-back (`lfence`) + `NV_PBFB_FLUSH`** before triggering `fermi_mmu_tlb_flush`.
- [ ] **Drain Pipelines Before Any Clock or Voltage Change:**
  Always serialize active `0x9197`/`0x90C0`/`0x9039` pushbuffers (`fd_drain_sync`) before changing PLL frequencies or `VID`, and guard `XBAR` clock floor (`>= 270 MHz`) whenever physical displays are scanning out.
- [ ] **Avoid Mid-Frame Engine Switches (`0x9197 ↔ 0x90C0`):**
  Running a compute kernel to swizzle pixels between 3D frames stalls `PGRAPH`. Prefer `0x9039` DMA + CPU SIMD (`SSSE3` `pshufb`) or stay on one engine per frame.
- [ ] **Verify Alignment on 128-Bit GPU Vector Kernels:**
  Whenever using `LD.E.128`/`ST.E.128` in `sm_21` kernels, guarantee base address and plane-offset alignment (e.g., 512-byte UV plane alignment for NV12 video).

---

## 4. Code Hygiene & Release Discipline

- [ ] **Keep Every File `<= 200` Lines (`make line-check`):**
  Split large assembly modules cleanly with modular `_p2.inc`/`_p3.inc` includes — makes audits, diffs, and bug isolation dramatically faster.
- [ ] **Keep Ring-3 Stack Frames `< 1 KiB` (Hot Context Buffers + `.rodata` Constants):**
  Never allocate multi-kilobyte pushbuffers, shader tables, or dummy textures on the call stack (host worker threads may have tiny `64–128 KiB` stacks). Embed hot reusable buffers inside heap-allocated context structs (`fermi_ctx`), allocate cold compiler/executor scratch via `calloc`/`free`, and place immutable fallback textures in `.rodata`.
- [ ] **Link Pure-Assembly `.so` Libraries With `-nostartfiles`:**
  Avoid pulling GCC's `st_size = 0` CRT stubs (`register_tm_clones`, `frame_dummy`, etc.) into pure-assembly shared libraries — keeping ELF symbol tables, unwind metadata, and binary sizes completely clean.
- [ ] **Handle `--help` / `-h` Before Any Hardware, VBIOS, or Socket Access:**
  Every CLI tool (`fermi-display`, `fermi-smi`, `fermi-viewer`, etc.) must validate CLI flags and exit cleanly on `--help`/`-h` with zero device or daemon I/O.
- [ ] **Keep `0 RWX`, `0 AVX2` (Ivy Bridge), and `2×` Deterministic Builds:**
  Verify `readelf -lW` shows `0` `RWE` segments, `objdump` shows `0` AVX2 instructions, and clean rebuilds match deterministically.
- [ ] **Double-Check SysV AMD64 Variadic Register Assignments:**
  Integer args 1..6 live in `rdi, rsi, rdx, rcx, r8, r9` (stack starts at arg 7!), and `al` must hold the XMM register count on every `printf`/`snprintf` call.
- [ ] **Verify Drop-In Compatibility With Unmodified C Harnesses:**
  Keep `csrc/` untouched as unmodified external-caller tests proving standard Linux apps link and run without a single driver header.
