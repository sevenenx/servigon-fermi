; =============================================================================
; vk_fermi_mem_p5.inc - Framebuffer, DescriptorSets & Compute Pipelines
; =============================================================================

pfunc vk_fermi_CreateFB
    push rbx
    push r12
    mov rbx, rsi                ; ci
    mov r12, rcx                ; out
    mov edi, 1
    mov esi, SZ_VK_FB
    call PLT.calloc
    test rax, rax
    jz .oom
    mov edx, [rbx + 0x30]       ; width
    mov [rax + VKFB_W], edx
    mov edx, [rbx + 0x34]       ; height
    mov [rax + VKFB_H], edx
    mov ecx, [rbx + 0x20]       ; attachmentCount
    mov r8, [rbx + 0x28]        ; pAttachments
    test r8, r8
    jz .chk_c
    test ecx, ecx
    jz .chk_c
    mov r9, [r8]
    mov r9, [r9 + VKIV_IMG]
    mov [rax + VKFB_COLOR], r9
    cmp ecx, 1
    jbe .chk_c
    mov r9, [r8 + 8]
    mov r9, [r9 + VKIV_IMG]
    mov [rax + VKFB_DEPTH], r9
.chk_c:
    mov r9, [rax + VKFB_COLOR]
    test r9, r9
    jz .ok
    mov edx, [r9 + VKIM_IS_R32F]
    mov [rax + VKFB_SHADOW], edx
    xor edx, edx
    cmp dword [r9 + VKIM_SAMPLES], 4
    setae dl
    mov [rax + VKFB_MSAA4], edx
.ok:
    mov [r12], rax
    xor eax, eax
    jmp .ret
.oom:
    mov eax, VK_ERROR_OUT_OF_HOST_MEMORY
.ret:
    pop r12
    pop rbx
    pret
pendfunc vk_fermi_CreateFB

pfunc vk_fermi_AllocDS
    push rbx
    push r12
    push r13
    push r14
    mov r12d, [rsi + 0x18]      ; ai->descriptorSetCount
    mov r13, rdx                ; out
    xor ebx, ebx
.lp:
    cmp ebx, r12d
    jae .ok
    mov edi, 1
    mov esi, SZ_VK_DS
    call PLT.calloc
    test rax, rax
    jz .oom
    mov [r13 + rbx*8], rax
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
pendfunc vk_fermi_AllocDS

pfunc vk_fermi_UpdateDS
    push rbx
    push r12
    xor r8d, r8d                ; i = 0
.lp:
    cmp r8d, esi
    jae .done
    mov rax, r8
    shl rax, 6                  ; sizeof(VkWriteDescriptorSet) = 64
    lea r9, [rdx + rax]         ; &ws[i]
    mov r10d, [r9 + 0x18]       ; b = dstBinding
    mov r11d, [r9 + 0x24]       ; dt = descriptorType
    mov rbx, [r9 + 0x10]        ; dstSet
    cmp r10d, VK_MAX_BINDS
    jae .nx
    mov rcx, [r9 + 0x30]        ; pBufferInfo
    test rcx, rcx
    jz .chk_img
    mov r12, [rcx + 0]          ; buf = pBufferInfo[0].buffer
    mov rax, [r12 + VKB_VA]
    add rax, [rcx + 8]          ; va = buf->gpu_va + offset
    mov [rbx + VKDS_BUF_VA + r10*8], rax
    mov rdi, [rcx + 16]         ; range
    cmp rdi, -1
    jne .have_sz
    mov rdi, [r12 + VKB_SIZE]
.have_sz:
    mov edi, edi
    mov [rbx + VKDS_BUF_SZ + r10*8], rdi
    cmp r10d, 4
    jae .chk_img
    cmp r11d, 6
    je .set_ubo
    cmp r11d, 8
    jne .chk_img
.set_ubo:
    mov [rbx + VKDS_UBO_VA + r10*8], rax
    mov [rbx + VKDS_UBO_SZ + r10*4], edi
    mov dword [rbx + VKDS_HAS_UBO], 1
.chk_img:
    mov rcx, [r9 + 0x28]        ; pImageInfo
    test rcx, rcx
    jz .nx
    mov rax, [rcx + 8]          ; imageView
    mov [rbx + VKDS_IV + r10*8], rax
    mov rax, [rcx + 0]          ; sampler
    mov [rbx + VKDS_SAMP + r10*8], rax
    mov dword [rbx + VKDS_HAS_IMG], 1
.nx:
    inc r8d
    jmp .lp
.done:
    pop r12
    pop rbx
    pret
pendfunc vk_fermi_UpdateDS
