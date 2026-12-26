# Real Mistakes, Surprises & Post-Mortems (`v4.2` → `v5.0`)

> **Why this file exists:** Every bug below happened for real during the `v5.0` 100 % Pure FASM2 rewrite on live NVIDIA GF108M silicon and Linux `7.0.0-56-generic`. None of them were obvious upfront — documenting the exact symptom, root cause, fix, and permanent regression guard ensures none of these bug classes ever return.

---

## Post-Mortem 1 — Ring-0 60 FPS Display `PRAMIN` (`0x1700`) vs Ring-3 Page-Table Race
- **Symptom:** After enabling dual `1920×1200@60 Hz` DisplayPort scanout alongside 3D apps, `fermi-daemon` hung mid-frame or failed `FERMI_IOC_WAIT_IRQ` (`PFIFO_INTR` stall).
- **What we missed:** Both Ring-0 (`fermi_evo_upload_fb` painting cursor/window updates at 60 Hz) and Ring-3 (`fermi-daemon` writing GPU page-table entries) shared the single hardware **`NV_PBUS_BAR0_WIN` (`0x001700`)** `PRAMIN` aperture register with no cross-ring lock! When Ring-0 moved `0x1700` mid-write, Ring-3's PTE updates landed in the wrong 64 KiB VRAM window.
- **Fix:**
  1. **Zero runtime `PRAMIN` in Ring-3:** Moved all runtime `SPT` page-table updates (`fd_map_gtt_pages`, `fd_unmap_gtt_pages`, `fd_map_user_va`) to a dedicated **`BAR1` Write-Combining** mapping (`FD_BAR1_GTT_SPT` at VRAM `0x1F800000`, `2 MiB` window) — completely eliminating `0x1700` contention during runtime!
  2. **Race-safe boot `PRAMIN`:** Hardened cold-boot `pramin_w32` / `pramin_w64` / `pramin_zero_4k` ([`src/fermi_pramin.inc`](../../src/fermi_pramin.inc)) with a post-write `0x1700` window + read-back check and bounded `256`-retry `pause` backoff covering a full `> 15 ms` display repaint.

---

## Post-Mortem 2 — Live PLL / VCore Clock-Switch vs Async 3D Ring Hang
- **Symptom:** After adding the 8-slot async 3D pushbuffer ring (`FIPC_OP_PUSH_RAW_ASYNC`), switching GPU clocks (`17 ↔ 540 ↔ 1575 MHz`) mid-workload hung `PFIFO`/`PGRAPH`.
- **What we missed:** Switching `GPCPLL`/`XBARPLL`/`VID` while `0x9197` 3D pushbuffers are actively executing glitches internal GPU clocks. Separately, startup `clk_restore_safe` skipped resetting `VID` and OneSrc dividers whenever `clk_saved_vid` wasn't already inside `[17..26]`.
- **Fix:** Call `fd_drain_sync` before **every** clock or voltage transition ([`src/fermi_daemon_ring.inc`](../../src/fermi_daemon_ring.inc)) and unconditionally initialize `VID` (`GF108_VID_BALANCED = 23` / `0.9125 V`) + `clk_clear_onesrc_divs` on daemon startup ([`src/fermi_clk.inc`](../../src/fermi_clk.inc)).

---

## Post-Mortem 3 — PCIe 2.0 `BAR1` WC Posted-Write Ordering vs `BAR0` MMU TLB Flush
- **Symptom:** Under `640 MiB` unified VRAM+GTT compute (`5 × 64 MiB` GTT buffers = `128 KiB` of PTE writes per buffer through `BAR1` WC), compute launch intermittently faulted with `PFIFO_INTR = 0x50000000` (bit 28 = `GF100_FIFO_INTR_MMU_FAULT`).
- **What we missed:** CPU `sfence` only flushes Write-Combining fill buffers onto the PCIe bus as **posted Memory Writes** targeting **BAR1**. Under PCIe 2.0 ordering rules, posted writes to **BAR1** are **not** ordered relative to MMIO writes to a different BAR (**BAR0** `0x100CBC` `fermi_mmu_tlb_flush`)! The GPU flushed its TLB and started fetching pages before trailing BAR1 PTE writes reached DDR3.
- **Fix ([`src/fermi_daemon_gtt.inc`](../../src/fermi_daemon_gtt.inc)):** Execute a **non-posted BAR1 read-back** (`mov rax, qword [rbx]` + `lfence` — enforces strict PCIe §2.4.1 posted-before-read ordering) followed by **`NV_PBFB_FLUSH` (`0x070000 = 1` + read-back)** before issuing `fermi_mmu_tlb_flush`.

