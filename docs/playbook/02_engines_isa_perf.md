# Chapter 2 — Command Rings, Engines, ISA Optimization & Shader Compilers

*Part of the [GPU Driver Engineering Playbook](../GPU_DRIVER_ENGINEERING_PLAYBOOK.md).*

---

## 1. Command Submission: PFIFO, GPFIFO, USERD & FECS/GPCCS

Every GPU command — DMA copy, Compute dispatch, or 3D draw — flows through the exact same hardware ring pipeline ([fermi_pfifo.inc](../../src/fermi_pfifo.inc), [fermi_pfifo_hw.inc](../../src/fermi_pfifo_hw.inc), [fermi_fifo.inc](../../src/fermi_fifo.inc)):

1. **Channel Instance Block (`4 KiB` VRAM):** Points PFIFO to the channel's `PDB` (MMU page directory), `RAMFC` (saved GPFIFO state), and `USERD` page.
2. **GPFIFO Ring (`512 × 8 B` entries):** Each entry is a `{gpu_va_pushbuf, length_dwords}` descriptor.
3. **Doorbell (`USERD[0x8C] = GP_PUT`):** Writing the new ring index to `USERD + 0x8C` (via BAR1 WC or PRAMIN) wakes PFIFO to fetch and stream the pushbuffer methods directly to the bound subchannel engine!
4. **Hardware Synchronization (`SEMAPHORE` + `PTIMER`):**
   Never `sleep()` waiting for a GPU! Append a PFIFO `SEMAPHORE_RELEASE` method writing a monotonically increasing 32-bit sequence number to a known VRAM address, then poll that VRAM word (with timeout) and compute exact nanosecond GPU execution duration from `PTIMER`!
5. **Falcon Microcode Boot (`FECS` & `GPCCS`):**
   Before `0x90C0` (Compute) or `0x9197` (3D) will accept a single method, PGRAPH's two internal Falcon microcontrollers — **FECS** (`0x409000`, Front-End Context Switch) and **GPCCS** (`0x41A000`, GPC Context Switch) — must be booted and signaled to generate the golden hardware context (`fermi_falcon.inc`, `fermi_pgraph_init.inc`, `fermi_pgraph_ctx.inc`, `fermi_pgraph_gen.inc`).

---

## 2. The Three Core Hardware Engines

We bind all three engines simultaneously on Channel 0 subchannels:

| Subchannel | Class ID | Engine | Role in `fermi_drv v2.0` |
|---|---|---|---|
| **Subch 0** | `0x90C0` | **Fermi Compute** | General `sm_21` SASS compute dispatches (`SGEMM`, `DGEMM`, AI kernels, `0.20 ms` RGB565 packer, Vulkan/CUDA compute) |
| **Subch 1** | `0x9197` | **Fermi 3D** | Block-Linear `16GOB` RGBA8 + Z32 depth rasterization, `TEX.P.LZ.2D` TIC/TSC sampling, custom SPIR-V/GLSL VP+FP shaders |
| **Subch 2** | `0x9039` | **Fermi M2MF** | VRAM↔VRAM GPU DMA (`13.3 GB/s`), inline TIC/TSC descriptor writes, and hardware `16GOB` Block-Linear → Pitch detiling! |

### Crucial Multi-Engine Rule
Subchannel 0 (`0x90C0`) and Subchannel 1 (`0x9197`) share PGRAPH silicon. Keep `CODE_ADDR` (`0x1608`) **permanently pinned** at `0x20100000` and dispatch shaders purely via stage-relative byte offsets (`CP_START_ID`, `VP_START_ID`, `FP_START_ID`). This lets Vulkan 3D, `glxgears`, and CUDA Compute interleave arbitrarily without ever resetting PGRAPH!

---

## 3. `sm_21` SASS Optimization Journey: `11 -> 136.45 GFLOPS` FP32 & `19.77 GFLOPS` FP64

GF108M has **2 SMs × 48 CUDA cores = 96 cores** at `1575 MHz`:
- **Theoretical FP32 Peak (FMA = 2 FLOPs/cycle):** `96 × 1.575 GHz × 2 = 151.2 GFLOPS` (per-SM dual-issue ceiling).
- **Theoretical FP64 Peak (1/12 FP32 rate on GF108 `sm_21`):** `~20.16 GFLOPS` (`DFMA` rate).

Writing our own bit-exact FASM2 `sm_21` ISA assembler ([sm21_sass.inc](../../src/sm21_sass.inc), [sm21_sass_ext.inc](../../src/sm21_sass_ext.inc)) let us climb systematically to silicon limits:

