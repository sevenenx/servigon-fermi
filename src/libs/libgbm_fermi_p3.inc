; libgbm_fermi_p3.inc - gbm_bo_destroy, accessors & gbm_surface_*

pfunc gbm_bo_destroy
    push rbx
    sub rsp, 24                 ; [rsp]=ioctl arg (8B)
    test rdi, rdi
    jz .ret
    mov rbx, rdi
    mov rax, [rbx + OFF_GB_DFN]
    test rax, rax
    jz .no_cb
    mov rdi, rbx
    mov rsi, [rbx + OFF_GB_UD]
    call rax
.no_cb:
    cmp dword [rbx + OFF_GB_HGTT], 0
    je .non_gtt
    mov eax, [rbx + OFF_GB_GEM]
    test eax, eax
    jz .free_gtt
    mov rcx, [rbx + OFF_GB_DEV]
    test rcx, rcx
    jz .free_gtt
    mov [rsp], eax
    mov dword [rsp + 4], 0
    mov edi, [rcx + 4]
    mov esi, IOC_GEM_CLOSE
    mov rdx, rsp
    call PLT.drmIoctl
.free_gtt:
    mov rcx, [rbx + OFF_GB_DEV]
    test rcx, rcx
    jz .free_bo
    mov rdi, [rcx + 8]
    test rdi, rdi
    jz .free_bo
    lea rsi, [rbx + OFF_GB_GTT]
    call PLT.fermi_gtt_free
    jmp .free_bo
.non_gtt:
    mov rdi, [rbx + OFF_GB_CPU]
    test rdi, rdi
    jz .cl_fd
    mov rsi, [rbx + OFF_GB_SZ]
    call PLT.munmap
.cl_fd:
    mov edi, [rbx + OFF_GB_FD]
    test edi, edi
    js .cl_gem
    call PLT.close
.cl_gem:
    mov rcx, [rbx + OFF_GB_DEV]
    test rcx, rcx
    jz .free_bo
    mov eax, [rbx + OFF_GB_GEM]
    cmp dword [rbx + OFF_GB_DUMB], 0
    je .try_close
    mov [rsp], eax
    mov edi, [rcx + 4]
    mov esi, IOC_DESTROY_DUMB
    mov rdx, rsp
    call PLT.drmIoctl
    jmp .free_bo
.try_close:
    test eax, eax
    jz .free_bo
    mov [rsp], eax
    mov dword [rsp + 4], 0
    mov edi, [rcx + 4]
    mov esi, IOC_GEM_CLOSE
    mov rdx, rsp
    call PLT.drmIoctl
.free_bo:
    mov rdi, rbx
    call PLT.free
.ret:
    add rsp, 24
    pop rbx
    pret
pendfunc gbm_bo_destroy

pfunc gbm_bo_map
    push rbx
    test rdi, rdi
    jz .null
    mov rbx, [rdi + OFF_GB_CPU]
    test rbx, rbx
    jz .null
    mov r10, [rbp + 16]         ; 7th arg = stride*
    test r10, r10
    jz .no_st
    mov eax, [rdi + OFF_GB_STR]
    mov [r10], eax
.no_st:
    mov r11, [rbp + 24]         ; 8th arg = map_data**
    test r11, r11
    jz .calc
    mov [r11], rbx
.calc:
    mov eax, [rdi + OFF_GB_STR]
    mov edx, edx
    imul rdx, rax
    add rbx, rdx
    push rsi
    mov edi, [rdi + OFF_GB_FMT]
    call gbm_bpp
    pop rsi
    shr eax, 3
    mov esi, esi
    imul rsi, rax
    lea rax, [rbx + rsi]
    pop rbx
    pret
.null:
    xor eax, eax
    pop rbx
    pret
pendfunc gbm_bo_map

pfunc gbm_bo_unmap
    pret
pendfunc gbm_bo_unmap

pfunc gbm_bo_write
    test rdi, rdi
    jz .err
    mov rax, [rdi + OFF_GB_CPU]
    test rax, rax
    jz .err
    test rsi, rsi
    jz .err
    cmp rdx, [rdi + OFF_GB_SZ]
    ja .err
    mov rdi, rax
    call PLT.memcpy
    xor eax, eax
    pret
.err:
    mov eax, -1
    pret
pendfunc gbm_bo_write

pfunc gbm_bo_get_width
    xor eax, eax
    test rdi, rdi
    jz .r
    mov eax, [rdi + OFF_GB_W]
.r: pret
pendfunc gbm_bo_get_width
pfunc gbm_bo_get_height
    xor eax, eax
    test rdi, rdi
    jz .r
    mov eax, [rdi + OFF_GB_H]
.r: pret
pendfunc gbm_bo_get_height
pfunc gbm_bo_get_stride
    xor eax, eax
    test rdi, rdi
    jz .r
    mov eax, [rdi + OFF_GB_STR]
.r: pret
pendfunc gbm_bo_get_stride
pfunc gbm_bo_get_stride_for_plane
    xor eax, eax
    test rdi, rdi
    jz .r
    test esi, esi
    jnz .r
    mov eax, [rdi + OFF_GB_STR]
.r: pret
pendfunc gbm_bo_get_stride_for_plane
pfunc gbm_bo_get_format
    xor eax, eax
    test rdi, rdi
    jz .r
    mov eax, [rdi + OFF_GB_FMT]
.r: pret
pendfunc gbm_bo_get_format

include 'libgbm_fermi_p3_s2.inc'
include 'libgbm_fermi_p3_s3.inc'
