#!/usr/bin/env bash
# /usr/local/libexec/fermi-hw - Least-privilege root-owned helper for GF108M (01:00.0)
# Installed immutable (root:root 0755) via install_hw_helper.sh; exact subcommand allowlist.
set -euo pipefail
export PATH="/usr/sbin:/usr/bin:/sbin:/bin"
umask 022

readonly PCI_DEV="0000:01:00.0"
readonly PCI_SYS="/sys/bus/pci/devices/${PCI_DEV}"
readonly WANT_VID="0x10de"
readonly WANT_DID="0x0def"
readonly PROBE_BIN="/usr/local/libexec/fermi-probe"
readonly VBIOS_BIN="/usr/local/libexec/fermi-vbios-dump"
readonly BRIDGE_KO="/usr/local/libexec/fermi_bridge.ko"
readonly LOG_FILE="/var/log/fermi-hw.log"
readonly DEV_USER="video"

log_sync() {
    printf '[%s] [fermi-hw] %s\n' "$(date '+%Y-%m-%d %H:%M:%S')" "$*" >> "$LOG_FILE"
    chmod 0644 "$LOG_FILE" 2>/dev/null || true
    sync "$LOG_FILE" 2>/dev/null || sync
}
die() { log_sync "ERROR: $*"; echo "fermi-hw: $*" >&2; exit 1; }

verify_gf108() {
    [[ -d "$PCI_SYS" ]] || die "PCI device $PCI_DEV not found"
    local vid did
    vid="$(cat "${PCI_SYS}/vendor")"; did="$(cat "${PCI_SYS}/device")"
    [[ "$vid" == "$WANT_VID" && "$did" == "$WANT_DID" ]] || \
        die "Refusing: $PCI_DEV is ${vid}:${did}, expected ${WANT_VID}:${WANT_DID}"
}

chmod_pci_bars() {
    local nodes=("${PCI_SYS}/resource0" "${PCI_SYS}/resource1")
    [[ -e "${PCI_SYS}/resource1_wc" ]] && nodes+=("${PCI_SYS}/resource1_wc")
    chown "root:${DEV_USER}" "${nodes[@]}"
    chmod 0660 "${nodes[@]}"
}

