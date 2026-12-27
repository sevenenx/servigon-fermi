# `/dev/dri/renderD*` Render Node, Cold-Boot Handoff & Zero-Daemon Upgrade

---

## 1. Standard Linux DRM Render Node (`/dev/dri/renderD*`)

`fermi_bridge.ko v6.0` registers `DRIVER_GEM | DRIVER_MODESET | DRIVER_ATOMIC | DRIVER_RENDER` along with `fermi_drm_open`, `fermi_drm_postclose`, and `7` `DRM_RENDER_ALLOW` driver ioctls (`0x40..0x46`):

| DRM IOCTL | Hex | Struct Size | Function |
|---|---:|---:|---|
| `DRM_IOCTL_FERMI_PM_CTL` | `0xC0186440` | `24 B` | Ring-0 PowerMizer (`17 / 540 / 1575 MHz`) & `75 °C` thermal status |
| `DRM_IOCTL_FERMI_SUBMIT` | `0xC0386441` | `56 B` | Direct GPFIFO pushbuffer submit (sync or async fence token) |
| `DRM_IOCTL_FERMI_USERPTR_DMA` | `0xC0286442` | `40 B` | Zero-copy `pin_user_pages_fast` scatter-gather `0x9039` M2MF DMA |
| `DRM_IOCTL_FERMI_FENCE_WAIT` | `0xC0186443` | `24 B` | Adaptive spin + kernel MSI `wait_queue` fence sync |
| `DRM_IOCTL_FERMI_VRAM_ALLOC` | `0xC0206444` | `32 B` | Per-FD `480 MiB` VRAM heap allocation |
| `DRM_IOCTL_FERMI_VRAM_FREE` | `0x40106445` | `16 B` | Release per-FD VRAM allocation (auto-reclaimed on close/`SIGKILL`) |
| `DRM_IOCTL_FERMI_GPU_STAT` | `0x80606446` | `96 B` | Full live Ring-0 SMI telemetry (`ABI 0x0600`) |

Because `/dev/dri/renderD*` is Linux's standard unprivileged GPU render node, `libfermi.so v6.0`, OpenGL 4.5, Vulkan 1.1+ DXVK, VA-API 1.20, VDPAU, Wayland clients, and Firefox can talk directly to GF108M without any socket path or user daemon.

---

## 2. Clean Cold-Boot Handoff (`fermi-boot`, Zero Background Daemon)

During early boot (before display-manager start), `/usr/local/libexec/fermi-boot` runs in four audited steps logged to `/var/log/fermi-logbook/`:

1. **Step 1 (`uio-bind`):** Cleanly enables PCI `0000:01:00.0` (while keeping `resource3`/BAR3 locked `0600 root:root`).
2. **Step 2 (`fermi-devinit`):** Executes idempotent GF108M VBIOS DEVINIT (DDR3, PTIMER, PMC).
3. **Step 2.5 (`fermi-engine-init --live --init-only`):** Runs once in `~100 ms` **before** `fermi_bridge.ko` loads to initialize Channel-0/BAR1 page tables, FECS/GPCCS Falcons, and `0x90C0`/`0x9039`/`0x9197` bindings, then **exits immediately (`0` resident daemon!)**.
4. **Step 3 (`insmod fermi_bridge.ko`):** Loads `27`-module pure FASM2 `fermi_bridge.ko v6.0`, arms MSI IRQ, brings up dual `1920×1200@60 Hz` DisplayPort KMS, and assumes 100 % exclusive Ring-0 ownership of the GPU.

---

## 3. Automatic Zero-Daemon Switch & Failsafe Rollback

- Running `./tools/install_dropin_user.sh` after booting `6.0` detects capability bit `0x20` (`FERMI_CAP_RING0_ENGINE`) on `/dev/fermi0` and automatically disables the legacy user `fermi-daemon.service` (`0` background daemon processes!).
- `libfermi.so v6.0` and `fermi-smi v6.0` remain 100 % backward-compatible with `v5.x` sockets (whenever an explicit `--sock` / `FERMI_SOCK` is passed or when running on an older `v5.x` kernel).
- The **1-second visible GRUB menu** (`fermi.noboot` for pure Intel iGPU failsafe, `fermi.noevo` for compute/bridge-only failsafe) and persistent **`fermi-logbook`** remain active on every install.
