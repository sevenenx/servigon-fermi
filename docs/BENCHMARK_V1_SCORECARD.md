# Fermi-Servigon `fermi_drv v1.0` — Slutligt Jämförelsekort (Benchmark & Revision Scorecard)

**Testplattform:** Lenovo ThinkPad T530 · Intel Ivy Bridge + **NVIDIA GF108M (NVS 5400M, `10de:0def`, rev `a1`)** · `sm_21` (`96` CUDA-kärnor, 2 SM) · `512 MiB` DDR3 (`14,4 GB/s` teoretisk max) · `256 MiB` BAR1 WC · **Linux `7.0.0-44-generic`** · **100 % `nouveau`-fri · `0` kärnmodul · `0 sudo` i drift**.

---

## 1. Helhetsjämförelse: `fermi_drv v1.0` vs `nouveau` (Linux 7.x) vs NVIDIA `390.157`

| Kategori / Mätpunkt | **`fermi_drv v1.0` (Vår Ring-3)** | **`nouveau` + Mesa (Linux 7.x)** | **NVIDIA `390.157` (Stängd)** | Resultat |
|---|---|---|---|---|
| **Linux 7.0.x kärnstöd** | **100 % (`uio_pci_generic`, ABI-oberoende)** | Ja (monolitisk Ring-0) | **0 % (trasig > 6.8, EOL 2022)** | **Vinner (∞ vs 390.157)** |
| **Kärnisolering / Crash Recovery** | **Ring-3 (`0` kernel panic, `ms` omstart) + Servigon OS CPL=3→0→3** | Ring-0 monolitisk (GPU-bugg kan hänga Linux) | Ring-0 monolitisk binärblob | **Vinner över båda** |
| **Klockfrekvens & Dynamic DVFS** | **Automatisk PowerMizer (`540 ↔ 1575 MHz`, termiskt skydd `76/82 °C`)** | Fast låg/opålitlig reclocking på GF108M (`~405–540 MHz`) | PowerMizer `1575 MHz` (ej på Linux 7.x) | **Matchar 390 / `3×` över nouveau** |
| **VRAM-kapacitet & Adressrymd** | **`480 MiB` mappad (`240M` BAR1 + `192M` Upper + `32M` BL-RT + `16M` Z32)** | ~480 MiB | ~480 MiB (ej på Linux 7.x) | **Full paritet** |
| **GPU VRAM-kopieringsbandbredd** | **`11,13 GB/s`** (SM-128b `memcpy128`) · **`4,31 GB/s`** (`0x9039` M2MF) | ~2–4 GB/s vid idle-klocka | ~11 GB/s | **~77 % av fysikalisk DDR3-topp** |
| **FP32 SGEMM (`2048×2048`)** | **`136,45 GFLOPS`** (`125,9 ms`, C & Python) | ~33 GFLOPS (utan full P0) | ~125–140 GFLOPS (ej på Linux 7.x) | **`4,05×` över nouveau · på/över 390** |
| **FP64 DGEMM (`512×512`)** | **`19,77 GFLOPS`** (`13,58 ms`, `78,5 %` av fysikalisk FP64-topp!) | ~5,4 GFLOPS | ~18–20 GFLOPS (ej på Linux 7.x) | **`3,66×` över nouveau · på/över 390** |
| **Modern AI / Transformer på `sm_21`** | **Full Self-Attention + LayerNorm + GELU-MLP (`220,8 µs`, `max_err = 8,57e-8`) + `fermi_cc` v2 (`0,42 ms`)** | Ingen native AI-stack | Ingen modern AI-stack (CUDA 8 EOL) | **Överträffar båda stort** |
| **Hårdvaru-3D (`0x9197` PBR+Z32+TEX+Alpha)** | **`504,8 FPS`** (`1,98 ms` render) · **`270,7 FPS`** (`3,69 ms` med HW M2MF detile) @ `1280×720` | ~40–90 FPS vid stock-klocka | ~200–350 FPS (ej på Linux 7.x) | **Överträffar båda** |
| **Vulkan 1.1 ICD (`libvulkan.so.1`)** | **JA — Äkta Khronos ICD (`libvulkan_fermi.so`) + SPIR-V→`sm_21` Compute & 3D!** | **NEJ** (NVK kräver Turing/Kepler+, aldrig Fermi) | **NEJ** (NVIDIA släppte aldrig Vulkan för Fermi) | **Världsunik på GF108M!** |
| **OpenGL ES 2.0 + EGL 1.4** | **JA (`libGLESv2_fermi.so` + `libEGL_fermi.so`, `0x9197` HW)** | Ja (Mesa `nvc0`) | Ja (ej på Linux 7.x) | **Full hårdvaruparitetsväg** |
| **CUDA Driver API & C-ABI** | **JA (`libfermi.so` `136,43 GFLOPS`, `libcuda_fermi.so` `126,52 GFLOPS`)** | **NEJ** | Ja (CUDA 8, död på Linux 7.x) | **Överträffar båda på Linux 7.x** |
| **Realtidsfönster (Wayland + X11)** | **JA (`fermi-viewer`: `355,5–424,5 FPS` GPU+Detile, `53,5 FPS` live Wayland `wl_shm` + `44,1 FPS` X11 `XShm`, `0` påverkan på `i915`)** | Ja (DRM PRIME) | Trasig på Wayland + Linux 7.x | **Full live-presentation utan `sudo`** |
| **Kodsäkerhet, Determinism & Storlek** | **`32,6 KiB` FASM2-daemon (`0 libc`, `0 RWX`, `2×` bit-exakt), `165/165` filer `<= 200` rader, `10/10` static ELF `0-RWX` / `0-libc` audit** | ~500 K+ rader C i Ring-0 | ~50 MiB stängd binärblob i Ring-0 | **Överlägsen kvalitet & revisionsbarhet** |

