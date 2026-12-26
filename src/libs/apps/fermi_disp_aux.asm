; =============================================================================
; fermi_disp_aux.asm - Pure FASM2 GF108M HPD GPIO, DP-AUX & Hybrid-Pad I2C DDC
; =============================================================================
format ELF64
include 'pic_abi.inc'
include 'fermi_disp_defs.inc'

extrn fermi_disp_rd32
extrn fermi_disp_wr32
extrn fedid_decode
extrn memset
extrn memcpy
extrn usleep

section '.rodata' align 8
plobj k_hpd_gpio
    db 1, 19, 15
pendobj k_hpd_gpio
align 4
plobj k_i2c_reg
    dd 0x00E764, 0x00E780, 0x00E79C
pendobj k_i2c_reg
plobj k_greg
    dd 0x00E104, 0x00E108, 0x00E280, 0x00E284
pendobj k_greg

section '.text' executable align 16

; static uint32_t aux_rd(gpu, reg)
plfunc aux_rd
    sub rsp, 16
    mov dword [rsp], 0
    mov rdx, rsp
    call PLT.fermi_disp_rd32
    mov eax, [rsp]
    add rsp, 16
    pret
pendfunc aux_rd

; static void aux_msk(gpu, reg, mask, val)
plfunc aux_msk
    push rbx
    push r12
    push r13
    push r14
    mov rbx, rdi                ; gpu
    mov r12d, esi               ; reg
    mov r13d, edx               ; mask
    mov r14d, ecx               ; val
    and r14d, r13d              ; val & mask
    mov rdi, rbx
    mov esi, r12d
    call aux_rd
    not r13d
    and eax, r13d
    or eax, r14d
    mov rdi, rbx
    mov esi, r12d
    mov edx, eax
    call PLT.fermi_disp_wr32
    pop r14
    pop r13
    pop r12
    pop rbx
    pret
pendfunc aux_msk

; static void aux_pad_mode(gpu, ch, to_i2c)
plfunc aux_pad_mode
    push rbx
    push r12
    push r13
    sub rsp, 8
    mov rbx, rdi                ; gpu
    imul r12d, esi, 0x50        ; b = ch * 0x50
    mov r13d, edx               ; to_i2c
    lea esi, [r12d + 0x00E500]
    mov edx, 0x0000C003
    mov ecx, 0x00000002
    test r13d, r13d
    jz .m1
    mov ecx, 0x0000C001
.m1:
    mov rdi, rbx
    call aux_msk
    mov rdi, rbx
    lea esi, [r12d + 0x00E50C]
    mov edx, 1
    xor ecx, ecx
    call aux_msk
    add rsp, 8
    pop r13
    pop r12
    pop rbx
    pret
pendfunc aux_pad_mode

; int fdp_read_hpd(gpu, port_idx, *gpio_hi, *aux_stat)
pfunc fdp_read_hpd
    push rbx
    push r12
    push r13
    push r14
    push r15
    sub rsp, 8
    test rdi, rdi
    jz .err
    test esi, esi
    js .err
    cmp esi, FDP_MAX_PORTS
    jge .err
    mov rbx, rdi                ; gpu
    mov r12d, esi               ; port_idx
    mov r13, rdx                ; gpio_hi
    mov r14, rcx                ; aux_stat
    lea rax, [k_hpd_gpio]
    movzx r15d, byte [rax + r12] ; line
    mov eax, r15d
    shr eax, 3
    lea rcx, [k_greg]
    mov esi, [rcx + rax*4]
    mov rdi, rbx
    call aux_rd                 ; gv
    mov ecx, r15d
    and ecx, 7
    shl ecx, 2
    mov edx, 4
    shl edx, cl
    xor r15d, r15d              ; hi = 0
    test eax, edx
    jz .no_hi
    mov r15d, 1
.no_hi:
    imul esi, r12d, 0x50
    add esi, 0x00E4E8
    mov rdi, rbx
    call aux_rd                 ; st
    test r13, r13
    jz .no_gh
    mov [r13], r15d
.no_gh:
    test r14, r14
    jz .no_st
    mov [r14], eax
.no_st:
    mov edx, r15d
    test eax, 0x10000000
    jz .ret_v
    mov edx, 1
.ret_v:
    mov eax, edx
    jmp .done
.err:
    mov eax, -1
.done:
    add rsp, 8
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    pret
pendfunc fdp_read_hpd

include 'fermi_disp_aux_p2.inc'
