; fermi_display_p2b.inc - disp_watch_hpd

; static void disp_watch_hpd(gpu, secs)
plfunc disp_watch_hpd
    push rbx
    push r12
    push r13
    push r14
    push r15
    sub rsp, 24                 ; [rsp+0..11]=prev[3], [rsp+12]=gh, [rsp+16]=st
    mov rbx, rdi                ; gpu
    lea r12d, [esi + esi]       ; secs * 2
    mov dword [rsp], -1
    mov dword [rsp + 4], -1
    mov dword [rsp + 8], -1
    xor r13d, r13d              ; t = 0
.t_l:
    cmp r13d, r12d
    jge .done
    xor r14d, r14d              ; p = 0..2
.p_l:
    cmp r14d, FDP_MAX_PORTS
    jge .t_wait
    mov dword [rsp + 12], 0
    mov dword [rsp + 16], 0
    mov rdi, rbx
    mov esi, r14d
    lea rdx, [rsp + 12]
    lea rcx, [rsp + 16]
    call PLT.fdp_read_hpd
    cmp eax, [rsp + r14*4]
    je .p_next
    mov [rsp + r14*4], eax
    mov r15d, eax
    cvtsi2sd xmm0, r13d
    mulsd xmm0, [k_half]
    lea rdi, [k_fmt_watch]
    lea esi, [r14d + 1]
    mov edx, r15d
    mov ecx, [rsp + 12]
    mov r8d, [rsp + 16]
    mov eax, 1
    call PLT.printf
    mov rax, [GOT.stdout]
    mov rdi, [rax]
    call PLT.fflush
.p_next:
    inc r14d
    jmp .p_l
.t_wait:
    mov edi, 500000
    call PLT.usleep
    inc r13d
    jmp .t_l
.done:
    add rsp, 24
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    pret
pendfunc disp_watch_hpd

include 'fermi_display_p3.inc'