---

## Post-Mortem 4 — 512-Byte Alignment Trap on 128-Bit Fused `sm_21` Video Kernels
- **Symptom:** Upgrading `deinterlace_sm21.asm` to 16-pixel (`LD.E.128`/`ST.E.128`) tiles with fused NV12 UV copy produced green chroma corruption on certain frame heights.
- **What we missed:** 128-bit GPU vector loads/stores require aligned base addresses; odd/unaligned NV12 UV plane offsets broke 16-byte alignment when UV copy was fused into the luma kernel.
- **Fix:** Enforce **512-byte alignment** on NV12 UV plane GPU VAs and fuse UV copy under explicit mode control in [`src/deinterlace_sm21.asm`](../../src/deinterlace_sm21.asm) + `32×4` coalesced tiles in [`src/nv12_to_xrgb8888_sm21.asm`](../../src/nv12_to_xrgb8888_sm21.asm) → `788–811 FPS` 1080p at `147.51 dB` PSNR.

---

## Post-Mortem 5 — SysV AMD64 Variadic Register Count Trap (`fermi-smi --json`)
- **Symptom:** `fermi-smi --json` shifted every JSON number after `"clients"` by one slot, printing a raw stack address (`140720938686704`) as `vram_used_bytes`.
- **What we missed:** In hand-written [`src/libs/fermi_smi_s2.inc`](../../src/libs/fermi_smi_s2.inc), `printf` received 5 integer arguments in registers (`rdi..r8`) and pushed the 6th integer argument onto the stack — forgetting **`r9`** is the 6th integer argument in SysV AMD64!
- **Lesson:** Always assert exact parsed JSON/formatted values in integration tests (`test_r2_pcie_dma_live.py` caught this immediately).

---

## Post-Mortem 6 — FASM2 `SHT_NOBITS` + `ld -r` Silent Relocation Wipe (`R_X86_64_NONE`)
- **Symptom:** On the very first cold-boot of the 100 % Pure FASM2 Ring-0 `fermi_bridge.ko`, Linux logged `BUG: kernel NULL pointer dereference ... RIP: strcmp+0x10 ← driver_find ← __pci_register_driver ← init_module+0x1e` (system stayed usable on Intel `i915`).
- **What we missed:** Our struct padding macros `sfield`/`send` in [`kmod/kmod_abi.inc`](../../kmod/kmod_abi.inc) used **`rb` (uninitialized reservation)**. In FASM2 `format ELF64`, a `.data` or `.rodata` section whose contents are solely zero-value pointer relocations (`dq sym`) plus `rb` gets marked **`SHT_NOBITS`**! When GNU `ld -r` links a `SHT_NOBITS` section carrying `.rela.*`, `ld` silently turns every relocation into **`R_X86_64_NONE`**, zeroing all 5 pointers in `fermi_pci_drv` and all 7 pointers in `fermi_fops` to `NULL`!
- **Permanent 3-Layer Fix:**
  1. Replaced every `rb` in initialized sections (`.data`, `.rodata`) with explicit initialized zeros (`db pad dup 0`) in [`kmod/kmod_abi.inc`](../../kmod/kmod_abi.inc), [`kmod/fermi_bridge_irq.asm`](../../kmod/fermi_bridge_irq.asm), and [`kmod/fermi_bridge_main.asm`](../../kmod/fermi_bridge_main.asm).
  2. Added a fail-closed guard in [`tools/fasm2_elf_obj.py`](../../tools/fasm2_elf_obj.py) aborting compilation if any `SHT_NOBITS` section carries relocations.
  3. Added `assert "R_X86_64_NONE" not in readelf -rW dist/fermi_bridge.ko` in [`tests/test_r1_kmod_build.py`](../../tests/test_r1_kmod_build.py).

