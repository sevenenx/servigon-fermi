; fermi_disp_dp_p3.inc - fdp_train_link TPS1/TPS2 loop + fdp_program_activesym

    mov dword [rsp + 44], 0     ; cr_ok = 0
    mov dword [rsp + 48], 0     ; eq_ok = 0
    mov dword [rsp + 52], 1     ; phase = 1
.phase_l:
    cmp dword [rsp + 52], 2
    jg .train_end
    mov eax, [rsp + 52]
    mov dl, 0x21
    cmp eax, 1
    je .got_pat
    mov dl, 0x22
.got_pat:
    mov [rsp + 20], dl          ; pat
    mov ecx, eax
    shl ecx, 24
    mov rdi, rbx
    lea esi, [r13d + 0x61C10C]
    mov edx, 0x0F001000
    call dp_msk
    sub rsp, 16
    mov qword [rsp], 0
    mov rdi, rbx
    mov esi, [rsp + 44]         ; ch
    mov edx, 8
    mov ecx, 0x102
    lea r8, [rsp + 36]          ; &pat
    mov r9d, 1
    call PLT.fdp_aux_xfer
    add rsp, 16
    mov dword [rsp + 56], 0     ; tries = 0
.tries_l:
    cmp dword [rsp + 56], 5
    jge .phase_chk
    xor r14d, r14d              ; i = 0..nr-1
.lane_drv:
    cmp r14d, [rsp + 36]
    jae .lane_drv_done
    xor eax, eax                ; adj = 0
    cmp dword [rsp + 56], 0
    jne .rd_adj
    cmp dword [rsp + 52], 1
    je .got_adj
.rd_adj:
    mov ecx, r14d
    shr ecx, 1
    movzx eax, byte [rsp + 16 + rcx] ; ls[4 + (i>>1)]
    mov ecx, r14d
    and ecx, 1
    shl ecx, 2
    shr eax, cl
    and eax, 0x0F
.got_adj:
    mov r15d, eax
    and r15d, 3                 ; vs
    shr eax, 2
    and eax, 3                  ; pe
    mov edx, 3
    sub edx, eax                ; lim = 3 - pe
    cmp r15d, edx
    jbe .vs_ok
    mov r15d, edx
.vs_ok:
    mov [rsp + 60], eax         ; save pe
    mov [rsp + 64], edx         ; save lim
    mov rdi, rbx
    mov esi, r13d               ; loff
    mov edx, r14d               ; ln
    mov ecx, r15d               ; vs
    mov r8d, eax                ; pe
    call dp_set_drive
    mov eax, [rsp + 60]         ; pe
    mov edx, [rsp + 64]         ; lim
    mov ecx, eax
    shl ecx, 3
    or ecx, r15d                ; vs | (pe << 3)
    cmp r15d, edx
    jb .no_mvs
    or ecx, 4
.no_mvs:
    cmp eax, 3
    jb .no_mpe
    or ecx, 0x20
.no_mpe:
    mov [rsp + 8 + r14], cl     ; lset[i]
    inc r14d
    jmp .lane_drv

include 'fermi_disp_dp_p3b.inc'
