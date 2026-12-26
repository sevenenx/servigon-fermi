; fermi_viewer_main4.inc - Live window render/present loop & cleanup

    xor r12d, r12d              ; f = 0
.wf_l:
    cmp r12d, [rsp + 1300]
    jae .wf_done
    mov rdi, [rsp + 1376]
    cmp dword [rsp + 1348], 0
    je .poll_x11
    call PLT.fv_wl_poll_closed
    jmp .poll_chk
.poll_x11:
    call PLT.fv_x11_poll_closed
.poll_chk:
    test eax, eax
    jnz .wf_done
    mov eax, r12d
    cvtsi2ss xmm0, rax
    mulss xmm0, [k_f32_008]
    lea rdi, [rsp + 352]
    lea rsi, [rsp + 64]
    mov edx, [rsp + 1308]
    lea rcx, [rsp + 288]
    call fv_build_objs
    sub rsp, 32
    lea rax, [k_clr]
    mov [rsp], rax
    mov qword [rsp + 8], 1
    lea rax, [rsp + 32 + 1352]
    mov [rsp + 16], rax
    mov rdi, rbx
    lea rsi, [rsp + 32]
    lea rdx, [rsp + 32 + 352]
    mov ecx, 3
    lea r8, [k_light]
    lea r9, [k_eye]
    call PLT.fermi_3d_render
    add rsp, 32
    test eax, eax
    jnz .wf_done
    mov rax, [rsp + 1352]
    add [rsp + 1360], rax
    cmp dword [rsp + 1384], 0
    je .sw_read
    mov rdi, rbx
    lea rsi, [rsp + 968]        ; &pm
    mov rdx, [rsp + FS3_FB_VA]
    mov rcx, [rsp + 1392]       ; xrgb
    call PLT.fermi_prime_present_xrgb
    jmp .got_px
.sw_read:
    mov rdi, rbx
    mov rsi, rsp
    mov rdx, [rsp + 1400]       ; raw
    call PLT.fermi_3d_read_rgba
    mov eax, [rsp + 1288]
    mov ecx, [rsp + 1292]
    imul rdx, rax, 1
    imul rdx, rcx
    mov rdi, [rsp + 1392]
    mov rsi, [rsp + 1400]
    call fv_rgba_to_xrgb
.got_px:
    inc dword [rsp + 1388]      ; done++
    mov byte [rsp + 1104], 0    ; title[0] = 0
    mov eax, r12d
    xor edx, edx
    mov ecx, 10
    div ecx
    cmp edx, 9
    jne .do_pres
    mov rdi, rbx
    lea rsi, [rsp + 928]
    call PLT.fermi_info
    call fv_now_s
    subsd xmm0, [rsp + 1368]    ; el
    pxor xmm1, xmm1             ; pfps = 0.0
    ucomisd xmm0, [k_d_1e_4]
    jbe .pf_ok
    mov eax, [rsp + 1388]
    cvtsi2sd xmm1, rax
    divsd xmm1, xmm0            ; pfps
.pf_ok:
    pxor xmm0, xmm0             ; gfps = 0.0
    cmp qword [rsp + 1360], 0
    je .gf_ok
    mov eax, [rsp + 1388]
    cvtsi2sd xmm0, rax
    cvtsi2sd xmm2, qword [rsp + 1360]
    mulsd xmm2, [k_d_1e_9]
    divsd xmm0, xmm2            ; gfps
.gf_ok:
    mov eax, [rsp + 1344]
    cvtsi2sd xmm2, rax
    mulsd xmm2, xmm0
    divsd xmm2, [k_d_1e6]
    lea rcx, [k_x11_lbl]
    cmp dword [rsp + 1348], 0
    je .t_lbl
    lea rcx, [k_wl_lbl]
.t_lbl:
    sub rsp, 16
    mov eax, [rsp + 16 + 928 + FI_MHZ]
    mov [rsp], rax
    mov eax, [rsp + 16 + 928 + FI_THERM]
    mov [rsp + 8], rax
    lea rdi, [rsp + 16 + 1104]
    mov esi, 160
    lea rdx, [k_fmt_title]
    mov r8d, [rsp + 16 + 1288]
    mov r9d, [rsp + 16 + 1292]
    mov eax, 3
    call PLT.snprintf
    add rsp, 16
.do_pres:
    xor edx, edx
    cmp byte [rsp + 1104], 0
    je .pr_call
    lea rdx, [rsp + 1104]
.pr_call:
    mov rdi, [rsp + 1376]
    mov rsi, [rsp + 1392]
    cmp dword [rsp + 1348], 0
    je .pr_x11
    call PLT.fv_wl_present_xrgb
    jmp .wf_next
.pr_x11:
    call PLT.fv_x11_present_xrgb
.wf_next:
    inc r12d
    jmp .wf_l

include 'fermi_viewer_main5.inc'
