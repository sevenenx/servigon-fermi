; =============================================================================
; fermi_smi.asm - 100% Pure FASM2 GF108M GPU Telemetry Monitor (nvidia-smi)
; =============================================================================
format ELF64
include 'pic_abi.inc'

extrn getenv
extrn strcmp
extrn printf
extrn fprintf
extrn stderr
extrn fermi_open
extrn fermi_close
extrn fermi_mem_info
extrn fermi_stats
extrn fermi_bridge_stat
extrn fermi_daemon_info
extrn snprintf
extrn readlink
extrn strstr

section '.rodata' align 8
plobj k_env_sock
    db 'FERMI_SOCK', 0
pendobj k_env_sock
plobj k_def_sock
    db '/tmp/fermi_drv.sock', 0
pendobj k_def_sock
plobj k_arg_sock
    db '--sock', 0
pendobj k_arg_sock
plobj k_arg_json
    db '--json', 0
pendobj k_arg_json
plobj k_err_conn
    db 'fermi-smi: cannot connect to fermi-daemon at %s', 10, 0
pendobj k_err_conn
plobj k_err_rpc
    db 'fermi-smi: telemetry RPC failed', 10, 0
pendobj k_err_rpc
plobj k_pm_ap0
    db 'AUTO(P0)', 0
pendobj k_pm_ap0
plobj k_pm_a17
    db 'AUTO(17MHz)', 0
pendobj k_pm_a17
plobj k_pm_aid
    db 'AUTO(IDLE)', 0
pendobj k_pm_aid
plobj k_pm_lp0
    db 'LOCK(P0)', 0
pendobj k_pm_lp0
plobj k_pm_di
    db 'DEEP_IDLE', 0
pendobj k_pm_di
plobj k_pm_id
    db 'IDLE', 0
pendobj k_pm_id
plobj k_v106
    db '1.06V', 0
pendobj k_v106
plobj k_v084
    db '0.84V', 0
pendobj k_v084
plobj k_v091
    db '0.91V', 0
pendobj k_v091
plobj k_br_r0
    db 'Full Ring-0DRM', 0
pendobj k_br_r0
plobj k_br_msi
    db 'Ring-0 MSI/DMA', 0
pendobj k_br_msi
plobj k_br_dma
    db 'Ring-0 DMA', 0
pendobj k_br_dma
plobj k_br_uio
    db 'Ring-3 UIO', 0
pendobj k_br_uio
plobj k_fmt_proc
    db '/proc/%u/exe', 0
pendobj k_fmt_proc
plobj k_deleted
    db ' (deleted)', 0
pendobj k_deleted
plobj k_warn_stale
    db '[WARN] Stale/deleted fermi-daemon PID %u (ABI 0x%04x, expected 0x%04x) - run: make reload-daemon', 10, 0
pendobj k_warn_stale
plobj k_fmt_json
    db '{"device":"NVIDIA GF108M (NVS 5400M)","pci":"0000:01:00.0",'
    db '"mhz":%u,"therm_c":%u,"pm":"%s","clients":%u,'
    db '"vram_used_bytes":%llu,"vram_total_bytes":%llu,'
    db '"gtt_used_bytes":%llu,"gtt_total_bytes":%llu,'
    db '"bridge_active":%u,"msi_armed":%u,"irq_count":%llu,'
    db '"launches":%llu,"dmas":%u,"gpu_ms":%.3f,'
    db '"pid":%u,"abi":"0x%04x","resets":%llu,"stale":%u}', 10, 0
pendobj k_fmt_json
plobj k_fmt_tbl
    db '+-------------------------------------------------------------------------+', 10
    db '| Fermi-Servigon SMI v6.1   Bridge: %-14s   100%% Pure FASM2     |', 10
    db '+-------------------------------+------------------+----------------------+', 10
    db '| GPU 0: NVIDIA GF108M NVS5400M | PCI 0000:01:00.0 | Arch: Fermi sm_21    |', 10
    db '| Clock: %4u MHz (%s) Power: %-11s | Temp: %2u C | Clients: %2u/16 |', 10
    db '| VRAM : %6.1f / %5.1f MiB     | Launches: %-6llu | DMAs: %-6u         |', 10
    db '| GTT  : %6.1f / %5.1f MiB     | MSI IRQs: %-6llu | Total: %5.1f MiB     |', 10
    db '| GPU Active Time: %10.2f ms | Resets: %-4llu     | RWX: 0  Nouveau: 0%%  |', 10
    db '+-------------------------------+------------------+----------------------+', 10, 0
pendobj k_fmt_tbl
align 8
plobj k_inv_mib
    dq 0x3EB0000000000000       ; 1.0 / 1048576.0
pendobj k_inv_mib
plobj k_inv_1e6
    dq 0x3EB0C6F7A0B5ED8D       ; 1.0e-6
pendobj k_inv_1e6

section '.text' executable align 16

; int main(int argc, char **argv)
; Locals (5 callee=40B, sub rsp, 440 -> 480B 16B-aligned):
;  [rsp+0]=mi(40B), [rsp+40]=st(32B), [rsp+72]=br(40B), [rsp+112]=did(16B),
;  [rsp+128]=stale(4B), [rsp+136]=proc_path(48B), [rsp+184]=exe_link(256B)
pfunc main
    push rbx
    push r12
    push r13
    push r14
    push r15
    sub rsp, 440
    mov r12d, edi               ; argc
    mov r13, rsi                ; argv
    lea rdi, [k_env_sock]
    call PLT.getenv
    mov r14, rax                ; sock
    xor r15d, r15d              ; json_mode = 0
    mov ebx, 1                  ; i = 1
.arg_loop:
    cmp ebx, r12d
    jge .arg_done
    mov rdi, [r13 + rbx*8]
    lea rsi, [k_arg_sock]
    call PLT.strcmp
    test eax, eax
    jnz .chk_json
    lea eax, [rbx + 1]
    cmp eax, r12d
    jge .arg_next
    inc ebx
    mov r14, [r13 + rbx*8]
    jmp .arg_next
.chk_json:
    mov rdi, [r13 + rbx*8]
    lea rsi, [k_arg_json]
    call PLT.strcmp
    test eax, eax
    jnz .arg_next
    mov r15d, 1
.arg_next:
    inc ebx
    jmp .arg_loop
.arg_done:
    mov rdi, r14                ; NULL -> auto-detect Full Ring-0 /dev/fermi0 -> XDG -> /tmp
    call PLT.fermi_open
    test rax, rax
    jnz .open_ok
    test r14, r14
    jnz .err_p
    lea r14, [k_def_sock]
.err_p:
    mov rax, [GOT.stderr]
    mov rdi, [rax]
    lea rsi, [k_err_conn]
    mov rdx, r14
    xor eax, eax
    call PLT.fprintf
    mov eax, 1
    jmp .ret

include 'fermi_smi_s2.inc'
