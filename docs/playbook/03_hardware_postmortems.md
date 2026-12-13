# Chapter 3 — Real Silicon Post-Mortems & 10-Second Hang Triage

*Part of the [GPU Driver Engineering Playbook](../GPU_DRIVER_ENGINEERING_PLAYBOOK.md).*

Every bug below happened **live on real GF108M silicon** during the development of `fermi_drv v1.0–v2.0`. Keeping this catalog beside you on GPU Driver #2 will save days of head-scratching.

---

## 1. The 8 Real Hardware Post-Mortems

### Post-Mortem #1 — Unsigned Negation Viewport Bug (`libfermi_3d.c`)
- **Symptom:** The entire 3D scene rendered solid clear-color blue with zero visible geometry, despite zero PGRAPH traps and valid vertex buffers.
- **Root Cause:** `st->height` was `uint32_t`. Writing `_f2u(-st->height * 0.5f)` negated the **unsigned** 32-bit integer first (`-480U = 0xFFFFFE20 = 4,294,966,816`), converting it to `+2.147e9f` instead of `-240.0f`! Every vertex projected billions of pixels off-screen.
- **Fix:** Explicit float cast BEFORE negation: `_f2u(-(float)st->height * 0.5f)`.
- **Universal Rule:** Never apply unary `-` to unsigned dimension fields (`width`, `height`, `pitch`). Always cast to `float`/`double` first.

### Post-Mortem #2 — Shared PGRAPH `0x1608 CODE_ADDR` Corruption Between 3D & Compute
- **Symptom:** Running a 3D frame, then a Compute kernel, then another 3D frame caused the second 3D draw to execute random bytes and trigger a PGRAPH MP trap!
- **Root Cause:** `0x90C0` Compute and `0x9197` 3D share the single PGRAPH `CODE_ADDR` base register (`0x1608`). Compute was reprogramming `CODE_ADDR` to the kernel's exact GPU VA instead of leaving the base fixed at `0x20100000` (`FD_VA_CODE`) and passing the byte offset via `NV90C0_CP_START_ID`!
- **Fix:** Pin `CODE_ADDR` (`0x1608`) permanently to `0x20100000` (`va & ~0x3FFFF`) in both `fermi_compute.inc` and `libfermi_3d*.c`, and pass only offsets (`CP_START_ID`, `VP_START_ID`, `FP_START_ID`).
- **Universal Rule:** On any unified-shader GPU, keep program base registers invariant across Compute and Graphics pipelines; index individual shaders strictly by offset.

### Post-Mortem #3 — Multi-Object CB0 L1 Cache Race (`TPC0_MP_ESR = 0x0003000E`)
- **Symptom:** Drawing 1 object worked 100 %, but drawing 2+ objects in a single pushbuffer produced intermittent `TPC0_MP_ESR = 0x0003000E` (`PC` faulting / corrupted matrices) or objects inheriting the wrong MVP matrix.
- **Root Cause:** `0x9197` pipelines consecutive draws aggressively. Updating CB0 inline (`0x2380`/`0x2390`) while warps from Draw N are still reading CB0 caused an L1/constant-cache hazard — compounded when 3D and Compute shared the same CB0 GPU VA (`0x20140000`).
- **Fix:** (1) Place VP CB0 (`0x20140200`), FP CB0 (`0x20140300`), and Compute CB0 (`0x20140000`) at **disjoint GPU VAs**; (2) Emit `0x0110` (`NVC0_3D_SERIALIZE`) before every inline CB0 update between draw calls!
- **Universal Rule:** Never overwrite a constant buffer in-place between draw calls without an explicit pipeline serialize barrier or ring-buffered CB slices.

### Post-Mortem #4 — Wrong Flush Method Across Subchannels (`0x1698` vs `0x021C`)
- **Symptom:** Issuing `0x1698` on `0x9197` 3D generated an illegal-method trap (`PGRAPH_INTR`).
- **Root Cause:** `0x1698` is a `0x90C0` **Compute-only** cache flush; `0x9197` 3D uses `0x021C` (`NVC0_3D_MEM_BARRIER = 0x1111`)!
- **Universal Rule:** Verify every method offset against the exact bound hardware class (`nvc0_3d.xml.h` vs `nvc0_compute.xml.h`), never copy-paste methods between engine classes.

### Post-Mortem #5 — `0x9197` `FRONT_FACE` Winding Inversion (`0x191C = 0x0901`)
- **Symptom:** Classic `glxgears` rendered at `2,000+ FPS` GPU, yet visually inspecting `m5_glxgears.png` revealed **hollow gears** (only the dark back faces were visible, `R=65 px` bright instead of `16,000+ px`!).
- **Root Cause:** We enabled `0x1918` (`CULL_FACE_ENABLE = 1`) without explicitly writing `0x191C` (`FRONT_FACE`) and `0x1920` (`CULL_FACE`). Fermi reset default `0x191C = 0x0900` (`CW`) inverted OpenGL's `GL_CCW` front-face convention when combined with `WINDOW_ORIGIN = UPPER_LEFT` (`0x179C = 0`).
- **Fix:** Explicitly emit `0x1918 = enable, 0x191C = 0x0901 (CCW), 0x1920 = 0x0405 (BACK)` in `libfermi_3d_ext.c`. Immediately turned `m5_glxgears.png` (`R=16,144, G=3,732, B=3,195`) AND `m3_vk_wsi_cube.png` into razor-sharp, vividly lit front-facing 3D meshes!
- **Universal Rule:** Never rely on GPU power-on reset state for culling, depth function, or viewport origin — set them explicitly AND always visually inspect rendered evidence!

