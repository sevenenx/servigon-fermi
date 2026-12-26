#!/usr/bin/env bash
# /usr/local/libexec/fermi-kmod-rebuild - Rebuild 100% FASM2 fermi_bridge.ko for target kernel
# Triggered by /etc/kernel/{postinst.d,header_postinst.d}/zz-fermi-bridge or fermi-boot.
set -euo pipefail
export PATH="/usr/sbin:/usr/bin:/sbin:/bin"
umask 022

readonly SRC_DIR="/usr/local/src/fermi_bridge"
readonly DST_KO="/usr/local/libexec/fermi_bridge.ko"
readonly LOG_FILE="/var/log/fermi-hw.log"
KVER="${1:-$(uname -r)}"
KDIR="/lib/modules/${KVER}/build"

log_sync() {
    printf '[%s] [fermi-kmod-rebuild] %s\n' "$(date '+%Y-%m-%d %H:%M:%S')" "$*" >> "$LOG_FILE"
    chmod 0644 "$LOG_FILE" 2>/dev/null || true
    sync "$LOG_FILE" 2>/dev/null || sync
}

[[ -d "${SRC_DIR}/kmod" && -f "${SRC_DIR}/tools/build_kmod_fasm2.py" ]] || exit 0
[[ -d "$KDIR" ]] || { log_sync "SKIP ${KVER}: headers missing at ${KDIR}"; exit 0; }

cur_vm="$(modinfo -F vermagic "$DST_KO" 2>/dev/null || true)"
if [[ -n "$cur_vm" && "$cur_vm" == "${KVER} "* ]]; then
    exit 0
fi

tmp_dir="$(mktemp -d /tmp/fermi-kmod-build.XXXXXX)"
trap 'rm -rf "$tmp_dir"' EXIT
cp -a "${SRC_DIR}/." "${tmp_dir}/"

log_sync "START 100% FASM2 rebuild fermi_bridge.ko for ${KVER} (was: ${cur_vm:-none})"
new_ko="${tmp_dir}/fermi_bridge.ko"
if ! FASM2=/usr/local/libexec/fasm2 python3 -B "${tmp_dir}/tools/build_kmod_fasm2.py" "$KDIR" "$new_ko" >> "$LOG_FILE" 2>&1; then
    log_sync "ERROR: FASM2 kmod build failed for ${KVER}"
    exit 1
fi

new_vm="$(modinfo -F vermagic "$new_ko" 2>/dev/null || true)"
[[ -n "$new_vm" && "$new_vm" == "${KVER} "* ]] || {
    log_sync "ERROR: built module vermagic mismatch (${new_vm:-none}) for ${KVER}"
    exit 1
}

install -o root -g root -m 0644 "$new_ko" "${DST_KO}.new"
mv -f "${DST_KO}.new" "$DST_KO"
sync
log_sync "COMPLETE: installed 100% FASM2 ${DST_KO} for ${KVER} (sha256=$(sha256sum "$DST_KO" | awk '{print $1}'))"
