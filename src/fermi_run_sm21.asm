; =============================================================================
; fermi_run_sm21.asm - Zero-libc Live NVIDIA GF108M Silicon Execution Runner
; Submits OUR 0x9039 + 0x90C0 pushbuffer + hello_sm21 + FP64 daxpy_sm21
; directly to real GF108M hardware via /dev/dri/renderD128 (0 libc, 0 sudo!).
; =============================================================================
format ELF64 executable 3
entry _start

segment readable executable

include 'fermi_regs.inc'
include 'sys_io.inc'
include 'fermi_fifo.inc'
include 'fermi_cp_init.inc'
include 'fermi_compute.inc'
include 'fermi_drm_abi.inc'
include 'fermi_run_verify.inc'

_start:
    lea r12, [default_render_node]
    cmp qword [rsp], 2
    jb .open_drm
    mov r12, [rsp + 16]
.open_drm:
    mov eax, SYS_OPEN
    mov rdi, r12
    mov esi, O_RDWR
    xor edx, edx
    syscall
    test rax, rax
    js .fail_open
    mov r13d, eax                            ; drm_fd

    ; 1. Allocate GF108M channel + 0x9039 (M2MF) + 0x90C0 (FERMI_COMPUTE_A)
    mov edi, r13d
    call drm_alloc_channel
    test eax, eax
    js .fail_ch
    mov r14d, eax                            ; channel_id
    mov edi, r13d
    mov esi, r14d
    mov edx, NV_CLASS_GF100_M2MF
    call drm_bind_grobj
    test rax, rax
    js .fail_obj
    mov edi, r13d
    mov esi, r14d
    mov edx, NV_CLASS_FERMI_COMPUTE_A
    call drm_bind_grobj
    test rax, rax
    js .fail_obj

    ; 2. Allocate & mmap BO_PUSH (64K GART) and BO_VRAM (256K VRAM)
    mov edi, r13d
    mov esi, 0x10000
    mov edx, NOUVEAU_GEM_DOMAIN_GART or NOUVEAU_GEM_DOMAIN_MAPPABLE
    lea rcx, [bo_push]
    call drm_bo_alloc_map
    test rax, rax
    js .fail_bo
    mov edi, r13d
    mov esi, 0x40000
    mov edx, NOUVEAU_GEM_DOMAIN_VRAM or NOUVEAU_GEM_DOMAIN_MAPPABLE
    lea rcx, [bo_vram]
    call drm_bo_alloc_map
    test rax, rax
    js .fail_bo

    ; 3. Upload SASS kernels + M2MF/DAXPY inputs to VRAM
    mov rdi, qword [bo_vram + BO_CPU_PTR]
    call prep_vram_inputs

    ; 4. Patch exact 40-bit GPU VAs into descriptors & CB0 parameter blocks
    mov rbx, qword [bo_vram + BO_GPU_VA]
    lea rax, [rbx + OFF_M2MF_SRC]
    mov qword [m2_desc + M2MF_SRC_VA], rax
    lea rax, [rbx + OFF_M2MF_DST]
    mov qword [m2_desc + M2MF_DST_VA], rax
    lea rax, [rbx + OFF_HELLO_OUT]
    mov qword [cb_hello + 0], rax
    lea rax, [rbx + OFF_HELLO_CODE]
    mov qword [cp_hello + COMP_CODE_VA], rax
    lea rax, [rbx + OFF_CB0_HELLO]
    mov qword [cp_hello + COMP_CB0_VA], rax
    lea rax, [rbx + OFF_DAXPY_X]
    mov qword [cb_daxpy + 0], rax
    lea rax, [rbx + OFF_DAXPY_Y]
    mov qword [cb_daxpy + 8], rax
    lea rax, [rbx + OFF_DAXPY_CODE]
    mov qword [cp_daxpy + COMP_CODE_VA], rax
    lea rax, [rbx + OFF_CB0_DAXPY]
    mov qword [cp_daxpy + COMP_CB0_VA], rax

    ; 5. Build single GF100 Pushbuffer: M2MF + 0x90C0 init + hello + DAXPY + fence
    mov rdi, qword [bo_push + BO_CPU_PTR]
    mov esi, NV_SUBCH_M2MF
    mov edx, NV_CLASS_GF100_M2MF
    call pb_emit_bind
    mov rdi, rax
    lea rsi, [m2_desc]
    call pb_emit_m2mf_copy
    mov rdi, rax
    mov esi, NV_SUBCH_COMPUTE
    mov edx, NV_CLASS_FERMI_COMPUTE_A
    call pb_emit_bind
    mov rdi, rax
    lea rsi, [rbx + OFF_TLS]
    mov edx, TLS_SIZE
    mov ecx, 2                               ; GF108 = 2 SMs
    call pb_emit_compute_init
    mov rdi, rax
    lea rsi, [cp_hello]
    call pb_emit_compute_launch
    mov rdi, rax
    lea rsi, [cp_daxpy]
    call pb_emit_compute_launch
    mov rdi, rax
    mov esi, NV_SUBCH_COMPUTE
    lea rdx, [rbx + OFF_FENCE]
    mov ecx, 0xCAFEBABE
    call pb_emit_query_fence
    sub rax, qword [bo_push + BO_CPU_PTR]
    mov r15d, eax                            ; pb_bytes

    ; 6. Submit to real GF108M GPU & synchronize
    mov edi, r13d
    mov esi, r14d
    lea rdx, [bo_push]
    lea rcx, [bo_vram]
    mov r8d, r15d
    call drm_submit_and_wait
    test rax, rax
    js .fail_exec

    ; 7. Verify all 4 real-hardware outputs bit-for-bit!
    mov rdi, qword [bo_vram + BO_CPU_PTR]
    call verify_silicon_results
    test eax, eax
    jnz .fail_verify

    lea rdi, [s_pass]
    call io_puts
    mov rdi, rbx
    call io_put_hex64
    lea rdi, [s_pb]
    call io_puts
    mov edi, r15d
    call io_put_u64
    lea rdi, [s_end]
    call io_puts
    mov eax, SYS_EXIT
    xor edi, edi
    syscall

.fail_open:   mov edi, 10
              jmp .die
.fail_ch:     mov edi, 11
              jmp .die
.fail_obj:    mov edi, 12
              jmp .die
.fail_bo:     mov edi, 13
              jmp .die
.fail_exec:   mov edi, 14
              jmp .die
.fail_verify: add eax, 20
              mov edi, eax
.die:
    push rdi
    lea rdi, [s_fail]
    call io_eputs
    pop rdi
    push rdi
    call io_put_u64
    lea rdi, [s_nl]
    call io_puts
    pop rdi
    mov eax, SYS_EXIT
    syscall

segment readable writeable

include 'fermi_run_data.inc'
