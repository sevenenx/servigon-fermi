# Chapter 6 — Shader CFG Compiler v4, Advanced `0x9197` 3D Silicon, OpenGL 4.2 Core & Vulkan 1.1+ / DXVK

> **Goal:** Upgrade a basic 3D driver into a **game-engine-class Ring-3 graphics stack** capable of structured shader control flow, hardware MSAA 4×, Cubemaps, Mipmaps, Shadow Maps, Deferred Shading MRT, Stencil `Z24S8`, hardware S3TC/DXT1–5 compression, **OpenGL 3.3/4.2 Core Profile**, and **Vulkan 1.1+ / DXVK-ready multi-pass pipelines** — all on real GF108M (`sm_21`) silicon.

---

## 1. Shader Compiler v4: Real `sm_21` CFG, Integers & `SPHV2` Bits

Modern game shaders require divergent branching, loops with early exit, fragment discard, integer bitops, screen-space derivatives, and UBO/SSBO buffers.

### Verified GF108M (`sm_21`) ISA Rules (`csrc/fermi_sc_sass_ext.h`)
Every rule below was live-verified against GF108M silicon (and cross-checked with Mesa `nv50_ir_emit_nvc0.cpp`):

| Feature | Exact `sm_21` Encoding / Rule | Hardware Pitfall Avoided |
|---|---|---|
| **Divergent `if/else`** | `SSY (0x60000000_00000007)` + `@!P0 BRA` + `NOP.S (0x40000000_000001F4)` | **`SSY` MUST target `end_idx + 1` (after `NOP.S`)!** Targeting `NOP.S` itself creates an infinite warp self-loop! |
| **Loops (`for`/`while`/`break`)** | `PBK (0x68000000_00000007)` + `@P0 BRK` + plain `NOP (0x40000000_000001E4)` | **`PBK` pairs with plain `NOP`, NOT `NOP.S`** (`BRK` itself pops the break stack!). |
| **Fragment `discard`** | `KIL (0x98000000_00000007)` + **`SPHV2 sph[0] \|= 0x8000`** | Without `SPHV2` bit 15 (`usesDiscard`), GF108 ROP traps on `KIL`! |
| **Integer & Bitwise** | `F2I`, `I2F`, `IADD`, `LOP (0x68000000_00000003 \| (sub << 6))` | `LOP` sub-op (`0=AND, 1=OR, 2=XOR`) is shifted `<< 6`, NOT `<< 5`! |
| **Quad Derivatives** | `QUADOP` `dFdx` (`0x48000099_00000300`), `dFdy` (`0x480000A5_00000340`) | Enables procedural anti-aliasing and normal-map tangent frames. |
| **Hardware Instancing** | `ALD a[0x2F8]` (`gl_InstanceID`) + **`SPHV2 sph[10] \|= 3 << 30`** | Without `sph[10]` bits 30..31, `a[0x2F8]` always reads `0` (`INSTANCE_ID` + `VERTEX_ID`). |
| **Multi-RT (MRT)** | Write `R0..R15` + **`SPHV2 sph[0] \|= 0x4000`** + `sph[18] = 0xFFFF` | Without `sph[0]` bit 14 (`MultipleRenderTargets`), RT0 broadcasts over RT1..RT3! |
| **Fragment `gl_FragCoord`** | `IPA.PASS a[0x70..0x7C]` + **`SPHV2 sph[5] \|= 0xF0000000`** | Required for Shadow Pass `gl_FragCoord.z` and screen-space effects. |

Live verification (`tests/test_d4_shader_cfg.py`) renders a **3D raymarched sphere (`for` + `PBK`/`BRK` + `if/else` Phong)** in `0.06 ms` (`evidence/d4_raymarch_cfg.png`), `if/else + discard`, bitwise XOR checkerboard, hardware `dFdx`/`dFdy`, and a `1024/1024` bit-exact SPIR-V divergent compute loop.

---

