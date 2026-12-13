# Chapter 1 — Safe Ring-3 Bring-Up, VBIOS/Thermal & GPU MMU

*Part of the [GPU Driver Engineering Playbook](../GPU_DRIVER_ENGINEERING_PLAYBOOK.md).*

---

## 1. Safe Ring-3 Hardware Access Without Kernel Modules

On modern Linux (`6.x` and `7.x`), you do **not** need a custom kernel module to drive a PCIe GPU from userspace:

1. **Why `uio_pci_generic` instead of VFIO?**
   VFIO requires hardware IOMMU (`VT-d` / `AMD-Vi`). On laptops like the ThinkPad T530 (Ivy Bridge without VT-d enabled for the dGPU), `iommu_group` is absent. Linux's built-in `uio_pci_generic` driver binds cleanly to `0000:01:00.0` (`10de:0def`), enables PCI Bus Master (`COMMAND.BME`), and exposes:
   - `/sys/bus/pci/devices/0000:01:00.0/resource0` — **BAR0 (`16 MiB` MMIO registers)**, mapped `PROT_READ | PROT_WRITE, MAP_SHARED` (uncached UC).
   - `/sys/bus/pci/devices/0000:01:00.0/resource1_wc` — **BAR1 (`256 MiB` VRAM aperture)**, mapped **Write-Combining (WC)** for high-speed streaming uploads.
2. **Eliminating `sudo` in the Engineering Loop:**
   Running `sudo` for every test run is both dangerous and slow. Instead, we ran **one** setup script ([install_hw_helper.sh](../../tools/install_hw_helper.sh)) that installs:
   - `/etc/udev/rules.d/99-fermi-gf108.rules` — grants `sr` RW permissions on `resource0` and `resource1_wc` whenever `0000:01:00.0` binds to `uio_pci_generic`.
   - `/usr/local/libexec/fermi-probe` — a `2,450 B` pure FASM2 `STRICT_RO` probe (`mmio_writes = 0` guaranteed at compile time).
   - Crash-proof persistent logging to `/var/log/fermi-hw.log` with `sync` after every critical transition.
3. **Hybrid / Optimus Safety Invariant:**
   The ThinkPad T530 desktop compositor runs exclusively on Intel HD 4000 (`00:02.0`, `i915`). By blacklisting `nouveau` (`prepare_nouveau_free_boot.sh`) and NEVER touching `00:02.0`, even a total GF108M PGRAPH fault cannot crash the user's graphical session!

### Golden Rule #1: Always Build `STRICT_RO` First
Before performing a single MMIO write on any new GPU, write a read-only probe ([fermi_probe.asm](../../src/fermi_probe.asm)) that verifies:
- `PMC_BOOT_0` (`0x000000`): confirms silicon identity (`0x0c1780a1` → chipset `0xC1` GF108, stepping `A1`).
- `PTIMER` (`0x009400` / `0x009410`): two consecutive reads confirm monotonic GPU clock progression (`delta_ns > 0`).
- `PTOP` (`0x022430`–`0x022438`) & `PFB_CSTATUS` (`0x10020C`): confirms GPCs (`1`), TPCs (`2`), FBPs (`1`), VRAM (`512 MiB`).
- `PTHERM` (`0x020400`): confirms die temperature sensor (`therm_c` in °C).
- `GPCPLL` (`0x137000` / `0x137004`): confirms active `M, N, P` divisors before touching clocks.

---

## 2. Cold-Boot VBIOS DEVINIT, Clocks & Closed-Loop Thermal Control

When `nouveau` is blacklisted, the dGPU boots into whatever state the BIOS/UEFI left it in (often uninitialized engines or minimal P12 clocks). Our FASM2 DEVINIT & PowerMizer subsystem ([fermi_devinit.asm](../../src/fermi_devinit.asm), [fermi_clk.inc](../../src/fermi_clk.inc), [fermi_volt.inc](../../src/fermi_volt.inc)) handles cold bring-up safely:

1. **VBIOS Extraction & Script Execution:**
   Read the 64 KiB VBIOS ROM from PRAMIN (`0x700000` / PROM `0x300000`), locate the `BIT` (`0xB8FF` `"BIT"`) header, parse `INIT` script tables, and execute register/PLL/memory-timing opcodes cleanly (`fermi_devinit_ops.inc`, `fermi_devinit_exec.inc`, `fermi_devinit_exec2.inc`).
