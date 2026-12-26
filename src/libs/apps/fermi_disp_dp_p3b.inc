; fermi_disp_dp_p3b.inc - fdp_train_link status check & finish

.lane_drv_done:
    sub rsp, 16
    mov qword [rsp], 0
    mov rdi, rbx
    mov esi, [rsp + 44]         ; ch
    mov edx, 8
    mov ecx, 0x103
    lea r8, [rsp + 24]          ; lset
    mov r9d, [rsp + 52]         ; nr
    call PLT.fdp_aux_xfer
    add rsp, 16
    mov edi, 200
    cmp dword [rsp + 52], 1
    je .do_usl
    mov edi, 500
.do_usl:
    call PLT.usleep
    sub rsp, 16
    mov qword [rsp], 0
    mov rdi, rbx
    mov esi, [rsp + 44]         ; ch
    mov edx, 9
    mov ecx, 0x202
    lea r8, [rsp + 28]          ; ls
    mov r9d, 6
    call PLT.fdp_aux_xfer
    add rsp, 16
    test eax, eax
    jnz .phase_chk
    mov r8d, 1                  ; need = 1 (phase 1) or 7 (phase 2)
    cmp dword [rsp + 52], 1
    je .got_need
    mov r8d, 7
.got_need:
    mov r9d, 1                  ; all = 1
    xor r14d, r14d
    mov r15d, [rsp + 36]        ; nr
.chk_ln:
    cmp r14d, r15d
    jae .chk_align
    mov ecx, r14d
    shr ecx, 1
    movzx eax, byte [rsp + 12 + rcx] ; ls[i>>1]
    mov ecx, r14d
    and ecx, 1
    shl ecx, 2
    shr eax, cl
    and eax, 7
    and eax, r8d
    cmp eax, r8d
    je .chk_ln_next
    xor r9d, r9d
.chk_ln_next:
    inc r14d
    jmp .chk_ln
.chk_align:
    cmp dword [rsp + 52], 2
    jne .chk_all
    test byte [rsp + 14], 1     ; ls[2] & 1
    jnz .chk_all
    xor r9d, r9d
.chk_all:
    test r9d, r9d
    jz .tries_next
    cmp dword [rsp + 52], 1
    jne .set_eq
    mov dword [rsp + 44], 1
    jmp .phase_chk
.set_eq:
    mov dword [rsp + 48], 1
    jmp .phase_chk
.tries_next:
    inc dword [rsp + 56]
    jmp .tries_l
.phase_chk:
    cmp dword [rsp + 52], 1
    jne .phase_next
    cmp dword [rsp + 44], 0
    je .train_end
.phase_next:
    inc dword [rsp + 52]
    jmp .phase_l
.train_end:
    mov byte [rsp + 24], 0      ; p0 = 0
    mov rdi, rbx
    lea esi, [r13d + 0x61C10C]
    mov edx, 0x0F001000
    mov ecx, 0x00001000
    call dp_msk
    sub rsp, 16
    mov qword [rsp], 0
    mov rdi, rbx
    mov esi, [rsp + 44]         ; ch
    mov edx, 8
    mov ecx, 0x102
    lea r8, [rsp + 40]          ; &p0
    mov r9d, 1
    call PLT.fdp_aux_xfer
    add rsp, 16
    mov al, [rsp + 36]
    mov [r12 + DP_TRAIN_LANES], al
    mov al, [rsp + 32]
    mov [r12 + DP_TRAIN_BW], al
    xor eax, eax
    cmp dword [rsp + 44], 0
    je .st_ok
    cmp dword [rsp + 48], 0
    je .st_ok
    mov eax, 1
.st_ok:
    mov [r12 + DP_TRAIN_OK], eax
    test eax, eax
    jnz .ret_z
    mov eax, -2
    jmp .ret
.ret_z:
    xor eax, eax
    jmp .ret
.err1:
    mov eax, -1
.ret:
    add rsp, 72
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    pret
pendfunc fdp_train_link

include 'fermi_disp_dp_p4.inc'
