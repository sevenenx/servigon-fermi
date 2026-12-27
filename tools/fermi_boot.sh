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
readonly ENGINIT_BIN="/usr/local/libexec/fermi-engine-init"
readonly REBUILD_BIN="/usr/local/libexec/fermi-kmod-rebuild"
readonly LOGBOOK_BIN="/usr/local/libexec/fermi-logbook"
readonly BRIDGE_KO="/usr/local/libexec/fermi_bridge.ko"
readonly VBIOS_ROM="/var/lib/fermi-drv/gf108m_vbios.rom"
readonly LOG_FILE="/var/log/fermi-hw.log"

log_sync() {
    printf '[%s] [fermi-boot] %s\n' "$(date '+%Y-%m-%d %H:%M:%S')" "$*" >> "$LOG_FILE"
    chmod 0644 "$LOG_FILE" 2>/dev/null || true
    sync "$LOG_FILE" 2>/dev/null || sync
}
die() {
    log_sync "ERROR: $*"
    [[ -x "$LOGBOOK_BIN" ]] && "$LOGBOOK_BIN" finish 1 "$*" || true
    echo "fermi-boot: $*" >&2
    exit 1
}
lb() { [[ -x "$LOGBOOK_BIN" ]] && "$LOGBOOK_BIN" "$@" || true; }

if grep -qw 'fermi\.noboot' /proc/cmdline; then
    log_sync "SKIPPED via kernel cmdline flag fermi.noboot"
    lb start "noboot"
    lb finish 0 "SKIPPED via fermi.noboot (Intel i915 failsafe)"
    exit 0
fi

BOOT_MODE="normal"
grep -qw 'fermi\.noevo' /proc/cmdline && BOOT_MODE="noevo"
lb start "$BOOT_MODE"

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
    lb phase "1/4 uio-bind"
    "$HW_HELPER" uio-bind
fi

# Step 2: Run idempotent VBIOS DEVINIT (initializes 1024 MiB DDR3, PTIMER, PMC_ENABLE)
log_sync "Step 2/3: running fermi-devinit on ${PCI_SYS}/resource0"
lb phase "2/4 fermi-devinit"
dev_out="$("$DEVINIT_BIN" "${PCI_SYS}/resource0" "$VBIOS_ROM")"
log_sync "devinit: ${dev_out}"
lb phase "2/4 devinit OK: ${dev_out}"

# Step 2.5 (v6.0): One-shot Channel-0 + FECS/GPCCS + BAR1 setup BEFORE insmod fermi_bridge.ko
# Exits immediately (0 background daemon!) so Ring-0 fermi_bridge.ko v6.0 owns GPU exclusively!
if [[ -x "$ENGINIT_BIN" && -r "${PCI_SYS}/resource1_wc" ]]; then
    log_sync "Step 2.5: one-shot Ring-0 Ch0/FECS pre-init (zero daemon)"
    lb phase "2.5/4 fermi-engine-init (one-shot)"
    "$ENGINIT_BIN" "${PCI_SYS}/resource0" "${PCI_SYS}/resource1_wc" /tmp/.fermi_boot_init.sock --live --init-only \
        && log_sync "fermi-engine-init: OK (Ch0+FECS+BAR1 primed, 0 daemon)" \
        || log_sync "WARN: fermi-engine-init non-zero (continuing safely into KMS)"
fi

# Step 3: Ensure vermagic matches running kernel, then load pure-PRAMIN fermi_bridge.ko
krel="$(uname -r)"
vmag="$(modinfo -F vermagic "$BRIDGE_KO" 2>/dev/null || true)"
if [[ -z "$vmag" || "$vmag" != "${krel} "* ]]; then
    log_sync "Kernel upgrade detected (module='${vmag:-none}', running='${krel}'); auto-rebuilding"
    lb phase "3/4 auto-rebuilding fermi_bridge.ko for ${krel}"
    [[ -x "$REBUILD_BIN" ]] || die "vermagic mismatch for ${krel} and missing ${REBUILD_BIN}"
    "$REBUILD_BIN" "$krel" || die "auto-rebuild of fermi_bridge.ko failed for ${krel}"
fi
log_sync "Step 3/3: loading fermi_bridge.ko"
if [[ "$BOOT_MODE" == "noevo" ]]; then
    log_sync "Safe mode requested via fermi.noevo (loading with no_evo=1)"
    lb phase "3/4 insmod fermi_bridge.ko (no_evo=1)"
    "$HW_HELPER" bridge-load-safe
else
    log_sync "Full pure-PRAMIN EVO=1 mode"
    lb phase "3/4 insmod fermi_bridge.ko (full EVO=1)"
    "$HW_HELPER" bridge-load
fi

lb finish 0 "GF108M initialized + fermi_bridge active (mode=${BOOT_MODE})"
log_sync "COMPLETE: GF108M initialized and fermi_bridge active (/dev/fermi0 + DRM/KMS)"