| Optimization Step | Kernel File | Measured GF108M Throughput | % Theoretical Peak | Key Bottleneck Solved |
|---|---|---|---|---|
| 1. Naive 1×1 FP32 tile | `sgemm_sm21.inc` | `~11.0 GFLOPS` | `7.3 %` | Global VRAM bandwidth bound (2 loads per FMA) |
| 2. 4×4 register blocking + SMEM | `sgemm4x4_sm21.inc` | `~54.2 GFLOPS` | `35.8 %` | Reused shared memory tiles across 4×4 accumulators |
| 3. 8×4 blocking + `LDS.128` | `sgemm8x4_v3_sm21.inc` | `~104.8 GFLOPS` | `69.3 %` | Vectorized 128-bit shared loads cut instruction issue pressure |
| 4. **128×128 CTA, 8×8 reg tile, unrolled K-step** | `sgemm128x128_sm21.inc` | **`136.45 GFLOPS`** | **`90.2 %`** | Maximized arithmetic intensity (`32 FLOPs/byte` SMEM) + dual-issue pairing |
| 5. Naive 1×1 FP64 | `dgemm_sm21.inc` | `~6.5 GFLOPS` | `32.2 %` | Uncoalesced 64-bit global reads |
| 6. **4×2 FP64 register-blocked SMEM** | `dgemm4x2_sm21.inc` | **`19.77 GFLOPS`** | **`98.1 %`** | Saturated GF108 `sm_21` `DFMA` issue pipeline! |

Beyond GEMM, we implemented native `sm_21` kernels for a complete **Transformer inference block** (`softmax_sm21.asm`, `layernorm_sm21.asm`, `gelu_sm21.asm`, `sgemm_rect_sm21.asm`, `conv2d_3x3_sm21.asm`, `relu_bias_sm21.asm`, `reduce_sum_sm21.asm`) — running a 2-layer Transformer block bit-exact in `0.70 ms` on GF108M!

---

## 4. Building a Zero-Dependency SPIR-V + GLSL → `sm_21` JIT Compiler

Instead of embedding a 60 MB LLVM/Mesa dependency, we built a **self-contained, 1,100-line modular C shader compiler** directly inside `libfermi.so` (`< 0.05 ms` compile time per shader!):

- **`csrc/fermi_sc_sass.h` (89 lines):** Bit-exact `sm_21` opcode emitter + **80-byte `0x9197` SPHv2 header generator** (`fsc_write_sph_vp`, `fsc_write_sph_fp`):
  - Encodes `ALD32` (`0x080 + attr*16`), `AST32` (`0x070` `gl_Position`, `0x080 + vary*16`), `IPA.PASS` (`0x07C` `1/w`), `IPA.MUL` (perspective-correct varying interpolation), `LDC32` (`c[0x0][off]`), `FADD`/`FMUL`/`FFMA`/`FMIN`/`FMAX`, `FSETP`+`SELP` (branchless ternary), `RRO.{SINCOS,EX2}` + `MUFU.{COS,SIN,EX2,LG2,RCP,RSQRT}`, `F2F.FLOOR`, and `TEX.P.LZ.2D` (4-register aligned destination, 2-register aligned UV source!).
- **`csrc/fermi_glsl_{lex,builtin,expr,stmt}.c`:** Recursive-descent GLSL ES 1.00 / Desktop 1.20 compiler supporting `attribute/uniform/varying`, `float/vec2/vec3/vec4/mat3/mat4/sampler2D`, swizzles, constructors, built-ins (`dot`, `cross`, `normalize`, `reflect`, `clamp`, `mix`, `pow`, `sin`, `cos`, `sqrt`, `abs`, `floor`, `fract`, `texture2D`), and **statement-level GPR recycling** (keeps complex Phong/Plasma shaders within `20–36` GPRs!).
- **`csrc/vk_spirv_{sm21,gfx}.c`:** Direct Khronos SPIR-V binary decoder lowering Compute, Vertex, and Fragment SSA graphs straight to `sm_21` SASS + SPHv2.

### Golden Rule #2: Link Fragment Varyings Against the Compiled Vertex Shader
In `0x9197` hardware, VP writes varyings to attribute slots `0x080 + slot * 16`, and FP reads them via `IPA.MUL` from the exact same byte offsets. Always pass `const fsc_prog_t *vp_ref` into `fsc_compile_glsl(..., FSC_STAGE_FP, vp_ref, ...)` during `glLinkProgram` so varying names bind to identical hardware slots regardless of declaration order!

---

*Next: [Chapter 3 — Real Silicon Post-Mortems & 10-Second Hang Triage](03_hardware_postmortems.md).*
