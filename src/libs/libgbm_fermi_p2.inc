; libgbm_fermi_p2.inc - gbm_bo_create, import, destroy

pfunc gbm_bo_create
    push rbx
    push r12
    push r13
    push r14
    push r15
    sub rsp, 56                 ; [rsp]=cd(32B), [rsp+32]=md(16B)
    test rdi, rdi
    jz .null
    test esi, esi
    jz .null
    test edx, edx
    jz .null
    mov r12, rdi                ; gbm
    mov r13d, esi               ; w
    mov r14d, edx               ; h
    mov r15d, r8d               ; flags
    mov edi, ecx
    call gbm_norm_fmt
    mov [rsp + 48], eax         ; fmt
    mov edi, 1
    mov esi, SZ_GBM_BO
    call PLT.calloc
    test rax, rax
    jz .null
    mov rbx, rax                ; bo
    mov dword [rbx], FGBM_BO_MAGIC
    mov [rbx + OFF_GB_DEV], r12
    mov [rbx + OFF_GB_W], r13d
    mov [rbx + OFF_GB_H], r14d
    mov eax, [rsp + 48]
    mov [rbx + OFF_GB_FMT], eax
    mov [rbx + OFF_GB_FLG], r15d
    mov dword [rbx + OFF_GB_FD], -1
    mov edi, eax
    call gbm_bpp
    mov [rsp + 52], eax         ; bpp
    shr eax, 3
    imul eax, r13d
    add eax, 63
    and eax, -64
    mov [rbx + OFF_GB_STR], eax
    mov ecx, r14d
    imul rax, rcx
    add rax, 4095
    and rax, -4096
    mov [rbx + OFF_GB_SZ], rax
    mov rdi, [r12 + 8]          ; gbm->gpu
    test rdi, rdi
    jz .dumb
    mov rsi, rax
    lea rdx, [rbx + OFF_GB_GTT]
    call PLT.fermi_gtt_alloc
    test eax, eax
    jnz .dumb
    mov dword [rbx + OFF_GB_HGTT], 1
    mov rax, [rbx + OFF_GB_GTT + GTT_CPU]
    mov [rbx + OFF_GB_CPU], rax
    mov eax, [rbx + OFF_GB_GTT + GTT_FD]
    mov [rbx + OFF_GB_FD], eax
    mov edi, [r12 + 4]
    mov esi, eax
    lea rdx, [rbx + OFF_GB_GEM]
    call PLT.drmPrimeFDToHandle
    test eax, eax
    jnz .gtt_fb
    cmp dword [rbx + OFF_GB_GEM], 0
    jne .ok
.gtt_fb:
    mov dword [rbx + OFF_GB_GEM], 1
    jmp .ok
.dumb:
    mov qword [rsp], 0
    mov qword [rsp + 8], 0
    mov qword [rsp + 16], 0
    mov qword [rsp + 24], 0
    mov [rsp], r14d             ; height
    mov [rsp + 4], r13d         ; width
    mov eax, [rsp + 52]
    mov [rsp + 8], eax          ; bpp
    mov edi, [r12 + 4]
    mov esi, IOC_CREATE_DUMB
    mov rdx, rsp
    call PLT.drmIoctl
    test eax, eax
    jnz .fail_free
    mov dword [rbx + OFF_GB_DUMB], 1
    mov eax, [rsp + 16]
    mov [rbx + OFF_GB_GEM], eax
    mov ecx, [rsp + 20]
    mov [rbx + OFF_GB_STR], ecx
    mov rdx, [rsp + 24]
    mov [rbx + OFF_GB_SZ], rdx
    mov [rsp + 32], eax         ; md.handle
    mov dword [rsp + 36], 0
    mov qword [rsp + 40], 0
    mov edi, [r12 + 4]
    mov esi, IOC_MAP_DUMB
    lea rdx, [rsp + 32]
    call PLT.drmIoctl
    test eax, eax
    jnz .prime_exp
    xor edi, edi
    mov rsi, [rbx + OFF_GB_SZ]
    mov edx, 3                  ; PROT_READ|PROT_WRITE
    mov ecx, 1                  ; MAP_SHARED
    mov r8d, [r12 + 4]
    mov r9, [rsp + 40]
    call PLT.mmap
    cmp rax, -1
    je .prime_exp
    mov [rbx + OFF_GB_CPU], rax
.prime_exp:
    mov edi, [r12 + 4]
    mov esi, [rbx + OFF_GB_GEM]
    mov edx, 0x80002            ; DRM_CLOEXEC | DRM_RDWR
    lea rcx, [rbx + OFF_GB_FD]
    call PLT.drmPrimeHandleToFD
.ok:
    mov rax, rbx
    jmp .ret
.fail_free:
    mov rdi, rbx
    call PLT.free
.null:
    xor eax, eax
.ret:
    add rsp, 56
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    pret
pendfunc gbm_bo_create

pfunc gbm_bo_create_with_modifiers
    mov r8d, 5                  ; GBM_BO_USE_SCANOUT | GBM_BO_USE_RENDERING
    call gbm_bo_create
    pret
pendfunc gbm_bo_create_with_modifiers

pfunc gbm_bo_create_with_modifiers2
    mov r8d, [rbp + 16]         ; 7th arg = flags
    call gbm_bo_create
    pret
pendfunc gbm_bo_create_with_modifiers2

pfunc gbm_bo_import
    push rbx
    push r12
    push r13
    push r14
    push r15
    sub rsp, 24                 ; [rsp]=mod(8B), [rsp+8]=fd, [rsp+12]=w, [rsp+16]=h, [rsp+20]=stride
    test rdi, rdi
    jz .null
    test rdx, rdx
    jz .null
    mov r12, rdi                ; gbm
    mov r15d, ecx               ; flags
    mov qword [rsp], 0
    cmp esi, GBM_BO_IMP_FD
    jne .chk_mod
    mov eax, [rdx]              ; fd
    mov [rsp + 8], eax
    mov eax, [rdx + 4]
    mov [rsp + 12], eax
    mov eax, [rdx + 8]
    mov [rsp + 16], eax
    mov eax, [rdx + 12]
    mov [rsp + 20], eax
    mov r13d, [rdx + 16]        ; fmt
    jmp .chk_vals

include 'libgbm_fermi_p2_s2.inc'
