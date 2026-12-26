; =============================================================================
; fermi_clk.inc - Safe GF108M VBIOS PLL Boost (GPCPLL/XBARPLL) + Thermal Guard
; Authoritative source: Linux nvkm/subdev/clk/gf100.c & GF108 VBIOS CSTEP/PLL
; Safety invariants:
;   - NEVER touches SPPLL0/SPPLL1/SYSPLL/MPLL (PCIe & DDR3 stay 100% locked)
;   - Hard thermal guard: refuses boost if PTHERM >= 75 C
;   - Always raises Vcore before clock, lowers clock before Vcore on restore!
; =============================================================================

include 'fermi_volt.inc'
include 'fermi_clk_low.inc'

NV_CLK_GPCPLL_CFG   = 0x00137000
NV_CLK_XBARPLL_CFG  = 0x00137040
NV_CLK_SSEL         = 0x00137100             ; bit0=GPC2, bit2=HUB07(XBAR)
NV_CLK_OUT_DIV0     = 0x00137250             ; + idx*4, bits[13:8]=PLL postdiv

GF108_THERM_MAX_C   = 75                     ; Hard thermal boost limit (C)
GF108_COEF_GPC1575  = 0x00012309             ; M=9, N=35, P=1 -> 1575.0 MHz
GF108_COEF_XBAR950  = 0x00023D0D             ; M=13, N=61, P=2 -> 950.2 MHz

; clk_prog_pll(rdi=hal, esi=idx, edx=coef, ecx=live_poll) -> eax (0=ok, -1=err)
clk_prog_pll:
    push rbx
    push r12
    push r13
    push r14
    push r15
    mov rbx, rdi
    mov r12d, esi                            ; idx (0=GPC, 2=XBAR)
    mov r13d, edx                            ; coef
    mov r14d, ecx                            ; live_poll
    mov ecx, r12d
    mov r15d, 1
    shl r15d, cl                             ; bit = (1 << idx)
    ; 1. Switch idx to OneSrc bypass before touching PLL
    mov esi, NV_CLK_SSEL
    mov edx, r15d
    xor ecx, ecx
    call pgraph_mask32
    ; 2. Disable sync/en & keep bit4=0 (GF108 lock enable!), write coef, enable
    mov eax, r12d
    shl eax, 5
    lea esi, [NV_CLK_GPCPLL_CFG + eax]
    push rsi                                 ; save pll_reg
    mov rdi, rbx
    mov edx, 0x15
    xor ecx, ecx
    call pgraph_mask32
    mov rax, qword [rsp]
    lea esi, [rax + 4]
    mov rdi, rbx
    mov edx, r13d
    call hal_mmio_wr32
    mov rsi, qword [rsp]
    mov rdi, rbx
    mov edx, 0x15
    mov ecx, 1
    call pgraph_mask32
    ; 3. Poll bit 17 (LOCK = 0x20000) in live mode
    test r14d, r14d
    jz .sync
    mov ecx, 500000
.wlock:
    push rcx
    mov rdi, rbx
    mov rsi, qword [rsp + 8]
    call hal_mmio_rd32
    pop rcx
    test eax, 0x00020000
    jnz .sync
    pause
    dec ecx
    jnz .wlock
    pop rsi
    mov eax, -1
    jmp .out
.sync:
    ; 4. Enable sync mode (bit 2), clear post-div [13:8], glitch-free switch!
    pop rsi
    mov rdi, rbx
    mov edx, 4
    mov ecx, 4
    call pgraph_mask32
    lea esi, [NV_CLK_OUT_DIV0 + r12d*4]
    mov rdi, rbx
    mov edx, 0x00003F00
    xor ecx, ecx
    call pgraph_mask32
    mov rdi, rbx
    mov esi, NV_CLK_SSEL
    mov edx, r15d
    mov ecx, r15d
    call pgraph_mask32
    xor eax, eax
.out:
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    ret

; clk_boost_turbo(rdi=hal, esi=live_poll) -> eax (0=ok, -1=err/thermal)
clk_boost_turbo:
    push rbx
    push r12
    mov rbx, rdi
    mov r12d, esi
    mov esi, NV_PTHERM_TEMP
    call hal_mmio_rd32
    and eax, 0x1FF
    cmp eax, GF108_THERM_MAX_C
    jae .err
    mov eax, GF108_VID_BALANCED              ; always restore balanced 0.9125V
    mov dword [clk_saved_vid], eax
    mov rdi, rbx
    mov esi, GF108_VID_MIN                   ; VID=17 (1.0625V)
    mov edx, r12d
    call clk_set_vid_atomic
    test eax, eax
    js .err
    mov rdi, rbx
    call clk_clear_onesrc_divs
    mov dword [clk_low_idle], 0
    mov rdi, rbx
    mov esi, 2                               ; XBARPLL = 950.2 MHz
    mov edx, GF108_COEF_XBAR950
    mov ecx, r12d
    call clk_prog_pll
    test eax, eax
    js .rollback
    mov rdi, rbx
    xor esi, esi                             ; GPCPLL = 1575.0 MHz
    mov edx, GF108_COEF_GPC1575
    mov ecx, r12d
    call clk_prog_pll
    test eax, eax
    js .rollback
    mov dword [clk_boost_active], 1
    xor eax, eax
    pop r12
    pop rbx
    ret
.rollback:
    mov rdi, rbx
    mov esi, r12d
    call clk_restore_safe
.err:
    mov eax, -1
    pop r12
    pop rbx
    ret

; clk_restore_safe(rdi=hal, esi=live_poll) - ALWAYS lowers clocks before voltage!
clk_restore_safe:
    push rbx
    push r12
    mov rbx, rdi
    mov r12d, esi
    mov esi, NV_CLK_SSEL
    mov edx, 5                               ; clear GPC2 (bit0) & HUB07 (bit2)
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
    mov esi, dword [clk_saved_vid]
    cmp esi, GF108_VID_MIN
    jb .use_bal
    cmp esi, GF108_VID_MAX
    jbe .set_vid
.use_bal:
    mov esi, GF108_VID_BALANCED
.set_vid:
    mov rdi, rbx
    mov edx, r12d
    call clk_set_vid_atomic
    mov rdi, rbx
    call clk_clear_onesrc_divs
.done:
    mov dword [clk_boost_active], 0
    mov dword [clk_low_idle], 0
    pop r12
    pop rbx
    ret
