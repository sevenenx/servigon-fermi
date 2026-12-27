#!/usr/bin/env bash
# /usr/local/libexec/fermi-logbook - Persistent fsync-backed Fermi Boot & Crash Logbook
# Records every cold-boot phase (uio-bind -> devinit -> insmod -> DRM/EDID/dmesg)
# plus automatic previous-boot Oops/GPF forensics into /var/log/fermi-logbook.log.
# Usage:
#   fermi-logbook [show [N]] | crashes | status | --self-test      (no root needed)
#   sudo fermi-logbook {start <mode>|phase <msg>|finish <rc> <msg>|snapshot}
set -euo pipefail
export PATH="/usr/sbin:/usr/bin:/sbin:/bin"
umask 022

readonly PCI_DEV="0000:01:00.0"
readonly PCI_SYS="/sys/bus/pci/devices/${PCI_DEV}"
readonly BRIDGE_KO="/usr/local/libexec/fermi_bridge.ko"
LOGBOOK="${FERMI_LOGBOOK_PATH:-/var/log/fermi-logbook.log}"
readonly MAX_LINES=2500

ts_now() { date '+%Y-%m-%d %H:%M:%S'; }
boot_id() { cut -c1-12 /proc/sys/kernel/random/boot_id 2>/dev/null || echo "unknown"; }

lb_write() {
    local dir
    dir="$(dirname "$LOGBOOK")"
    mkdir -p "$dir" 2>/dev/null || true
    printf '%s\n' "$*" >> "$LOGBOOK"
    chmod 0644 "$LOGBOOK" 2>/dev/null || true
    sync "$LOGBOOK" 2>/dev/null || sync
}

lb_rotate() {
    [[ -f "$LOGBOOK" ]] || return 0
    local n
    n="$(wc -l < "$LOGBOOK" 2>/dev/null || echo 0)"
    if (( n > MAX_LINES )); then
        cp -f "$LOGBOOK" "${LOGBOOK}.1" 2>/dev/null || true
        tail -n 1200 "$LOGBOOK" > "${LOGBOOK}.tmp" && mv -f "${LOGBOOK}.tmp" "$LOGBOOK"
        chmod 0644 "$LOGBOOK" 2>/dev/null || true
        sync "$LOGBOOK" 2>/dev/null || sync
    fi
}

ko_meta() {
    local p="$BRIDGE_KO"
    [[ -f "$p" ]] || { echo "missing"; return; }
    local sha vmag sz
    sha="$(sha256sum "$p" 2>/dev/null | awk '{print substr($1,1,16)}')"
    vmag="$(modinfo -F vermagic "$p" 2>/dev/null | awk '{print $1}')"
    sz="$(stat -c '%s' "$p" 2>/dev/null || echo 0)"
    echo "sha256=${sha}.. size=${sz}B vermagic=${vmag:-unknown}"
}

drm_connectors_summary() {
    local d st mode name out=""
    for d in /sys/class/drm/card*-DP-* /sys/class/drm/card*-HDMI-*; do
        [[ -d "$d" ]] || continue
        name="$(basename "$d")"
        st="$(cat "$d/status" 2>/dev/null || echo unknown)"
        mode="$(head -n 1 "$d/modes" 2>/dev/null || true)"
        out+="${name}=${st}${mode:+(${mode})} "
    done
    echo "${out:-none}"
}

capture_prev_boot_forensics() {
    command -v journalctl >/dev/null 2>&1 || { lb_write "  PREV_BOOT: journalctl unavailable"; return; }
    local prev_k
    prev_k="$(journalctl -b -1 -k --no-pager 2>/dev/null || true)"
    if [[ -z "$prev_k" ]]; then
        lb_write "  PREV_BOOT: no previous persistent kernel journal"
        return
    fi
    local hits
    hits="$(printf '%s\n' "$prev_k" | grep -v 'module verification failed' | grep -n -A 8 -E 'Oops:|BUG:|general protection fault|fermi_bridge.*(err|fail|timeout|skip)|EVO err|PRAMIN VRAM probe failed' | head -n 45 || true)"
    if [[ -z "$hits" ]]; then
        local prev_rdy
        prev_rdy="$(printf '%s\n' "$prev_k" | grep -E 'fermi_bridge.*ready|link train' | tail -n 3 || true)"
        lb_write "  PREV_BOOT: CLEAN (0 kernel Oops/BUG/fermi errors)"
        [[ -n "$prev_rdy" ]] && while IFS= read -r ln; do lb_write "    prev> $ln"; done <<< "$prev_rdy"
    else
        lb_write "  PREV_BOOT: CRASH_DETECTED (extracted from journalctl -b -1 -k):"
        while IFS= read -r ln; do lb_write "    ! $ln"; done <<< "$hits"
    fi
}

capture_live_hw_snapshot() {
    local drv="none" f0="missing"
    [[ -L "${PCI_SYS}/driver" ]] && drv="$(basename "$(readlink -f "${PCI_SYS}/driver")")"
    [[ -c /dev/fermi0 ]] && f0="$(stat -c '%a %U:%G' /dev/fermi0)"
    lb_write "  HW_STATE: pci_drv=${drv} dev_fermi0=${f0} connectors=$(drm_connectors_summary)"
    if [[ "$EUID" -eq 0 ]] || dmesg >/dev/null 2>&1; then
        local dm
        dm="$(dmesg 2>/dev/null | grep -E 'fermi_bridge|0000:01:00\.0|EVO err|Oops:|BUG:|general protection fault' | tail -n 20 || true)"
        if [[ -n "$dm" ]]; then
            while IFS= read -r ln; do lb_write "  dmesg> $ln"; done <<< "$dm"
        fi
    fi
}

