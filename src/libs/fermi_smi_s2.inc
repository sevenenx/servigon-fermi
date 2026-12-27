.open_ok:
    mov rbx, rax
    lea rdi, [rsp + 72]
    xor eax, eax
    mov ecx, 8
    rep stosq                   ; zero br(40B) + did(16B) + stale(8B)
    mov rdi, rbx
    mov rsi, rsp
    call PLT.fermi_mem_info
    test eax, eax
    jnz .rpc_fail
    mov rdi, rbx
    lea rsi, [rsp + 40]
    call PLT.fermi_stats
    test eax, eax
    jnz .rpc_fail
    mov rdi, rbx
    lea rsi, [rsp + 72]
    call PLT.fermi_bridge_stat
    mov rdi, rbx
    lea rsi, [rsp + 112]
    call PLT.fermi_daemon_info
    test eax, eax
    jnz .mark_stale
    cmp dword [rsp + 112 + DID_ABI], FIPC_ABI_V60
    je .did_done
    cmp dword [rsp + 112 + DID_ABI], FIPC_ABI_V51
    jne .mark_stale
    mov ecx, [rsp + 112 + DID_PID]
    test ecx, ecx
    jz .did_done
    lea rdi, [rsp + 136]
    mov esi, 48
    lea rdx, [k_fmt_proc]
    xor eax, eax
    call PLT.snprintf
    lea rdi, [rsp + 136]
    lea rsi, [rsp + 184]
    mov edx, 255
    call PLT.readlink
    test rax, rax
    jle .did_done
    mov byte [rsp + 184 + rax], 0
    lea rdi, [rsp + 184]
    lea rsi, [k_deleted]
    call PLT.strstr
    test rax, rax
    jz .did_done
.mark_stale: mov dword [rsp + 128], 1
.did_done: mov eax, [rsp + MI_BOOST]
    mov ecx, [rsp + MI_MHZ]
    cmp dword [rsp + MI_PMAUTO], 0
    je .pm_lock
    lea r12, [k_pm_ap0]
    test eax, eax
    jnz .pm_ok
    lea r12, [k_pm_a17]
    cmp ecx, 100
    jbe .pm_ok
    lea r12, [k_pm_aid]
    jmp .pm_ok
.pm_lock: lea r12, [k_pm_lp0]
    test eax, eax
    jnz .pm_ok
    lea r12, [k_pm_di]
    cmp ecx, 100
    jbe .pm_ok
    lea r12, [k_pm_id]
.pm_ok: lea r13, [k_v106]
    test eax, eax
    jnz .vc_ok
    lea r13, [k_v084]
    cmp ecx, 100
    jbe .vc_ok
    lea r13, [k_v091]
.vc_ok: lea r14, [k_br_r0]
    cmp dword [rsp + 112 + DID_ABI], FIPC_ABI_V60
    je .br_ok
    lea r14, [k_br_uio]
    cmp dword [rsp + 72 + BR_ACTIVE], 0
    je .br_ok
    lea r14, [k_br_msi]
    cmp dword [rsp + 72 + BR_MSI], 0
    jne .br_ok
    lea r14, [k_br_dma]
.br_ok:
    test r15d, r15d
    jz .print_tbl
    ; JSON output (6 GP regs + 12 stack args = 96B, 16-byte aligned!)
    cvtsi2sd xmm0, qword [rsp + 40 + ST_GPU_NS]
    mulsd xmm0, [k_inv_1e6]
    sub rsp, 96
    mov rax, [rsp + 96 + MI_TOTAL]
    mov [rsp], rax
    mov rax, [rsp + 96 + 72 + BR_GTT_USED]
    mov [rsp + 8], rax
    mov rax, [rsp + 96 + 72 + BR_GTT_TOT]
    mov [rsp + 16], rax
    mov eax, [rsp + 96 + 72 + BR_ACTIVE]
    mov [rsp + 24], rax
    mov eax, [rsp + 96 + 72 + BR_MSI]
    mov [rsp + 32], rax
    mov rax, [rsp + 96 + 72 + BR_IRQ_CNT]
    mov [rsp + 40], rax
    mov rax, [rsp + 96 + 40 + ST_LAUNCHES]
    mov [rsp + 48], rax
    mov eax, [rsp + 96 + 40 + ST_DMAS]
    mov [rsp + 56], rax
    mov eax, [rsp + 96 + 112 + DID_PID]
    mov [rsp + 64], rax
    mov eax, [rsp + 96 + 112 + DID_ABI]
    mov [rsp + 72], rax
    mov rax, [rsp + 96 + 112 + DID_RESETS]
    mov [rsp + 80], rax
    mov eax, [rsp + 96 + 128]
    mov [rsp + 88], rax
    lea rdi, [k_fmt_json]
    mov esi, [rsp + 96 + MI_MHZ]
    mov edx, [rsp + 96 + MI_THERM]
    mov rcx, r12
    mov r8d, [rsp + 96 + MI_CLIENTS]
    mov r9, [rsp + 96 + MI_USED]
    mov eax, 1
    call PLT.printf
    add rsp, 96
    jmp .close_ok
.print_tbl:
    movsd xmm6, [k_inv_mib]
    cvtsi2sd xmm0, qword [rsp + MI_USED]
    mulsd xmm0, xmm6
    cvtsi2sd xmm1, qword [rsp + MI_TOTAL]
    mulsd xmm1, xmm6
    cvtsi2sd xmm2, qword [rsp + 72 + BR_GTT_USED]
    mulsd xmm2, xmm6
    cvtsi2sd xmm3, qword [rsp + 72 + BR_GTT_TOT]
    mulsd xmm3, xmm6
    movapd xmm4, xmm1
    addsd xmm4, xmm3
    cvtsi2sd xmm5, qword [rsp + 40 + ST_GPU_NS]
    mulsd xmm5, [k_inv_1e6]
    sub rsp, 48
    mov eax, [rsp + 48 + MI_CLIENTS]
    mov [rsp], rax
    mov rax, [rsp + 48 + 40 + ST_LAUNCHES]
    mov [rsp + 8], rax
    mov eax, [rsp + 48 + 40 + ST_DMAS]
    mov [rsp + 16], rax
    mov rax, [rsp + 48 + 72 + BR_IRQ_CNT]
    mov [rsp + 24], rax
    mov rax, [rsp + 48 + 112 + DID_RESETS]
    mov [rsp + 32], rax
    lea rdi, [k_fmt_tbl]
    mov rsi, r14
    mov edx, [rsp + 48 + MI_MHZ]
    mov rcx, r13
    mov r8, r12
    mov r9d, [rsp + 48 + MI_THERM]
    mov eax, 6
    call PLT.printf
    add rsp, 48
    cmp dword [rsp + 128], 0
    je .close_ok
    mov rax, [GOT.stderr]
    mov rdi, [rax]
    lea rsi, [k_warn_stale]
    mov edx, [rsp + 112 + DID_PID]
    mov ecx, [rsp + 112 + DID_ABI]
    mov r8d, FIPC_ABI_V51
    xor eax, eax
    call PLT.fprintf
.close_ok:
    mov rdi, rbx
    call PLT.fermi_close
    xor eax, eax
    jmp .ret
.rpc_fail:
    mov rax, [GOT.stderr]
    mov rdi, [rax]
    lea rsi, [k_err_rpc]
    xor eax, eax
    call PLT.fprintf
    mov rdi, rbx
    call PLT.fermi_close
    mov eax, 1
.ret:
    add rsp, 440
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    pret
pendfunc main
pic_noexec_stack
