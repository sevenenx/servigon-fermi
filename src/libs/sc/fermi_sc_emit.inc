; =============================================================================
; fermi_sc_emit.inc - Local PIC SASS Instruction Packing & Emission Helpers
; Requires: extrn fsc_emit (in including .asm unit)
; =============================================================================

; void se_dab(c=rdi, op=rsi, d=edx, a=ecx, b=r8d)
plfunc se_dab
    and edx, 63
    shl rdx, 14
    or rsi, rdx
    and ecx, 63
    shl rcx, 20
    or rsi, rcx
    and r8d, 63
    shl r8, 26
    or rsi, r8
    call PLT.fsc_emit
    pret
pendfunc se_dab

; void se_dabc(c=rdi, op=rsi, d=edx, a=ecx, b=r8d, cc=r9d)
plfunc se_dabc
    and edx, 63
    shl rdx, 14
    or rsi, rdx
    and ecx, 63
    shl rcx, 20
    or rsi, rcx
    and r8d, 63
    shl r8, 26
    or rsi, r8
    and r9d, 63
    shl r9, 49
    or rsi, r9
    call PLT.fsc_emit
    pret
pendfunc se_dabc

; void se_ds26(c=rdi, op=rsi, d=edx, s=ecx)
plfunc se_ds26
    and edx, 63
    shl rdx, 14
    or rsi, rdx
    and ecx, 63
    shl rcx, 26
    or rsi, rcx
    call PLT.fsc_emit
    pret
pendfunc se_ds26

; void se_mov32i(c=rdi, d=esi, imm32=edx)
plfunc se_mov32i
    mov rax, OP_MOV32I
    and esi, 63
    shl rsi, 14
    or rax, rsi
    mov edx, edx
    shl rdx, 26
    or rax, rdx
    mov rsi, rax
    call PLT.fsc_emit
    pret
pendfunc se_mov32i

; void se_setp(c=rdi, op=rsi, cmp=edx, pd=ecx, a=r8d, b=r9d)
plfunc se_setp
    and edx, 15
    shl rdx, 55
    or rsi, rdx
    and ecx, 7
    shl rcx, 17
    or rsi, rcx
    and r8d, 63
    shl r8, 20
    or rsi, r8
    and r9d, 63
    shl r9, 26
    or rsi, r9
    call PLT.fsc_emit
    pret
pendfunc se_setp

; void se_ldc(c=rdi, op=rsi, d=edx, bank=ecx, off=r8d)
plfunc se_ldc
    and edx, 63
    shl rdx, 14
    or rsi, rdx
    and ecx, 15
    shl rcx, 42
    or rsi, rcx
    and r8d, 0xFFFF
    shl r8, 26
    or rsi, r8
    call PLT.fsc_emit
    pret
pendfunc se_ldc

; void se_attr(c=rdi, op=rsi, d=edx, off=ecx, rw=r8d)
plfunc se_attr
    and edx, 63
    shl rdx, 14
    or rsi, rdx
    and ecx, 0x3FF
    shl rcx, 32
    or rsi, rcx
    and r8d, 63
    shl r8, 26
    or rsi, r8
    call PLT.fsc_emit
    pret
pendfunc se_attr

; void se_tex(c=rdi, op=rsi, d4=edx, uv=ecx, r3=r8d, unit=r9d)
plfunc se_tex
    and edx, 63
    shl rdx, 14
    or rsi, rdx
    and ecx, 63
    shl rcx, 20
    or rsi, rcx
    and r8d, 63
    shl r8, 26
    or rsi, r8
    mov eax, r9d
    and eax, 0xFF
    shl rax, 32
    or rsi, rax
    and r9d, 0x1F
    shl r9, 40
    or rsi, r9
    call PLT.fsc_emit
    pret
pendfunc se_tex

; void se_lop(c=rdi, d=esi, a=edx, b=ecx, sub=r8d)
plfunc se_lop
    mov rax, OP_LOP
    and r8d, 3
    shl r8, 6
    or rax, r8
    and esi, 63
    shl rsi, 14
    or rax, rsi
    and edx, 63
    shl rdx, 20
    or rax, rdx
    and ecx, 63
    shl rcx, 26
    or rax, rcx
    mov rsi, rax
    call PLT.fsc_emit
    pret
pendfunc se_lop

; void se_patch_rel(insns=rdi, from_idx=rsi, to_idx=rdx)
plfunc se_patch_rel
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
pendfunc se_patch_rel
