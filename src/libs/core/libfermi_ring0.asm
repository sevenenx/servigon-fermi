; =============================================================================
; libfermi_ring0.asm - 100% Pure FASM2 Direct Ring-0 Engine Client (v6.0)
; Zero fermi-daemon, zero socket IPC, zero SHM copy: talks directly via ioctl
; to /dev/fermi0 or /dev/dri/renderD* (DRM_RENDER_ALLOW) on fermi_bridge v6.0!
; =============================================================================
format ELF64
include 'pic_abi.inc'
include 'fermi_core_defs.inc'

extrn open
extrn close
extrn ioctl
extrn calloc
extrn strcmp
extrn strncmp
extrn __errno_location

section '.rodata' align 8
plobj k_dev_fermi0
    db '/dev/fermi0', 0
pendobj k_dev_fermi0
plobj k_dev_dri_pfx
    db '/dev/dri/renderD', 0
pendobj k_dev_dri_pfx
plobj k_dev_dri_129
    db '/dev/dri/renderD129', 0
pendobj k_dev_dri_129
plobj k_dev_dri_128
    db '/dev/dri/renderD128', 0
pendobj k_dev_dri_128

section '.bss' writeable align 8
plobj g_r0_code_off
    rd 1
pendobj g_r0_code_off

section '.text' executable align 16

; static int r0_ioctl_cmd(ctx, fermi_cmd, drm_cmd, arg) -> eax (0 or -errno)
plfunc r0_ioctl_cmd
    push rbx
    sub rsp, 8
    mov rbx, rdi
    mov edi, [rbx + OFF_FC_FD]
    cmp dword [rbx + OFF_FC_R0], 2
    cmove esi, edx              ; use DRM_IOCTL_FERMI_* on /dev/dri/renderD*
    mov rdx, rcx
    xor eax, eax
    call PLT.ioctl
    test eax, eax
    jns .ok
    call PLT.__errno_location
    mov eax, [rax]
    neg eax
    jmp .ret
.ok:
    xor eax, eax
.ret:
    add rsp, 8
    pop rbx
    pret
pendfunc r0_ioctl_cmd

; static fermi_ctx_t *r0_open_one(rdi=path, esi=mode 1|2) -> ctx or NULL
plfunc r0_open_one
    push rbx
    push r12
    push r13
    sub rsp, 104                ; [rsp]=info/stat(96B)
    mov r13d, esi
    mov esi, 2                  ; O_RDWR
    xor eax, eax
    call PLT.open
    test eax, eax
    js .null
    mov r12d, eax
    cmp r13d, 2
    je .probe_drm
    mov edi, r12d
    mov esi, R0_IOC_INFO
    mov rdx, rsp
    xor eax, eax
    call PLT.ioctl
    test eax, eax
    js .cl_null
    test dword [rsp + 48], R0_CAP_RING0_ENGINE
    jz .cl_null
    jmp .alloc_ctx
.probe_drm:
    mov edi, r12d
    mov esi, R0_DRM_GPU_STAT
    mov rdx, rsp
    xor eax, eax
    call PLT.ioctl
    test eax, eax
    js .cl_null
    cmp dword [rsp + 0], FIPC_ABI_V60
    jne .cl_null
.alloc_ctx:
    mov edi, 1
    mov esi, SZ_FCTX
    call PLT.calloc
    test rax, rax
    jz .cl_null
    mov [rax + OFF_FC_FD], r12d
    mov [rax + OFF_FC_R0], r13d
    jmp .ret
.cl_null:
    mov edi, r12d
    call PLT.close
.null:
    xor eax, eax
.ret:
    add rsp, 104
    pop r13
    pop r12
    pop rbx
    pret
pendfunc r0_open_one

; fermi_ctx_t *fermi_r0_try_open(const char *path_or_null) -> ctx or NULL
pfunc fermi_r0_try_open
    push rbx
    sub rsp, 8
    mov rbx, rdi
    test rbx, rbx
    jz .auto
    lea rsi, [k_dev_fermi0]
    call PLT.strcmp
    test eax, eax
    jnz .chk_dri
    mov rdi, rbx
    mov esi, 1
    call r0_open_one
    jmp .ret
.chk_dri:
    mov rdi, rbx
    lea rsi, [k_dev_dri_pfx]
    mov edx, 16
    call PLT.strncmp
    test eax, eax
    jnz .null
    mov rdi, rbx
    mov esi, 2
    call r0_open_one
    jmp .ret
.auto:
    lea rdi, [k_dev_fermi0]
    mov esi, 1
    call r0_open_one
    test rax, rax
    jnz .ret
    lea rdi, [k_dev_dri_129]
    mov esi, 2
    call r0_open_one
    test rax, rax
    jnz .ret
    lea rdi, [k_dev_dri_128]
    mov esi, 2
    call r0_open_one
    jmp .ret
.null:
    xor eax, eax
.ret:
    add rsp, 8
    pop rbx
    pret
pendfunc fermi_r0_try_open

; int fermi_v60_is_ring0(fermi_ctx_t *ctx) -> 0 (sock), 1 (/dev/fermi0), 2 (DRM render)
pfunc fermi_v60_is_ring0
    xor eax, eax
    test rdi, rdi
    jz .done
    mov eax, [rdi + OFF_FC_R0]
.done:
    pret
pendfunc fermi_v60_is_ring0

include 'libfermi_ring0_p2.inc'
include 'libfermi_ring0_p3.inc'
include 'libfermi_ring0_p4.inc'
include 'libfermi_ring0_p5.inc'
pic_noexec_stack