---

## Post-Mortem 7 — Ring-0 `[rbp - 40]` Callee-Saved `r15` Clobber by `EDID[120..127]` (Boot-Logo Freeze!)
- **Symptom:** After fixing Post-Mortem 6, `fermi_bridge v5.0` initialized cleanly on cold boot (`KMS=1, EVO=1, MSI=1 irq=32`), yet the machine froze on the boot logo when GNOME started! `journalctl -b -1 -k` showed `gnome-shell`'s `KMS thread` dying with:
  `Oops: general protection fault, non-canonical address 0x990120200a303434` (`R15=RSI=0x990120200a303434`) in `drm_mode_prune_invalid ← drm_helper_probe_single_connector_modes`.
- **Forensic Decode:** `0x990120200a303434` in little-endian ASCII is `34 34 30 0a 20 20 01 99` = **`"440\n  \x01\x99"`** = **`EDID[120..127]`** (the last 8 bytes of the connected Samsung `S24E650` monitor serial + checksum!).
- **What we missed:** In [`kmod/fermi_bridge_aux.asm`](../../kmod/fermi_bridge_aux.asm) (`fermi_dp_aux_xfer`), 5 callee-saved pushes (`rbx, r12, r13, r14, r15`) occupied **`[rbp - 8 .. rbp - 40]`**, but the 16-byte local AUX buffer `x[4]` was placed at **`[rbp - 48 .. rbp - 33]`** — **overlapping saved `r15` at `[rbp - 40 .. rbp - 33]`!** Reading the final 16-byte EDID block overwrote saved `r15` with `EDID[120..127]`, which `pop r15` returned straight into Linux DRM's `&connector->modes` pointer!
- **Fix & Permanent Guard:** Enlarged frame to `sub rsp, 56` (`96 B`), moved `x[4]` to `[rbp - 56 .. rbp - 41]`, clamped `len <= 16`, and added automated **`check_fasm2_ring0_abi()`** to [`tests/test_r1_kmod_build.py`](../../tests/test_r1_kmod_build.py) verifying every `[rbp - N]` access across all 21 Ring-0 modules (`0` overlaps, `0` stack underflows).

---

## Post-Mortem 8 — Linux `struct drm_display_mode` `u16` Timing Over-Read (Caught Proactively!)
- **Discovery:** Before rebooting after Post-Mortem 7, we wrote an automated Kbuild `sizeof(((struct *)0)->field)` field-width verifier checking all **188** kernel `OFF_*` accesses and **327** internal struct accesses across `kmod/*.{asm,inc}`.
- **What it caught ([`kmod/fermi_bridge_kms.asm`](../../kmod/fermi_bridge_kms.asm)):** All 10 timing fields in Linux `struct drm_display_mode` (`crtc_hdisplay`, `crtc_vdisplay`, `crtc_htotal`, `crtc_vtotal`, `crtc_hsync_start`, `crtc_hsync_end`, `crtc_hblank_end`, `crtc_vsync_start`, `crtc_vsync_end`, `crtc_vblank_end`) are **`u16` (2 bytes)**, NOT `u32`! `fermi_crtc_enable` had loaded all 10 using 32-bit `mov` instead of **`movzx ..., word [...]`**, concatenating adjacent 16-bit timing fields into corrupt 32-bit numbers (`0x07800780`) that would have broken EVO modeset right after EDID succeeded!
- **Fix & Permanent Guard:** Switched all 10 loads to `movzx ..., word [...]`, widened `blankus` multiply to 64-bit, guarded 64-bit `OFF_VMA_PGOFF` upper bits in [`kmod/fermi_bridge_dmabuf.asm`](../../kmod/fermi_bridge_dmabuf.asm), guarded `ratio >= 100000` underflow in [`kmod/fermi_bridge_sor_p2.inc`](../../kmod/fermi_bridge_sor_p2.inc), and added a permanent `u16` `OFF_DM_*` check to [`tests/test_r1_kmod_build.py`](../../tests/test_r1_kmod_build.py).