## 2. Advanced `0x9197` 3D Hardware (`libfermi_tex_adv.c` & `libfermi_3d_adv.c`)

To fit rich game scenes comfortably in GF108M's `512 MiB` DDR3 and unlock full `0x9197` hardware capabilities, we partitioned the `16 MiB` `ZETA` aperture into `8 MiB` `Z32_FLOAT` (`kind=0x7B`) + `8 MiB` `Z24_S8_UNORM` (`kind=0x11`) in `src/fermi_daemon_rt_ext.inc` and built 5 hardware engines:

1. **Hardware S3TC/DXT1 (8×) & DXT5 (4×) Compression:** Linear blocks are swizzled into Block-Linear VRAM via `0x9039 M2MF` (`0x0300 = 0x00100010` `EXEC_LINEAR_IN`) and sampled natively by GF108's texture unit (`TIC` formats `0x24` DXT1 / `0x26` DXT5).
2. **Block-Linear Mipmap Chains (`TSC`):** All mip levels (`L0..Lmax`) are packed sequentially in Block-Linear VRAM with `TIC_5` `last_level << 28` and **`TSC[2] = 0x00F00000`** (`MAX_LOD_CLAMP` is bits `23..12`, NOT `11..0` which is `MIN_LOD`!).
3. **Hardware Cubemaps (`TEX.CUBE`):** Six block-linear faces aligned to tile-size stride, sampled via **`0x8233C000_00000106`** (`dim = 3 << 20`, NOT `4 << 20`) and `TIC_5_DEPTH = 1` (number of cubemaps, NOT 6!).
4. **Deferred Shading 4× MRT & Stencil (`Z24S8`):** Programs `RT0..RT3` (`0x0800 + i*0x40`), `COLOR_MASK_COMMON = 0x0F90`, `RT_SEPARATE_FRAG_DATA = 0x0FAC = 1`, `RT_CONTROL = 0x121C`, `COLOR_MASK(0..3) = 0x1A00..0x1A0C = 0x1111`; Stencil uses `Z24S8` (`kind=0x11`, format `0x16`), `CLEAR_STENCIL = 0x0DA0`, `STENCIL_ENABLE = 0x1380`.
5. **Hardware Shadow Maps & MSAA 4× Resolve:**
   - **Shadow Map:** Renders `gl_FragCoord.z` into a `256×256` `R32_FLOAT` (`0xE5`) Block-Linear RT and binds it zero-copy as a texture (`TIC[0] = 0x3A4BFFCF`, `TSC[0] = 0x00000E92` `DEPTH_COMPARE LEQUAL`) sampled via `TEX.2D.DC` (`fsc_tex2d_shadow`).
   - **MSAA 4×:** Enables `MULTISAMPLE_ENABLE (0x1534) = 1`, `MULTISAMPLE_MODE (0x15D0) = 2 (MS4)` with `2w × 2h` RT/ZETA surfaces, then resolves in a single GPU pass (`fermi_adv_resolve_msaa4`) by binding the `2w × 2h` Block-Linear RT with bilinear `TSC`!

Visual proof: `tests/test_d5_hw_features.py` → [d5_msaa_cubemap_shadow.png](../../evidence/d5_msaa_cubemap_shadow.png) (all 5 features bit-exact!).

---

## 3. Drop-In OpenGL 4.2 Core Profile (`dist/dropin/libGL.so.1`)

