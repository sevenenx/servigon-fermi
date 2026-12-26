; =============================================================================
; vk_fermi_core_p4.inc - Device Queue, ProcAddr & Khronos ICD Entrypoints
; =============================================================================

plfunc vk_get_dev_queue
    mov rax, [rdi + VKD_QUEUE]
    mov [rcx], rax
    pret
pendfunc vk_get_dev_queue

plfunc vk_get_dev_proc_addr
    push rbx
    sub rsp, 8
    test rsi, rsi
    jz .null
    mov rbx, rsi
    mov rdi, rbx
    lea rsi, [ks_gdpa]
    call PLT.strcmp
    test eax, eax
    jnz .c2
    lea rax, [vk_get_dev_proc_addr]
    jmp .ret
.c2:
    mov rdi, rbx
    lea rsi, [ks_ddev]
    call PLT.strcmp
    test eax, eax
    jnz .c3
    lea rax, [vk_destroy_dev]
    jmp .ret
.c3:
    mov rdi, rbx
    lea rsi, [ks_gdq]
    call PLT.strcmp
    test eax, eax
    jnz .lk
    lea rax, [vk_get_dev_queue]
    jmp .ret
.lk:
    mov rdi, rbx
    call PLT.vk_fermi_lookup_device
    jmp .ret
.null:
    xor eax, eax
.ret:
    add rsp, 8
    pop rbx
    pret
pendfunc vk_get_dev_proc_addr

pfunc vk_icdNegotiateLoaderICDInterfaceVersion
    cmp dword [rdi], 5
    jbe .ok
    mov dword [rdi], 5
.ok:
    xor eax, eax
    pret
pendfunc vk_icdNegotiateLoaderICDInterfaceVersion

pfunc vk_icdGetInstanceProcAddr
    push rbx
    push r12
    test rsi, rsi
    jz .null
    mov rbx, rsi
    lea r12, [g_inst_tbl]
.lp:
    mov rsi, [r12]
    test rsi, rsi
    jz .wsi
    mov rdi, rbx
    call PLT.strcmp
    test eax, eax
    jz .hit
    add r12, 16
    jmp .lp
.hit:
    mov rax, [r12 + 8]
    jmp .ret
.wsi:
    mov rdi, rbx
    call PLT.vk_fermi_lookup_wsi_inst
    test rax, rax
    jnz .ret
    xor edi, edi
    mov rsi, rbx
    call vk_get_dev_proc_addr
    jmp .ret
.null:
    xor eax, eax
.ret:
    pop r12
    pop rbx
    pret
pendfunc vk_icdGetInstanceProcAddr

pfunc vk_icdGetPhysicalDeviceProcAddr
    call vk_icdGetInstanceProcAddr
    pret
pendfunc vk_icdGetPhysicalDeviceProcAddr