---

## Post-Mortem 9 — Linux `7.0` 5-Argument `__kvmalloc_node_noprof` ABI Shift (`CR2=0xe20`)
- **Symptom:** After 100 % Pure FASM2 Ring-0 booted cleanly with dual `1920×1200` DP monitors and passed `R2` (`32 MiB` DMA at `2,050 MB/s`), `R4` (`vkcube_wsi`, allocating a `1.2 MiB` = `300`-page = `2,400 B` pointer table) faulted with `BUG: kernel NULL pointer dereference, address: 0000000000000e20` inside `__kvmalloc_node_noprof+0xe0`!
- **What we missed:** Linux `7.0` expanded `__kvmalloc_node_noprof` from 3 args `(size, flags, node)` to **5 args `(size, bucket=NULL, align=1, flags, node=-1)`** for slab-bucket hardening! Passing `GFP_KERNEL | __GFP_ZERO` (`0xDC0`) in `rsi` caused the `kmalloc` slab fast-path (`< 4 KiB` allocations) to dereference `bucket[0x60]` = `0xDC0 + 0x60 = 0xE20` — while `R2`'s `64 KiB` pointer array skipped the slab path straight into `vmalloc` and hid the bug!
- **Fix & Full Call-ABI Audit:** Updated both calls in [`kmod/fermi_bridge_dma.asm`](../../kmod/fermi_bridge_dma.asm) to `(rdi=size, esi=0, edx=1, ecx=GFP_KERNEL|__GFP_ZERO, r8d=-1)` and compiled an automated Kbuild `gcc -S` verification of **all 33 complex kernel calls** against live Linux `7.0.0-56` headers — confirming **33/33 exact register-level parity**.

---

## Post-Mortem 10 — Bundling `fasm2` for Root Auto-Rebuild Hooks
- **Symptom:** Installing only the `fasm2` wrapper script into `/usr/local/libexec/fasm2` failed during kernel postinst rebuild because `fasm2` resolves `fasmg.x64` and `include/` relative to its own directory.
- **Fix ([`tools/install_hw_helper.sh`](../../tools/install_hw_helper.sh)):** Copy the full `fasm2-dist/` directory (`root:root`) into `/usr/local/libexec/fasm2-dist` and symlink `/usr/local/libexec/fasm2 -> fasm2-dist/fasm2`.

---

## Post-Mortem 11 — Oversized Ring-3 Stack Frames (`21.2 KiB` SPIR-V, `14.4 KiB` 3D Pushbuffers, `11.4 KiB` `vk_exec_cb`, `4 KiB` Dummy Textures)
- **Symptom:** Static call-graph stack-depth auditing across all compiled Ring-3 `.so` libraries revealed six oversized stack allocations in `libfermi.so` (`fsc_compile_spirv_gfx` `21,208 B`, `fsc_compile_spirv` `16,400 B`, `fermi_3d_render` `14,456 B`, `fermi_3d_render_custom` `14,440 B`, `fermi_adv_render` `14,440 B`, `vk_compile_spirv_to_sm21` `8,424 B`), an `11,400 B` frame in `vk_exec_cb` (`libvulkan_fermi.so`), and three `4,096 B` stack buffers (`wh[4096]`) for dummy white textures in `libvulkan_fermi.so`, `libGL.so.1`, and `libEGL.so.1`. Multi-threaded host apps with tight worker-thread stacks (`64–128 KiB`, e.g. browser/DXVK/Wayland threads) risk stack overflow when calling into large frames.
- **Fixes (Zero Hot-Path Overhead):**
  1. **Reusable Context Pushbuffer (`libfermi.so`):** Moved the `14,400 B` `pb[3600]` scratch array into `struct fermi_ctx` (`OFF_FC_PB = 0x10020`, `SZ_FCTX = 0x13860`) in [`src/libs/core/fermi_core_defs.inc`](../../src/libs/core/fermi_core_defs.inc) + `libfermi_3d*.{asm,inc}` — allocated once in `fermi_open` (zero per-frame `malloc`/`free`), dropping all three 3D render stack frames from `14,440–14,456 B` down to **`40–56 B`**.
  2. **Heap Scratch for Cold Compiler & Vulkan Executor Paths:** Migrated `fsc_compile_spirv_gfx` (`21,208 B → 8 B`), `vk_compile_spirv_to_sm21` (`8,424 B → 56 B`), `fsc_compile_spirv` (`16,400 B → 24 B`), and `vk_exec_cb` (`11,400 B → 520 B`, placing `EC_HEAP` strictly at `0x0200` after the `192 B` `EC_PCONST` slot `0x0140..0x01FF` so push-constants never alias the heap pointer) to `calloc`/`free`.
  3. **`.rodata` Static Fallback Textures:** Replaced all three `4,096 B` stack `wh[4096]` arrays with read-only `db 4096 dup 0xFF` constants in [`src/libs/vk/vk_fermi_game.asm`](../../src/libs/vk/vk_fermi_game.asm), [`src/libs/egl/libegl_fermi.asm`](../../src/libs/egl/libegl_fermi.asm), and [`src/libs/gl/libglx_fermi.asm`](../../src/libs/gl/libglx_fermi.asm).
