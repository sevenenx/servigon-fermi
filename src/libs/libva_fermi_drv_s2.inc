plfunc va_qEntry
    cmp esi, VAProfileNone
    jne .all
    mov dword [rdx], VAEntrypointVideoProc
    mov dword [rcx], 1
    xor eax, eax
    pret
.all:
    mov dword [rdx], VAEntrypointVLD
    mov dword [rdx + 4], VAEntrypointVideoProc
    mov dword [rdx + 8], VAEntrypointEncSlice
    mov dword [rcx], 3
    xor eax, eax
    pret
pendfunc va_qEntry

plfunc va_getCfgA
    xor eax, eax
.l: cmp eax, r8d
    jge .d
    mov dword [rcx + rax*8 + 4], VA_RT_FORMAT_YUV420 or VA_RT_FORMAT_RGB32
    inc eax
    jmp .l
.d: xor eax, eax
    pret
pendfunc va_getCfgA

plfunc va_mkCfg
    mov dword [r9], 1
    xor eax, eax
    pret
pendfunc va_mkCfg

plfunc va_qCfgA
    test rdx, rdx
    jz .e
    mov dword [rdx], VAProfileH264High
.e: test rcx, rcx
    jz .n
    mov dword [rcx], VAEntrypointVLD
.n: test r9, r9
    jz .ok
    mov dword [r9], 0
.ok: xor eax, eax
    pret
pendfunc va_qCfgA

include 'libva_fermi_drv_p2.inc'
pic_noexec_stack
