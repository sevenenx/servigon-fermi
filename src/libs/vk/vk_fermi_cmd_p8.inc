; =============================================================================
; vk_fermi_cmd_p8.inc - QueueSubmit, WaitIdle & Device ProcAddr Lookup
; =============================================================================

plfunc vk_q_submit
    push rbx
    push r12
    push r13
    push r14
    push r15
    sub rsp, 24                 ; [0]=f, [8]=cnt, [16]=subs
    mov rbx, [rdi + VKQ_DEV]    ; dev
    mov [rsp + 0], rcx          ; f
    mov [rsp + 8], esi          ; cnt
    mov [rsp + 16], rdx         ; subs
    xor r12d, r12d              ; i = 0
.ilp:
    cmp r12d, [rsp + 8]
    jae .sig
    imul rax, r12, 0x48         ; sizeof(VkSubmitInfo) = 72
    mov r13, [rsp + 16]
    add r13, rax
    mov r14d, [r13 + 0x28]      ; commandBufferCount
    xor r15d, r15d              ; j = 0
.jlp:
    cmp r15d, r14d
    jae .inx
    mov rax, [r13 + 0x30]       ; pCommandBuffers
    mov rdi, rbx
    mov rsi, [rax + r15*8]
    call vk_exec_cb
    test eax, eax
    jnz .lost
    inc r15d
    jmp .jlp
.inx:
    inc r12d
    jmp .ilp
.sig:
    mov rax, [rsp + 0]
    test rax, rax
    jz .ok
    mov dword [rax + VKF_SIG], 1
.ok:
    xor eax, eax
    jmp .ret
.lost:
    mov eax, VK_ERROR_DEVICE_LOST
.ret:
    add rsp, 24
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    pret
pendfunc vk_q_submit

plfunc vk_q_wait_idle
    mov rdi, [rdi + VKQ_DEV]
    mov rdi, [rdi + VKD_GPU]
    xor esi, esi
    xor edx, edx
    call PLT.fermi_sync
    test eax, eax
    mov eax, 0
    mov ecx, VK_ERROR_DEVICE_LOST
    cmovnz eax, ecx
    pret
pendfunc vk_q_wait_idle

plfunc vk_dev_wait_idle
    mov rdi, [rdi + VKD_GPU]
    xor esi, esi
    xor edx, edx
    call PLT.fermi_sync
    test eax, eax
    mov eax, 0
    mov ecx, VK_ERROR_DEVICE_LOST
    cmovnz eax, ecx
    pret
pendfunc vk_dev_wait_idle

pfunc vk_fermi_lookup_device
    push rbx
    push r12
    mov rbx, rdi
    lea r12, [g_dev_tbl]
.lp:
    mov rsi, [r12]
    test rsi, rsi
    jz .chain
    mov rdi, rbx
    call PLT.strcmp
    test eax, eax
    jz .hit
    add r12, 16
    jmp .lp
.hit:
    mov rax, [r12 + 8]
    jmp .ret
.chain:
    mov rdi, rbx
    call PLT.vk_fermi_lookup_game_dev
    test rax, rax
    jnz .ret
    mov rdi, rbx
    call PLT.vk_fermi_lookup_dxvk_dev
    test rax, rax
    jnz .ret
    mov rdi, rbx
    call PLT.vk_fermi_lookup_wsi_dev
.ret:
    pop r12
    pop rbx
    pret
pendfunc vk_fermi_lookup_device
