; =============================================================================
; vk_fermi_mem_p6.inc - Compute & Graphics Pipeline Creation
; =============================================================================

pfunc vk_fermi_CreateCompPipe
    push rbx
    push r12
    push r13
    push r14
    mov r12d, edx               ; cnt
    mov r13, rcx                ; cis
    mov r14, r9                 ; out
    xor ebx, ebx
.lp:
    cmp ebx, r12d
    jae .ok
    mov edi, 1
    mov esi, SZ_VK_PIPE
    call PLT.calloc
    test rax, rax
    jz .oom
    imul rdx, rbx, 0x60         ; sizeof(VkComputePipelineCreateInfo) = 96
    mov rcx, [r13 + rdx + 0x30] ; cis[i].stage.module
    mov dword [rax + VKP_IS_COMP], 1
    mov edx, [rcx + VKSM_OFF]
    mov [rax + VKP_CODE_OFF], edx
    mov edx, [rcx + VKSM_GPR]
    mov [rax + VKP_GPR], edx
    mov edx, [rcx + VKSM_LX]
    mov [rax + VKP_LX], edx
    mov edx, [rcx + VKSM_LY]
    mov [rax + VKP_LY], edx
    mov edx, [rcx + VKSM_LZ]
    mov [rax + VKP_LZ], edx
    mov [r14 + rbx*8], rax
    inc ebx
    jmp .lp
.ok:
    xor eax, eax
    jmp .ret
.oom:
    mov eax, VK_ERROR_OUT_OF_HOST_MEMORY
.ret:
    pop r14
    pop r13
    pop r12
    pop rbx
    pret
pendfunc vk_fermi_CreateCompPipe

pfunc vk_fermi_CreateGfxPipe
    push rbx
    push r12
    push r13
    push r14
    push r15
    sub rsp, 24                 ; [rsp+0]=out, [rsp+8]=cnt, [rsp+16]=cis
    mov [rsp + 0], r9
    mov [rsp + 8], edx
    mov [rsp + 16], rcx
    xor ebx, ebx                ; i = 0
.lp:
    cmp ebx, [rsp + 8]
    jae .ok
    mov edi, 1
    mov esi, SZ_VK_PIPE
    call PLT.calloc
    test rax, rax
    jz .oom
    mov r12, rax                ; p
    mov r13, [rsp + 16]         ; cis
    xor r14d, r14d              ; has_vp
    xor r15d, r15d              ; has_fp
    test r13, r13
    jz .no_ci
    imul rdx, rbx, 0x90         ; sizeof(VkGraphicsPipelineCreateInfo) = 144
    add r13, rdx                ; &cis[i]
    mov ecx, [r13 + 0x14]       ; stageCount
    mov r8, [r13 + 0x18]        ; pStages
    test r8, r8
    jz .no_ci
    xor edx, edx                ; s = 0
.slp:
    cmp edx, ecx
    jae .no_ci
    imul r9, rdx, 0x30          ; sizeof(VkPipelineShaderStageCreateInfo) = 48
    mov r10, [r8 + r9 + 0x18]   ; sm = pStages[s].module
    test r10, r10
    jz .snx
    cmp dword [r10 + VKSM_COMP], 0
    je .snx
    mov r11d, [r8 + r9 + 0x14]  ; pStages[s].stage
    cmp r11d, 0x01
    je .is_vp
    cmp dword [r10 + VKSM_STAGE], FSC_STAGE_VP
    jne .chk_fp
.is_vp:
    mov eax, [r10 + VKSM_OFF]
    mov [r12 + VKP_VP_OFF], eax
    mov eax, [r10 + VKSM_GPR]
    mov [r12 + VKP_VP_GPR], eax
    mov r14d, 1
.chk_fp:
    cmp r11d, 0x10
    je .is_fp
    cmp dword [r10 + VKSM_STAGE], FSC_STAGE_FP
    jne .snx
.is_fp:
    mov eax, [r10 + VKSM_OFF]
    mov [r12 + VKP_FP_OFF], eax
    mov eax, [r10 + VKSM_GPR]
    mov [r12 + VKP_FP_GPR], eax
    mov r15d, 1
.snx:
    inc edx
    jmp .slp
.no_ci:
    and r14d, r15d
    mov [r12 + VKP_HAS_CGFX], r14d
    mov rdi, r12
    mov rsi, r13
    call PLT.vk_fermi_parse_gfx_pipe
    mov rcx, [rsp + 0]
    mov [rcx + rbx*8], r12
    inc ebx
    jmp .lp
.ok:
    xor eax, eax
    jmp .ret
.oom:
    mov eax, VK_ERROR_OUT_OF_HOST_MEMORY
.ret:
    add rsp, 24
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    pret
pendfunc vk_fermi_CreateGfxPipe
