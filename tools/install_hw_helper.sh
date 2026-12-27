#!/usr/bin/env bash
# One-time explicit installer for least-privilege GF108M (01:00.0) hardware access.
# Logs every step with sync to /var/log/fermi-hw.log so every phase is traceable.
# Usage:
#   sudo ./fermi_drv/tools/install_hw_helper.sh                # install helper + kmod + sudoers + udev + systemd autostart
#   sudo ./fermi_drv/tools/install_hw_helper.sh --no-autostart # install without enabling systemd boot service
#   sudo ./fermi_drv/tools/install_hw_helper.sh --ignore-mutter
#   sudo ./fermi_drv/tools/install_hw_helper.sh --uninstall
#   ./fermi_drv/tools/install_hw_helper.sh --verify            # check status without root
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
DRV_ROOT="$(cd "${SCRIPT_DIR}/.." && pwd)"
PROBE_SRC="${DRV_ROOT}/dist/fermi-probe"
DEVINIT_SRC="${DRV_ROOT}/dist/fermi-devinit"
ENGINIT_SRC="${DRV_ROOT}/dist/fermi-daemon"
BRIDGE_SRC="${DRV_ROOT}/dist/fermi_bridge.ko"
HELPER_SRC="${SCRIPT_DIR}/fermi_hw.sh"; BOOT_SRC="${SCRIPT_DIR}/fermi_boot.sh"
LOGBOOK_SRC="${SCRIPT_DIR}/fermi_logbook.sh"; REBUILD_SRC="${SCRIPT_DIR}/fermi-kernel-postinst.sh"
KMOD_SRC_DIR="${DRV_ROOT}/kmod"
UNIT_SRC="${SCRIPT_DIR}/fermi-bridge-boot.service"
VBIOS_SRC="${SCRIPT_DIR}/vbios_dump.py"
SUMS_FILE="${DRV_ROOT}/dist/SHA256SUMS"

LIBEXEC_DIR="/usr/local/libexec"
PROBE_DST="${LIBEXEC_DIR}/fermi-probe"
DEVINIT_DST="${LIBEXEC_DIR}/fermi-devinit"
ENGINIT_DST="${LIBEXEC_DIR}/fermi-engine-init"
BRIDGE_DST="${LIBEXEC_DIR}/fermi_bridge.ko"
HELPER_DST="${LIBEXEC_DIR}/fermi-hw"; BOOT_DST="${LIBEXEC_DIR}/fermi-boot"
LOGBOOK_DST="${LIBEXEC_DIR}/fermi-logbook"; REBUILD_DST="${LIBEXEC_DIR}/fermi-kmod-rebuild"
KMOD_SRC_DST="/usr/local/src/fermi_bridge"
KHOOK1="/etc/kernel/postinst.d/zz-fermi-bridge"
KHOOK2="/etc/kernel/header_postinst.d/zz-fermi-bridge"
VBIOS_DST="${LIBEXEC_DIR}/fermi-vbios-dump"
UNIT_DST="/etc/systemd/system/fermi-bridge-boot.service"
SUDOERS_DST="/etc/sudoers.d/fermi-hw"
UDEV_DST="/etc/udev/rules.d/99-fermi-gf108.rules"
LOG_FILE="/var/log/fermi-hw.log"
DEV_USER="${SUDO_USER:-$(id -un)}"

log_sync() {
    local ts
    ts="$(date '+%Y-%m-%d %H:%M:%S')"
    printf '[%s] [install] %s\n' "$ts" "$*" | tee -a "$LOG_FILE"
    chmod 0644 "$LOG_FILE" 2>/dev/null || true
    sync "$LOG_FILE" 2>/dev/null || sync
}

die() { echo "install_hw_helper: $*" >&2; exit 1; }

do_verify() {
    local ok=1
    for p in "$PROBE_DST" "$DEVINIT_DST" "$BRIDGE_DST" "$HELPER_DST" "$BOOT_DST" "$LOGBOOK_DST" "$VBIOS_DST" "$UDEV_DST" "$UNIT_DST"; do
        if [[ -s "$p" ]]; then
            echo "[OK] $p ($(stat -c '%sB %a %U:%G' "$p"))"
        else
            echo "[MISSING/EMPTY] $p"
            ok=0
        fi
    done
    echo "[INFO] fermi-bridge-boot.service: $(systemctl is-enabled fermi-bridge-boot.service 2>/dev/null || echo disabled)"
    "${SCRIPT_DIR}/install_grub_failsafe.sh" --verify || ok=0
    if sudo -n "$HELPER_DST" status >/dev/null 2>&1; then
        echo "[OK] passwordless sudo -n $HELPER_DST status works"
    else
        echo "[NOT READY] passwordless sudo -n $HELPER_DST not active yet"
        ok=0
    fi
    [[ "$ok" -eq 1 ]]
}

