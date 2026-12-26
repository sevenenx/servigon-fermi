; =============================================================================
; fermi_disp_dp.asm - Pure FASM2 GF108M Physical DP Link Training & ActiveSym
; =============================================================================
format ELF64
include 'pic_abi.inc'
include 'fermi_disp_defs.inc'

extrn fermi_disp_rd32
extrn fermi_disp_wr32
extrn fdp_aux_xfer
extrn usleep

section '.rodata' align 8
plobj k_dp_lanes
    db 2, 1, 0, 3
pendobj k_dp_lanes
plobj k_dpcfg
    db 0, 0, 0x16, 0x00, 0x00
    db 0, 1, 0x1A, 0x0A, 0x00
    db 0, 2, 0x21, 0x16, 0x02
    db 0, 3, 0x2C, 0x2E, 0x06
    db 1, 0, 0x21, 0x00, 0x00
    db 1, 1, 0x28, 0x0F, 0x02
    db 1, 2, 0x30, 0x1F, 0x06
    db 2, 0, 0x2D, 0x00, 0x01
    db 2, 1, 0x36, 0x17, 0x06
    db 3, 0, 0x43, 0x00, 0x06
pendobj k_dpcfg

section '.text' executable align 16

; static uint32_t dp_rd(gpu, reg)
plfunc dp_rd
    sub rsp, 16
    mov dword [rsp], 0
    mov rdx, rsp
    call PLT.fermi_disp_rd32
    mov eax, [rsp]
    add rsp, 16
    pret
pendfunc dp_rd

; static void dp_msk(gpu, reg, mask, val)
plfunc dp_msk
    push rbx
    push r12
    push r13
    push r14
    mov rbx, rdi
    mov r12d, esi
    mov r13d, edx
    mov r14d, ecx
    and r14d, r13d
    mov rdi, rbx
    mov esi, r12d
    call dp_rd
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
pendfunc dp_msk

; static void dp_set_drive(gpu, loff, ln, vs, pe)
plfunc dp_set_drive
    push rbx
    push r12
    push r13
    push r14
    push r15
    sub rsp, 24                 ; [rsp]=dc, [rsp+4]=pd, [rsp+8]=pu, [rsp+12]=sh, [rsp+16]=ln
    mov rbx, rdi                ; gpu
    mov r12d, esi               ; loff
    movzx r13d, dl              ; ln
    movzx r14d, cl              ; vs
    movzx r15d, r8b             ; pe
    mov [rsp + 16], r13d
    mov dword [rsp], 0x16       ; dc
    mov dword [rsp + 4], 0      ; pd
    mov dword [rsp + 8], 0      ; pu
    lea rax, [k_dpcfg]
    xor ecx, ecx
.find_l:
    cmp ecx, 10
    jge .found
    movzx edx, byte [rax]
    cmp edx, r14d
    jne .find_next
    movzx edx, byte [rax + 1]
    cmp edx, r15d
    jne .find_next
    movzx edx, byte [rax + 2]
    mov [rsp], edx
    movzx edx, byte [rax + 3]
    mov [rsp + 4], edx
    movzx edx, byte [rax + 4]
    mov [rsp + 8], edx
    jmp .found
.find_next:
    add rax, 5
    inc ecx
    jmp .find_l
.found:
    lea rax, [k_dp_lanes]
    movzx ecx, byte [rax + r13]
    shl ecx, 3                  ; sh
    mov [rsp + 12], ecx
    mov edx, 0xFF
    shl edx, cl
    mov r14d, [rsp]             ; dc
    shl r14d, cl
    mov rdi, rbx
    lea esi, [r12d + 0x61C118]
    mov ecx, r14d
    call dp_msk
    mov ecx, [rsp + 12]
    mov edx, 0xFF
    shl edx, cl
    mov r14d, [rsp + 4]         ; pd
    shl r14d, cl
    mov rdi, rbx
    lea esi, [r12d + 0x61C120]
    mov ecx, r14d
    call dp_msk
    cmp dword [rsp + 16], 0
    je .set_pu
    mov rdi, rbx
    lea esi, [r12d + 0x61C130]
    call dp_rd
    shr eax, 8
    and eax, 0xFF
    cmp eax, [rsp + 8]
    jae .done
.set_pu:
    mov ecx, [rsp + 8]
    shl ecx, 8
    mov rdi, rbx
    lea esi, [r12d + 0x61C130]
    mov edx, 0xFF00
    call dp_msk
.done:
    add rsp, 24
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    pret
pendfunc dp_set_drive

include 'fermi_disp_dp_p2.inc'
