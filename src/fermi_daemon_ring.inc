; =============================================================================
; fermi_daemon_ring.inc - 252-Slot BAR1-WC Async Ring, LPT Filler & Therm Guard
; =============================================================================

; fd_fill_lpt(rdi=lpt_vram, rsi=vram_phys_base, edx=start_idx, ecx=count)
; fd_fill_lpt_kind(..., r8d=pte_storage_kind) - kind=0x00 linear, 0xFE BL, 0x7B Z32
fd_fill_lpt:
    xor r8d, r8d
fd_fill_lpt_kind:
    push rbx
    push r12
    push r13
    push r14
    push r15
    mov r12, rdi
    mov r13, rsi
    mov r14d, edx
    mov ebx, ecx
    mov r15d, r8d
    and r15d, 0xFF
    shl r15, 36                              ; GF100 PTE bits [43:36] = storage kind
.lp:
    test ebx, ebx
    jz .done
    mov rdi, r13
    mov esi, GF100_TARGET_VRAM
    mov edx, GF100_PTE_PRESENT
    call fermi_pte_encode
    or rax, r15
    mov rdx, rax
    lea rdi, [hal_ctx]
    lea rsi, [r12 + r14*8]
    call pramin_wr64
    add r13, 0x20000                         ; +128 KiB
    inc r14
    dec ebx
    jmp .lp
.done:
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    ret

; fd_pb_slot_cpu() -> rax = CPU BAR1 ptr to current 1 KiB PB slot
fd_pb_slot_cpu:
    mov eax, dword [fd_pb_slot]
    shl eax, 10                              ; 1 KiB slot stride (252 slots!)
    add rax, qword [bar1_ctx + BAR1_BASE]
    add rax, FD_BAR1_PB_OFF
    ret

; fd_read_therm_cached(edi=force_mmio) -> eax = therm_c (RDTSC cached ~80ms!)
fd_read_therm_cached:
    push rbx
    mov ebx, edi
    rdtsc
    shl rdx, 32
    or rax, rdx
    test ebx, ebx
    jnz .do_mmio
    mov rcx, qword [fd_therm_tsc]
    test rcx, rcx
    jz .do_mmio
    mov rdx, rax
    sub rdx, rcx
    cmp rdx, 200000000                       ; ~80 ms @ 2.5 GHz
    jae .do_mmio
    mov eax, dword [fd_therm_cached]
    pop rbx
    ret
.do_mmio:
    mov qword [fd_therm_tsc], rax
    lea rdi, [hal_ctx]
    mov esi, NV_PTHERM_TEMP
    call hal_mmio_rd32
    and eax, 0x1FF
    mov dword [fd_therm_cached], eax
    pop rbx
    ret

; fd_check_therm_guard() - Dynamic PowerMizer boost-on-work + thermal guard
;   >= 82 C: hard safe idle   >= 76 C: throttle   < 72 C: clear cooldown
fd_check_therm_guard:
    mov dword [fd_idle_ticks], 0
    xor edi, edi
    call fd_read_therm_cached
    cmp eax, 82
    jae .throttle
    cmp eax, 76
    jae .chk_throt
    cmp eax, 72
    jae .chk_auto
    mov dword [fd_therm_cool], 0
.chk_auto:
    cmp dword [clk_low_idle], 0
    je .no_wake
    call fd_drain_sync
    lea rdi, [hal_ctx]
    mov esi, r15d
    call clk_exit_deep_idle                  ; wake 17 MHz -> 540 MHz (< 0.1 ms)
.no_wake:
    cmp dword [fd_pm_auto], 0
    je .ok
    cmp dword [clk_boost_active], 0
    jne .ok
    cmp dword [fd_therm_cool], 0
    jne .ok
    call fd_drain_sync
    lea rdi, [hal_ctx]
    mov esi, r15d
    call clk_boost_turbo
    ret
.chk_throt:
    cmp dword [clk_boost_active], 0
    je .ok
.throttle:
    mov dword [fd_therm_cool], 1
    call fd_drain_sync
    lea rdi, [hal_ctx]
    mov esi, r15d
    call clk_restore_safe
.ok:
    ret

; fd_pm_on_tick() - 500 ms idle tick: 1575 -> 540 (1.5s) -> 17 MHz DEEP_IDLE (+2.0s)
fd_pm_on_tick:
    cmp dword [fd_pm_auto], 0
    je .ret
    inc dword [fd_idle_ticks]
    cmp dword [clk_boost_active], 0
    je .chk_deep
    cmp dword [fd_idle_ticks], 3             ; 3 x 500 ms = 1.5 s: 1575 -> 540 MHz
    jb .ret
    mov dword [fd_idle_ticks], 0
    lea rdi, [hal_ctx]
    mov esi, r15d
    call clk_restore_safe
    ret
.chk_deep:
    cmp dword [clk_low_idle], 0
    jne .ret
    cmp dword [fd_idle_ticks], 4             ; 4 x 500 ms = 2.0 s: 540 -> 17 MHz @ 0.8375V
    jb .ret
    mov dword [fd_idle_ticks], 0
    lea rdi, [hal_ctx]
    mov esi, r15d
    call clk_enter_deep_idle
.ret:
    ret

; fd_submit_ring(rdi=pb_end) - writes GPFIFO IB & rings BAR1+0x8C doorbell
fd_submit_ring:
    push rbx
    call fd_pb_slot_cpu
    sub rdi, rax
    shr rdi, 2
    mov esi, edi
    mov eax, dword [fd_pb_slot]
    shl eax, 10
    add rax, FD_VA_WORK + 0x1000
    mov rdi, rax
    xor edx, edx
    call gpfifo_make_entry
    mov ecx, dword [fd_ib_put]
    and ecx, 511
    mov rbx, qword [bar1_ctx + BAR1_BASE]
    mov qword [rbx + FD_BAR1_GP_OFF + rcx*8], rax
    sfence
    mov eax, dword [fd_ib_put]
    inc eax
    and eax, 511
    mov dword [fd_ib_put], eax
    mov dword [rbx + NV_USERD_IB_PUT], eax
    sfence
    mov eax, dword [fd_pb_slot]
    inc eax
    cmp eax, FD_PB_SLOTS
    jb .keep
    xor eax, eax
.keep:
    mov dword [fd_pb_slot], eax
    pop rbx
    ret

; fd_submit_wait(rdi=pb_end, esi=wait_seq) -> eax (0=ok, -1=timeout)
fd_submit_wait:
    push rbx
    push r12
    mov r12d, esi
    call fd_submit_ring
    lea rdi, [hal_ctx]
    mov esi, NV_PMC_BOOT_0
    call hal_mmio_rd32
    mov edi, r12d
    call fd_wait_fence
    pop r12
    pop rbx
    ret
