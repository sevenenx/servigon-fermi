# Chapter 5 — Physical Display Outputs (`NV_PDISP` / EVO), EDID & High-FPS Async PRIME

> **Goal:** Drive GF108M's physical external display engine (**Mini-DisplayPort / HDMI / Dock-DP**) completely in Ring 3 — while keeping ThinkPad T530's built-in `LVDS-1` / `VGA-1` on Intel `i915` (`00:02.0`) 100 % untouched — and double live PRIME window throughput via GPU-packed async readback.

---

## 1. Hybrid Optimus Topology on ThinkPad T530

ThinkPad T530 uses an NVIDIA Optimus muxless wiring where:
- **Intel HD 4000 (`00:02.0`, `i915`)** owns the internal **LVDS-1** laptop panel and **VGA-1** DAC.
- **NVIDIA GF108M (`01:00.0`, `fermi-daemon`)** owns the external **Mini-DisplayPort**, **HDMI**, and **Dock DisplayPort** connectors via its **EVO Display Engine (`NV_PDISP` @ `0x610000`)**.

```mermaid
flowchart LR
    subgraph iGPU["Intel i915 (00:02.0) — UNTOUCHED"]
        LVDS["Internal LVDS-1 Panel<br/>(Desktop Compositor: Wayland / X11)"]
    end

    subgraph dGPU["NVIDIA GF108M (01:00.0) — 100% Ring 3"]
        VBIOS["VBIOS DCB 4.0<br/>(gf108m_vbios.rom)"] --> PMGR["PMGR I2C / DP-AUX<br/>(0x00E138 / 0x00E4E4)"]
        ENG3D["0x9197 3D Engine"] --> BL["VRAM Block-Linear RT"]
        BL --> EVO["EVO Display Engine (NV_PDISP)<br/>0x857D Core + 0x857C Base + 0x857A Cursor"]
        EVO --> EXT["External Mini-DP / HDMI / Dock-DP<br/>(Direct VRAM Scanout, 0 PCIe Readback)"]
        BL --> M2MF["0x9039 Detile -> Linear FB"]
        M2MF --> PACK["0x90C0 RGB565 GPU Packer<br/>(Double-Buffered Async Ping-Pong)"]
    end

    PACK -- "Half-Bandwidth BAR1 WC Readback + LUT565" --> LVDS
```

**Hard Safety Rule:** Never touch PCI `00:02.0`, `SOR0` LVDS, or `DAC` VGA. Inside `fermi-daemon` (`src/fermi_daemon_disp.inc`), every `FIPC_OP_DISP_RD` / `FIPC_OP_DISP_WR` request is strictly filtered against an explicit MMIO allowlist covering only GF108M `PMGR` (`0x00E000..0x00EFFF`) and `PDISP` (`0x610000..0x61FFFF` + `0x640000..0x64FFFF`). Any out-of-range MMIO address is rejected with `-EINVAL`.

---

## 2. VBIOS DCB 4.0 Parsing & DP-AUX / I2C EDID (`fermi-display`)

Every NVIDIA GPU stores its board-specific connector wiring in the **Display Control Block (DCB 4.0)** inside its VBIOS ROM (`/var/lib/fermi-drv/gf108m_vbios.rom`):
1. Read the 16-bit DCB table pointer at ROM offset `0x36`.
2. Validate signature `"ECB"` / `"DCB"` (`0x4EDCB` header magic, version `0x40`).
3. Decode each 8-byte DCB device record (`csrc/fermi_disp_dcb.c`):
   - `type` (`0`=Analog, `2`=TMDS/HDMI, `3`=LVDS, `6`=DisplayPort)
   - `i2c_idx` (index into DCB I2C/AUX port table)
   - `heads` bitmask (`HEAD0`/`HEAD1`), `or_mask` (`SOR0`/`SOR1`), `link` (`A`/`B`), `location` (`0`=on-chip)
4. Read live HPD (Hot-Plug Detect) bits from `NV_PDISP` and query EDID safely over `PMGR` DP-AUX (`0x00E4E4`) / I2C (`0x00E138`) without stalling the host desktop (`fermi-display --probe --edid --json`).

---

## 3. Ring-3 EVO Display Engine (`0x857D` / `0x857C` / `0x857A`)