---

## 2. Detaljerade Mätresultat per Grind (Live GF108M Kisel)

### Grind G1 — Full Hårdvaru-3D (`0x9197` FERMI_B: Block-Linear RT, `Z32_FLOAT` ZETA, 2D TEX, Blinn-Phong, Alpha)
- **Z32_FLOAT djupocklusion:** Verifierad bit-exakt (`center(near)=(255,25,25,255)` täcker `outer(far)=(25,255,25,255)`).
- **Hårdvaru-2D-texturering (TIC/TSC + `TEX.P.LZ.2D`):** Bilinjär sampling verifierad (`cellA=(214,189,154,255)`, `cellB=(33,89,149,255)`).
- **`1280×720` HD-scen (4 objekt, Early-Z, `TILE_MODE_16GOB`, 20-GPR 100%-beläggnings-FP):**
  - Native GPU-rendering: **`504,8 FPS` (`1,98 ms`)**
  - GPU-rendering + `0x9039` M2MF HW-detile: **`270,7 FPS` (`3,69 ms`)**
  - Pixlar: `lit = 529 724`, `spec = 2 266`, `temp = 65 °C`.
- **Visuellt bevis:** [g1_scene_720p.png](../evidence/g1_scene_720p.png) (`401 KiB`).

### Grind G2 — `480 MiB` VRAM-pool, Hårdvaru-DMA & Automatisk PowerMizer
- **PowerMizer-regulator i `fermi-daemon`:** Auto-boost vid last `540 → 1575 MHz` (`64 °C`), automatisk nedklockning `1575 → 540 MHz` efter `2,1 s` tomgång (`>= 76 °C` mjuk strypning, `>= 82 °C` hård nödvila).
- **480 MiB GPU-adressrymd (`Ch0 PDE[5..10]`):** `400 MiB` distinkt fysiskt DDR3-test (`208 MiB` BAR1 + `192 MiB` Upper) verifierat SHA-256 bit-exakt.
- **Bandbredd:** `0x9039` M2MF DMA (`192 MiB`) = **`4,31 GB/s`** · SM 128-bit `memcpy128_sm21` (`16 MiB`) = **`11,13 GB/s`** (`3,02 ms`) · `0x9039` Linear↔Block-Linear (`640×480`, `kind=0xFE`) = **`1,15 ms`** bit-exakt.

### Grind G3 — Compute (`>= 135` FP32 / `>= 18` FP64), Transformer AI & `fermi_cc` v2
- **FP32 SGEMM (`sgemm128x128_sm21`, `512` trådar/CTA, `K=16` dubbelbuffrad, konfliktfri 4-banks registerbijektion):**
  - `2048×2048`: **`136,45 GFLOPS`** (`125,9 ms`, mål `>= 135`)
  - `1024×1024`: **`126,53 GFLOPS`**
- **FP64 DGEMM (`dgemm4x2_sm21`, 8-ackumulator dubbelbuffrad `64×32×8`):**
  - `512×512`: **`19,77 GFLOPS`** (`13,58 ms`, `78,5 %` av fysikalisk FP64-topp, mål `>= 18`)
- **End-to-End Transformer Self-Attention + LayerNorm + GELU-MLP (`S=64, D=64, H=128`):**
  - **`220,8 µs`** 100 % på GF108M (`softmax`, `layernorm`, `gelu`, `sgemm_rect`), **`max_err = 8,57e-08`** mot FP64 CPU-referens.
- **`fermi_cc` v2:** Konstantvikning, 2D-grid, flertalsutdata och `sum_range`-reduktion — kompileringstid **`0,42 ms`**, bit-exakt på kisel.