lock_pci_bars_root_only() {
    local p nodes=()
    for p in resource0 resource1 resource1_wc; do [[ -e "${PCI_SYS}/${p}" ]] && nodes+=("${PCI_SYS}/${p}"); done
    [[ ${#nodes[@]} -gt 0 ]] && chown root:root "${nodes[@]}" && chmod 0600 "${nodes[@]}"
}

chmod_vfio_group() {
    verify_gf108
    [[ -L "${PCI_SYS}/iommu_group" ]] || die "No IOMMU group on $PCI_DEV"
    local grp node
    grp="$(basename "$(readlink -f "${PCI_SYS}/iommu_group")")"
    [[ "$grp" =~ ^[0-9]+$ ]] || die "Invalid IOMMU group: $grp"
    node="/dev/vfio/${grp}"
    [[ -c "$node" ]] || die "VFIO device node missing: $node"
    chown "root:${DEV_USER}" "$node" && chmod 0660 "$node"
    log_sync "granted root:${DEV_USER} 0660 on ${node}"
    echo "fermi-hw: granted root:${DEV_USER} 0660 on ${node}"
}

chmod_uio_dev() {
    verify_gf108
    local udir udev
    for udir in "${PCI_SYS}"/uio/uio*; do
        [[ -d "$udir" ]] || continue
        udev="/dev/$(basename "$udir")"
        chown "root:${DEV_USER}" "$udev" && chmod 0660 "$udev"
        chmod_pci_bars
        log_sync "granted root:${DEV_USER} 0660 on ${udev} + BAR0/BAR1 (BAR3 blocked)"
        echo "fermi-hw: granted root:${DEV_USER} 0660 on ${udev} + BAR0/BAR1 (BAR3 blocked)"
        return 0
    done
    die "No UIO device under ${PCI_SYS}/uio"
}

chmod_bridge_dev() {
    verify_gf108
    local i d n
    for ((i = 0; i < 20; i++)); do [[ -c /dev/fermi0 ]] && break; sleep 0.05; done
    [[ -c /dev/fermi0 ]] || die "/dev/fermi0 did not appear"
    chown "root:${DEV_USER}" /dev/fermi0 && chmod 0660 /dev/fermi0
    for d in "${PCI_SYS}"/drm/card*; do [[ -d "$d" ]] && n="/dev/dri/$(basename "$d")" && [[ -c "$n" ]] && chown root:video "$n" && chmod 0660 "$n"; done
    for d in "${PCI_SYS}"/drm/renderD*; do [[ -d "$d" ]] && n="/dev/dri/$(basename "$d")" && [[ -c "$n" ]] && chown "root:${DEV_USER}" "$n" && chmod 0660 "$n"; done
    lock_pci_bars_root_only
    log_sync "granted root:${DEV_USER} 0660 on /dev/fermi0 + 01:00.0 DRI (BAR0/BAR1/BAR3 locked 0600 root:root)"
    echo "fermi-hw: granted root:${DEV_USER} 0660 on /dev/fermi0 + 01:00.0 DRI (BAR0/BAR1/BAR3 locked 0600 root:root)"
}

cmd_probe() {
    verify_gf108; [[ -x "$PROBE_BIN" ]] || die "Missing probe binary: $PROBE_BIN"
    log_sync "exec probe on ${PCI_SYS}/resource0"
    exec "$PROBE_BIN" "${PCI_SYS}/resource0"
}

cmd_status() {
    verify_gf108
    echo "=== PCI 01:00.0 ==="
    lspci -nnk -s "$PCI_DEV"
    echo "runtime_status=$(cat "${PCI_SYS}/power/runtime_status" 2>/dev/null || echo unknown)"
    if [[ -L "${PCI_SYS}/iommu_group" ]]; then echo "iommu_group=$(basename "$(readlink -f "${PCI_SYS}/iommu_group")")"
    else echo "iommu_group=none (no VT-d; use fermi_bridge or uio_pci_generic)"; fi
    [[ -c /dev/fermi0 ]] && echo "bridge_dev=/dev/fermi0 ($(stat -c '%a %U:%G' /dev/fermi0))" || echo "bridge_dev=none"
    echo "cmdline=$(cat /proc/cmdline)"
}

cmd_dmesg() { dmesg | grep -iE '01:00\.0|fermi_bridge|fermi0|nouveau|vfio|uio|iommu|dmar|nvrm' | tail -n 40 || true; }
cmd_logbook() { exec /usr/local/libexec/fermi-logbook snapshot; }
cmd_dump_vbios() {
    verify_gf108; [[ -x "$VBIOS_BIN" ]] || die "Missing VBIOS helper: $VBIOS_BIN"
    log_sync "exec safe pure-sysfs ACPI+iomem dump"
    exec /usr/bin/python3 -B "$VBIOS_BIN"
}

cmd_pci_reset() {
    verify_gf108; [[ -w "${PCI_SYS}/reset" ]] || die "PCI reset sysfs unavailable"
    log_sync "pci-reset start on ${PCI_DEV}"
    echo 1 > "${PCI_SYS}/reset"
    log_sync "pci-reset done on ${PCI_DEV}"
    [[ -c /dev/fermi0 ]] && chmod_bridge_dev || true
    [[ -d "${PCI_SYS}/uio" ]] && chmod_uio_dev || true
}

bind_driver() {
    local drv="$1" cur=""
    verify_gf108; log_sync "bind_driver $drv start"
    modprobe "$drv"
    [[ -L "${PCI_SYS}/driver" ]] && cur="$(basename "$(readlink -f "${PCI_SYS}/driver")")"
    if [[ "$cur" != "$drv" ]]; then
        [[ -n "$cur" ]] && echo "$PCI_DEV" > "${PCI_SYS}/driver/unbind"
        echo "$drv" > "${PCI_SYS}/driver_override"
        echo "$PCI_DEV" > /sys/bus/pci/drivers_probe
    fi
    log_sync "bind_driver $drv done"
}

unbind_driver() {
    local drv="$1" cur=""
    verify_gf108; log_sync "unbind_driver $drv start"
    [[ -L "${PCI_SYS}/driver" ]] && cur="$(basename "$(readlink -f "${PCI_SYS}/driver")")"
    [[ "$cur" == "$drv" ]] && echo "$PCI_DEV" > "/sys/bus/pci/drivers/${drv}/unbind"
    echo "" > "${PCI_SYS}/driver_override"
    log_sync "unbind_driver $drv done"
    echo "fermi-hw: unbound ${PCI_DEV} from ${drv}"
}

cmd_bridge_load() {
    local cur="" owner extra="${1:-}" krel vmag
    verify_gf108
    [[ -f "$BRIDGE_KO" ]] || die "Missing root-owned ${BRIDGE_KO} (re-run install_hw_helper.sh)"
    owner="$(stat -c '%u:%g' "$BRIDGE_KO")"
    [[ "$owner" == "0:0" ]] || die "Refusing non-root ${BRIDGE_KO} (${owner})"
    krel="$(uname -r)"; vmag="$(modinfo -F vermagic "$BRIDGE_KO" 2>/dev/null || true)"
    [[ -n "$vmag" && "$vmag" == "${krel} "* ]] || die "vermagic mismatch (${vmag:-none}) vs ${krel}; rebuild: make build-kmod && sudo ./tools/install_hw_helper.sh"
    log_sync "bridge-load start (${extra:-full}) sha256=$(sha256sum "$BRIDGE_KO" | awk '{print $1}')"
    [[ -L "${PCI_SYS}/driver" ]] && cur="$(basename "$(readlink -f "${PCI_SYS}/driver")")"
    if [[ -n "$cur" && "$cur" != "fermi_bridge" ]]; then
        echo "$PCI_DEV" > "${PCI_SYS}/driver/unbind"; echo "" > "${PCI_SYS}/driver_override"
    fi
    if ! grep -q '^fermi_bridge ' /proc/modules; then
        [[ -n "$extra" ]] && insmod "$BRIDGE_KO" "$extra" || insmod "$BRIDGE_KO"
    elif [[ -w /sys/module/fermi_bridge/parameters/no_evo ]]; then
        [[ "$extra" == "no_evo=1" ]] && echo 1 > /sys/module/fermi_bridge/parameters/no_evo || echo 0 > /sys/module/fermi_bridge/parameters/no_evo
    fi
    cur=""; [[ -L "${PCI_SYS}/driver" ]] && cur="$(basename "$(readlink -f "${PCI_SYS}/driver")")"
    if [[ "$cur" != "fermi_bridge" ]]; then
        echo "fermi_bridge" > "${PCI_SYS}/driver_override"; echo "$PCI_DEV" > /sys/bus/pci/drivers_probe
    fi
    chmod_bridge_dev; log_sync "bridge-load complete"
}

cmd_bridge_unload() {
    verify_gf108; log_sync "bridge-unload start"
    unbind_driver fermi_bridge
    if grep -q '^fermi_bridge ' /proc/modules; then rmmod fermi_bridge 2>/dev/null || log_sync "rmmod deferred (compositor holds old DRM fd)"; fi
    bind_driver uio_pci_generic; chmod_uio_dev
    log_sync "bridge-unload complete (restored uio_pci_generic)"
}

[[ $# -eq 1 ]] || die "Usage: fermi-hw {probe|status|dmesg|logbook|dump-vbios|pci-reset|uio-bind|uio-unbind|uio-chmod|vfio-bind|vfio-unbind|vfio-chmod|bridge-load|bridge-load-safe|bridge-unload|bridge-chmod}"
log_sync "CMD=$1"
case "$1" in
    probe)            cmd_probe ;;
    status)           cmd_status ;;
    dmesg)            cmd_dmesg ;;
    logbook)          cmd_logbook ;;
    dump-vbios)       cmd_dump_vbios ;;
    pci-reset)        cmd_pci_reset ;;
    uio-bind)         bind_driver uio_pci_generic; chmod_uio_dev ;;
    uio-unbind)       unbind_driver uio_pci_generic ;;
    uio-chmod)        chmod_uio_dev ;;
    vfio-bind)        [[ -L "${PCI_SYS}/iommu_group" ]] || die "No VT-d/IOMMU"; bind_driver vfio-pci; chmod_vfio_group ;;
    vfio-unbind)      unbind_driver vfio-pci ;;
    vfio-chmod)       chmod_vfio_group ;;
    bridge-load)      cmd_bridge_load ;;
    bridge-load-safe) cmd_bridge_load "no_evo=1" ;;
    bridge-unload)    cmd_bridge_unload ;;
    bridge-chmod)     chmod_bridge_dev ;;
    *)                die "Unknown subcommand: $1" ;;
esac
