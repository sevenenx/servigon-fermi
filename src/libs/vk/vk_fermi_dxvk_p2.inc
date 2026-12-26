; =============================================================================
; vk_fermi_dxvk_p2.inc - Extension Enum, Update Templates & Query Pools
; =============================================================================
section '.text' executable align 16

pfunc vk_fermi_enum_inst_ext
    push rbx
    push r12
    test rsi, rsi
    jnz .cp
    mov dword [rdi], 6
    xor eax, eax
    jmp .ret
.cp:
    mov rbx, rdi                ; cnt
    mov r12d, [rbx]
    cmp r12d, 6
    jbe .n_ok
    mov r12d, 6
.n_ok:
    mov rdi, rsi                ; p
    lea rsi, [g_inst_exts]
    imul rdx, r12, SZ_VKEXT
    call PLT.memcpy
    mov [rbx], r12d
    xor eax, eax
    mov ecx, VK_INCOMPLETE
    cmp r12d, 6
    cmovb eax, ecx
.ret:
    pop r12
    pop rbx
    pret
pendfunc vk_fermi_enum_inst_ext

pfunc vk_fermi_enum_dev_ext
    push rbx
    push r12
    test rsi, rsi
    jnz .cp
    mov dword [rdi], 16
    xor eax, eax
    jmp .ret
.cp:
    mov rbx, rdi
    mov r12d, [rbx]
    cmp r12d, 16
    jbe .n_ok
    mov r12d, 16
.n_ok:
    mov rdi, rsi
    lea rsi, [g_dev_exts]
    imul rdx, r12, SZ_VKEXT
    call PLT.memcpy
    mov [rbx], r12d
    xor eax, eax
    mov ecx, VK_INCOMPLETE
    cmp r12d, 16
    cmovb eax, ecx
.ret:
    pop r12
    pop rbx
    pret
pendfunc vk_fermi_enum_dev_ext

plfunc vk_create_dut
    push rbx
    push r12
    push r13
    sub rsp, 8
    mov r12, rsi                ; ci
    mov r13, rcx                ; out
    mov edi, 1
    mov esi, SZ_VKDUT
    call PLT.calloc
    test rax, rax
    jz .oom
    mov rbx, rax
    xor edx, edx
    test r12, r12
    jz .set_n
    mov edx, [r12 + 0x14]       ; entryCount
    cmp edx, 16
    jbe .set_n
    mov edx, 16
.set_n:
    mov [rbx + VKDUT_N], edx
    test edx, edx
    jz .ok
    mov rsi, [r12 + 0x18]       ; pEntries
    test rsi, rsi
    jz .ok
    lea rdi, [rbx + VKDUT_E]
    shl rdx, 5                  ; * 32
    call PLT.memcpy
.ok:
    mov [r13], rbx
    xor eax, eax
    jmp .ret
.oom:
    mov eax, VK_ERROR_OUT_OF_HOST_MEMORY
.ret:
    add rsp, 8
    pop r13
    pop r12
    pop rbx
    pret
pendfunc vk_create_dut

plfunc vk_update_ds_tmpl
    push rbx
    push r12
    push r13
    push r14
    push r15
    sub rsp, 72                 ; [rsp..rsp+63]=VkWriteDescriptorSet
    test rsi, rsi
    jz .done
    test rdx, rdx
    jz .done
    test rcx, rcx
    jz .done
    mov rbx, rdi                ; d
    mov r12, rsi                ; ds
    mov r13, rdx                ; t
    mov r14, rcx                ; data
    xor r15d, r15d              ; i = 0
.lp:
    cmp r15d, [r13 + VKDUT_N]
    jae .done
    mov rdi, rsp
    xor eax, eax
    mov ecx, 8
    rep stosq
    mov rax, r15
    shl rax, 5                  ; * 32
    lea rdx, [r13 + VKDUT_E + rax]
    mov [rsp + 0x10], r12       ; dstSet
    mov eax, [rdx + 0]          ; binding
    mov [rsp + 0x18], eax
    mov dword [rsp + 0x20], 1   ; descriptorCount
    mov ecx, [rdx + 12]         ; type
    mov [rsp + 0x24], ecx
    mov rax, [rdx + 16]         ; offset
    add rax, r14                ; p = data + offset
    cmp ecx, 3
    ja .buf
    mov [rsp + 0x28], rax       ; pImageInfo
    jmp .upd
.buf:
    mov [rsp + 0x30], rax       ; pBufferInfo
.upd:
    mov rdi, rbx
    mov esi, 1
    mov rdx, rsp
    xor ecx, ecx
    xor r8d, r8d
    call PLT.vk_fermi_UpdateDS
    inc r15d
    jmp .lp
.done:
    add rsp, 72
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    pret
pendfunc vk_update_ds_tmpl
