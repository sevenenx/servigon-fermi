; =============================================================================
; vk_fermi_game_p2b.inc - Graphics Pipeline State Parser
; =============================================================================

pfunc vk_fermi_parse_gfx_pipe
    push rbx
    push r12
    push r13
    push r14
    mov rbx, rdi                ; p
    mov r12, rsi                ; ci
    mov dword [rbx + VKP_VSTRIDE], 64
    mov dword [rbx + VKP_FLAGS], 13
    mov dword [rbx + VKP_DFUNC], 0x201
    test r12, r12
    jz .done
    mov r13, [r12 + 0x20]       ; pVertexInputState
    test r13, r13
    jz .chk_rs
    cmp dword [r13 + 0x14], 0   ; vertexBindingDescriptionCount
    je .chk_va
    mov rax, [r13 + 0x18]       ; pVertexBindingDescriptions
    test rax, rax
    jz .chk_va
    mov eax, [rax + 4]          ; stride
    mov [rbx + VKP_VSTRIDE], eax
    mov dword [rbx + VKP_IS_ADV], 1
.chk_va:
    mov r14d, [r13 + 0x20]      ; vertexAttributeDescriptionCount
    test r14d, r14d
    jz .chk_rs
    mov r13, [r13 + 0x28]       ; pVertexAttributeDescriptions
    test r13, r13
    jz .chk_rs
    mov dword [rbx + VKP_VFMT + 0], 0x38200000
    mov dword [rbx + VKP_VFMT + 4], 0x38200000
    mov dword [rbx + VKP_VFMT + 8], 0x38200000
    mov dword [rbx + VKP_VFMT + 12], 0x38200000
    xor ecx, ecx                ; a = 0
.vlp:
    cmp ecx, r14d
    jae .vdone
    mov rax, rcx
    shl rax, 4                  ; sizeof(VkVertexInputAttributeDescription) = 16
    mov edx, [r13 + rax + 0]    ; location
    cmp edx, 4
    jae .vnx
    push rcx
    push rdx
    mov edi, [r13 + rax + 8]    ; format
    mov esi, [r13 + rax + 12]   ; offset
    call vk_vtx_fmt
    pop rdx
    pop rcx
    mov [rbx + VKP_VFMT + rdx*4], eax
.vnx:
    inc ecx
    jmp .vlp
.vdone:
    mov dword [rbx + VKP_HAS_VFMT], 1
    mov dword [rbx + VKP_IS_ADV], 1
.chk_rs:
    mov rax, [r12 + 0x40]       ; pRasterizationState
    test rax, rax
    jz .chk_ds
    cmp dword [rax + 0x20], 0   ; cullMode
    je .ncull
    or dword [rbx + VKP_FLAGS], 1
    jmp .rs_adv
.ncull:
    and dword [rbx + VKP_FLAGS], -2
.rs_adv:
    mov dword [rbx + VKP_IS_ADV], 1
.chk_ds:
    mov rax, [r12 + 0x50]       ; pDepthStencilState
    test rax, rax
    jz .chk_cb
    cmp dword [rax + 0x14], 0   ; depthTestEnable
    je .ndt
    or dword [rbx + VKP_FLAGS], 4
    jmp .chk_dw
.ndt:
    and dword [rbx + VKP_FLAGS], -5
.chk_dw:
    cmp dword [rax + 0x18], 0   ; depthWriteEnable
    je .ndw
    or dword [rbx + VKP_FLAGS], 8
    jmp .set_dc
.ndw:
    and dword [rbx + VKP_FLAGS], -9
.set_dc:
    mov ecx, [rax + 0x1C]       ; depthCompareOp
    and ecx, 7
    add ecx, 0x200
    mov [rbx + VKP_DFUNC], ecx
    mov dword [rbx + VKP_IS_ADV], 1
.chk_cb:
    mov rax, [r12 + 0x58]       ; pColorBlendState
    test rax, rax
    jz .chk_ms
    cmp dword [rax + 0x1C], 0   ; attachmentCount
    je .chk_ms
    mov rax, [rax + 0x20]       ; pAttachments
    test rax, rax
    jz .chk_ms
    cmp dword [rax + 0], 0      ; blendEnable
    je .chk_ms
    or dword [rbx + VKP_FLAGS], 2
    mov dword [rbx + VKP_IS_ADV], 1
.chk_ms:
    mov rax, [r12 + 0x48]       ; pMultisampleState
    test rax, rax
    jz .done
    cmp dword [rax + 0x14], 4   ; rasterizationSamples >= 4
    jb .done
    mov dword [rbx + VKP_MSAA4], 1
    mov dword [rbx + VKP_IS_ADV], 1
.done:
    pop r14
    pop r13
    pop r12
    pop rbx
    pret
pendfunc vk_fermi_parse_gfx_pipe
