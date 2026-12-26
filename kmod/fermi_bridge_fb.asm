; fermi_bridge_fb.asm - Pure FASM2 Ring-0 60 FPS Dirty-Span FB Upload (0 BAR3)
format ELF64
include 'kmod_offsets.inc'
include 'kmod_abi.inc'
include 'fermi_bridge_defs.inc'
NV_PBUS_BAR0_WIN = 0x001700
extrn fermi_vram_flush
extrn fermi_pramin_write_span
extrn mutex_lock
extrn mutex_unlock
extrn vzalloc_noprof
extrn __cond_resched
section '.text' executable align 16
kfunc fermi_evo_upload_fb
    push rbx
    push r12
    push r13
    push r14
    push r15
    sub rsp, 56
    test rdi, rdi
    jz .exit
    cmp dword [rdi + FDEV_VRAM_RDY], 0
    je .exit
    test rdx, rdx
    jz .exit
    movzx r12d, sil
    cmp r12d, FERMI_HEADS
    jae .exit
    mov rbx, rdi
    mov [rbp - 56], rdx
    mov [rbp - 60], ecx
    mov [rbp - 72], r9d
    mov eax, FERMI_DISP_FB0_OFF
    mov edx, FERMI_DISP_FB1_OFF
    test r12d, r12d
    cmovnz eax, edx
    add rax, FERMI_DISP_VRAM_BASE
    mov [rbp - 48], rax
    mov eax, [rbx + FDEV_HEAD_PITCH + r12*4]
    test eax, eax
    jnz .have_dp
    lea eax, [r8*4 + 255]
    and eax, -256
.have_dp:
    mov [rbp - 64], eax
    cmp ecx, eax
    cmovb eax, ecx
    and eax, -8
    jz .exit
    mov [rbp - 68], eax
    mov eax, [rbp - 64]
    mov edx, [rbp - 72]
    imul rax, rdx
    cmp rax, FERMI_DISP_FB_MAXSZ
    jbe .h_ok
    mov eax, FERMI_DISP_FB_MAXSZ
    xor edx, edx
    div dword [rbp - 64]
    mov [rbp - 72], eax
.h_ok:
    lea rdi, [rbx + FDEV_DISP_LOCK]
    call PLT.mutex_lock
    mov rax, [rbx + FDEV_FB_SHADOW + r12*8]
    test rax, rax
    jnz .have_sh
    mov edi, FERMI_DISP_FB_MAXSZ
    call PLT.vzalloc_noprof
    mov [rbx + FDEV_FB_SHADOW + r12*8], rax
.have_sh:
    mov [rbp - 96], rax         ; sh_base
    mov qword [rbp - 88], 0     ; dirty=0, full=0
    mov ecx, [rbp - 64]
    mov edx, [rbp - 72]
    test rax, rax
    jz .set_full
    cmp [rbx + FDEV_SH_PITCH + r12*4], ecx
    jne .set_full
    cmp [rbx + FDEV_SH_H + r12*4], edx
    je .setup_win
.set_full:
    mov [rbx + FDEV_SH_PITCH + r12*4], ecx
    mov [rbx + FDEV_SH_H + r12*4], edx
    mov dword [rbp - 84], 1
.setup_win:
    mov rax, [rbx + FDEV_BAR0]
    mov eax, [rax + NV_PBUS_BAR0_WIN]
    mov [rbp - 76], eax         ; old_win
    mov [rbp - 80], eax         ; cur_win
    xor r13d, r13d              ; y
.row_loop:
    cmp r13d, [rbp - 72]
    jae .rows_done
    mov eax, [rbp - 60]
    imul rax, r13
    add rax, [rbp - 56]
    mov r14, rax                ; sr
    mov r15, [rbp - 96]
    test r15, r15
    jz .do_full_row
    mov eax, [rbp - 64]
    imul rax, r13
    add r15, rax                ; sh
    cmp dword [rbp - 84], 0
    jne .do_full_row
    mov ecx, [rbp - 68]
    shr ecx, 3
    xor edx, edx
.find_x0:
    mov rax, [r14 + rdx*8]
    cmp rax, [r15 + rdx*8]
    jne .found_x0
    inc edx
    cmp edx, ecx
    jb .find_x0
    jmp .row_next
.found_x0:
    lea r8d, [rcx - 1]
.find_x1:
    cmp r8d, edx
    jbe .found_x1
    mov rax, [r14 + r8*8]
    cmp rax, [r15 + r8*8]
    jne .found_x1
    dec r8d
    jmp .find_x1
.found_x1:
    mov ecx, r8d
    sub ecx, edx
    inc ecx
    lea rsi, [r14 + rdx*8]
    lea rdi, [r15 + rdx*8]
    mov r9d, ecx
    rep movsq
    mov r8d, r9d
    shl r8d, 3
    lea rcx, [r14 + rdx*8]
    mov eax, [rbp - 64]
    imul rax, r13
    add rax, [rbp - 48]
    lea rdx, [rax + rdx*8]
    mov rdi, rbx
    lea rsi, [rbp - 80]
    call PLT.fermi_pramin_write_span
    mov dword [rbp - 88], 1
    jmp .row_next
.do_full_row:
    test r15, r15
    jz .skip_sh_copy
    mov rdi, r15
    mov rsi, r14
    mov ecx, [rbp - 68]
    shr ecx, 3
    rep movsq
.skip_sh_copy:
    mov eax, [rbp - 64]
    imul rax, r13
    add rax, [rbp - 48]
    mov rdx, rax
    mov rcx, r14
    mov r8d, [rbp - 68]
    mov rdi, rbx
    lea rsi, [rbp - 80]
    call PLT.fermi_pramin_write_span
    mov dword [rbp - 88], 1
.row_next:
    mov eax, r13d
    and eax, 63
    cmp eax, 63
    jne .inc_y
    mov rax, [rbx + FDEV_BAR0]
    mov ecx, [rbp - 76]
    mov [rax + NV_PBUS_BAR0_WIN], ecx
    mov [rbp - 80], ecx
    call PLT.__cond_resched
.inc_y:
    inc r13d
    jmp .row_loop

include 'fermi_bridge_fb_p2.inc'
