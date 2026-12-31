; =============================================================================
; libfermi_v61.asm - Pure FASM2 v6.1 Capabilities, Telemetry V1 & Builtin Loader
; Exports: fermi_abi_version, fermi_has_cap, fermi_telem_v1, fermi_set_therm_cap,
;          fermi_load_builtin_kernel, fermi_launch_async, fermi_launch_batch
; =============================================================================
format ELF64
include 'pic_abi.inc'
include 'fermi_core_defs.inc'

extrn ioctl
extrn __errno_location
extrn getenv
extrn snprintf
extrn strstr
extrn strrchr
extrn dladdr
extrn access
extrn fermi_load_kernel_file
extrn fermi_launch
extrn fermi_push_raw

section '.rodata' align 8
plobj k_caps_csv
    db ',ring0,sgemm_rect_tn,sgemm_rect_beta,sgemm_rect_4x4,batch_async,'
    db 'userptr_safe,runtime_pm,telem_v1,hw_vblank,double_buf_evo,therm_cap,'
    db 'disp_dma,exclusive_compute,ring0_self_heal,daemon_collision_guard,bar0_lockdown,', 0
pendobj k_caps_csv
plobj k_env_sdir
    db 'FERMI_SHADER_DIR', 0
pendobj k_env_sdir
plobj k_env_home
    db 'HOME', 0
pendobj k_env_home
plobj k_bin_ext
    db '.bin', 0
pendobj k_bin_ext
plobj k_dotdot
    db '..', 0
pendobj k_dotdot
plobj k_fmt_p2
    db '%s/%s%s', 0
pendobj k_fmt_p2
plobj k_fmt_dir
    db '%.*s/%s%s', 0
pendobj k_fmt_dir
plobj k_fmt_cur
    db '%s/.local/share/servigon-fermi/current/dist/%s%s', 0
pendobj k_fmt_cur
plobj k_empty
    db 0
pendobj k_empty

section '.text' executable align 16

; uint32_t fermi_abi_version(void)
pfunc fermi_abi_version
    mov eax, FIPC_ABI_V62
    pret
pendfunc fermi_abi_version

; int fermi_has_cap(const char *csv) -> 1 iff ALL comma-separated tokens supported
pfunc fermi_has_cap
    push rbx
    push r12
    push r13
    sub rsp, 88                 ; 3 pushes (24B) + 88 = 112 (16B aligned!), [rsp]=tok[72]
    test rdi, rdi
    jz .no
    mov rbx, rdi                ; cursor
    xor r13d, r13d              ; matched_cnt = 0
.tok_lp:
    mov al, [rbx]
    test al, al
    jz .done_ok
    cmp al, ' '
    je .skip_ws
    cmp al, ','
    je .skip_ws
    mov byte [rsp], ','
    lea r12, [rsp + 1]
    xor ecx, ecx
.copy_tok:
    mov al, [rbx]
    test al, al
    jz .end_tok
    cmp al, ','
    je .end_tok
    cmp al, ' '
    je .end_tok
    cmp ecx, 60
    jae .no
    mov [r12 + rcx], al
    inc ecx
    inc rbx
    jmp .copy_tok
.end_tok:
    test ecx, ecx
    jz .tok_lp
    mov byte [r12 + rcx], ','
    mov byte [r12 + rcx + 1], 0
    lea rdi, [k_caps_csv]
    mov rsi, rsp
    call PLT.strstr
    test rax, rax
    jz .no
    inc r13d
    jmp .tok_lp
.skip_ws:
    inc rbx
    jmp .tok_lp
.done_ok:
    xor eax, eax
    test r13d, r13d
    setnz al
    jmp .ret
.no:
    xor eax, eax
.ret:
    add rsp, 88
    pop r13
    pop r12
    pop rbx
    pret
pendfunc fermi_has_cap

; int fermi_telem_v1(fermi_ctx_t *ctx, fermi_telem_v1_t *out)
pfunc fermi_telem_v1
    push rbx
    sub rsp, 8                  ; 1 push + 8 = 16B aligned!
    test rdi, rdi
    jz .einval
    test rsi, rsi
    jz .einval
    cmp dword [rdi + OFF_FC_R0], 0
    je .enodev
    mov ebx, [rdi + OFF_FC_FD]
    mov rdx, rsi
    mov esi, R0_IOC_TELEM_V1
    mov eax, R0_DRM_TELEM_V1
    cmp dword [rdi + OFF_FC_R0], 2
    cmove esi, eax
    mov edi, ebx
    xor eax, eax
    call PLT.ioctl
    test eax, eax
    jns .ok
    call PLT.__errno_location
    mov eax, [rax]
    neg eax
    jmp .ret
.ok: xor eax, eax
    jmp .ret
.enodev: mov eax, -ENODEV
    jmp .ret
.einval: mov eax, -EINVAL
.ret: add rsp, 8
    pop rbx
    pret
pendfunc fermi_telem_v1

; int fermi_set_therm_cap(fermi_ctx_t *ctx, uint32_t max_therm_c)
pfunc fermi_set_therm_cap
    push rbx
    sub rsp, 40                 ; 1 push + 40 = 48 (16B aligned!), [rsp]=pm_ctl(24B)
    test rdi, rdi
    jz .einval
    cmp dword [rdi + OFF_FC_R0], 0
    je .enodev
    mov dword [rsp + 0], 4      ; FERMI_PM_CMD_SET_THERM_CAP
    mov [rsp + 4], esi
    mov qword [rsp + 8], 0
    mov qword [rsp + 16], 0
    mov ebx, [rdi + OFF_FC_FD]
    mov esi, R0_IOC_PM_CTL
    mov eax, R0_DRM_PM_CTL
    cmp dword [rdi + OFF_FC_R0], 2
    cmove esi, eax
    mov edi, ebx
    mov rdx, rsp
    xor eax, eax
    call PLT.ioctl
    test eax, eax
    jns .ok
    call PLT.__errno_location
    mov eax, [rax]
    neg eax
    jmp .ret
.ok: xor eax, eax
    jmp .ret
.enodev: mov eax, -ENODEV
    jmp .ret
.einval: mov eax, -EINVAL
.ret: add rsp, 40
    pop rbx
    pret
pendfunc fermi_set_therm_cap

include 'libfermi_v61_p2.inc'
include 'libfermi_v61_p3.inc'
pic_noexec_stack
