; =============================================================================
; vk_fermi_core_p3.inc - Format Queries & Device Creation / Destruction
; =============================================================================

plfunc vk_get_phys_fmt_props
    test rdx, rdx
    jz .done
    mov dword [rdx + 0], 0x1FFF
    mov dword [rdx + 4], 0x1FFF
    mov dword [rdx + 8], 0x1FFF
.done:
    pret
pendfunc vk_get_phys_fmt_props

plfunc vk_get_phys_img_fmt_props
    mov rax, [rbp + 16]         ; 7th arg: uint32_t *o
    test rax, rax
    jz .ok
    mov dword [rax + 0], 4096
    mov dword [rax + 4], 4096
    mov dword [rax + 8], 256
    mov dword [rax + 12], 13
    mov dword [rax + 16], 1
    mov dword [rax + 20], 1
    mov dword [rax + 24], 0
    mov dword [rax + 28], 16
.ok:
    xor eax, eax
    pret
pendfunc vk_get_phys_img_fmt_props

plfunc vk_get_phys_sparse_props
    mov rax, [rbp + 16]         ; 7th arg: uint32_t *cnt
    test rax, rax
    jz .done
    mov dword [rax], 0
.done:
    pret
pendfunc vk_get_phys_sparse_props

plfunc vk_enum_dev_ext
    mov rdi, rdx
    mov rsi, rcx
    call PLT.vk_fermi_enum_dev_ext
    pret
pendfunc vk_enum_dev_ext

plfunc vk_enum_zero
    test rsi, rsi
    jz .ok
    mov dword [rsi], 0
.ok:
    xor eax, eax
    pret
pendfunc vk_enum_zero

plfunc vk_create_dev
    push rbx
    push r12
    push r13
    push r14
    mov r14, rcx                ; out
    lea rdi, [k_env_sock]
    call PLT.getenv
    test rax, rax
    jnz .hsock
    lea rax, [k_def_sock]
.hsock:
    mov rdi, rax
    call PLT.fermi_open
    test rax, rax
    jz .einit
    mov rbx, rax                ; gpu
    mov rdi, rbx
    mov esi, 2
    call PLT.fermi_boost
    call PLT.fermi_bl_reset
    mov edi, 1
    mov esi, SZ_VK_DEV
    call PLT.calloc
    mov r12, rax                ; dev
    mov edi, 1
    mov esi, SZ_VK_Q
    call PLT.calloc
    mov r13, rax                ; q
    test r12, r12
    jz .eoom
    test r13, r13
    jz .eoom
    mov qword [r12 + VKD_MAGIC], VK_ICD_LOADER_MAGIC
    mov qword [r13 + VKQ_MAGIC], VK_ICD_LOADER_MAGIC
    mov [r12 + VKD_GPU], rbx
    mov [r12 + VKD_QUEUE], r13
    mov [r13 + VKQ_DEV], r12
    lea rdi, [k_env_sdir]
    call PLT.getenv
    test rax, rax
    jnz .hsdir
    lea rax, [k_def_sdir]
.hsdir:
    lea rdi, [r12 + VKD_SDIR]
    mov esi, 256
    lea rdx, [k_fmt_s]
    mov rcx, rax
    xor eax, eax
    call PLT.snprintf
    mov [r14], r12
    xor eax, eax
    jmp .ret
.eoom:
    mov rdi, r12
    call PLT.free
    mov rdi, r13
    call PLT.free
    mov rdi, rbx
    call PLT.fermi_close
    mov eax, VK_ERROR_OUT_OF_HOST_MEMORY
    jmp .ret
.einit:
    mov eax, VK_ERROR_INITIALIZATION_FAILED
.ret:
    pop r14
    pop r13
    pop r12
    pop rbx
    pret
pendfunc vk_create_dev

plfunc vk_destroy_dev
    push rbx
    sub rsp, 8
    test rdi, rdi
    jz .done
    mov rbx, rdi
    mov rdi, [rbx + VKD_QUEUE]
    call PLT.free
    mov rdi, [rbx + VKD_GPU]
    call PLT.fermi_close
    mov rdi, rbx
    call PLT.free
.done:
    add rsp, 8
    pop rbx
    pret
pendfunc vk_destroy_dev
