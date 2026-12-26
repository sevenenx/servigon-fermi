; fermi_disp_dp_p4b.inc - fdp_program_activesym watermark & hsym/vsym

.tu_done:
    ; wm = ((((100000 - ratio) * btu * ratio) / 100000) / 100000) + 6
    mov rax, 100000
    sub rax, r12
    mov ecx, [rsp + 40]         ; btu
    imul rax, rcx
    imul rax, r12
    mov rcx, 100000
    xor edx, edx
    div rcx
    xor edx, edx
    div rcx
    add eax, 6
    cmp eax, 6
    jae .wm_hi
    mov eax, 6
    jmp .wm_ok
.wm_hi:
    cmp eax, 63
    jbe .wm_ok
    mov eax, 63
.wm_ok:
    mov r14d, eax               ; wm
    mov r13d, [rsp]             ; soff
    mov ecx, [rsp + 40]         ; btu
    shl ecx, 2
    mov rdi, rbx
    lea esi, [r13d + 0x61C10C]
    mov edx, 0x000001FC
    call dp_msk
    mov ecx, [rsp + 52]         ; bva
    shl ecx, 24
    mov eax, [rsp + 48]         ; bvf
    shl eax, 16
    or ecx, eax
    mov eax, [rsp + 44]         ; bvi
    shl eax, 8
    or ecx, eax
    or ecx, r14d                ; wm
    mov rdi, rbx
    lea esi, [r13d + 0x61C128]
    mov edx, 0x010F7F3F
    call dp_msk
    ; hsym
    mov eax, [rsp + 20]         ; hblank
    cmp eax, 7
    jbe .hb_one
    sub eax, 7
    jmp .hb_mul
.hb_one:
    mov eax, 1
.hb_mul:
    mov ecx, [rsp + 4]          ; link_kbps
    imul rax, rcx
    xor edx, edx
    mov ecx, [rsp + 16]         ; pclk_khz
    div rcx
    mov r14d, eax               ; hsym
    mov eax, 12
    xor edx, edx
    div dword [rsp + 8]         ; 12 / lanes
    imul ecx, dword [rsp + 12], 3 ; 3 * ef
    add eax, ecx
    cmp r14d, eax
    jbe .hs_ok
    sub r14d, eax
.hs_ok:
    ; vsym
    mov eax, [rsp + 24]         ; vblank
    cmp eax, 25
    jbe .vb_one
    sub eax, 25
    jmp .vb_mul
.vb_one:
    mov eax, 1
.vb_mul:
    mov ecx, [rsp + 4]          ; link_kbps
    imul rax, rcx
    xor edx, edx
    mov ecx, [rsp + 16]         ; pclk_khz
    div rcx
    mov r15d, eax               ; vsym
    mov eax, 36
    xor edx, edx
    div dword [rsp + 8]         ; 36 / lanes
    add eax, 4
    cmp r15d, eax
    jbe .vs_ok
    sub r15d, eax
.vs_ok:
    mov rdi, rbx
    lea esi, [r13d + 0x61C1E8]
    mov edx, 0xFFFF
    mov ecx, r14d
    and ecx, 0xFFFF
    call dp_msk
    mov rdi, rbx
    lea esi, [r13d + 0x61C1EC]
    mov edx, 0xFFFFFF
    mov ecx, r15d
    and ecx, 0xFFFFFF
    call dp_msk
.ret:
    add rsp, 72
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    pret
pendfunc fdp_program_activesym

pic_noexec_stack
