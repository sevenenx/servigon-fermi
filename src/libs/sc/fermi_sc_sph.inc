; =============================================================================
; fermi_sc_sph.inc - Local PIC 80-byte GF108M (0x9197) SPHv2 Header Writers
; =============================================================================

; void sph_write_vp(uint32_t sph[20]=rdi, uint32_t n_attr=esi, uint32_t n_vary=edx)
plfunc sph_write_vp
    mov r8, rdi
    xor eax, eax
    mov ecx, 10
    rep stosq
    mov dword [r8], 0x00020461
    cmp esi, 4
    jbe .aok
    mov esi, 4
.aok:
    shl esi, 2                  ; in_fl = min(n_attr, 4) * 4
    cmp esi, 16
    je .afull
    mov ecx, esi
    mov eax, 1
    shl eax, cl
    dec eax
    jmp .aset
.afull:
    mov eax, 0x0000FFFF
.aset:
    mov [r8 + 24], eax          ; sph[6]
    or dword [r8 + 40], 0xC0000000 ; sph[10] |= (3 << 30)
    cmp edx, 4
    jbe .vok
    mov edx, 4
.vok:
    mov eax, 0x0000F000         ; 0xF << 12
    test edx, edx
    jz .vset
    mov ecx, edx
    shl ecx, 2
    mov r9d, 1
    shl r9d, cl
    dec r9d
    shl r9d, 16
    or eax, r9d
.vset:
    mov [r8 + 52], eax          ; sph[13]
    pret
pendfunc sph_write_vp

; void sph_write_fp(uint32_t sph[20]=rdi, uint32_t n_vary=esi)
plfunc sph_write_fp
    mov r8, rdi
    xor eax, eax
    mov ecx, 10
    rep stosq
    mov dword [r8], 0x00021462
    mov dword [r8 + 20], 0x80000000 ; sph[5] = FRAG_COORD.w
    cmp esi, 4
    jbe .vok
    mov esi, 4
.vok:
    shl esi, 2                  ; n = min(n_vary, 4) * 4
    xor eax, eax                ; interp = 0
    xor ecx, ecx                ; i = 0
.lp:
    cmp ecx, esi
    jae .done
    mov edx, 2
    push rcx
    shl ecx, 1
    shl edx, cl
    pop rcx
    or eax, edx
    inc ecx
    jmp .lp
.done:
    mov [r8 + 24], eax          ; sph[6]
    mov dword [r8 + 72], 0x0000000F ; sph[18] = RT0 RGBA
    pret
pendfunc sph_write_fp

; void sph_write_fp_mrt(uint32_t sph[20]=rdi, uint32_t n_vary=esi, uint32_t mrt_mask=edx)
plfunc sph_write_fp_mrt
    push rbx
    push r12
    mov rbx, rdi
    mov r12d, edx
    call sph_write_fp
    cmp r12d, 1
    jbe .no_mrt
    or dword [rbx], 0x00004000  ; SPHv2 MultipleRenderTargets
.no_mrt:
    xor eax, eax                ; om = 0
    xor ecx, ecx                ; rt = 0
.lp:
    cmp ecx, 4
    jae .done
    bt r12d, ecx
    jnc .nxt
    mov edx, 0xF
    push rcx
    shl ecx, 2
    shl edx, cl
    pop rcx
    or eax, edx
.nxt:
    inc ecx
    jmp .lp
.done:
    test eax, eax
    jnz .set
    mov eax, 0x0000000F
.set:
    mov [rbx + 72], eax
    pop r12
    pop rbx
    pret
pendfunc sph_write_fp_mrt
