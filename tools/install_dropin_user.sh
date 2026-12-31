#!/usr/bin/env bash
# install_dropin_user.sh - Zero-sudo drop-in installer/uninstaller for Fermi-Servigon v5.1
set -euo pipefail

DRV_ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
DIST="$DRV_ROOT/dist"
DROPIN="$DIST/dropin"
BIN_DIR="$HOME/.local/bin"
ICD_DIR="$HOME/.config/vulkan/icd.d"
UNIT_DIR="$HOME/.config/systemd/user"
UNIT_FILE="$UNIT_DIR/fermi-daemon.service"

if [[ "${1:-}" == "--uninstall" ]]; then
    systemctl --user stop fermi-daemon.service >/dev/null 2>&1 || true
    rm -f "$BIN_DIR/fermi-run" "$BIN_DIR/fermi-firefox" "$BIN_DIR/fermi-smi" "$BIN_DIR/fermi-viewer" \
          "$BIN_DIR/fermi-display" "$ICD_DIR/fermi_icd.json" "$UNIT_FILE"
    systemctl --user daemon-reload >/dev/null 2>&1 || true
    echo "[fermi-dropin] Uninstalled user drop-in files (0 sudo)."
    exit 0
fi

for req in "$DIST/fermi-daemon" "$DIST/fermi-smi" "$DIST/fermi-viewer" "$DIST/fermi-display" \
           "$DIST/libvulkan_fermi.so" "$DROPIN/libEGL.so.1" "$DROPIN/libgbm.so.1" \
           "$DROPIN/libGLESv2.so.2" "$DROPIN/libGL.so.1" "$DROPIN/libcuda.so.1" \
           "$DROPIN/fermi_drv_video.so" "$DROPIN/libvdpau_fermi.so.1"; do
    if [[ ! -e "$req" ]]; then
        echo "[fermi-dropin] Missing build artifact: $req (run: make -C fermi_drv build)" >&2
        exit 1
    fi
done

mkdir -p "$BIN_DIR" "$ICD_DIR" "$UNIT_DIR"

# 1. Install Vulkan 1.1+ WSI ICD user manifest
cat > "$ICD_DIR/fermi_icd.json" <<EOF
{
  "file_format_version": "1.0.0",
  "ICD": {
    "library_path": "$DIST/libvulkan_fermi.so",
    "api_version": "1.1.0"
  }
}
EOF

# 2. v6.0 Full Ring-0 needs ZERO fermi-daemon when fermi_bridge.ko v6.0 is loaded!
# Stop legacy user daemon cleanly if running on v6.0; keep fallback unit only for v5.x.
if [[ -r /dev/fermi0 ]] && python3 -B -c "import fcntl,os,struct; fd=os.open('/dev/fermi0',os.O_RDONLY); b=bytearray(88); fcntl.ioctl(fd,0x80584601,b); os.close(fd); raise SystemExit(0 if (struct.unpack_from('<I',b,48)[0]&0x20) else 1)" 2>/dev/null; then
    systemctl --user disable --now fermi-daemon.service >/dev/null 2>&1 || true
    rm -f "$UNIT_FILE"
    systemctl --user daemon-reload >/dev/null 2>&1 || true
    echo "[fermi-dropin] Ring-0 v6.0 detected: disabled legacy fermi-daemon.service (0 daemon RAM!)"
else
cat > "$UNIT_FILE" <<EOF
[Unit]
Description=Fermi-Servigon GF108M Fallback GPU Daemon (v5.x compat)
ConditionPathExists=!/dev/fermi0
After=graphical-session.target

[Service]
Type=simple
ExecStartPre=/bin/rm -f /tmp/fermi_drv.sock %t/fermi_drv.sock
ExecStart=$DIST/fermi-daemon /sys/bus/pci/devices/0000:01:00.0/resource0 /sys/bus/pci/devices/0000:01:00.0/resource1_wc /tmp/fermi_drv.sock --live --xdg-sock %t/fermi_drv.sock
ExecStop=$DIST/fermi-client /tmp/fermi_drv.sock --shutdown-only
KillSignal=SIGTERM
TimeoutStopSec=5
Restart=on-failure
RestartSec=1

[Install]
WantedBy=default.target
EOF
systemctl --user daemon-reload >/dev/null 2>&1 || true
fi

