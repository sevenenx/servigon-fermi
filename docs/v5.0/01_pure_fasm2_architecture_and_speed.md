# 100 % Pure FASM2 Architecture & Performance Engineering (`v5.0`)

> **Scope:** Technical blueprint covering how `fermi_drv v5.0` eliminates every driver `.c` file across Linux `7.x` Ring-0 (`kmod/`) and Ring-3 (`src/libs/`), stays compatible with future Linux kernel updates, and achieves **`+63 %` to `+124 %`** live performance gains over `v4.2`.

---

## 1. Pure FASM2 Linux `7.x` Ring-0 Kernel Module (`kmod/fermi_bridge.ko`)

Writing a Linux `7.x` kernel module in **100 % pure FASM2** without a single `.c` file requires solving four hard kernel ABI problems cleanly:

### 1.1 Zero Hardcoded Kernel Struct Offsets (`gen_kmod_offsets.py`)
Linux DRM/KMS and core structs (`struct drm_device`, `struct drm_crtc`, `struct drm_connector`, `struct pci_driver`, `struct file_operations`, `struct drm_display_mode`) change layout across kernel minor releases.
- [`tools/gen_kmod_offsets.py`](../../tools/gen_kmod_offsets.py) and [`tools/gen_kmod_offsets_ext.py`](../../tools/gen_kmod_offsets_ext.py) run Linux Kbuild's own `asm-offsets` (`probe.s`) technique in an ephemeral `/tmp` build directory against `/lib/modules/$(uname -r)/build`.
- Every build regenerates `kmod/kmod_offsets.inc` + `kmod/kmod_offsets_ext.inc` (`173` exact sizes, offsets, and kernel flags) automatically.
- Zero `.c` files ever exist in the repository, yet the module automatically adapts to any Linux `7.x` header layout.

### 1.2 Linux `7.x` `objtool`, IBT (`endbr64`), and Retpoline Compliance (`kmod_abi.inc`)
Modern x86-64 Linux kernels enforce strict CFG and mitigation contracts via `objtool` during `modpost`:
- **`kfunc` / `klfunc` / `kret` macros ([`kmod/kmod_abi.inc`](../../kmod/kmod_abi.inc)):**
  - Every function entry emits `endbr64` (Indirect Branch Tracking) + standard frame pointer (`push rbp; mov rbp, rsp`).
  - Every return emits `pop rbp; jmp PLT.__x86_return_thunk` (Spectre/Retbleed return thunk — never bare `ret`).
  - Every indirect call goes through `call PLT.__x86_indirect_thunk_rax` (Retpoline).
  - Inter-function padding inside `.text` uses `0xCC` (`int3`) instead of `0x90`, preventing `objtool` fall-through warnings.
  - Every object file emits `.note.GNU-stack` non-executable (`0 RWX`, `0` executable stack).

### 1.3 ELF64 Symbol Typing & `SHT_PROGBITS` Struct Macros (`fasm2_elf_obj.py`)
- FASM2's `format ELF64` emits untyped (`STT_NOTYPE`, `st_size = 0`) symbols. Linux `objtool` and `modpost` require `STT_FUNC` with exact byte sizes on every function and `STT_OBJECT` on data objects.
- [`tools/fasm2_elf_obj.py`](../../tools/fasm2_elf_obj.py) wraps `fasm2`, reads explicit `kfunc`/`klfunc`/`kobj`/`klobj` size markers, and patches `Elf64_Sym` (`STT_FUNC` / `STT_OBJECT` + `st_size`) directly in the `.o` file before `ld -r` + Kbuild `modpost`.
- All kernel vtables (`pci_driver`, `file_operations`, `drm_driver`, `drm_*_funcs`, `dma_buf_ops`, `dev_pm_ops`) are laid out using `sfield` / `send` macros with **initialized zeros (`db pad dup 0`)** — never `rb` — so sections remain `SHT_PROGBITS` and preserve all relocations.

