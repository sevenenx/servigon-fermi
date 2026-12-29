pfunc gbm_bo_get_bpp
    xor eax, eax
    test rdi, rdi
    jz .r
    mov edi, [rdi + OFF_GB_FMT]
    call gbm_bpp
.r: pret
pendfunc gbm_bo_get_bpp
pfunc gbm_bo_get_offset
    xor eax, eax
    pret
pendfunc gbm_bo_get_offset
pfunc gbm_bo_get_device
    xor eax, eax
    test rdi, rdi
    jz .r
    mov rax, [rdi + OFF_GB_DEV]
.r: pret
pendfunc gbm_bo_get_device
pfunc gbm_bo_get_handle
    xor eax, eax
    test rdi, rdi
    jz .r
    mov eax, [rdi + OFF_GB_GEM]
.r: pret
pendfunc gbm_bo_get_handle
pfunc gbm_bo_get_handle_for_plane
    call gbm_bo_get_handle
    pret
pendfunc gbm_bo_get_handle_for_plane
pfunc gbm_bo_get_fd
    mov eax, -1
    test rdi, rdi
    jz .r
    mov edi, [rdi + OFF_GB_FD]
    test edi, edi
    js .r
    call PLT.dup
.r: pret
pendfunc gbm_bo_get_fd
pfunc gbm_bo_get_fd_for_plane
    mov eax, -1
    test esi, esi
    jnz .r
    call gbm_bo_get_fd
.r: pret
pendfunc gbm_bo_get_fd_for_plane
pfunc gbm_bo_get_modifier
    xor eax, eax
    test rdi, rdi
    jz .r
    mov rax, [rdi + OFF_GB_MOD]
.r: pret
pendfunc gbm_bo_get_modifier
pfunc gbm_bo_get_plane_count
    mov eax, 1
    test rdi, rdi
    jz .r
    cmp dword [rdi + OFF_GB_FMT], GBM_FMT_NV12
    mov ecx, 2
    cmove eax, ecx
.r: pret
pendfunc gbm_bo_get_plane_count
pfunc gbm_bo_set_user_data
    test rdi, rdi
    jz .r
    mov [rdi + OFF_GB_UD], rsi
    mov [rdi + OFF_GB_DFN], rdx
.r: pret
pendfunc gbm_bo_set_user_data
pfunc gbm_bo_get_user_data
    xor eax, eax
    test rdi, rdi
    jz .r
    mov rax, [rdi + OFF_GB_UD]
.r: pret
pendfunc gbm_bo_get_user_data

pfunc gbm_surface_create
    push rbx
    push r12
    push r13
    push r14
    push r15
    sub rsp, 8
    test rdi, rdi
    jz .null
    test esi, esi
    jz .null
    test edx, edx
    jz .null
    mov r12, rdi
    mov r13d, esi
    mov r14d, edx
    mov r15d, r8d
    mov edi, ecx
    call gbm_norm_fmt
    mov [rsp], rax
    mov edi, 1
    mov esi, SZ_GBM_SURF
    call PLT.calloc
    mov rcx, [rsp]
    test rax, rax
    jz .null
    mov rbx, rax
    mov dword [rbx], FGBM_SURF_MAGIC
    mov [rbx + 8], r12
    mov [rbx + 16], r13d
    mov [rbx + 20], r14d
    mov [rbx + 24], ecx
    mov [rbx + 28], r15d
    mov dword [rbx + OFF_GS_BK], 1
    mov rdi, r12
    mov esi, r13d
    mov edx, r14d
    mov r8d, r15d
    call gbm_bo_create
    mov [rbx + OFF_GS_BOS], rax
    mov rdi, r12
    mov esi, r13d
    mov edx, r14d
    mov ecx, [rbx + 24]
    mov r8d, r15d
    call gbm_bo_create
    mov [rbx + OFF_GS_BOS + 8], rax
    cmp qword [rbx + OFF_GS_BOS], 0
    je .fail
    test rax, rax
    jz .fail
    mov rax, rbx
    jmp .ret
.fail:
    mov rdi, rbx
    call gbm_surface_destroy
.null:
    xor eax, eax
.ret:
    add rsp, 8
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    pret
pendfunc gbm_surface_create

pfunc gbm_surface_create_with_modifiers
    mov r8d, 5
    call gbm_surface_create
    pret
pendfunc gbm_surface_create_with_modifiers
pfunc gbm_surface_create_with_modifiers2
    mov r8d, [rbp + 16]
    call gbm_surface_create
    pret
pendfunc gbm_surface_create_with_modifiers2

pfunc gbm_surface_lock_front_buffer
    xor eax, eax
    test rdi, rdi
    jz .r
    mov ecx, [rdi + OFF_GS_FR]
    mov dword [rdi + OFF_GS_LCK + rcx*4], 1
    mov rax, [rdi + OFF_GS_BOS + rcx*8]
.r: pret
pendfunc gbm_surface_lock_front_buffer

pfunc gbm_surface_release_buffer
    test rdi, rdi
    jz .r
    test rsi, rsi
    jz .r
    cmp [rdi + OFF_GS_BOS], rsi
    jne .b1
    mov dword [rdi + OFF_GS_LCK], 0
    pret
.b1:
    cmp [rdi + OFF_GS_BOS + 8], rsi
    jne .r
    mov dword [rdi + OFF_GS_LCK + 4], 0
.r: pret
pendfunc gbm_surface_release_buffer

