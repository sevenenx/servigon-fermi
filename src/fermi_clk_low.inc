; =============================================================================
; fermi_clk_low.inc - GF108M Ultra-Low Dynamic Idle (17 MHz GPC2 @ 0.8375 V)
; Uses glitch-free OneSrc bypass dividers (OUT_DIV_GPC=62 -> 540/32 = 16.9 MHz,
; OUT_DIV_XBR=22 -> 540/12 = 45.0 MHz) + VBIOS minimum VID=26 (0.8375 V).
; Never touches SPPLL0/MPLL (PCIe & DDR3 stay 100% locked; < 0.1 ms wakeup!).
; =============================================================================

NV_CLK_OUT_DIV_XBR = 0x00137258
GF108_DIV_GPC_DEEP = 62                      ; 540 / (1 + 62*0.5) = 16.875 MHz
GF108_DIV_XBR_DEEP = 22                      ; 540 / (1 + 22*0.5) = 45.0 MHz
GF108_DIV_XBR_DISP = 2                       ; 540 / (1 +  2*0.5) = 270.0 MHz (active display scanout)
GF108_VID_BALANCED = 23                      ; 0.9125 V (VBIOS boot)

; _disp_any_sor_active(rdi=hal) -> eax (1 if SOR1..3 powered on for external display, 0 if off)
_disp_any_sor_active:
    push rbx
    mov rbx, rdi
    mov esi, 0x0061C804                      ; SOR1_PWR (DP-1)
    call hal_mmio_rd32
    test eax, 1
    jnz .on
    mov rdi, rbx
    mov esi, 0x0061D004                      ; SOR2_PWR (DP-2)
    call hal_mmio_rd32
    test eax, 1
    jnz .on
    mov rdi, rbx
    mov esi, 0x0061D804                      ; SOR3_PWR (DP-3)
    call hal_mmio_rd32
    and eax, 1
    pop rbx
    ret
.on:
    mov eax, 1
    pop rbx
    ret

; clk_enter_deep_idle(rdi=hal, esi=live_poll) - clocks down FIRST, then Vcore!
clk_enter_deep_idle:
    push rbx
    push r12
    mov rbx, rdi
    mov r12d, esi
    ; 1. Ensure OneSrc bypass (SSEL=0) & disable GPCPLL/XBARPLL
    mov esi, NV_CLK_SSEL
    mov edx, 5
    xor ecx, ecx
    call pgraph_mask32
    mov rdi, rbx
    mov esi, NV_CLK_GPCPLL_CFG
    mov edx, 0x15
    xor ecx, ecx
    call pgraph_mask32
    mov rdi, rbx
    mov esi, NV_CLK_XBARPLL_CFG
    mov edx, 0x15
    xor ecx, ecx
    call pgraph_mask32
    ; 2. Apply OneSrc bypass dividers: GPC2 -> 17 MHz, XBAR -> 45 MHz (or 270 MHz if DP active!)
    mov rdi, rbx
    mov esi, NV_CLK_OUT_DIV0
    mov edx, 0x3F
    mov ecx, GF108_DIV_GPC_DEEP
    call pgraph_mask32
    mov rdi, rbx
    call _disp_any_sor_active
    mov ecx, GF108_DIV_XBR_DEEP
    test eax, eax
    jz .set_xbr
    mov ecx, GF108_DIV_XBR_DISP              ; Keep XBAR 270 MHz for glitch-free dual 1920x1200 scanout
.set_xbr:
    mov rdi, rbx
    mov esi, NV_CLK_OUT_DIV_XBR
    mov edx, 0x3F
    call pgraph_mask32
    ; 3. Lower Vcore atomically to VBIOS floor VID=26 (0.8375 V)
    mov rdi, rbx
    mov esi, GF108_VID_MAX
    mov edx, r12d
    call clk_set_vid_atomic
    mov dword [clk_boost_active], 0
    mov dword [clk_low_idle], 1
    pop r12
    pop rbx
    ret

; clk_clear_onesrc_divs(rdi=hal) - resets GPC2 & XBAR OneSrc bypass dividers to 540 MHz
clk_clear_onesrc_divs:
    push rbx
    mov rbx, rdi
    mov esi, NV_CLK_OUT_DIV0
    mov edx, 0x3F
    xor ecx, ecx
    call pgraph_mask32
    mov rdi, rbx
    mov esi, NV_CLK_OUT_DIV_XBR
    mov edx, 0x3F
    xor ecx, ecx
    call pgraph_mask32
    pop rbx
    ret

; clk_exit_deep_idle(rdi=hal, esi=live_poll) - Vcore UP first, then 540 MHz!
clk_exit_deep_idle:
    push rbx
    push r12
    mov rbx, rdi
    mov r12d, esi
    mov esi, GF108_VID_BALANCED              ; 0.9125 V before raising MHz
    mov edx, r12d
    call clk_set_vid_atomic
    mov rdi, rbx
    call clk_clear_onesrc_divs
    mov dword [clk_low_idle], 0
    pop r12
    pop rbx
    ret

; clk_current_mhz() -> eax = 17 (DEEP_IDLE), 540 (BALANCED), or 1575 (TURBO)
clk_current_mhz:
    mov eax, 1575
    cmp dword [clk_boost_active], 0
    jne .done
    mov eax, 17
    cmp dword [clk_low_idle], 0
    jne .done
    mov eax, 540
.done:
    ret