### 1.4 Automatic Kernel Upgrade Rebuilds (`postinst.d`)
- [`tools/install_hw_helper.sh`](../../tools/install_hw_helper.sh) installs the pure FASM2 sources (`/usr/local/src/fermi_bridge/`), the full `fasm2-dist/` runtime directory (`fasmg.x64` + `include/`), and hooks in `/etc/kernel/postinst.d/zz-fermi-bridge` + `/etc/kernel/header_postinst.d/zz-fermi-bridge`.
- On any `apt` kernel upgrade (or vermagic mismatch detected by `/usr/local/libexec/fermi-boot`), `/usr/local/libexec/fermi-kmod-rebuild` regenerates `kmod_offsets.inc`, reassembles all 21 Ring-0 `.asm` units, runs `objtool` + `modpost`, and replaces `/usr/local/libexec/fermi_bridge.ko` automatically.
- **Result:** `17.6 KiB` `.text` (down **38 %** from `v4.2`'s `28.3 KiB` GCC `.text`), `0` `objtool` warnings, `depends: ""`.

---

## 2. Pure FASM2 Ring-3 PIC `.so` Drop-In Stack (`src/libs/`)

All 9 pure-FASM2 shared drop-in libraries and all 12 Ring-3 executables are written in pure FASM2:
- **Zero-CRT `-nostartfiles` PIC Shared Libraries:** Every global/data access uses RIP-relative addressing (`[rip + sym]`); cross-DSO symbols use explicit `PLT.*` calls; [`tools/fasm2_pic_build.py`](../../tools/fasm2_pic_build.py) links every pure FASM2 `.so` with `gcc -shared -nostartfiles -Wl,-z,noexecstack -Wl,-Bsymbolic` — eliminating all GCC CRT `st_size = 0` stubs (`deregister_tm_clones`, `register_tm_clones`, `__do_global_dtors_aux`, `frame_dummy`) while guaranteeing `0 RWX` and drop-in ELF `SONAME` compatibility with unmodified system apps (`glxgears`, `vkcube_wsi`, `es2gears`, `ffmpeg`, Firefox, `libvulkan.so.1`).
- **Low-Stack-Footprint & Zero-Per-Frame-Alloc Discipline:**
  - Hot 3D pushbuffer builders (`fermi_3d_render`, `fermi_3d_render_custom`, `fermi_adv_render`) reuse a pre-allocated `14,400 B` `pb[3600]` buffer embedded inside `struct fermi_ctx` (`OFF_FC_PB = 0x10020`, allocated once in `fermi_open` — zero per-frame heap allocation and `< 64 B` stack frames).
  - Cold shader-compilation scratch frames (`fsc_compile_spirv_gfx`, `vk_compile_spirv_to_sm21`, `fsc_compile_spirv`) and Vulkan command-buffer staging arrays (`vk_exec_cb`) allocate on the heap via `calloc`/`free` rather than reserving `8–21 KiB` on caller thread stacks.
  - Static `32×32` RGBA fallback white textures live in `.rodata` (`db 4096 dup 0xFF`) instead of `4 KiB` stack buffers across `libvulkan_fermi.so`, `libGL.so.1`, and `libEGL.so.1`.
  - Result: largest single stack frame across all 243 functions in `libfermi.so` is **`568 B`** (`-97.3 %`), `libvulkan_fermi.so` worst-case call-chain stack is **`904 B`** (`-94.3 %`), `libGL.so.1` is **`456 B`** (`-89.7 %`), and `libEGL.so.1` is **`216 B`** (`-94.8 %`).
- **Ivy Bridge ISA Discipline (`0 AVX2`):** Target ThinkPad T530 CPU is Intel Ivy Bridge (no AVX2/FMA). Every hot CPU routine uses SSE2 / SSSE3 (`pshufb` 64-byte unrolled pixel swizzles), strictly avoiding AVX2 opcodes.
- **Strict Modularity (`<= 200` lines/file):** Every `.asm`, `.inc`, `.py`, and `.sh` file in the entire repository stays strictly `<= 200` lines (`653` files, `0` over limit).

---

## 3. Performance Engineering: How `v5.0` Achieved `+63 %` to `+124 %` Over `v4.2`

Rewriting into assembly alone does not double GPU frame rates — the real leap came from eliminating CPU↔GPU pipeline bubbles and PCIe/MMIO stalls across every hot path:

| Optimization | File(s) | Bottleneck Removed | Measured Gain |
|---|---|---|---|
| **8-Slot `128 KiB` Async 3D Ring + `FIPC_FLAG_NOREPLY`** | `src/fermi_daemon_ring.inc`, `src/libs/core/libfermi_3d.asm` | Per-draw Unix-socket roundtrip + synchronous GPU fence stalls | Core driver of `+74–124 %` GL/VK speedup |
| **7-Slot `4 KiB` Rotating `CB0` Ring** | `src/libs/core/libfermi_3d_adv.asm` | Forced `fermi_sync()` between consecutive draws to avoid clobbering in-flight uniform buffers | Eliminated mid-frame pipeline flushes |
| **Depthless Pass Skip & Async TIC/TSC Upload** | `src/libs/core/libfermi_tex_adv.asm` | Redundant Z-buffer clears / ZETA binds when `z_va == 0` | Cut draw setup latency on post-processing & UI passes |
| **Zero-Compute-Switch `0x9039` M2MF + 16-px SSSE3 `pshufb` PRIME** | `src/libs/core/libfermi_prime.asm` | Replaced `0x90C0` swizzle kernel (which caused a `~0.8 ms` `0x9197 → 0x90C0 → 0x9197` PGRAPH engine switch on every frame!) with DMA to GTT + unrolled CPU SSSE3 `pshufb` (`< 0.15 ms`) | `glxgears` `~1,400 → 2,649 FPS` (`+89 %`), `vkcube_wsi` `~260 → 440 FPS` (`+69 %`) |
| **Fused 128-bit `sm_21` Video Kernels (`LD.E.128`/`ST.E.128`)** | `src/deinterlace_sm21.asm`, `src/nv12_to_xrgb8888_sm21.asm` | Separate UV copy launch + 32-bit scattered memory loads; replaced with fused Y+UV pass and `32×4` warp-coalesced 128-bit tiles | 1080p GPU video `440.5 → 788–811 FPS` (`+79–84 %`) at `147.51 dB` PSNR |
| **`RDTSC` ~80 ms Thermal Cache** | `src/fermi_clk.inc` | Thousands of blocking PCIe BAR0 MMIO reads (`NV_PTHERM_TEMP`) per second inside tight frame loops (exact live reads preserved on `INFO`/`STATS` and hard `76/82 °C` guards) | Lower daemon CPU overhead during 900+ FPS bursts |
| **64-bit Unrolled `PRAMIN` Dirty-Span Display Upload** | `kmod/fermi_bridge_fb.asm`, `kmod/fermi_bridge_vram.asm` | 32-bit full-frame scanout copies; replaced with `qword` shadow diff `[x0..x1]` + 32-byte unrolled `writeq` bursts | Smooth 60 FPS dual `1920×1200` desktop with `0 BAR3` |
