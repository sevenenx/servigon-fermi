; =============================================================================
; fermi_bridge_dp.asm - Pure FASM2 Ring-0 GF108M Physical DP Link Training
; ThinkPad T530 VBIOS SOR1..3 PHY Init + TPS1 Clock Recovery + TPS2 EQ
; =============================================================================
format ELF64
include 'kmod_offsets.inc'
include 'kmod_abi.inc'
include 'fermi_bridge_defs.inc'

extrn fermi_dp_aux_xfer
extrn __udelay
extrn _dev_info

section '.rodata' align 8
klobj k_dp_lanes
    db 2, 1, 0, 3
kendobj k_dp_lanes
klobj k_dpcfg
    db 0,0,0x16,0x00,0x00, 0,1,0x1A,0x0A,0x00, 0,2,0x21,0x16,0x02, 0,3,0x2C,0x2E,0x06
    db 1,0,0x21,0x00,0x00, 1,1,0x28,0x0F,0x02, 1,2,0x30,0x1F,0x06
    db 2,0,0x2D,0x00,0x01, 2,1,0x36,0x17,0x06, 3,0,0x43,0x00,0x06
kendobj k_dpcfg
klobj str_dp_train
    db 'fermi_bridge: DP-%u SOR%u link train %s (%ux %s)', 10, 0
kendobj str_dp_train
klobj str_ok
    db 'OK', 0
kendobj str_ok
klobj str_fail
    db 'FAIL', 0
kendobj str_fail
klobj str_27g
    db '2.7G', 0
kendobj str_27g
klobj str_162g
    db '1.62G', 0
kendobj str_162g

section '.text' executable align 16

; static void dp_msk(bar0=rdi, reg=esi, mask=edx, val=ecx)
klfunc dp_msk
    mov eax, [rdi + rsi]
    not edx
    and eax, edx
    not edx
    and ecx, edx
    or eax, ecx
    mov [rdi + rsi], eax
    kret
kendfunc dp_msk

; int fermi_dp_train_link(struct fermi_dev *d, struct fermi_dp_port *p, u32 pclk_khz)
; Stack locals relative to rbp (5 callee = 40B, sub rsp, 56 -> aligned):
;  -48: ls[6] + cfg[2] (8B)   -56: lset[4] + pat/d0/p0 (8B)
;  -60: soff   -64: bw/nr/ef/cr (4 bytes)   -68: eq/phase/tries (4 bytes)
kfunc fermi_dp_train_link
    push rbx
    push r12
    push r13
    push r14
    push r15
    sub rsp, 56
    mov rbx, rdi                ; d
    mov r12, rsi                ; p
    cmp dword [r12 + DP_SINK_TYPE], FERMI_SINK_DP
    jne .ret0
    movzx eax, byte [r12 + DP_SOR_IDX]
    cmp eax, 1
    jb .ret0
    cmp eax, 3
    ja .ret0
    shl eax, 11
    mov [rbp - 60], eax         ; soff
    mov r13, [rbx + FDEV_BAR0]
    mov al, 0x06
    cmp byte [r12 + DP_DPCD + 1], 0x0A
    jb .bw_max_ok
    mov al, 0x0A
.bw_max_ok:
    movzx ecx, byte [r12 + DP_DPCD + 2]
    mov r8d, ecx
    and ecx, 0x1F
    cmp ecx, 1
    mov r9d, 1
    cmovb ecx, r9d
    cmp ecx, 4
    mov r9d, 4
    cmova ecx, r9d              ; nr = max_ln (1..4)
    mov [rbp - 63], cl
    shr r8d, 7
    mov [rbp - 62], r8b         ; ef
    mov edx, edx
    imul rdx, 3
    mov r9d, ecx
    imul r9, 162000
    mov r10b, 0x06
    cmp rdx, r9
    cmova r10d, eax
    mov [rbp - 64], r10b        ; bw
    mov byte [rbp - 61], 0      ; cr
    mov byte [rbp - 68], 0      ; eq
    mov byte [rbp - 52], 1      ; d0 = 1
    mov rdi, rbx
    movzx esi, byte [r12 + DP_AUX_CH]
    mov edx, 8
    mov ecx, 0x600
    lea r8, [rbp - 52]
    mov r9d, 1
    call PLT.fermi_dp_aux_xfer
    test eax, eax
    jz .d0_ok
    mov edi, 1000
    call PLT.__udelay
    mov rdi, rbx
    movzx esi, byte [r12 + DP_AUX_CH]
    mov edx, 8
    mov ecx, 0x600
    lea r8, [rbp - 52]
    mov r9d, 1
    call PLT.fermi_dp_aux_xfer
.d0_ok:
    mov edi, 1000
    call PLT.__udelay
    ; VBIOS SOR1..3 DP PHY init
    or dword [r13 + 0xE800], 0x100
    or dword [r13 + 0xE820], 0x100
    mov r14d, [rbp - 60]        ; soff
    or dword [r13 + r14 + 0x61C10C], 0x4001
    or dword [r13 + r14 + 0x61C128], 0x80000000
    mov ecx, 0x03000000
    cmp byte [rbp - 64], 0x06
    jbe .phy_rbr
    or ecx, 0x40000
.phy_rbr:
    mov rdi, r13
    lea esi, [r14 + 0x614300]
    mov edx, 0x030C0000
    call dp_msk
    mov dword [r13 + r14 + 0x61C00C], 0x01000300
    mov dword [r13 + r14 + 0x61C010], 0x0020152F
    mov dword [r13 + r14 + 0x61C014], 0x00020000
    mov rdi, r13
    lea esi, [r14 + 0x61C010]
    mov edx, 0x1E00
    mov ecx, 0x1000
    call dp_msk
    mov edi, 100
    call PLT.__udelay
    and dword [r13 + r14 + 0x61C010], not 0x1000
    mov rdi, r13
    lea esi, [r14 + 0x614300]
    mov edx, 0x00030000
    mov ecx, 0x00010000
    call dp_msk
    mov edi, 50
    call PLT.__udelay
    xor ecx, ecx                ; lmask
    xor eax, eax
    movzx r8d, byte [rbp - 63]  ; nr
    lea r9, [k_dp_lanes]
.lm:
    movzx edx, byte [r9 + rax]
    bts ecx, edx
    inc eax
    cmp eax, r8d
    jb .lm
    or ecx, 0x00400000
    mov rdi, r13
    lea esi, [r14 + 0x61C130]
    mov edx, 0x004000FF
    call dp_msk
    mov rdi, r13
    lea esi, [r14 + 0x61C034]
    mov edx, 0x80110000
    mov ecx, 0x80000000
    call dp_msk
    mov edi, 100
    call PLT.__udelay
    movzx ecx, byte [rbp - 63]
    mov eax, 1
    shl eax, cl
    dec eax
    shl eax, 16
    or eax, 1
    cmp byte [rbp - 62], 0
    je .no_ef
    or eax, 0x4000

include 'fermi_bridge_dp_p2.inc'
include 'fermi_bridge_dp_p3.inc'
