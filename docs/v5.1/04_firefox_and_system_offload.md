# Firefox WebGL 2 & Safe System-Wide GF108M GPU Offload

> **Golden Desktop Safety Rule:** On hybrid Optimus laptops (Intel iGPU + NVIDIA GF108M), **never** overwrite system `/usr/lib/x86_64-linux-gnu/libGL.so.1` or `libEGL.so.1`, because GNOME Shell / Mutter relies on Mesa for desktop compositing. `v5.1` routes **Vulkan 1.1+**, **VA-API 1.20**, **VDPAU**, **Wayland EGL**, and **Firefox WebGL 2** cleanly onto GF108M while leaving system Mesa 100 % untouched.

---

## 1. What `v5.1` Adds for Wayland, Firefox & System Offload

1. **Dual-Socket Daemon Listener (`--xdg-sock` + `/tmp/fermi_drv.sock`):**
   - `fermi-daemon` now accepts `--xdg-sock <path>` (e.g. `%t/fermi_drv.sock` under `systemd --user`) alongside `/tmp/fermi_drv.sock` in a single `poll()` loop (`src/fermi_daemon.asm`, `src/fermi_daemon_v51.inc`, `src/fermi_daemon_poll.inc`).
   - `libfermi.so` (`fermi_open` in `src/libs/core/libfermi_ipc_p2_s2.inc`) automatically tries `$FERMI_SOCK`, then `$XDG_RUNTIME_DIR/fermi_drv.sock`, then `/tmp/fermi_drv.sock` — so sandboxed Wayland apps that only see `$XDG_RUNTIME_DIR` connect automatically without extra flags.
2. **100 % Pure FASM2 `libwayland-egl.so.1` (`src/libs/egl/libwayland_egl_fermi.asm`):**
   - Exports the complete standard Wayland EGL ABI (`wl_egl_window_create`, `wl_egl_window_destroy`, `wl_egl_window_resize`, `wl_egl_window_get_attached_size`) as a standalone PIC `.so` in `dist/dropin/libwayland-egl.so.1` (`0` RWX, `0` AVX2).
3. **WebGL 2 / GLES 3.0 Sync & Blit Exports (`src/libs/gles2/libgles2_webgl2.inc`):**
   - Added `glFenceSync`, `glClientWaitSync`, `glDeleteSync`, `glBlitFramebuffer`, `glDrawBuffers`, and `glGetStringi` directly to `dist/dropin/libGLESv2.so.2` so modern WebGL 2 / ANGLE / Gecko render paths resolve required ES 3.0 entry points cleanly.
4. **Zero-Copy DMA-BUF Presentation (`fermi_prime_present_dmabuf`):**
   - Exported from `libfermi.so` (`src/libs/core/libfermi_v51.asm`) so Wayland/GBM clients can present GF108M-rendered buffers via `zwp_linux_dmabuf_v1` without a CPU GTT readback copy.
5. **Safe System Offload Installer (`tools/install_system_offload.sh`) & Desktop Audit (`tools/fermi_desktop_audit.py`):**
   - Installs:
     - `/etc/vulkan/icd.d/fermi_icd.json` → `dist/libvulkan_fermi.so` (Vulkan 1.1+ / DXVK)
     - `/usr/lib/x86_64-linux-gnu/dri/fermi_drv_video.so` → `dist/dropin/fermi_drv_video.so` (VA-API 1.20)
     - `/usr/lib/x86_64-linux-gnu/vdpau/libvdpau_fermi.so.1` → `dist/dropin/libvdpau_fermi.so.1` (VDPAU)
     - `/usr/local/bin/fermi-firefox` (isolated `LD_LIBRARY_PATH` + Wayland + WebRender + VA-API launcher)
   - Leaves `/usr/lib/x86_64-linux-gnu/libGL.so.1` and `libEGL.so.1` **completely untouched** (`--status` and `--uninstall` supported).

---

## 2. Honest Note About Ubuntu Snap Firefox vs Mozilla `.deb` Firefox

On Ubuntu desktops where Firefox is packaged as a **strict-confinement Snap** (`/snap/firefox/...`):
- AppArmor & Snap mount namespaces intentionally block user `LD_LIBRARY_PATH`, `/tmp/fermi_drv.sock`, and custom drop-in EGL/VA-API libraries from outside the snap sandbox.
- **`fermi-firefox` detects this automatically** and informs the user instead of failing silently.
- **To get full GF108M WebGL 2 + VA-API hardware offload in Firefox:**
  1. Install Mozilla's official `.deb` package (`/usr/lib/firefox/firefox`) or tarball (`/opt/firefox/firefox`), OR run Chromium/LibreWolf/Floorp outside strict Snap confinement.
  2. Run `sudo ./tools/install_system_offload.sh --install`.
  3. Launch with `fermi-firefox` (which sets `FERMI_SOCK=$XDG_RUNTIME_DIR/fermi_drv.sock`, `MOZ_ENABLE_WAYLAND=1`, `MOZ_WEBRENDER=1`, `LIBVA_DRIVER_NAME=fermi`, and `LD_LIBRARY_PATH=dist/dropin:dist`).

---

## 3. Safe Usage & Audit Commands

```bash
# Inspect offload status (read-only)
./tools/install_system_offload.sh --status

# Install safe system-wide Vulkan / VA-API / VDPAU + fermi-firefox (leaves GNOME Mesa intact)
sudo ./tools/install_system_offload.sh --install

# Launch individual desktop apps on GF108M without touching the rest of the desktop
fermi-firefox
./tools/fermi_run_app.sh glxgears
./tools/fermi_run_app.sh vkcube

# Remove system-wide offload symlinks cleanly at any time
sudo ./tools/install_system_offload.sh --uninstall
```
