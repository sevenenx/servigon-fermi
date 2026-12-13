; =============================================================================
; fermi_devinit_bios.inc - GF108M VBIOS BIT 'I'/'M' & M0203 RAMCFG Parser
; =============================================================================

; di_parse_vbios(rdi=di_ctx) -> eax (0=ok, -1=bad)
di_parse_vbios:
    push rbx
    push r12
    push r13
    mov rbx, rdi
    mov r12, qword [rbx + DI_ROM]
    mov ecx, dword [rbx + DI_ROM_LEN]
    cmp ecx, 0x400
    jb .fail
    mov eax, 0x4000
    cmp ecx, eax
    cmovb eax, ecx
    sub eax, 12
    xor r13d, r13d
.find_bit:
    cmp r13d, eax
    jae .fail
    cmp dword [r12 + r13], 0x4942B8FF        ; FF B8 'B' 'I'
    jne .next_b
    cmp word [r12 + r13 + 4], 0x0054         ; 'T' 00
    je .got_bit
.next_b:
    inc r13d
    jmp .find_bit
.got_bit:
    movzx eax, byte [r12 + r13 + 8]          ; hdr_len
    movzx ecx, byte [r12 + r13 + 9]          ; tok_len
    movzx edx, byte [r12 + r13 + 10]         ; tok_cnt
    add r13, rax
.tok_lp:
    test edx, edx
    jz .chk_ok
    movzx r8d, byte [r12 + r13]              ; tid
    movzx r9d, byte [r12 + r13 + 1]          ; dver
    movzx r10d, word [r12 + r13 + 4]         ; dptr
    cmp r8d, 'I'
    jne .chk_m
    movzx eax, word [r12 + r10 + 0]
    mov dword [rbx + DI_SCRIPT_TBL], eax
    movzx eax, word [r12 + r10 + 4]
    mov dword [rbx + DI_MACRO_TBL], eax
    movzx eax, word [r12 + r10 + 6]
    mov dword [rbx + DI_COND_TBL], eax
    movzx eax, word [r12 + r10 + 14]
    mov dword [rbx + DI_UNK_SCRIPT], eax
    jmp .tok_nxt
.chk_m:
    cmp r8d, 'M'
    jne .tok_nxt
    movzx eax, byte [r12 + r10 + 0]
    cmp r9d, 2
    je .m_v2
    movzx eax, byte [r12 + r10 + 2]
.m_v2:
    mov dword [rbx + DI_RAMCFG_CNT], eax
    movzx eax, word [r12 + r10 + 1]
    mov dword [rbx + DI_M_XLAT], eax
    movzx eax, word [r12 + r10 + 3]
    mov dword [rbx + DI_M0203], eax
.tok_nxt:
    add r13, rcx
    dec edx
    jmp .tok_lp
.chk_ok:
    mov dword [rbx + DI_RAMCFG_VAL], -1
    cmp dword [rbx + DI_SCRIPT_TBL], 0
    je .fail
    xor eax, eax
    jmp .out
.fail:
    mov eax, -1
.out:
    pop r13
    pop r12
    pop rbx
    ret

; di_ramcfg_index(rdi=di_ctx) -> eax (cached GF108M ramcfg group)
di_ramcfg_index:
    mov eax, dword [rdi + DI_RAMCFG_VAL]
    cmp eax, -1
    jne .ret_ok
    push rbx
    push r12
    push r13
    mov rbx, rdi
    mov rdi, qword [rbx + DI_HAL]
    mov esi, 0x00101000                      ; PEXTDEV_BOOT_0
    call hal_mmio_rd32
    shr eax, 2
    and eax, 0x0F                            ; strap [5:2]
    mov r12d, eax
    mov r13, qword [rbx + DI_ROM]
    mov eax, dword [rbx + DI_M0203]
    test eax, eax
    jz .use_xlat
    cmp byte [r13 + rax], 0x10
    jne .use_xlat
    movzx ecx, byte [r13 + rax + 1]          ; hdr
    movzx edx, byte [r13 + rax + 2]          ; elen
    movzx r8d, byte [r13 + rax + 3]          ; ecnt
    cmp byte [r13 + rax + 4], 0              ; type == RAMCFG
    jne .use_xlat
    add eax, ecx
.m_lp:
    test r8d, r8d
    jz .use_xlat
    movzx r9d, byte [r13 + rax]
    shr r9d, 4
    cmp r9d, r12d
    je .m_hit
    add eax, edx
    dec r8d
    jmp .m_lp
.m_hit:
    movzx eax, byte [r13 + rax + 1]
    and eax, 0x0F
    jmp .save
.use_xlat:
    mov eax, r12d
    mov ecx, dword [rbx + DI_M_XLAT]
    test ecx, ecx
    jz .save
    add rcx, r13
    movzx eax, byte [rcx + r12]
.save:
    mov dword [rbx + DI_RAMCFG_VAL], eax
    pop r13
    pop r12
    pop rbx
.ret_ok:
    ret

; di_cond_met(rdi=di_ctx, esi=cond_idx) -> eax (1=met, 0=not)
di_cond_met:
    push rbx
    push r12
    push r13
    mov rbx, rdi
    mov r12, qword [rbx + DI_ROM]
    imul eax, esi, 12
    add eax, dword [rbx + DI_COND_TBL]
    mov esi, dword [r12 + rax + 0]
    mov r13d, dword [r12 + rax + 4]
    mov r12d, dword [r12 + rax + 8]
    call di_rd32
    and eax, r13d
    cmp eax, r12d
    sete al
    movzx eax, al
    pop r13
    pop r12
    pop rbx
    ret