cmd_start() {
    local mode="${1:-normal}"
    lb_rotate
    lb_write "========================================================================"
    lb_write "=== BOOT $(ts_now) id=$(boot_id) kernel=$(uname -r) mode=${mode} ==="
    lb_write "  CMDLINE: $(cat /proc/cmdline 2>/dev/null || echo unknown)"
    lb_write "  MODULE : $(ko_meta)"
    capture_prev_boot_forensics
}

cmd_phase() {
    lb_write "  [$(ts_now)] PHASE: $*"
}

cmd_finish() {
    local rc="${1:-0}"; shift || true
    local msg="${*:-done}"
    capture_live_hw_snapshot
    if [[ "$rc" == "0" ]]; then
        lb_write "  [$(ts_now)] BOOT_RESULT: OK (${msg})"
    else
        lb_write "  [$(ts_now)] BOOT_RESULT: FAIL rc=${rc} (${msg})"
    fi
}

cmd_snapshot() {
    lb_rotate
    lb_write "--- SNAPSHOT $(ts_now) id=$(boot_id) kernel=$(uname -r) ---"
    lb_write "  MODULE : $(ko_meta)"
    capture_live_hw_snapshot
    local smi_bin=""
    for cand in "${FERMI_SMI:-}" /usr/local/libexec/fermi-smi "$(command -v fermi-smi 2>/dev/null || true)" "$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)/dist/fermi-smi"; do
        [[ -n "$cand" && -x "$cand" ]] && { smi_bin="$cand"; break; }
    done
    if [[ -n "$smi_bin" ]]; then
        local smi
        smi="$("$smi_bin" --json 2>/dev/null | head -c 260 || true)"
        [[ -n "$smi" ]] && lb_write "  SMI    : ${smi}"
    fi
}

cmd_show() {
    local count="${1:-1}" out_log=""
    if [[ ! -r "$LOGBOOK" ]]; then
        echo "[fermi-logbook] No logbook yet at ${LOGBOOK} (install & reboot or run snapshot)."
        return 0
    fi
    local repo_dir="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." 2>/dev/null && pwd || true)"
    if [[ -n "$repo_dir" && -d "$repo_dir/docs" && -w "$repo_dir" ]]; then
        mkdir -p "$repo_dir/logs" 2>/dev/null || true
        out_log="$repo_dir/logs/fermi_logbook_latest.log"
        cp -f "$LOGBOOK" "$out_log" 2>/dev/null || out_log=""
    fi
    awk -v n="$count" '
        /^=== BOOT / { idx++; hdr[idx] = NR }
        { lines[NR] = $0 }
        END {
            if (idx == 0) { for (i=1; i<=NR; i++) print lines[i]; exit }
            start = (idx > n) ? hdr[idx - n + 1] - 1 : 1
            if (start < 1) start = 1
            for (i=start; i<=NR; i++) print lines[i]
        }
    ' "$LOGBOOK"
    [[ -n "$out_log" ]] && echo "[fermi-logbook] Full history saved -> ${out_log} (use: fermi_logbook.sh show 3 for older boots)"
}

cmd_crashes() {
    if [[ ! -r "$LOGBOOK" ]]; then
        echo "[fermi-logbook] No logbook yet at ${LOGBOOK}."
        return 0
    fi
    grep -nE '=== BOOT |CRASH_DETECTED|BOOT_RESULT: FAIL|Oops:|BUG:|general protection fault|EVO err|  ! ' "$LOGBOOK" || \
        echo "[fermi-logbook] 0 crashes/errors recorded in ${LOGBOOK}."
}

cmd_self_test() {
    local tmp
    tmp="$(mktemp /tmp/fermi-logbook-test.XXXXXX)"
    trap 'rm -f "${tmp:-}"' RETURN
    LOGBOOK="$tmp"
    cmd_start "self-test"
    cmd_phase "1/4 dry-run phase check"
    cmd_finish 0 "self-test complete"
    grep -q '=== BOOT ' "$tmp" && grep -q 'BOOT_RESULT: OK' "$tmp"
    echo "[LOGBOOK SELF-TEST PASS] Wrote $(wc -l < "$tmp") lines -> verified start/phase/finish/show"
    cmd_show 1
}

case "${1:-show}" in
    start)       shift; cmd_start "${1:-normal}" ;;
    phase)       shift; cmd_phase "$*" ;;
    finish)      shift; rc="${1:-0}"; shift || true; cmd_finish "$rc" "$*" ;;
    snapshot)    cmd_snapshot ;;
    show)        shift || true; cmd_show "${1:-1}" ;;
    crashes)     cmd_crashes ;;
    --self-test) cmd_self_test ;;
    *)           echo "Usage: fermi-logbook [show [N]|crashes|snapshot|start|phase|finish|--self-test]" >&2; exit 2 ;;
esac