GF108M exposes NVIDIA's **EVO (`NV50`/`GT215`/`GF100`) Display Pushbuffer Engine** (`csrc/fermi_disp_evo.c`):
- **Core Channel (`0x857D`):** Programs `HEAD0` raster timing (`SyncEnd`, `DisplayEnd`, `Total`, `Blank`), `SOR` routing, pixel clock PLL, and `UPDATE` commit (`0x0080`).
- **Base Channel (`0x857C`):** Binds a 2D VRAM framebuffer directly (`ISO` ctxdma + offset + pitch + format `A8R8G8B8`), enabling **zero-copy direct VRAM scanout** to external Mini-DP/HDMI monitors with **0 PCIe readback**!
- **Cursor PIO Channel (`0x857A`):** Low-latency hardware cursor position updates via direct PIO writes.
- **Headless / Unplugged Verification:** Even when no external cable is attached, `fermi-display --evo-test` configures `HEAD0`'s internal Raster Generator (`RG`), verifies live hardware VBlank / scanline counters advancing in `NV_PDISP_RG_DPCA` / `VBLANK`, and cleanly restores `PDISP` state on exit.

---

## 4. Double-Buffered Async GPU-Packed PRIME (`libfermi_prime.c`)

For windows displayed on the built-in `LVDS-1` (`i915`) laptop screen, frames rendered in GF108M DDR3 VRAM must cross PCIe 2.0 BAR1 WC to host RAM (`XShm` / `wl_shm`).

### Bottleneck Analysis
- Uncompressed `640×480×4 B = 1.23 MiB/frame` over PCIe BAR1 WC readback capped raw throughput around `25–30 FPS`.
- **Two-part Ring-3 Solution (`pack_rgb565_1x1_sm21.asm` + `libfermi_prime.c`):**
  1. **On-GPU `0x90C0` RGB565 Packer (`36` `sm_21` instructions):** Packs two `RGBA8` pixels into one `u32` (`2 × RGB565`) directly in GF108M DDR3 at `~13 GiB/s`, cutting PCIe BAR1 readback bytes **in half (`2×`)** with zero downscaling (`1:1` crisp pixels!).
  2. **Double-Buffered Async Ping-Pong (`pack_va[0..1]`):** Submits `pack(Frame N)` asynchronously (`async = 1`) into `pack_va[cur]` while the CPU simultaneously reads completed `pack(Frame N-1)` from `pack_va[cur ^ 1]` and expands via a cache-resident `256 KiB` `g_lut565[65536]` lookup table straight into `XShm` / `wl_shm`.

---

## 5. Silicon Post-Mortem: `0x90C0` Compute vs `0x9197` 3D Stage-0 `CB0` Aliasing

> **Hall-of-Fame GF108M Hardware Discovery:** Interleaving our `0x90C0` RGB565 PRIME packer between `0x9197` 3D frames uncovered a real transistor-level Fermi silicon quirk!

- **Symptom:** Frame 0 of `glxgears`, `es2gears`, and `vkcube_wsi` rendered perfectly; Frame 1..N rendered only the clear color (all 3D triangles vanished!).
- **Root Cause Isolation:**
  1. A vertex shader reading `u_c` from `VP CB0` (`0x20140200`) returned `(0,0,0,0)` on Frame 1, while `FP CB0` (`0x20140300`) still returned exact data.
  2. Writing a sentinel color to `FD_VA_CB0` (`0x20140000`, the `0x90C0` compute CB0) immediately appeared inside the Vertex Shader!
  3. Because `fermi_daemon_init.inc` ran `pb_emit_compute_init` *without* ever issuing `NV90C0_CB_BIND (0x1694)`, `PGRAPH`'s Compute `CB0` descriptor was invalid when `0x9197` bound `VP CB0` on Frame 0. When `0x90C0` bound `0x20140000` for the *very first time* at the end of Frame 0, `PGRAPH`'s aliased Stage-0/Compute `CB0` slot latched `0x20140000`, shadowing `0x9197`'s `VP CB0` (`0x2410`).
- **Permanent 5-Line Silicon Fix (`src/fermi_daemon_init.inc`):** Emit `NV90C0_CB_SIZE=256`, `NV90C0_CB_ADDR=FD_VA_CB0`, `NV90C0_CB_BIND=1` **once at channel init right before `pb_emit_3d_init`**. With that pre-bind in place, `0x90C0` Compute and `0x9197` 3D interleave flawlessly at `135+ FPS` (`glxgears`), `45+ FPS` (`vkcube_wsi`), and `40+ FPS` (`es2gears`)!

---

*Continue to [Chapter 6 — Shader CFG, Advanced 3D Silicon, OpenGL 4.2 Core & Vulkan/DXVK](06_game_engines_gl4_dxvk.md).*
