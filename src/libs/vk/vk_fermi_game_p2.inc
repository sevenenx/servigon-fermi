; =============================================================================
; vk_fermi_game_p2.inc - Sampler & RenderPass Creation
; =============================================================================

pfunc vk_fermi_CreateSampler
    push rbx
    push r12
    mov rbx, rsi                ; ci
    mov r12, rcx                ; out
    mov edi, 1
    mov esi, SZ_VK_SAMP
    call PLT.calloc
    test rax, rax
    jz .oom
    test rbx, rbx
    jz .done
    mov edx, [rbx + 0x14]       ; magFilter
    mov [rax + VKS_MAG], edx
    mov edx, [rbx + 0x18]       ; minFilter
    mov [rax + VKS_MIN], edx
    mov edx, [rbx + 0x1C]       ; mipmapMode
    mov [rax + VKS_MIP], edx
    mov edx, [rbx + 0x20]       ; addressModeU
    mov [rax + VKS_ADDR_U], edx
    mov edx, [rbx + 0x24]       ; addressModeV
    mov [rax + VKS_ADDR_V], edx
    mov edx, [rbx + 0x38]       ; compareEnable
    mov [rax + VKS_CMP_EN], edx
    mov edx, [rbx + 0x3C]       ; compareOp
    mov [rax + VKS_CMP_OP], edx
.done:
    mov [r12], rax
    xor eax, eax
    jmp .ret
.oom:
    mov eax, VK_ERROR_OUT_OF_HOST_MEMORY
.ret:
    pop r12
    pop rbx
    pret
pendfunc vk_fermi_CreateSampler

pfunc vk_fermi_CreateRP
    push rbx
    push r12
    mov rbx, rsi                ; ci
    mov r12, rcx                ; out
    mov edi, 1
    mov esi, SZ_VK_RP
    call PLT.calloc
    test rax, rax
    jz .oom
    test rbx, rbx
    jz .done
    cmp dword [rbx + 0x14], 0   ; attachmentCount
    je .done
    mov rdx, [rbx + 0x18]       ; pAttachments
    test rdx, rdx
    jz .done
    mov ecx, [rdx + 4]          ; format
    cmp ecx, 100
    je .sh
    cmp ecx, 126
    je .sh
    cmp ecx, 129
    jne .chk_ms
.sh:
    mov dword [rax + VKRP_SHADOW], 1
.chk_ms:
    cmp dword [rdx + 8], 4      ; samples >= 4
    jb .done
    mov dword [rax + VKRP_MSAA4], 1
.done:
    mov [r12], rax
    xor eax, eax
    jmp .ret
.oom:
    mov eax, VK_ERROR_OUT_OF_HOST_MEMORY
.ret:
    pop r12
    pop rbx
    pret
pendfunc vk_fermi_CreateRP

include 'vk_fermi_game_p2b.inc'
