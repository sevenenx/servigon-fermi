#!/usr/bin/env bash
# install_system_offload.sh - Safe System-Wide GF108M GPU Offload Installer (v5.1)
# Installs Vulkan 1.1+ ICD, VA-API 1.20, VDPAU & fermi-firefox WITHOUT touching
# system libGL.so.1 / libEGL.so.1 (so GNOME Shell / Mutter stays 100% crash-proof!).
set -euo pipefail

DRV_ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
DIST="$DRV_ROOT/dist"
DROPIN="$DIST/dropin"
ACTION="${1:---install}"

VK_ICD="/etc/vulkan/icd.d/fermi_icd.json"
VA_DST="/usr/lib/x86_64-linux-gnu/dri/fermi_drv_video.so"
VDP_DST="/usr/lib/x86_64-linux-gnu/vdpau/libvdpau_fermi.so.1"
FF_WRAP="/usr/local/bin/fermi-firefox"

status_report() {
    echo "=== Fermi 6.0 System Offload Status ==="
    for p in "$VK_ICD" "$VA_DST" "$VDP_DST" "$FF_WRAP"; do
        if [[ -e "$p" || -L "$p" ]]; then
            echo "  [INSTALLED] $p"
        else
            echo "  [absent]    $p"
        fi
    done
    echo "  [SAFE]      System /usr/lib/x86_64-linux-gnu/libGL.so.1 & libEGL.so.1 untouched (GNOME Shell safe)"
}

if [[ "$ACTION" == "--status" ]]; then
    status_report
    exit 0
fi

if [[ "$EUID" -ne 0 ]]; then
    echo "install_system_offload: run with sudo: sudo $0 [--install|--uninstall|--status]" >&2
    exit 1
fi

if [[ "$ACTION" == "--uninstall" ]]; then
    rm -f "$VK_ICD" "$VA_DST" "$VDP_DST" "$FF_WRAP"
    echo "[fermi-offload] Removed system-wide Vulkan/VA-API/VDPAU offload links."
    status_report
    exit 0
fi

if [[ "$ACTION" != "--install" ]]; then
    echo "Usage: sudo $0 [--install|--uninstall|--status]" >&2
    exit 2
fi

for req in "$DIST/libvulkan_fermi.so" "$DROPIN/fermi_drv_video.so" \
           "$DROPIN/libvdpau_fermi.so.1" "$DIST/libfermi.so"; do
    if [[ ! -f "$req" ]]; then
        echo "[fermi-offload] Missing build artifact: $req (run: make build)" >&2
        exit 1
    fi
done

mkdir -p /etc/vulkan/icd.d /usr/lib/x86_64-linux-gnu/dri /usr/lib/x86_64-linux-gnu/vdpau /usr/local/bin

cat > "$VK_ICD" <<EOF
{
  "file_format_version": "1.0.0",
  "ICD": {
    "library_path": "$DIST/libvulkan_fermi.so",
    "api_version": "1.1.0"
  }
}
EOF
chmod 644 "$VK_ICD"

ln -sf "$DROPIN/fermi_drv_video.so" "$VA_DST"
ln -sf "$DROPIN/libvdpau_fermi.so.1" "$VDP_DST"

cat > "$FF_WRAP" <<EOF
#!/usr/bin/env bash
set -euo pipefail
FF_BIN=""
for cand in /usr/lib/firefox/firefox /opt/firefox/firefox /usr/local/firefox/firefox; do
    [[ -x "\$cand" ]] && { FF_BIN="\$cand"; break; }
done
if [[ -z "\$FF_BIN" ]]; then
    if command -v firefox >/dev/null 2>&1 && [[ "\$(readlink -f "\$(command -v firefox)")" == *snap* ]]; then
        echo "[fermi-firefox] Ubuntu Snap Firefox uses strict confinement (blocks user LD_LIBRARY_PATH)." >&2
        echo "[fermi-firefox] Install Mozilla .deb Firefox or /opt/firefox for full GF108M WebGL2+VAAPI offload." >&2
        exec env MOZ_ENABLE_WAYLAND=1 firefox "\$@"
    fi
    FF_BIN="\$(command -v firefox)"
fi
SOCK="\${FERMI_SOCK:-\${XDG_RUNTIME_DIR:-/tmp}/fermi_drv.sock}"
[[ -S "\$SOCK" ]] || SOCK="/tmp/fermi_drv.sock"
export FERMI_SOCK="\$SOCK"
export FERMI_SHADER_DIR="$DIST"
export VK_ICD_FILENAMES="$VK_ICD"
export VK_DRIVER_FILES="$VK_ICD"
export LIBVA_DRIVERS_PATH="$DROPIN"
export LIBVA_DRIVER_NAME="fermi"
export VDPAU_DRIVER="fermi"
export VDPAU_DRIVER_PATH="$DROPIN"
export MOZ_ENABLE_WAYLAND=1
export MOZ_WEBRENDER=1
export MOZ_X11_EGL=1
export MOZ_DISABLE_RDD_SANDBOX=1
export LD_LIBRARY_PATH="$DROPIN:$DIST\${LD_LIBRARY_PATH:+:\$LD_LIBRARY_PATH}"
exec "\$FF_BIN" "\$@"
EOF
chmod 755 "$FF_WRAP"

echo "[fermi-offload] System-wide GF108M offload installed safely!"
status_report
