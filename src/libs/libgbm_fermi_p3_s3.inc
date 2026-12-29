pfunc gbm_surface_has_free_buffers
    xor eax, eax
    test rdi, rdi
    jz .r
    cmp dword [rdi + OFF_GS_LCK], 0
    je .y
    cmp dword [rdi + OFF_GS_LCK + 4], 0
    jne .r
.y: mov eax, 1
.r: pret
pendfunc gbm_surface_has_free_buffers

pfunc gbm_surface_destroy
    push rbx
    sub rsp, 8
    test rdi, rdi
    jz .r
    mov rbx, rdi
    mov rdi, [rbx + OFF_GS_BOS]
    call gbm_bo_destroy
    mov rdi, [rbx + OFF_GS_BOS + 8]
    call gbm_bo_destroy
    mov rdi, rbx
    call PLT.free
.r: add rsp, 8
    pop rbx
    pret
pendfunc gbm_surface_destroy

pfunc gbm_format_get_name
    xor eax, eax
    test rsi, rsi
    jz .r
    mov [rsi], edi
    mov byte [rsi + 4], 0
    mov rax, rsi
.r: pret
pendfunc gbm_format_get_name