Building on D4 & D5, `csrc/libgl_{core33,prog33,fbo33}.c` upgrades `dist/dropin/libGL.so.1` from GL 2.1 to **OpenGL 4.2 Core (`GLSL 4.20`)** while keeping full GL 1.x/2.1 FFP (`glxgears`) backward compatibility:
- `glXCreateContextAttribsARB` (Core Profile 3.3 / 4.2)
- VAOs (`glGenVertexArrays`, `glBindVertexArray`, arbitrary strides & attribute formats), VBO/IBO/UBO (`glBindBufferBase`, `glUniformBlockBinding`)
- Hardware Instancing (`glDrawArraysInstanced`, `glDrawElementsInstanced` via `0x1618` `0x04000000`)
- MRT FBOs (`glDrawBuffers`), `glRenderbufferStorageMultisample` (MSAA 4×), `glBlitFramebuffer` (hardware MSAA resolve!)
- `glCompressedTexImage2D` (S3TC DXT1/DXT5), `glGenerateMipmap`, `GL_TEXTURE_CUBE_MAP`, `GL_COMPARE_REF_TO_TEXTURE`, `glStencilFunc`/`glStencilOp`, `glBlendFuncSeparate`/`glBlendEquation`.

Live verification (`tests/test_d6_gl33_engine.py`): an unmodified OpenGL 3.3 Core app (`gl33_engine_demo`, linked ONLY `-lGL -lX11 -lm`, `0 libfermi`) renders 9 instanced DXT1 cubes, real-time shadow map, cubemap skybox, UBO lighting, and MSAA 4× resolve → [d6_gl33_engine.png](../../evidence/d6_gl33_engine.png) (`1,447` unique colors).

---

## 4. Game-Ready Vulkan 1.1+ & DXVK Layer (`dist/libvulkan_fermi.so`)

`csrc/vk_fermi_game.c` + upgraded `vk_spirv_gfx.c` bring `libvulkan_fermi.so` to game-engine / DXVK readiness:
- **Advertised Device Extensions (5):** `VK_KHR_swapchain`, `VK_KHR_maintenance1`, `VK_KHR_maintenance2`, `VK_KHR_maintenance3`, `VK_EXT_extended_dynamic_state` (`vkCmdSetCullModeEXT`, `vkCmdSetDepthTestEnableEXT`, `vkCmdSetDepthWriteEnableEXT`, `vkCmdSetDepthCompareOpEXT`).
- **Real Descriptor Sets:** `UNIFORM_BUFFER` → hardware `c[1..4]`, `STORAGE_BUFFER` → compute/gfx SSBO VAs, `COMBINED_IMAGE_SAMPLER` → hardware `TIC`/`TSC` on sampler units `0..7` (2D, DXT1/5, Mipmap, Cubemap, Shadow Compare!).
- **Zero-Copy Native `VkVertexInputState`:** Translates `VkVertexInputBindingDescription` + `VkVertexInputAttributeDescription` (`R32G32B32_SFLOAT`, `R32G32_SFLOAT`, `R32G32B32A32_SFLOAT`, `R8G8B8A8_UNORM`) straight into GF108M `0x1160..0x116C` (`NV9197_VTX_ATTRIB_FMT`) hardware registers!
- **Multi-Pass & Indirect Commands:** Shadow Map RenderPass (`R32F`) → Main MSAA 4× RenderPass → **`vkCmdDrawIndexedIndirect`** (reads `VkDrawIndexedIndirectCommand` directly from GPU VRAM!) → **`vkCmdResolveImage`** (hardware MSAA 4× resolve + detile!) → **`vkCmdBlitImage`** → live Wayland WSI swapchain presentation!
- **Shader GPR Hygiene Lesson:** GF108M's `sm_21` register file caps at `63` GPRs/thread. Using compact `vec3`/`vec2` SPIR-V types and pre-multiplying the shadow bias matrix in the UBO (standard game-engine practice) keeps complex shadow+DXT1+UBO fragment shaders well below `56` GPRs without register spilling.

Live verification (`tests/test_d7_vk_game_stack.py`): an unmodified Vulkan 1.1+ app (`vk_game_demo`, `0 libfermi`, system `libvulkan.so.1`) executes the full multi-pass pipeline live on GF108M → [d7_vk_game_pipeline.png](../../evidence/d7_vk_game_pipeline.png) (`1,686` unique colors).

---

*See [BENCHMARK_V21_SCORECARD.md](../BENCHMARK_V21_SCORECARD.md) for all final v2.1 live measurements and regression evidence.*
