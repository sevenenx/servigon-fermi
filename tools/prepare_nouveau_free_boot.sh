#!/usr/bin/env bash
# Prepare Linux 7.x for 100% nouveau-free bare-metal GF108M (01:00.0) Ring-3 driver.
# Leaves Intel HD 4000 (00:02.0, i915) display completely untouched!
# Usage:
#   sudo ./fermi_drv/tools/prepare_nouveau_free_boot.sh           # enable + update helper
#   sudo ./fermi_drv/tools/prepare_nouveau_free_boot.sh --revert  # restore nouveau
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
BL_CONF="/etc/modprobe.d/blacklist-fermi-nouveau.conf"
KVER="$(uname -r)"

die() { echo "prepare_nouveau_free_boot: $*" >&2; exit 1; }
[[ "$EUID" -eq 0 ]] || die "Run with sudo"

case "${1:---enable}" in
    --enable)
        # 1. Refresh root-owned fermi-hw (adds resource1 BAR1 permission to uio-bind)
        "${SCRIPT_DIR}/install_hw_helper.sh" --install
        # 2. Blacklist nouveau (never touches Intel i915!) & refresh initramfs
        cat > "$BL_CONF" <<'EOF'
# Managed by fermi_drv/tools/prepare_nouveau_free_boot.sh
# Keeps 0000:01:00.0 (NVIDIA GF108M) free for Ring-3 uio_pci_generic driver.
blacklist nouveau
options nouveau modeset=0
EOF
        chmod 0644 "$BL_CONF"
        echo "[fermi-boot] Wrote ${BL_CONF}; updating initramfs for ${KVER}..."
        update-initramfs -u -k "$KVER"
        echo "[fermi-boot] READY! Reboot once (sudo reboot), then after login tell the agent to run:"
        echo "  make -C fermi_drv hw-uio-bind bare-fence-live bare-compute-live"
        ;;
    --revert)
        rm -f "$BL_CONF"
        echo "[fermi-boot] Removed ${BL_CONF}; restoring initramfs for ${KVER}..."
        update-initramfs -u -k "$KVER"
        echo "[fermi-boot] Reverted. Reboot to restore nouveau."
        ;;
    *)
        die "Usage: $0 [--enable|--revert]"
        ;;
esac