do_uninstall() {
    [[ "$EUID" -eq 0 ]] || die "Run with sudo to uninstall"
    systemctl disable fermi-bridge-boot.service 2>/dev/null || true
    rm -f "$SUDOERS_DST" "$UDEV_DST" "$UNIT_DST" "$HELPER_DST" "$BOOT_DST" "$LOGBOOK_DST" "$REBUILD_DST" "$PROBE_DST" "$DEVINIT_DST" "$BRIDGE_DST" "$VBIOS_DST" "$KHOOK1" "$KHOOK2"
    rm -rf "$KMOD_SRC_DST"
    [[ -x "${SCRIPT_DIR}/install_grub_failsafe.sh" ]] && "${SCRIPT_DIR}/install_grub_failsafe.sh" --uninstall || true
    systemctl daemon-reload 2>/dev/null || true
    udevadm control --reload-rules 2>/dev/null || true
    sync
    echo "[fermi-hw] Uninstalled cleanly."
}

do_install() {
    [[ "$EUID" -eq 0 ]] || die "Run once with: sudo $0"
    [[ "$DEV_USER" =~ ^[a-z_][a-z0-9_-]*$ ]] || die "Invalid DEV_USER: $DEV_USER"
    [[ -x "$PROBE_SRC" && -x "$DEVINIT_SRC" ]] || die "Build first: make -C ${DRV_ROOT} build"
    [[ -f "$SUMS_FILE" ]] || die "Missing ${SUMS_FILE}"

    log_sync "START install for DEV_USER=${DEV_USER}"
    (cd "${DRV_ROOT}/dist" && grep -E '  (fermi-probe|fermi-devinit)$' SHA256SUMS | sha256sum -c - >/dev/null) || \
        die "SHA-256 check failed for fermi-probe or fermi-devinit"

    log_sync "Installing binaries into ${LIBEXEC_DIR}"
    install -d -o root -g root -m 0755 "$LIBEXEC_DIR"
    install -o root -g root -m 0755 "$PROBE_SRC" "$PROBE_DST"
    install -o root -g root -m 0755 "$DEVINIT_SRC" "$DEVINIT_DST"
    [[ -x "$ENGINIT_SRC" ]] && install -o root -g root -m 0755 "$ENGINIT_SRC" "$ENGINIT_DST"
    sed "s|^readonly DEV_USER=.*|readonly DEV_USER=\"${DEV_USER}\"|" "$HELPER_SRC" > "${HELPER_DST}.tmp"
    install -o root -g root -m 0755 "${HELPER_DST}.tmp" "$HELPER_DST"
    rm -f "${HELPER_DST}.tmp"
    install -o root -g root -m 0755 "$BOOT_SRC" "$BOOT_DST"
    install -o root -g root -m 0755 "$LOGBOOK_SRC" "$LOGBOOK_DST"
    install -o root -g root -m 0755 "$REBUILD_SRC" "$REBUILD_DST"
    install -o root -g root -m 0755 "$VBIOS_SRC" "$VBIOS_DST"
    if [[ -d "$KMOD_SRC_DIR" ]]; then
        rm -rf "$KMOD_SRC_DST"
        install -d -o root -g root -m 0755 "$KMOD_SRC_DST/kmod" "$KMOD_SRC_DST/tools"
        install -o root -g root -m 0644 "${KMOD_SRC_DIR}"/*.asm "${KMOD_SRC_DIR}"/*.inc "${KMOD_SRC_DIR}"/*.h "${KMOD_SRC_DIR}/Makefile" "$KMOD_SRC_DST/kmod/"
        install -o root -g root -m 0644 "${SCRIPT_DIR}"/{build_kmod_fasm2,fasm2_elf_obj,gen_kmod_offsets,gen_kmod_offsets_ext}.py "$KMOD_SRC_DST/tools/"
        if [[ -d "/home/${DEV_USER}/.local/share/usb-text/fasm2" ]]; then
            rm -rf "${LIBEXEC_DIR}/fasm2-dist" "${LIBEXEC_DIR}/fasm2"
            cp -a "/home/${DEV_USER}/.local/share/usb-text/fasm2" "${LIBEXEC_DIR}/fasm2-dist"
            chown -R root:root "${LIBEXEC_DIR}/fasm2-dist"
            ln -sf "${LIBEXEC_DIR}/fasm2-dist/fasm2" "${LIBEXEC_DIR}/fasm2"
        fi
        install -d -o root -g root -m 0755 /etc/kernel/postinst.d /etc/kernel/header_postinst.d
        ln -sf "$REBUILD_DST" "$KHOOK1"
        ln -sf "$REBUILD_DST" "$KHOOK2"
        log_sync "Installed 100% FASM2 kernel auto-rebuild sources (${KMOD_SRC_DST}) + postinst hooks"
    fi
    if [[ -f "$BRIDGE_SRC" ]]; then
        log_sync "Installing Ring-0 micro-bridge ${BRIDGE_DST} (sha256=$(sha256sum "$BRIDGE_SRC" | awk '{print $1}'))"
        install -o root -g root -m 0644 "$BRIDGE_SRC" "$BRIDGE_DST"
    fi
    if [[ -f "$UNIT_SRC" ]]; then
        install -o root -g root -m 0644 "$UNIT_SRC" "$UNIT_DST"
        systemctl daemon-reload 2>/dev/null || true
        if [[ "${NO_AUTOSTART:-0}" -eq 1 ]]; then
            systemctl disable fermi-bridge-boot.service 2>/dev/null || true
            log_sync "Installed ${UNIT_DST} (autostart disabled via --no-autostart)"
        else
            systemctl enable fermi-bridge-boot.service 2>/dev/null || true
            log_sync "Installed and enabled systemd boot autostart (${UNIT_DST})"
        fi
    fi

    log_sync "Writing udev rules ${UDEV_DST}"
    local mutter_tag=""
    if [[ "${IGNORE_MUTTER:-0}" -eq 1 ]]; then
        mutter_tag='TAG+="mutter-device-ignore", '
    fi
    cat > "$UDEV_DST" <<EOF
# Auto-grant ${DEV_USER} access to NVIDIA GF108M (0000:01:00.0) Bridge/DRM/UIO/VFIO nodes
KERNEL=="fermi0", SUBSYSTEM=="fermi_bridge", GROUP="${DEV_USER}", MODE="0660"
SUBSYSTEM=="drm", KERNELS=="0000:01:00.0", DRIVERS=="fermi_bridge", ${mutter_tag}TAG+="uaccess", GROUP="${DEV_USER}", MODE="0660"
ACTION=="add|bind", SUBSYSTEM=="pci", KERNEL=="0000:01:00.0", ATTR{vendor}=="0x10de", ATTR{device}=="0x0def", DRIVER=="fermi_bridge", RUN+="${HELPER_DST} bridge-chmod"
ACTION=="add|bind", SUBSYSTEM=="pci", KERNEL=="0000:01:00.0", ATTR{vendor}=="0x10de", ATTR{device}=="0x0def", DRIVER=="vfio-pci", RUN+="${HELPER_DST} vfio-chmod"
ACTION=="add|bind", SUBSYSTEM=="pci", KERNEL=="0000:01:00.0", ATTR{vendor}=="0x10de", ATTR{device}=="0x0def", DRIVER=="uio_pci_generic", RUN+="${HELPER_DST} uio-chmod"
EOF
    chown root:root "$UDEV_DST"
    chmod 0644 "$UDEV_DST"
    udevadm control --reload-rules 2>/dev/null || true

    log_sync "Validating and installing sudoers ${SUDOERS_DST}"
    local tmp_sudo
    tmp_sudo="$(mktemp /tmp/fermi-hw-sudoers.XXXXXX)"
    trap 'rm -f "$tmp_sudo"' EXIT
    cat > "$tmp_sudo" <<EOF
# Least-privilege GF108M (0000:01:00.0) hardware helper (exact subcommands only)
${DEV_USER} ALL=(root) NOPASSWD: ${HELPER_DST} probe, \\
    ${HELPER_DST} status, \\
    ${HELPER_DST} dmesg, \\
    ${HELPER_DST} logbook, \\
    ${HELPER_DST} dump-vbios, \\
    ${HELPER_DST} pci-reset, \\
    ${HELPER_DST} uio-bind, \\
    ${HELPER_DST} uio-unbind, \\
    ${HELPER_DST} vfio-bind, \\
    ${HELPER_DST} vfio-unbind, \\
    ${HELPER_DST} bridge-load, \\
    ${HELPER_DST} bridge-load-safe, \\
    ${HELPER_DST} bridge-unload
EOF
    visudo -cf "$tmp_sudo" >/dev/null || die "visudo validation failed; aborting"
    install -o root -g root -m 0440 "$tmp_sudo" "$SUDOERS_DST"
    rm -f "$tmp_sudo"
    trap - EXIT

    if [[ "${NO_GRUB:-0}" -ne 1 && -x "${SCRIPT_DIR}/install_grub_failsafe.sh" ]]; then
        log_sync "Configuring 1s visible GRUB menu + Fermi Failsafe entries"
        "${SCRIPT_DIR}/install_grub_failsafe.sh" --install
    fi

    sync
    log_sync "Synced all installed files; self-testing pure read-only status (zero HW I/O)"
    sudo -u "$DEV_USER" sudo -n "$HELPER_DST" status
    log_sync "INSTALL COMPLETE (log saved at ${LOG_FILE})"
}

case "${1:---install}" in
    --install)       do_install ;;
    --no-autostart)  NO_AUTOSTART=1 do_install ;;
    --no-grub)       NO_GRUB=1 do_install ;;
    --ignore-mutter) IGNORE_MUTTER=1 do_install ;;
    --uninstall)     do_uninstall ;;
    --verify)        do_verify ;;
    *)               die "Usage: $0 [--install|--no-autostart|--no-grub|--ignore-mutter|--uninstall|--verify]" ;;
esac