- **Result:** Max single stack frame in `libfermi.so` dropped **`21,208 B → 568 B`** (`-97.3 %`); worst-case call-chain stack depth dropped to **`904 B`** in `libvulkan_fermi.so` (`-94.3 %`), **`456 B`** in `libGL.so.1` (`-89.7 %`), and **`216 B`** in `libEGL.so.1` (`-94.8 %`), with zero performance regressions across `K3`–`K6`, `G4`, `R4`, and `R6`.

---

## Post-Mortem 12 — Unwanted GCC CRT Stubs (`st_size = 0`) Polluting Pure FASM2 `.so` Symbol Tables
- **Symptom:** Even though [`tools/fasm2_elf_obj.py`](../../tools/fasm2_elf_obj.py) emitted exact `STT_FUNC` + `st_size` on every hand-written FASM2 function, ELF symbol inspection reported `75,690 B` max function size in `libfermi.so`, `25,811 B` in `libGL.so.1`, and `17,058 B` in `libvulkan_fermi.so`.
- **Root Cause:** Linking pure FASM2 `.o` files via `gcc -shared` without `-nostartfiles` pulled in GCC's `crtbeginS.o`/`crtendS.o` helper stubs (`deregister_tm_clones`, `register_tm_clones`, `__do_global_dtors_aux`, `frame_dummy`) whose ELF symbol size is `st_size = 0`, causing size estimators to merge adjacent functions up to the next sized symbol.
- **Fix ([`tools/fasm2_pic_build.py`](../../tools/fasm2_pic_build.py)):** Added `-nostartfiles` to `build_fasm2_so()` (`gcc -shared -nostartfiles -Wl,-z,noexecstack -Wl,-Bsymbolic`). All 9 pure FASM2 `.so` libraries now contain **zero** GCC CRT stubs, shrunk `2–6 KiB` each, and report true max function sizes (`libfermi.so` `2,297 B`, `libGL.so.1` `1,132 B`, `libvulkan_fermi.so` `2,764 B`).

---

## Post-Mortem 13 — `fermi-display --help` Triggering 619 Live DP-AUX RPCs
- **Symptom:** Running `./dist/fermi-display --help` ignored the flag, parsed the `128 KiB` VBIOS ROM, connected to `fermi-daemon`, and executed `619` hardware DisplayPort AUX transactions (`1,445` syscalls, `> 1.4 s` runtime) instead of printing usage help.
- **Fix ([`src/libs/apps/fermi_display.asm`](../../src/libs/apps/fermi_display.asm), [`src/libs/apps/fermi_display_p3.inc`](../../src/libs/apps/fermi_display_p3.inc)):** Added immediate `--help` / `-h` detection in `main()` before `fdcb_parse_vbios` and `fermi_open` — printing usage and returning `0` in **`3 ms`** with **`47` syscalls** and **zero hardware I/O**.
