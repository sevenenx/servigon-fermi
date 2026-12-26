; fermi_viewer_main3.inc - Headless summary + Live Wayland/X11 Window loop

.hl_done:
    call fv_now_s
    subsd xmm0, [rsp + 1368]    ; dt
    movsd [rsp + 1368], xmm0
    mov eax, [rsp + 1288]
    mov ecx, [rsp + 1292]
    imul r13, rax, 4
    imul r13, rcx               ; total_bytes = W*H*4
    mov rdi, r13
    call PLT.malloc
    mov r12, rax                ; chkfb
    mov rdi, rbx
    mov rsi, rsp                ; &st
    mov rdx, r12
    call PLT.fermi_3d_read_rgba
    xor r14d, r14d              ; lit = 0
    xor rcx, rcx
.lit_l:
    cmp rcx, r13
    jae .lit_done
    cmp byte [r12 + rcx], 40
    ja .lit_inc
    cmp byte [r12 + rcx + 1], 45
    ja .lit_inc
    cmp byte [r12 + rcx + 2], 55
    jbe .lit_n
.lit_inc:
    inc r14d
.lit_n:
    add rcx, 4
    jmp .lit_l
.lit_done:
    mov rdi, r12
    call PLT.free
    mov rdi, rbx
    lea rsi, [rsp + 928]        ; &inf
    call PLT.fermi_info
    mov eax, [rsp + 1296]       ; hframes
    cvtsi2sd xmm0, rax
    movapd xmm1, xmm0
    divsd xmm0, [rsp + 1368]    ; fps
    cvtsi2sd xmm2, qword [rsp + 1360]
    mulsd xmm2, [k_d_1e_9]
    divsd xmm1, xmm2            ; gfps
    mov eax, [rsp + 1344]       ; total_tris
    cvtsi2sd xmm2, rax
    mulsd xmm2, xmm0
    divsd xmm2, [k_d_1e6]       ; Mtri/s
    sub rsp, 16
    mov eax, [rsp + 16 + 928 + FI_THERM]
    mov [rsp], rax
    lea rdi, [k_fmt_hl]
    mov esi, [rsp + 16 + 1288]
    mov edx, [rsp + 16 + 1292]
    mov ecx, [rsp + 16 + 1296]
    mov r8d, r14d
    mov r9d, [rsp + 16 + 928 + FI_MHZ]
    mov eax, 3
    call PLT.printf
    add rsp, 16
    cmp r14d, 50000
    jae .win_sec
    mov rax, [GOT.stderr]
    mov rdi, [rax]
    lea rsi, [k_err_img]
    xor eax, eax
    call PLT.fprintf
    mov eax, 1
    jmp .ret

.win_sec:
    cmp dword [rsp + 1300], 0
    je .finish_ok
    mov dword [rsp + 1348], 0   ; is_wl = 0
    mov qword [rsp + 1376], 0   ; win = NULL
    mov rdi, [rsp + 1280]
    lea rsi, [k_s_x11]
    call PLT.strcmp
    test eax, eax
    jz .try_x11
    mov edi, [rsp + 1288]
    mov esi, [rsp + 1292]
    lea rdx, [k_init_title]
    call PLT.fv_wl_open
    test rax, rax
    jz .try_x11
    mov [rsp + 1376], rax
    mov dword [rsp + 1348], 1
.try_x11:
    cmp qword [rsp + 1376], 0
    jne .win_ok
    mov rdi, [rsp + 1280]
    lea rsi, [k_s_wayland]
    call PLT.strcmp
    test eax, eax
    jz .no_dpy
    mov edi, [rsp + 1288]
    mov esi, [rsp + 1292]
    lea rdx, [k_init_title]
    call PLT.fv_x11_open
    mov [rsp + 1376], rax
    test rax, rax
    jnz .win_ok
.no_dpy:
    mov rax, [GOT.stderr]
    mov rdi, [rax]
    lea rsi, [k_err_dpy]
    xor eax, eax
    call PLT.fprintf
    mov eax, 1
    jmp .ret
.win_ok:
    lea rdi, [rsp + 968]        ; zero pm
    xor esi, esi
    mov edx, SZ_FERMI_PRIME
    call PLT.memset
    mov dword [rsp + 1384], 0   ; use_pm = 0
    cmp dword [rsp + 1304], 0
    jne .pm_done
    test dword [rsp + 1288], 127
    jnz .pm_done
    test dword [rsp + 1292], 15
    jnz .pm_done
    sub rsp, 16
    mov rax, [rsp + 16 + 1272]  ; sdir
    mov [rsp], rax
    mov rdi, rbx
    lea rsi, [rsp + 16 + 968]   ; &pm
    mov edx, [rsp + 16 + 1288]  ; W
    mov ecx, edx                ; W
    mov r8d, [rsp + 16 + 1292]  ; H
    mov r9d, 1
    call PLT.fermi_prime_init
    add rsp, 16
    test eax, eax
    jnz .pm_done
    mov dword [rsp + 1384], 1
.pm_done:
    mov eax, [rsp + 1288]
    mov ecx, [rsp + 1292]
    imul r13, rax, 4
    imul r13, rcx
    mov rdi, r13
    call PLT.malloc
    mov [rsp + 1392], rax       ; xrgb
    mov rdi, r13
    call PLT.malloc
    mov [rsp + 1400], rax       ; raw
    mov qword [rsp + 1360], 0   ; gns_sum
    mov qword [rsp + 1352], 0   ; gns
    mov dword [rsp + 1388], 0   ; done = 0
    call fv_now_s
    movsd [rsp + 1368], xmm0    ; t0
    mov rdi, rbx
    lea rsi, [rsp + 928]        ; &inf
    call PLT.fermi_info

include 'fermi_viewer_main4.inc'