2. **Safe VBIOS-Verified P-States (GF108M):**
   Never invent arbitrary PLL multipliers or voltages! Extract the exact OEM VBIOS voltage/clock table (`vbios_dump.py`):
   - **Safe Idle (P8):** `540 MHz` shader (`270 MHz` GPC), `0.85 V` (`M=9, N=35, P=1` / safe boot clock).
   - **VBIOS P0 Boost:** `1575 MHz` shader (`787.5 MHz` GPC), `1.0625 V` via GPIO PWM/VID (`fermi_volt.inc`).
   - **Transition Rule:** Always raise voltage **before** raising frequency, and lower frequency **before** lowering voltage — with a 2 ms regulator settling delay (`nanosleep`).
3. **Automatic PowerMizer & Thermal Watchdog (`fermi_daemon_poll.inc`):**
   Every daemon `poll()` cycle checks GPU idle time and die temperature (`0x020400`):
   - **Auto-Boost:** Any compute launch, 3D pushbuffer, or DMA wakes GF108M from `540 MHz` to `1575 MHz` in `< 2 ms`.
   - **Auto-Idle:** After `1.5 s` with zero GPU submissions, automatically drops back to `540 MHz` idle.
   - **Soft Thermal Throttle (`>= 76 °C`):** Steps clocks down to protect laptop thermals.
   - **Hard Emergency Idle (`>= 82 °C`):** Forces `540 MHz` idle until cooled.

---

## 3. Physical VRAM, PRAMIN & 40-Bit Two-Level GPU MMU

Because we have **no VT-d / IOMMU**, we use **100 % VRAM-resident structures** (never DMA'ing to unpinned host physical RAM!). This is both simpler AND 100 % immune to host memory corruption!

### PRAMIN Sliding Window ([fermi_pramin.inc](../../src/fermi_pramin.inc))
- Writing `phys_addr >> 16` to `NV_PBUS_BAR0_WINDOW` (`0x001700`) maps any `1 MiB` slice of physical `512 MiB` VRAM into BAR0 offset `0x700000..0x7FFFFF`.
- We use PRAMIN for low-frequency control structures: Instance Blocks, Page Directory (`PDB`), Page Tables (`SPT`/`LPT`), RAMFC, and Upper VRAM (`256–448 MiB`, beyond the `256 MiB` BAR1 aperture!).

### 40-Bit Virtual Address Map (`fermi_mmu.inc` & `fermi_daemon_rt.inc`)

GF108M's 2-level MMU divides each 40-bit GPU VA into a `128 MiB` Page Directory Entry (`PDE[0..2047]`), pointing to either a **Large Page Table (`LPT`, `128 KiB` pages)** or a **Small Page Table (`SPT`, `4 KiB` pages)**:

| GPU VA Range | Size | Page Size | Storage Type (`PTE`) | Purpose |
|---|---|---|---|---|
| `0x20000000..0x201FFFFF` | `2 MiB` | `4 KiB` SPT | `0x00` (Pitch) | GPFIFO, USERD, Semaphores, `CODE` (`0x20100000`), CB0s (`0x20140000..300`), TIC/TSC (`0x20180000..90000`) |
| `0x20200000..0x20FFFFFF` | `14 MiB` | `128 KiB` LPT | `0xDB` / `0xFE` (**Tiled!**) | `0x9197` 16GOB Block-Linear Color RT (`0x20200000`) & Z32 Depth Buffer (`0x20800000`) |
| `0x28000000..0x36FFFFFF` | `240 MiB` | `128 KiB` LPT | `0x00` (Pitch, BAR1 WC) | Dynamic Multi-Client BAR1 Heap (`OP_ALLOC`, fast WC host upload) |
| `0x38000000..0x43FFFFFF` | `192 MiB` | `128 KiB` LPT | `0x00` (Pitch, Upper VRAM) | Extended Upper VRAM Heap (`OP_ALLOC flag=1`, total **`480 MiB`** usable!) |

### Critical Lesson: Block-Linear `storage_type` in PTEs!
On Fermi (and virtually all modern NVIDIA/AMD GPUs), **tiling is not just a 3D register bit — it is enforced by the MMU PTE!**
- Setting `0x0814 = 0x40` (`16GOB` Block-Linear) on the 3D color target or `0x0FEC = 0x40` on the Z32 depth buffer will silently produce garbage or MMU faults unless the backing PTEs carry the matching hardware `storage_type` (`0xFE` for 32-bit generic color, `0xDB` for Z32 depth!).
- Always flush the GPU MMU TLB (`0x100CBC = 0x00000001`, poll `0x100C80` bit 0) after modifying any PDE/PTE!

---

*Next: [Chapter 2 — Command Rings, Engines, ISA Optimization & Shader Compilers](02_engines_isa_perf.md).*