### Post-Mortem #6 — PCIe BAR1 WC Readback Bottleneck (`13 -> 33.8 MB/s` + `0.20 ms` RGB565 Packer)
- **Symptom:** Headless 720p rendering ran at `370 FPS`, yet reading back `1280×720×4` (`3.68 MB`) over BAR1 WC using `rep movsq` took `283 ms` (`13.0 MB/s`, `3.5 FPS` display!).
- **Root Cause:** Reading from Write-Combining (`WC`) PCIe memory with normal cached/scalar loads causes uncoalesced 8-byte PCIe read transactions.
- **Fix:**
  1. Upgraded `fermi_daemon_vram.inc` `RD_VRAM` to **SSE4.1 `MOVNTDQA` (`64 B` unrolled streaming load bursts)** → **`31.8–33.8 MB/s`** (`2.5×` speedup!).
  2. Wrote a 43-instruction `sm_21` Compute shader (`pack_rgb565_2x2_sm21.asm`, `344 B`, `0.20 ms` on GF108M) that halves readback bandwidth (`4 B/px -> 2 B/px` + 2×2 downscale option) → **`53.5 FPS` live Wayland `wl_shm` 720p** and **`81.0 FPS` live X11 `XShm` `glxgears`**!
- **Universal Rule:** On `uio_pci_generic` (no DMA-to-host-RAM), ALWAYS read BAR1 WC with `MOVNTDQA` (never `memcpy`/`rep movsq`) and consider on-GPU pixel packing before readback.

### Post-Mortem #7 — ABI & Alignment Traps (Khronos WSI, GLSL `sampler2D`, `16GOB` Pitch)
Three subtle ABI bugs caught cleanly before shipping:
1. **Khronos `VkIcdWsiPlatform` enum:** `WAYLAND = 1`, `XLIB = 4` (verified via Khronos `vk_icd.h` & `objdump` on `libvulkan.so.1`), NOT arbitrary numbers!
2. **GLSL `sampler2D` CB0 Offset-0 Aliasing:** `sampler2D` uniforms live in TIC/TSC slots, NOT CB0; calling `glUniform1i(u_tex, 0)` must NOT write `0` into `fp_cb0[0]` or it clobbers the first float/vec4 uniform!
3. **16GOB Render Target Pitch Alignment:** `0x9197` `16GOB` tiling + `0x9039` M2MF detile require `pitch % 64 == 0` (width multiple of 16 pixels). Classic `glxgears` uses `300×300` (`300 % 16 = 12`). Rounding internal RT width to `rt_w = (win_w + 15) & ~15` (`300 -> 304`) and blitting `win_w` columns eliminated diagonal stride shear on arbitrary window sizes!

### Post-Mortem #8 — Unchecked Shader Compile Failure Leading to `0x0` PC Hang
- **Symptom:** A GLSL syntax mismatch in our Desktop GL FFP fragment shader (`(u_lit > 0.5) ? ...` with parenthesized ternary condition) returned `-33` from `fsc_compile_glsl`, leaving `ffp_fp_off = 0`. Submitting a draw at `code_off = 0` triggered a PGRAPH MP trap (`pmc_intr = 0x00001100`) and timed out after 30 s.
- **Fix:** Replace ternary with `mix(v_col.xyz, lit, u_lit)` AND always abort context initialization if shader compilation returns non-zero (`never` submit a draw with an uncompiled shader!).
- **Best Part:** Because the driver runs 100 % in Ring 3, the fault caused **zero kernel panic and zero reboot** — `fermi-probe` diagnosed it in 1 second and restarting `fermi-daemon` recovered GF108M immediately!

---

## 2. The 10-Second GPU Hang Triage Recipe

Whenever a GPU submission times out on GF108M (or any Fermi/Kepler/Maxwell GPU), run `/usr/local/libexec/fermi-probe` (`STRICT_RO`, `0` writes) and check these 6 registers in order:

| Step | Register (GF108M) | What It Tells You Immediately |
|---|---|---|
| 1 | `PMC_INTR` (`0x000100`) | Bit 8 (`0x0100`) = PFIFO fault; Bit 12 (`0x1000`) = **PGRAPH fault/trap**; `0x0000` = GPU idle (host bug, not GPU hang!) |
| 2 | `PFIFO_INTR` (`0x002100`) | Illegal pushbuffer header, bad GPFIFO address, or unbound subchannel |
| 3 | `PGRAPH_STATUS` (`0x400700`) | `0` = idle; non-zero bitmask identifies exact stalled pipeline unit (FE, VFETCH, TPC, ROP, ZCULL) |
| 4 | `PGRAPH_INTR` (`0x400100`) | Bit 0 = Illegal method; Bit 4 = Data error; Bit 20 = **MP/Shader Exception** (`TRAP`) |
| 5 | `TPC0_MP_ESR` (`0x504648`) | Exact shader warp error (`0x0003000E` = illegal opcode/PC/CB0 out-of-bounds!) |
| 6 | `PTHERM` (`0x020400`) & `PTIMER` | Confirms GPU hasn't thermally tripped and clock is still ticking |

**Recovery in Ring 3:** Simply terminate and restart `fermi-daemon --live` (`systemctl --user restart fermi-daemon.service`). `fermi_pgraph_init.inc` asserts `PMC_ENABLE` reset on PGRAPH+PFIFO and restores a clean channel in `< 40 ms` — **never a system reboot!**

---

*Next: [Chapter 4 — Multi-Client Drop-In Linux APIs & Microkernel Portability](04_dropin_apis_and_microkernel.md).*