### Grind G4 — Nativa C-bibliotek (`libfermi.so` + `libcuda_fermi.so`)
- **`libfermi.so` (`c_bench_fermi`):** SGEMM `2048×2048` = **`136,43 GFLOPS`** (`125,92 ms`), Upper VRAM DMA roundtrip bit-exakt, `0x9197` 3D ZETA+TEX+Detile = **`0,23 ms`**.
- **`libcuda_fermi.so` (`c_cuda_demo`):** `cuInit`/`cuCtxCreate`/`cuMemAlloc`/`cuMemcpyHtoD`/`DtoD`/`DtoH`/`cuModuleLoadData`/`cuLaunchKernel` — SGEMM `1024×1024` = **`126,52 GFLOPS`** (`16,97 ms`, bit-exakt).

### Grind G5 — Äkta Vulkan 1.1 ICD (`libvulkan_fermi.so`) & OpenGL ES 2.0 (`libGLESv2_fermi.so`)
- **Systemets riktiga `/usr/lib/x86_64-linux-gnu/libvulkan.so.1` (`1.3.275`):** Laddade `dist/fermi_icd.json` → `libvulkan_fermi.so` (`Fermi-Servigon GF108M (NVS 5400M)`, PCI `10de:0def`, `480 MiB DEVICE_LOCAL`).
- **Vulkan 1.1 SPIR-V → `sm_21` Compute:** Kompilering av riktig SPIR-V-binär (`0x07230203`, ReLU-FMA över `1024` floats) → bit-exakt live på GF108M.
- **Vulkan 1.1 3D Graphics (`640×480` ZETA+Blinn-Phong):** `lit = 81 699`, `spec = 5 141` → [g5_vulkan_3d.png](../evidence/g5_vulkan_3d.png) (`143 KiB`).
- **OpenGL ES 2.0 + EGL 1.4 (`640×480` texturerad Blinn-Phong):** `lit = 188 962`, `spec = 5 890` → [g5_gles2_3d.png](../evidence/g5_gles2_3d.png) (`165 KiB`).

### Grind G6 — Realtidsfönster på ThinkPad T530 (`fermi-viewer`: Wayland `wl_shm` + X11 `XShm`)
- **Headless `1280×720` (60 roterande bildrutor):** **`355,5 FPS` väggtid (`370,0 FPS` GPU+Detile, `1,43 Mtri/s`)**, `lit = 99 478`.
- **Live Wayland `wl_shm` + `xdg-shell` (`1280×720`, 30 bildrutor):** **`53,5 FPS` live på skärm (`422,5 FPS` GPU+Detile)** via `0,20 ms` GPU `pack_rgb565_2x2_sm21` + SSE4.1 `MOVNTDQA` BAR1 WC-läsning (`2,5×` snabbare än `rep movsq`), `0` påverkan på Intel `i915`.
- **Live X11 `XShm`-fallback (`1280×720`, 10 bildrutor):** **`44,1 FPS` live på skärm (`424,5 FPS` GPU+Detile)**.

### Grind G7 — Servigon OS v0.3-paritet, Säkerhetsrevision & Hygien
- **Microkernel HAL Portability:** `servigon_os.elf` (`25 412 B`) och `servigon_os_fermi.elf` (`29 554 B`) `2×` bit-exakt deterministiska; både `test_servigon_os.py` och `test_servigon_fermi.py` (`CPL=3 → #PF → CPL=0 → CPL=3`, `crc64=0xac28b3262db12664`) **PASS**.
- **Radgräns (`Loc4 <= 200`):** Hela repo (`766` filer, `85 211` rader) = **`0` fel, `0` över gräns** · hela `fermi_drv` (`165` filer `.asm/.inc/.c/.h/.py/.sh`, `20 609` rader) = **`0` fel, `0` över gräns**.
- **Minnessäkerhet & ELF-hygien:** `readelf -lW` visar **`0 RWE`** på samtliga `20/20` ELF-binärer och `.so`-bibliotek; `verify_elf_static` visar **`RWX_MAPPINGS=0 UNLOAD_VERIFIED=1`** på samtliga `10/10` FASM2-binärer.
- **Hygien & Säkert viloläge:** `0` `__pycache__`/`.pyc`, `0` kvarhängande `fermi-daemon`, `/usr/local/libexec/fermi-probe` verifierar `gpcpll=0x00010000` (`540 MHz`), `therm_c=61 °C`, `mmio_writes=0`.

---

## 3. Reproducerbara Kommandon (100 % `0 sudo`)

```bash
# 1. Full radgränskontroll, 2x deterministiskt FASM2-bygge + C-stack + enhetstester
make line-check
make line-check build test

# 2. Samtliga 6 live GF108M kiselgrindar (G1..G6)
make test-gates

# 3. Microkernel HAL Portability Verification
make -C microkernel-port line-check build test

# 4. Kör realtids-3D-fönstret direkt på din ThinkPad T530 (Wayland/X11)
./dist/fermi-daemon \
  /sys/bus/pci/devices/0000:01:00.0/resource0 \
  /sys/bus/pci/devices/0000:01:00.0/resource1_wc /tmp/fermi_drv.sock --live &
./dist/fermi-viewer --width 1280 --height 720 --window-frames 300
```