# 3. Install PRIME-like fermi-run wrapper + fermi-smi + fermi-viewer in ~/.local/bin
cat > "$BIN_DIR/fermi-run" <<EOF
#!/usr/bin/env bash
set -euo pipefail
if [[ \$# -lt 1 ]]; then
    echo "Usage: fermi-run <command> [args...]" >&2
    exit 2
fi
SOCK="\${FERMI_SOCK:-/tmp/fermi_drv.sock}"
if [[ ! -c /dev/fermi0 ]] && ! "$DIST/fermi-smi" --sock "\$SOCK" --json >/dev/null 2>&1; then
    if command -v systemctl >/dev/null 2>&1 && [[ -f "$UNIT_FILE" ]]; then
        systemctl --user restart fermi-daemon.service >/dev/null 2>&1 || true
    fi
    for _ in \$(seq 1 60); do
        "$DIST/fermi-smi" --sock "\$SOCK" --json >/dev/null 2>&1 && break
        sleep 0.05
    done
    if ! "$DIST/fermi-smi" --sock "\$SOCK" --json >/dev/null 2>&1; then
        rm -f "\$SOCK"
        "$DIST/fermi-daemon" /sys/bus/pci/devices/0000:01:00.0/resource0 /sys/bus/pci/devices/0000:01:00.0/resource1_wc "\$SOCK" --live >/tmp/fermi_daemon_user.log 2>&1 &
        for _ in \$(seq 1 60); do
            "$DIST/fermi-smi" --sock "\$SOCK" --json >/dev/null 2>&1 && break
            sleep 0.05
        done
    fi
fi
export FERMI_SOCK="\$SOCK"
export FERMI_SHADER_DIR="$DIST"
export VK_ICD_FILENAMES="$ICD_DIR/fermi_icd.json"
export VK_DRIVER_FILES="$ICD_DIR/fermi_icd.json"
export GBM_BACKENDS_PATH="$DROPIN"
export LIBVA_DRIVERS_PATH="$DROPIN"
export LIBVA_DRIVER_NAME="fermi"
export VDPAU_DRIVER="fermi"
export VDPAU_DRIVER_PATH="$DROPIN"
export LD_LIBRARY_PATH="$DROPIN:$DIST\${LD_LIBRARY_PATH:+:\$LD_LIBRARY_PATH}"
exec "\$@"
EOF
chmod +x "$BIN_DIR/fermi-run"
cat > "$BIN_DIR/fermi-firefox" <<'EOF'
#!/usr/bin/env bash
set -euo pipefail
FF_BIN=""
for cand in /usr/lib/firefox/firefox /opt/firefox/firefox /usr/local/firefox/firefox; do
    [[ -x "$cand" ]] && { FF_BIN="$cand"; break; }
done
if [[ -z "$FF_BIN" ]]; then
    if command -v firefox >/dev/null 2>&1 && [[ "$(readlink -f "$(command -v firefox)")" == *snap* ]]; then
        echo "[fermi-firefox] Detected Ubuntu Snap Firefox (strict confinement blocks user LD_LIBRARY_PATH)." >&2
        echo "[fermi-firefox] For full GF108M WebGL2/VA-API/Vulkan offload, install official Mozilla .deb Firefox" >&2
        echo "[fermi-firefox] or tarball in /opt/firefox. Launching Snap Firefox with Wayland+VAAPI hints..." >&2
        exec env MOZ_ENABLE_WAYLAND=1 firefox "$@"
    fi
    FF_BIN="$(command -v firefox)"
fi
export MOZ_ENABLE_WAYLAND=1 MOZ_WEBRENDER=1 MOZ_X11_EGL=1
export MOZ_DISABLE_RDD_SANDBOX=1 LIBVA_DRIVER_NAME=fermi
exec "$HOME/.local/bin/fermi-run" "$FF_BIN" "$@"
EOF
chmod +x "$BIN_DIR/fermi-firefox"
ln -sf "$DIST/fermi-smi" "$BIN_DIR/fermi-smi"
ln -sf "$DIST/fermi-viewer" "$BIN_DIR/fermi-viewer"
ln -sf "$DIST/fermi-display" "$BIN_DIR/fermi-display"

# 4. Version-neutral consumer symlink + pkg-config (Enhancement #4)
SHARE_DIR="$HOME/.local/share/servigon-fermi"
PC_DIR="$HOME/.local/lib/pkgconfig"
mkdir -p "$SHARE_DIR" "$PC_DIR"
ln -sfn "$DRV_ROOT" "$SHARE_DIR/current"
cat > "$PC_DIR/servigon-fermi.pc" <<EOF
prefix=$SHARE_DIR/current
libdir=\${prefix}/dist
includedir=\${prefix}/include
Name: servigon-fermi
Description: Unofficial Driver for NVIDIA Fermi GF108M (Full Ring-0 Pure FASM2)
Version: 6.2.0
Libs: -L\${libdir} -Wl,-rpath,\${libdir} -lfermi
Cflags: -I\${includedir}
EOF

echo "[fermi-dropin] Installed (0 sudo):"
echo "  - $BIN_DIR/fermi-run"
echo "  - $BIN_DIR/fermi-smi -> $DIST/fermi-smi"
echo "  - $BIN_DIR/fermi-viewer -> $DIST/fermi-viewer"
echo "  - $BIN_DIR/fermi-display -> $DIST/fermi-display"
echo "  - $SHARE_DIR/current -> $DRV_ROOT"
echo "  - $PC_DIR/servigon-fermi.pc"
echo "  - $ICD_DIR/fermi_icd.json"
echo "  - $UNIT_FILE"
