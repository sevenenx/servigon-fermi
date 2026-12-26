; =============================================================================
; fermi_sc_pack.inc - Local PIC Pure 64-bit SASS Instruction Packers
; =============================================================================

; uint64_t sp_dab(op=rdi, d=esi, a=edx, b=ecx)
plfunc sp_dab
    mov rax, rdi
    and esi, 63
    shl rsi, 14
    or rax, rsi
    and edx, 63
    shl rdx, 20
    or rax, rdx
    and ecx, 63
    shl rcx, 26
    or rax, rcx
    pret
pendfunc sp_dab

; uint64_t sp_dabc(op=rdi, d=esi, a=edx, b=ecx, cc=r8d)
plfunc sp_dabc
    mov rax, rdi
    and esi, 63
    shl rsi, 14
    or rax, rsi
    and edx, 63
    shl rdx, 20
    or rax, rdx
    and ecx, 63
    shl rcx, 26
    or rax, rcx
    and r8d, 63
    shl r8, 49
    or rax, r8
    pret
pendfunc sp_dabc

; uint64_t sp_ds26(op=rdi, d=esi, s=edx)
plfunc sp_ds26
    mov rax, rdi
    and esi, 63
    shl rsi, 14
    or rax, rsi
    and edx, 63
    shl rdx, 26
    or rax, rdx
    pret
pendfunc sp_ds26

; uint64_t sp_mov32i(d=edi, imm32=esi)
plfunc sp_mov32i
    mov rax, OP_MOV32I
    and edi, 63
    shl rdi, 14
    or rax, rdi
    mov esi, esi
    shl rsi, 26
    or rax, rsi
    pret
pendfunc sp_mov32i

; uint64_t sp_setp(op=rdi, cmp=esi, pd=edx, a=ecx, b=r8d)
plfunc sp_setp
    mov rax, rdi
    and esi, 15
    shl rsi, 55
    or rax, rsi
    and edx, 7
    shl rdx, 17
    or rax, rdx
    and ecx, 63
    shl rcx, 20
    or rax, rcx
    and r8d, 63
    shl r8, 26
    or rax, r8
    pret
pendfunc sp_setp

; uint64_t sp_ldc(op=rdi, d=esi, bank=edx, off=ecx)
plfunc sp_ldc
    mov rax, rdi
    and esi, 63
    shl rsi, 14
    or rax, rsi
    and edx, 15
    shl rdx, 42
    or rax, rdx
    and ecx, 0xFFFF
    shl rcx, 26
    or rax, rcx
    pret
pendfunc sp_ldc

; uint64_t sp_attr(op=rdi, d=esi, off=edx, rw=ecx)
plfunc sp_attr
    mov rax, rdi
    and esi, 63
    shl rsi, 14
    or rax, rsi
    and edx, 0x3FF
    shl rdx, 32
    or rax, rdx
    and ecx, 63
    shl rcx, 26
    or rax, rcx
    pret
pendfunc sp_attr

; uint64_t sp_tex(op=rdi, d4=esi, uv=edx, r3=ecx, unit=r8d)
plfunc sp_tex
    mov rax, rdi
    and esi, 63
    shl rsi, 14
    or rax, rsi
    and edx, 63
    shl rdx, 20
    or rax, rdx
    and ecx, 63
    shl rcx, 26
    or rax, rcx
    mov r9d, r8d
    and r9d, 0xFF
    shl r9, 32
    or rax, r9
    and r8d, 0x1F
    shl r8, 40
    or rax, r8
    pret
pendfunc sp_tex

; uint64_t sp_lop(d=edi, a=esi, b=edx, sub=ecx)
plfunc sp_lop
    mov rax, OP_LOP
    and ecx, 3
    shl rcx, 6
    or rax, rcx
    and edi, 63
    shl rdi, 14
    or rax, rdi
    and esi, 63
    shl rsi, 20
    or rax, rsi
    and edx, 63
    shl rdx, 26
    or rax, rdx
    pret
pendfunc sp_lop

; void sp_patch_rel(insns=rdi, from_idx=rsi, to_idx=rdx)
plfunc sp_patch_rel
    mov eax, edx
    sub eax, esi
    dec eax
    shl eax, 3
    and eax, 0x00FFFFFF
    shl rax, 26
    mov rcx, [rdi + rsi * 8]
    mov r8, OP_REL_MASK
    and rcx, r8
    or rcx, rax
    mov [rdi + rsi * 8], rcx
    pret
pendfunc sp_patch_rel
