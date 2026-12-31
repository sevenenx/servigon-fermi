; =============================================================================
; fermi_devinit_ops.inc - GF108M DEVINIT Context, Sleep & BAR0/VGA Primitives
; =============================================================================

SYS_NANOSLEEP   = 35
SYS_READLINK    = 89
DI_EX_CONFIG    = 78

; di_check_ring0_live() - refuse live DEVINIT if Ring-0 fermi_bridge is already bound!
di_check_ring0_live:
    test r14d, r14d
    jnz .ok                                  ; --mock test mode: skip host sysfs check
    mov eax, SYS_READLINK
    lea rdi, [s_di_pci_drv]
    lea rsi, [vbios_buf]
    mov edx, 127
    syscall
    cmp rax, 12
    jl .ok
    lea r8, [vbios_buf + rax]
    mov rcx, 0x72625f696d726566              ; "fermi_br" (LE)
    cmp qword [r8 - 12], rcx
    jne .ok
    cmp dword [r8 - 4], 0x65676469           ; "idge" (LE)
    jne .ok
    lea rdi, [s_di_r0_clash]
    call io_eputs
    mov edi, DI_EX_CONFIG
    mov eax, SYS_EXIT
    syscall
.ok:
    ret

; DiCtx struct (72 bytes)
DI_HAL          = 0
DI_ROM          = 8
DI_ROM_LEN      = 16
DI_EXEC         = 20
DI_SCRIPT_TBL   = 24
DI_MACRO_TBL    = 28
DI_COND_TBL     = 32
DI_UNK_SCRIPT   = 36
DI_RAMCFG_CNT   = 40
DI_M_XLAT       = 44
DI_M0203        = 48
DI_RAMCFG_VAL   = 52
DI_REPEAT       = 56
DI_REPEND       = 60
DI_NO_SLEEP     = 64
DI_CTX_SIZE     = 72

; di_sleep_us(rdi=di_ctx, rsi=usec)
di_sleep_us:
    cmp dword [rdi + DI_NO_SLEEP], 0
    jne .ret
    test rsi, rsi
    jz .ret
    sub rsp, 32
    mov rax, rsi
    xor edx, edx
    mov rcx, 1000000
    div rcx
    mov qword [rsp + 0], rax
    imul rdx, rdx, 1000
    mov qword [rsp + 8], rdx
    mov eax, SYS_NANOSLEEP
    mov rdi, rsp
    xor esi, esi
    syscall
    add rsp, 32
.ret:
    ret

; di_is_exec(rdi=di_ctx) -> eax (1 if active else 0)
di_is_exec:
    mov eax, dword [rdi + DI_EXEC]
    cmp eax, 1
    je .yes
    and eax, 5
    cmp eax, 5
    je .yes
    xor eax, eax
    ret
.yes:
    mov eax, 1
    ret

; di_rd32(rdi=di_ctx, esi=reg) -> eax
di_rd32:
    call di_is_exec
    test eax, eax
    jz .zero
    and esi, 0x00FFFFFC
    mov rdi, qword [rdi + DI_HAL]
    jmp hal_mmio_rd32
.zero:
    xor eax, eax
    ret

; di_wr32(rdi=di_ctx, esi=reg, edx=val)
di_wr32:
    call di_is_exec
    test eax, eax
    jz .skip
    and esi, 0x00FFFFFC
    mov rdi, qword [rdi + DI_HAL]
    jmp hal_mmio_wr32
.skip:
    ret

; di_mask32(rdi=di_ctx, esi=reg, edx=clr_mask, ecx=set_val)
di_mask32:
    push rbx
    push r12
    push r13
    push r14
    mov rbx, rdi
    mov r12d, esi
    mov r13d, edx
    mov r14d, ecx
    call di_is_exec
    test eax, eax
    jz .done
    and r12d, 0x00FFFFFC
    mov rdi, qword [rbx + DI_HAL]
    mov esi, r12d
    call hal_mmio_rd32
    not r13d
    and eax, r13d
    or eax, r14d
    mov rdi, qword [rbx + DI_HAL]
    mov esi, r12d
    mov edx, eax
    call hal_mmio_wr32
.done:
    pop r14
    pop r13
    pop r12
    pop rbx
    ret

; di_rd8_bar0(rdi=di_ctx, esi=off) -> al ; di_wr8_bar0(rdi=di_ctx, esi=off, edx=val8)
di_rd8_bar0:
    mov r8, qword [rdi + DI_HAL]
    mov r9, qword [r8 + HAL_BAR0_BASE]
    mov r10d, esi
    cmp r10, qword [r8 + HAL_BAR0_SIZE]
    jae .oob
    lfence
    movzx eax, byte [r9 + r10]
    ret
.oob:
    xor eax, eax
    ret

di_wr8_bar0:
    mov r8, qword [rdi + DI_HAL]
    cmp qword [r8 + HAL_BAR0_RW], 0
    je .done
    mov r9, qword [r8 + HAL_BAR0_BASE]
    mov r10d, esi
    cmp r10, qword [r8 + HAL_BAR0_SIZE]
    jae .done
    mov byte [r9 + r10], dl
    sfence
    inc qword [r8 + HAL_WR_COUNT]
.done:
    ret

; di_wrvgac(rdi=di_ctx, esi=cr_idx, edx=val8) -> BAR0 0x6013D4/0x6013D5
di_wrvgac:
    push rbx
    push r12
    mov rbx, rdi
    mov r12d, edx
    mov edx, esi
    mov esi, 0x006013D4
    call di_wr8_bar0
    mov rdi, rbx
    mov esi, 0x006013D5
    mov edx, r12d
    call di_wr8_bar0
    pop r12
    pop rbx
    ret