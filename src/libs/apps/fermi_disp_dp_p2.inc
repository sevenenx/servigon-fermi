; fermi_disp_dp_p2.inc - fdp_train_link implementation

; int fdp_train_link(gpu, *st, pclk_khz)
; Locals (5 callee=40B, sub rsp, 72 -> 112B aligned):
;  [rsp+0]=d0(1), [rsp+4]=cfg[2], [rsp+8]=lset[4], [rsp+12]=ls[6],
;  [rsp+20]=pat(1), [rsp+24]=p0(1), [rsp+28]=ch, [rsp+32]=bw, [rsp+36]=nr,
;  [rsp+40]=ef, [rsp+44]=cr_ok, [rsp+48]=eq_ok, [rsp+52]=phase, [rsp+56]=tries
pfunc fdp_train_link
    push rbx
    push r12
    push r13
    push r14
    push r15
    sub rsp, 72
    test rdi, rdi
    jz .err1
    test rsi, rsi
    jz .err1
    cmp dword [rsi + DP_SINK_TYPE], FDP_SINK_DP
    jne .err1
    mov eax, [rsi + DP_SOR_IDX]
    cmp eax, 1
    jb .err1
    cmp eax, 3
    ja .err1
    mov rbx, rdi                ; gpu
    mov r12, rsi                ; st
    mov r13d, eax
    shl r13d, 11                ; soff = loff = sor_idx * 0x800
    mov eax, [r12 + DP_AUX_CH]
    mov [rsp + 28], eax         ; ch
    ; max_bw, max_ln, bw, nr, ef
    mov ecx, 0x06
    cmp byte [r12 + DP_DPCD + 1], 0x0A
    jb .got_mbw
    mov ecx, 0x0A
.got_mbw:
    movzx eax, byte [r12 + DP_DPCD + 2]
    mov r8d, eax
    and eax, 0x1F
    jnz .got_mln
    mov eax, 2
.got_mln:
    cmp eax, 4
    jbe .mln_ok
    mov eax, 4
.mln_ok:
    mov [rsp + 36], eax         ; nr = max_ln
    mov r9d, edx                ; pclk_khz
    imul r9, r9, 3
    mov r10d, eax
    imul r10, r10, 162000
    mov edx, 0x06
    cmp r9, r10
    jbe .got_bw
    mov edx, ecx
.got_bw:
    mov [rsp + 32], edx         ; bw
    shr r8d, 7
    and r8d, 1
    mov [rsp + 40], r8d         ; ef
    mov byte [rsp], 1           ; d0 = 1
    mov [rsp + 4], dl           ; cfg[0] = bw
    mov ecx, eax                ; nr
    test r8d, r8d
    jz .no_ef_bit
    or ecx, 0x80
.no_ef_bit:
    mov [rsp + 5], cl           ; cfg[1]
    mov dword [rsp + 8], 0      ; lset[4] = 0
    mov qword [rsp + 12], 0     ; ls[6] = 0
    ; Wake sink D0
    sub rsp, 16
    mov qword [rsp], 0
    mov rdi, rbx
    mov esi, [rsp + 44]         ; ch
    mov edx, 8
    mov ecx, 0x600
    lea r8, [rsp + 16]          ; &d0
    mov r9d, 1
    call PLT.fdp_aux_xfer
    add rsp, 16
    ; Power/init SOR + DP link regs
    mov rdi, rbx
    mov esi, 0x00E800
    mov edx, 0x100
    mov ecx, 0x100
    call dp_msk
    mov rdi, rbx
    mov esi, 0x00E820
    mov edx, 0x100
    mov ecx, 0x100
    call dp_msk
    mov rdi, rbx
    lea esi, [r13d + 0x61C10C]
    mov edx, 0x4001
    mov ecx, 0x4001
    call dp_msk
    mov rdi, rbx
    lea esi, [r13d + 0x61C128]
    mov edx, 0x80000000
    mov ecx, 0x80000000
    call dp_msk
    mov ecx, 0x03000000
    cmp dword [rsp + 32], 0x06
    jbe .bw_clk
    or ecx, 0x40000
.bw_clk:
    mov rdi, rbx
    lea esi, [r13d + 0x614300]
    mov edx, 0x030C0000
    call dp_msk
    mov rdi, rbx
    lea esi, [r13d + 0x61C00C]
    mov edx, 0x01000300
    call PLT.fermi_disp_wr32
    mov rdi, rbx
    lea esi, [r13d + 0x61C010]
    mov edx, 0x0020152F
    call PLT.fermi_disp_wr32
    mov rdi, rbx
    lea esi, [r13d + 0x61C014]
    mov edx, 0x00020000
    call PLT.fermi_disp_wr32
    mov rdi, rbx
    lea esi, [r13d + 0x61C010]
    mov edx, 0x1E00
    mov ecx, 0x1000
    call dp_msk
    mov edi, 100
    call PLT.usleep
    mov rdi, rbx
    lea esi, [r13d + 0x61C010]
    mov edx, 0x1000
    xor ecx, ecx
    call dp_msk
    mov rdi, rbx
    lea esi, [r13d + 0x614300]
    mov edx, 0x00030000
    mov ecx, 0x00010000
    call dp_msk
    mov edi, 50
    call PLT.usleep

include 'fermi_disp_dp_p2b.inc'
