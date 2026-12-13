#!/usr/bin/env bash
# /usr/local/libexec/fermi-boot - Safe cold-boot GF108M DEVINIT + fermi_bridge.ko loader
# Invoked by fermi-bridge-boot.service before display-manager.service.
# Escape hatch: add 'fermi.noboot' to the Linux kernel command line in GRUB.
set -euo pipefail
export PATH="/usr/sbin:/usr/bin:/sbin:/bin"
umask 022

readonly PCI_DEV="0000:01:00.0"
readonly PCI_SYS="/sys/bus/pci/devices/${PCI_DEV}"
readonly WANT_VID="0x10de"
readonly WANT_DID="0x0def"
readonly HW_HELPER="/usr/local/libexec/fermi-hw"
readonly DEVINIT_BIN="/usr/local/libexec/fermi-devinit"
readonly VBIOS_ROM="/var/lib/fermi-drv/gf108m_vbios.rom"
readonly LOG_FILE="/var/log/fermi-hw.log"

log_sync() {
    printf '[%s] [fermi-boot] %s\n' "$(date '+%Y-%m-%d %H:%M:%S')" "$*" >> "$LOG_FILE"
    chmod 0644 "$LOG_FILE" 2>/dev/null || true
    sync "$LOG_FILE" 2>/dev/null || sync
}
die() { log_sync "ERROR: $*"; echo "fermi-boot: $*" >&2; exit 1; }

if grep -qw 'fermi\.noboot' /proc/cmdline; then
    log_sync "SKIPPED via kernel cmdline flag fermi.noboot"
    exit 0
fi

[[ -d "$PCI_SYS" ]] || die "PCI device $PCI_DEV missing"
vid="$(cat "${PCI_SYS}/vendor")"; did="$(cat "${PCI_SYS}/device")"
[[ "$vid" == "$WANT_VID" && "$did" == "$WANT_DID" ]] || \
    die "Refusing: $PCI_DEV is ${vid}:${did}, expected ${WANT_VID}:${WANT_DID}"

[[ -x "$HW_HELPER" ]] || die "Missing $HW_HELPER"
[[ -x "$DEVINIT_BIN" ]] || die "Missing $DEVINIT_BIN"
[[ -r "$VBIOS_ROM" ]] || die "Missing VBIOS ROM $VBIOS_ROM"

# Abort cleanly if nouveau somehow bound before us
if [[ -L "${PCI_SYS}/driver" ]]; then
    cur="$(basename "$(readlink -f "${PCI_SYS}/driver")")"
    if [[ "$cur" == "nouveau" ]]; then
        die "Refusing: nouveau is bound to $PCI_DEV (blacklist nouveau first)"
    fi
fi

log_sync "START cold-boot bring-up on ${PCI_DEV}"

# Step 1: Enable PCI device cleanly via uio_pci_generic (BAR3 stays 0600 root:root)
if [[ ! -L "${PCI_SYS}/driver" ]] || [[ "$(basename "$(readlink -f "${PCI_SYS}/driver")")" != "fermi_bridge" ]]; then
    log_sync "Step 1/3: binding uio_pci_generic for cold-boot BAR0 access"
    "$HW_HELPER" uio-bind
fi

# Step 2: Run idempotent VBIOS DEVINIT (initializes 1024 MiB DDR3, PTIMER, PMC_ENABLE)
log_sync "Step 2/3: running fermi-devinit on ${PCI_SYS}/resource0"
dev_out="$("$DEVINIT_BIN" "${PCI_SYS}/resource0" "$VBIOS_ROM")"
log_sync "devinit: ${dev_out}"

# Step 3: Load zero-BAR3 pure-PRAMIN fermi_bridge.ko v4.2 (EVO=1, 60 FPS dirty-span)
log_sync "Step 3/3: loading fermi_bridge.ko (full pure-PRAMIN EVO=1)"
"$HW_HELPER" bridge-load

log_sync "COMPLETE: GF108M initialized and fermi_bridge active (/dev/fermi0 + DRM/KMS)"
