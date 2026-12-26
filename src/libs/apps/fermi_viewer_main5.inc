; fermi_viewer_main5.inc - window summary & cleanup

.wf_done:
    call fv_now_s
    subsd xmm0, [rsp + 1368]    ; dt
    mov eax, [rsp + 1388]       ; done
    cvtsi2sd xmm2, rax
    divsd xmm2, xmm0            ; present FPS
    pxor xmm1, xmm1             ; gfps
    cmp qword [rsp + 1360], 0
    je .wgf_ok
    cvtsi2sd xmm1, rax
    cvtsi2sd xmm3, qword [rsp + 1360]
    mulsd xmm3, [k_d_1e_9]
    divsd xmm1, xmm3
.wgf_ok:
    movapd xmm0, xmm2
    lea rsi, [k_x11_be]
    cmp dword [rsp + 1348], 0
    je .wbe_ok
    lea rsi, [k_wl_be]
.wbe_ok:
    lea rdx, [k_pm_bar1]
    cmp dword [rsp + 1384], 0
    je .wpm_ok
    lea rdx, [k_pm_565]
    cmp dword [rsp + 968 + FP_TURBO_GTT], 0
    je .wpm_ok
    lea rdx, [k_pm_gtt]
.wpm_ok:
    sub rsp, 16
    mov eax, [rsp + 16 + 928 + FI_MHZ]
    mov [rsp], rax
    mov eax, [rsp + 16 + 928 + FI_THERM]
    mov [rsp + 8], rax
    lea rdi, [k_fmt_win]
    mov ecx, [rsp + 16 + 1288]
    mov r8d, [rsp + 16 + 1292]
    mov r9d, [rsp + 16 + 1388]
    mov eax, 2
    call PLT.printf
    add rsp, 16
    mov rdi, [rsp + 1376]
    cmp dword [rsp + 1348], 0
    je .cl_x11
    call PLT.fv_wl_close
    jmp .cl_pm
.cl_x11:
    call PLT.fv_x11_close
.cl_pm:
    mov rdi, rbx
    lea rsi, [rsp + 968]
    call PLT.fermi_prime_fini
    mov rdi, [rsp + 1392]
    call PLT.free
    mov rdi, [rsp + 1400]
    call PLT.free
.finish_ok:
    mov rdi, rbx
    xor esi, esi
    call PLT.fermi_boost
    mov rdi, rbx
    call PLT.fermi_close
    xor eax, eax
.ret:
    add rsp, 1464
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    pret
pendfunc main

pic_noexec_stack
