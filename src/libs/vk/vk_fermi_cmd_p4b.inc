; =============================================================================
; vk_fermi_cmd_p4b.inc - Dynamic State Recorders & Noop Recorder
; =============================================================================

plfunc vk_cmd_set_cull
    push rbx
    sub rsp, 8
    mov ebx, esi
    mov esi, VK_OP_SET_CULL
    call vk_rec_cmd
    test rax, rax
    jz .d
    mov [rax + VKR_U0], ebx
.d: add rsp, 8
    pop rbx
    pret
pendfunc vk_cmd_set_cull

plfunc vk_cmd_set_dt
    push rbx
    sub rsp, 8
    mov ebx, esi
    mov esi, VK_OP_SET_DEPTH_TEST
    call vk_rec_cmd
    test rax, rax
    jz .d
    mov [rax + VKR_U0], ebx
.d: add rsp, 8
    pop rbx
    pret
pendfunc vk_cmd_set_dt

plfunc vk_cmd_set_dw
    push rbx
    sub rsp, 8
    mov ebx, esi
    mov esi, VK_OP_SET_DEPTH_WRITE
    call vk_rec_cmd
    test rax, rax
    jz .d
    mov [rax + VKR_U0], ebx
.d: add rsp, 8
    pop rbx
    pret
pendfunc vk_cmd_set_dw

plfunc vk_cmd_set_do
    push rbx
    sub rsp, 8
    mov ebx, esi
    mov esi, VK_OP_SET_DEPTH_OP
    call vk_rec_cmd
    test rax, rax
    jz .d
    mov [rax + VKR_U0], ebx
.d: add rsp, 8
    pop rbx
    pret
pendfunc vk_cmd_set_do

plfunc vk_cmd_noop
    pret
pendfunc vk_cmd_noop
