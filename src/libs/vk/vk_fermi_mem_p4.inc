; =============================================================================
; vk_fermi_mem_p4.inc - Shaders, Stubs, Fences & Framebuffer
; =============================================================================

pfunc vk_fermi_CreateShader
    push rbx
    push r12
    push r13
    push r14
    push r15
    sub rsp, 8
    mov r12, rdi                ; d
    mov r13, rsi                ; ci
    mov r14, rcx                ; out
    mov edi, 1
    mov esi, SZ_VK_SM
    call PLT.calloc
    mov rbx, rax                ; sm
    mov edi, 1
    mov esi, SZ_FSC
    call PLT.calloc
    mov r15, rax                ; prog
    test rbx, rbx
    jz .oom
    test r15, r15
    jz .oom
    mov rdi, [r13 + 0x20]       ; ci->pCode
    mov rsi, [r13 + 0x18]       ; ci->codeSize
    shr rsi, 2
    xor edx, edx
    mov rcx, r15
    call PLT.fsc_compile_spirv
    test eax, eax
    jnz .einit
    mov eax, [r15 + FSC_STAGE]
    mov [rbx + VKSM_STAGE], eax
    mov eax, [r15 + FSC_GPR]
    mov [rbx + VKSM_GPR], eax
    mov eax, [r15 + FSC_LX]
    mov [rbx + VKSM_LX], eax
    mov eax, [r15 + FSC_LY]
    mov [rbx + VKSM_LY], eax
    mov eax, [r15 + FSC_LZ]
    mov [rbx + VKSM_LZ], eax
    mov rdx, [r15 + FSC_BYTES]
    test rdx, rdx
    jz .done_ld
    mov rdi, [r12 + VKD_GPU]
    lea rsi, [r15 + FSC_BIN]
    lea rcx, [rbx + VKSM_OFF]
    call PLT.fermi_load_code
    test eax, eax
    jnz .dev_oom
    mov dword [rbx + VKSM_COMP], 1
.done_ld:
    mov rdi, r15
    call PLT.free
    mov [r14], rbx
    xor eax, eax
    jmp .ret
.dev_oom:
    mov rdi, rbx
    call PLT.free
    mov rdi, r15
    call PLT.free
    mov eax, VK_ERROR_OUT_OF_DEVICE_MEMORY
    jmp .ret
.einit:
    mov rdi, rbx
    call PLT.free
    mov rdi, r15
    call PLT.free
    mov eax, VK_ERROR_INITIALIZATION_FAILED
    jmp .ret
.oom:
    mov rdi, rbx
    call PLT.free
    mov rdi, r15
    call PLT.free
    mov eax, VK_ERROR_OUT_OF_HOST_MEMORY
.ret:
    add rsp, 8
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    pret
pendfunc vk_fermi_CreateShader

pfunc vk_fermi_DestroyShader
    mov rdi, rsi
    call PLT.free
    pret
pendfunc vk_fermi_DestroyShader

pfunc vk_fermi_CreateStubObj
    push rbx
    sub rsp, 8
    mov rbx, rcx
    mov edi, 1
    mov esi, 16
    call PLT.calloc
    mov [rbx], rax
    test rax, rax
    jz .oom
    xor eax, eax
    jmp .ret
.oom:
    mov eax, VK_ERROR_OUT_OF_HOST_MEMORY
.ret:
    add rsp, 8
    pop rbx
    pret
pendfunc vk_fermi_CreateStubObj

pfunc vk_fermi_DestroyStubObj
    mov rdi, rsi
    call PLT.free
    pret
pendfunc vk_fermi_DestroyStubObj

pfunc vk_fermi_WaitFences
    test rdi, rdi
    jz .ok
    mov rdi, [rdi + VKD_GPU]
    test rdi, rdi
    jz .ok
    xor esi, esi
    xor edx, edx
    call PLT.fermi_sync
.ok:
    xor eax, eax
    pret
pendfunc vk_fermi_WaitFences

pfunc vk_fermi_ResetFences
    xor ecx, ecx
.lp:
    cmp ecx, esi
    jae .ok
    mov rax, [rdx + rcx*8]
    test rax, rax
    jz .nx
    mov dword [rax + VKF_SIG], 0
.nx:
    inc ecx
    jmp .lp
.ok:
    xor eax, eax
    pret
pendfunc vk_fermi_ResetFences
