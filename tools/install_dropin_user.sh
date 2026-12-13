#!/usr/bin/env bash
# install_dropin_user.sh - Zero-sudo drop-in installer/uninstaller for Fermi-Servigon v4.0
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
    rm -f "$BIN_DIR/fermi-run" "$BIN_DIR/fermi-smi" "$BIN_DIR/fermi-viewer" \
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

# 2. Install systemd --user unit for multi-client fermi-daemon v2
cat > "$UNIT_FILE" <<EOF
[Unit]
Description=Fermi-Servigon GF108M Ring-3 Multi-Client GPU Daemon v2.0
After=graphical-session.target

[Service]
Type=simple
ExecStartPre=/bin/rm -f /tmp/fermi_drv.sock
ExecStart=$DIST/fermi-daemon /sys/bus/pci/devices/0000:01:00.0/resource0 /sys/bus/pci/devices/0000:01:00.0/resource1_wc /tmp/fermi_drv.sock --live
ExecStop=$DIST/fermi-client /tmp/fermi_drv.sock --shutdown
Restart=on-failure
RestartSec=1

[Install]
WantedBy=default.target
EOF
systemctl --user daemon-reload >/dev/null 2>&1 || true

# 3. Install PRIME-like fermi-run wrapper + fermi-smi + fermi-viewer in ~/.local/bin
cat > "$BIN_DIR/fermi-run" <<EOF
#!/usr/bin/env bash
set -euo pipefail
if [[ \$# -lt 1 ]]; then
    echo "Usage: fermi-run <command> [args...]" >&2
    exit 2
fi
SOCK="\${FERMI_SOCK:-/tmp/fermi_drv.sock}"
if ! "$DIST/fermi-smi" --sock "\$SOCK" --json >/dev/null 2>&1; then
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
ln -sf "$DIST/fermi-smi" "$BIN_DIR/fermi-smi"
ln -sf "$DIST/fermi-viewer" "$BIN_DIR/fermi-viewer"
ln -sf "$DIST/fermi-display" "$BIN_DIR/fermi-display"

echo "[fermi-dropin] Installed (0 sudo):"
echo "  - $BIN_DIR/fermi-run"
echo "  - $BIN_DIR/fermi-smi -> $DIST/fermi-smi"
echo "  - $BIN_DIR/fermi-viewer -> $DIST/fermi-viewer"
echo "  - $BIN_DIR/fermi-display -> $DIST/fermi-display"
echo "  - $ICD_DIR/fermi_icd.json"
echo "  - $UNIT_FILE"
