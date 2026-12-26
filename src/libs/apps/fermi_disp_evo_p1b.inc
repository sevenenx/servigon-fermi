; fermi_disp_evo_p1b.inc - fevo_vpll_calc

; int fevo_vpll_calc(khz, *m_out, *n_out, *fn_out, *p_out)
pfunc fevo_vpll_calc
    cmp edi, 12000
    jb .e1
    cmp edi, 400000
    ja .e1
    mov r9, rdx                 ; save n_out
    mov r10, rcx                ; save fn_out
    mov eax, 1000000
    xor edx, edx
    div edi                     ; P = 1000000 / khz
    cmp eax, 63
    jbe .p_lo
    mov eax, 63
.p_lo:
    cmp eax, 1
    jae .p_ok
    mov eax, 1
.p_ok:
    mov r11d, eax               ; P
    imul eax, edi               ; tmp = khz * P * 1
    mov ecx, eax                ; save tmp
    xor edx, edx
    mov edi, 27000
    div edi                     ; eax = N, edx = rem
    cmp edx, 13500
    jae .n_chk
    cmp eax, 8
    jbe .n_chk
    dec eax
    imul edi, eax, 27000
    mov edx, ecx
    sub edx, edi                ; rem = tmp - N * 27000
.n_chk:
    cmp eax, 8
    jb .e2
    cmp eax, 255
    ja .e2
    mov edi, eax                ; save N
    shl edx, 13
    add edx, 13500
    mov eax, edx
    xor edx, edx
    mov ecx, 27000
    div ecx
    sub eax, 4096
    and eax, 0xFFFF             ; fN
    test rsi, rsi
    jz .no_m
    mov dword [rsi], 1
.no_m:
    test r9, r9
    jz .no_n
    mov [r9], edi
.no_n:
    test r10, r10
    jz .no_fn
    mov [r10], eax
.no_fn:
    test r8, r8
    jz .ok
    mov [r8], r11d
.ok:
    xor eax, eax
    pret
.e2:
    mov eax, -2
    pret
.e1:
    mov eax, -1
    pret
pendfunc fevo_vpll_calc

include 'fermi_disp_evo_p2.inc'
