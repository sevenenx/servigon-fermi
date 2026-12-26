; =============================================================================
; libfermi_disp.asm - 100% Pure FASM2 Ring-3 Display / PMGR / DP-AUX IPC
; =============================================================================
format ELF64
include 'pic_abi.inc'
include 'fermi_core_defs.inc'

extrn fermi_rpc
extrn memcpy

section '.rodata' align 8
plobj k_edid_hdr
    db 0x00, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0x00
pendobj k_edid_hdr

section '.text' executable align 16

pfunc fermi_disp_rd32
    push rbx
    sub rsp, 88                 ; [rsp]=a[10], [rsp+48]=rep
    test rdi, rdi
    jz .ei
    test rdx, rdx
    jz .ei
    mov rbx, rdx
    mov qword [rsp], 0
    mov qword [rsp + 8], 0
    mov qword [rsp + 16], 0
    mov qword [rsp + 24], 0
    mov qword [rsp + 32], 0
    mov [rsp], esi
    mov esi, FIPC_OP_DISP_RD
    mov rdx, rsp
    xor ecx, ecx
    xor r8d, r8d
    lea r9, [rsp + 48]
    call PLT.fermi_rpc
    test eax, eax
    jnz .r
    mov ecx, [rsp + 48 + REP_AUX]
    mov [rbx], ecx
    jmp .r
.ei: mov eax, -EINVAL
.r: add rsp, 88
    pop rbx
    pret
pendfunc fermi_disp_rd32

pfunc fermi_disp_wr32
    sub rsp, 88
    test rdi, rdi
    jz .ei
    mov qword [rsp], 0
    mov qword [rsp + 8], 0
    mov qword [rsp + 16], 0
    mov qword [rsp + 24], 0
    mov qword [rsp + 32], 0
    mov [rsp], esi
    mov [rsp + 4], edx
    mov esi, FIPC_OP_DISP_WR
    mov rdx, rsp
    xor ecx, ecx
    xor r8d, r8d
    lea r9, [rsp + 48]
    call PLT.fermi_rpc
    add rsp, 88
    pret
.ei: mov eax, -EINVAL
    add rsp, 88
    pret
pendfunc fermi_disp_wr32

; int fermi_disp_dp_aux(ctx, ch, cmd, addr, buf, len, stat_out*)
pfunc fermi_disp_dp_aux
    push rbx
    push r12
    push r13
    push r14
    sub rsp, 104                ; [rsp]=a[10](40B), [rsp+48]=rep(32B), [rsp+80]=raw(16B)
    test rdi, rdi
    jz .ei
    cmp esi, 3
    ja .ei
    test r9d, r9d
    jz .ei
    cmp r9d, 16
    ja .ei
    mov rbx, rdi
    mov r12d, edx               ; cmd
    mov r13, r8                 ; buf
    mov r14d, r9d               ; len
    mov qword [rsp], 0
    mov qword [rsp + 8], 0
    mov qword [rsp + 16], 0
    mov qword [rsp + 24], 0
    mov qword [rsp + 32], 0
    mov [rsp], esi              ; ch
    mov [rsp + 4], edx          ; cmd
    mov [rsp + 8], ecx          ; addr
    mov [rsp + 12], r9d         ; len
    test r13, r13
    jz .call_rpc
    test r12d, 1
    jnz .call_rpc
    lea rdi, [rsp + 16]
    mov rsi, r13
    mov edx, r14d
    call PLT.memcpy
.call_rpc:
    mov rdi, rbx
    mov esi, FIPC_OP_DISP_AUX
    mov rdx, rsp
    xor ecx, ecx
    xor r8d, r8d
    lea r9, [rsp + 48]
    call PLT.fermi_rpc
    test eax, eax
    jnz .ret
    mov rcx, [rbp + 16]         ; 7th arg = stat_out*
    test rcx, rcx
    jz .rd_cp
    mov edx, [rsp + 48 + REP_AUX]
    mov [rcx], edx
.rd_cp:
    test r13, r13
    jz .ok
    test r12d, 1
    jz .ok
    mov rax, [rsp + 48 + REP_Q0]
    mov [rsp + 80], rax
    mov rax, [rsp + 48 + REP_Q1]
    mov [rsp + 88], rax
    mov rdi, r13
    lea rsi, [rsp + 80]
    mov edx, r14d
    call PLT.memcpy
.ok: xor eax, eax
    jmp .ret
.ei: mov eax, -EINVAL
.ret:
    add rsp, 104
    pop r14
    pop r13
    pop r12
    pop rbx
    pret
pendfunc fermi_disp_dp_aux

pfunc fermi_disp_aux_edid
    push rbx
    push r12
    push r13
    push r14
    sub rsp, 32                 ; [rsp+0]=arg7(stat*), [rsp+16]=st(4B), [rsp+20]=z(1B)
    test rdi, rdi
    jz .ei
    test rdx, rdx
    jz .ei
    cmp esi, 3
    ja .ei
    mov rbx, rdi
    mov r12d, esi
    mov r13, rdx
    mov rdi, r13
    xor eax, eax
    mov ecx, 16
    rep stosq
    mov dword [rsp + 16], 0
    mov byte [rsp + 20], 0
    lea rax, [rsp + 16]
    mov [rsp], rax
    mov rdi, rbx
    mov esi, r12d
    mov edx, 4
    mov ecx, 0x50
    lea r8, [rsp + 20]
    mov r9d, 1
    call fermi_disp_dp_aux
    test eax, eax
    jnz .eio
    test dword [rsp + 16], 0x000F0F00
    jnz .enodev
    xor r14d, r14d

include 'libfermi_disp_s2.inc'
