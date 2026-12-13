; =============================================================================
; fermi_gemm_run.inc - Timed GPU Kernel Launcher & GFLOPS Reporter (0-libc)
; =============================================================================

copy_bytes:
    rep movsb
    ret

; init_gemm_gpu(rdi=render_node_path) -> r13d=fd, r14d=ch, eax=0 on ok
init_gemm_gpu:
    mov eax, SYS_OPEN
    mov esi, O_RDWR
    xor edx, edx
    syscall
    test rax, rax
    js .err
    mov r13d, eax
    mov edi, r13d
    call drm_alloc_channel
    test eax, eax
    js .err
    mov r14d, eax
    mov edi, r13d
    mov esi, r14d
    mov edx, NV_CLASS_FERMI_COMPUTE_A
    call drm_bind_grobj
    test rax, rax
    js .err
    mov edi, r13d
    mov esi, 0x10000
    mov edx, NOUVEAU_GEM_DOMAIN_GART or NOUVEAU_GEM_DOMAIN_MAPPABLE
    lea rcx, [bo_push]
    call drm_bo_alloc_map
    test rax, rax
    js .err
    mov edi, r13d
    mov esi, 0x400000
    mov edx, NOUVEAU_GEM_DOMAIN_VRAM or NOUVEAU_GEM_DOMAIN_MAPPABLE
    lea rcx, [bo_vram]
    call drm_bo_alloc_map
    test rax, rax
    js .err
    mov rbx, qword [bo_vram + BO_CPU_PTR]
    lea rdi, [rbx + GEMM_OFF_NOOP]
    lea rsi, [k_noop_start]
    mov ecx, k_noop_end - k_noop_start
    call copy_bytes
    lea rdi, [rbx + GEMM_OFF_SGEMM]
    lea rsi, [k_sgemm_start]
    mov ecx, k_sgemm_end - k_sgemm_start
    call copy_bytes
    lea rdi, [rbx + GEMM_OFF_DGEMM]
    lea rsi, [k_dgemm_start]
    mov ecx, k_dgemm_end - k_dgemm_start
    call copy_bytes
    lea rdi, [rbx + GEMM_OFF_SG4X4]
    lea rsi, [k_sg4x4_start]
    mov ecx, k_sg4x4_end - k_sg4x4_start
    call copy_bytes
    ; One-time 0x90C0 channel setup
    mov rdi, qword [bo_push + BO_CPU_PTR]
    mov esi, NV_SUBCH_COMPUTE
    mov edx, NV_CLASS_FERMI_COMPUTE_A
    call pb_emit_bind
    mov rdi, rax
    mov rsi, qword [bo_vram + BO_GPU_VA]
    add rsi, GEMM_OFF_TLS
    mov edx, GEMM_TLS_SIZE
    mov ecx, 2
    call pb_emit_compute_init
    sub rax, qword [bo_push + BO_CPU_PTR]
    mov r8d, eax
    mov edi, r13d
    mov esi, r14d
    lea rdx, [bo_push]
    lea rcx, [bo_vram]
    call drm_submit_and_wait
    test rax, rax
    js .err
    xor eax, eax
    ret
.err:
    mov eax, -1
    ret

; run_timed_kernel(edi=code_off, esi=N, edx=grid_dim, ecx=shared_sz, r8d=bx, r9d=by)
;   -> rax = gpu_ns (hardware 16-byte PTIMER QUERY before & after launch)
run_timed_kernel:
    push rbx
    push r12
    mov rbx, qword [bo_vram + BO_GPU_VA]
    lea rax, [rbx + rdi]
    mov qword [cp_desc + COMP_CODE_VA], rax
    lea rax, [rbx + GEMM_OFF_CB0]
    mov qword [cp_desc + COMP_CB0_VA], rax
    lea rax, [rbx + GEMM_OFF_A]
    mov qword [cb_gemm + 0], rax
    lea rax, [rbx + GEMM_OFF_B]
    mov qword [cb_gemm + 8], rax
    lea rax, [rbx + GEMM_OFF_C]
    mov qword [cb_gemm + 16], rax
    mov dword [cb_gemm + 24], esi
    mov dword [cp_desc + COMP_GRID_X], edx
    mov dword [cp_desc + COMP_GRID_Y], edx
    mov dword [cp_desc + COMP_GRID_Z], 1
    mov dword [cp_desc + COMP_BLOCK_X], r8d
    mov dword [cp_desc + COMP_BLOCK_Y], r9d
    mov dword [cp_desc + COMP_BLOCK_Z], 1
    mov eax, 28
    cmp ecx, 8000
    jb .set_gpr
    mov eax, 48                              ; 4x4 register-blocked SGEMM uses 48 GPRs
.set_gpr:
    mov dword [cp_desc + COMP_GPR_ALLOC], eax
    mov dword [cp_desc + COMP_SHARED_SZ], ecx
    mov rdi, qword [bo_push + BO_CPU_PTR]
    mov esi, NV_SUBCH_COMPUTE
    lea rdx, [rbx + GEMM_OFF_TS]
    mov ecx, 1
    call pb_emit_query_ts
    mov rdi, rax
    lea rsi, [cp_desc]
    call pb_emit_compute_launch
    mov rdi, rax
    mov esi, NV_SUBCH_COMPUTE
    lea rdx, [rbx + GEMM_OFF_TS + 16]
    mov ecx, 2
    call pb_emit_query_ts
    sub rax, qword [bo_push + BO_CPU_PTR]
    mov r8d, eax
    mov edi, r13d
    mov esi, r14d
    lea rdx, [bo_push]
    lea rcx, [bo_vram]
    call drm_submit_and_wait
    test rax, rax
    js .err
    mov r12, qword [bo_vram + BO_CPU_PTR]
    mov rax, qword [r12 + GEMM_OFF_TS + 24]
    sub rax, qword [r12 + GEMM_OFF_TS + 8]
    pop r12
    pop rbx
    ret
.err:
    mov rax, -1
    pop r12
    pop rbx
    ret

; print_gemm_line(rdi=label, rsi=gpu_ns, edx=N)
print_gemm_line:
    push r12
    push r13
    mov r12, rsi
    mov r13d, edx
    call io_puts
    mov rdi, r12
    call io_put_u64
    lea rdi, [s_gf]
    call io_puts
    mov rax, r13
    imul rax, r13
    imul rax, r13
    imul rax, 200
    mov rcx, r12
    test rcx, rcx
    jnz .div
    mov ecx, 1
.div:
    xor edx, edx
    div rcx
    mov rdi, rax
    call print_fixed2
    lea rdi, [s_pass]
    call io_puts
    pop r13
    pop r12
    ret
