; =============================================================================
; libcuda_ext.asm - 100% Pure FASM2 CUDA Streams, Context Stack & Pinned GTT
; =============================================================================
format ELF64
include 'pic_abi.inc'

CUDA_SUCCESS               = 0
CUDA_ERROR_INVALID_VALUE   = 1
CUDA_ERROR_OUT_OF_MEMORY   = 2
CUDA_ERROR_INVALID_CONTEXT = 201
CUDA_ERROR_LAUNCH_FAILED   = 719

; fcu_pin_t (56 bytes): cpu_ptr(0), size(8), is_gtt(16), gtt(24..55)
PIN_CPU   = 0
PIN_SIZE  = 8
PIN_ISGTT = 16
PIN_GTT   = 24
SZ_PIN    = 56

extrn g_fcu_cur_ctx
extrn fcu_cur_gpu
extrn cuCtxSynchronize
extrn calloc
extrn free
extrn fermi_gtt_alloc
extrn fermi_gtt_free
extrn fermi_dma_copy
extrn fermi_write
extrn fermi_read

section '.bss' writeable align 8
plobj g_ctx_stack
    rq 32
pendobj g_ctx_stack
plobj g_ctx_sp
    rd 1
    rd 1
pendobj g_ctx_sp
plobj g_pins
    rb (64 * SZ_PIN)
pendobj g_pins

section '.text' executable align 16

; static fcu_pin_t *find_pin(p, n, *off_out)
plfunc find_pin
    lea rax, [g_pins]
    xor ecx, ecx
.loop:
    mov r8, [rax + PIN_CPU]
    test r8, r8
    jz .next
    cmp rdi, r8
    jb .next
    mov r9, rdi
    sub r9, r8
    lea r10, [r9 + rsi]
    cmp r10, [rax + PIN_SIZE]
    ja .next
    test rdx, rdx
    jz .ok
    mov [rdx], r9
.ok:
    pret
.next:
    add rax, SZ_PIN
    inc ecx
    cmp ecx, 64
    jb .loop
    xor eax, eax
    pret
pendfunc find_pin

pfunc cuCtxPushCurrent
    test rdi, rdi
    jz .ic
    mov eax, [g_ctx_sp]
    cmp eax, 32
    jae .oom
    lea rcx, [g_ctx_stack]
    mov rdx, [g_fcu_cur_ctx]
    mov [rcx + rax*8], rdx
    inc eax
    mov [g_ctx_sp], eax
    mov [g_fcu_cur_ctx], rdi
    xor eax, eax
    pret
.ic: mov eax, CUDA_ERROR_INVALID_CONTEXT
    pret
.oom: mov eax, CUDA_ERROR_OUT_OF_MEMORY
    pret
pendfunc cuCtxPushCurrent

pfunc cuCtxPopCurrent
    mov rax, [g_fcu_cur_ctx]
    test rdi, rdi
    jz .no_o
    mov [rdi], rax
.no_o:
    mov ecx, [g_ctx_sp]
    xor edx, edx
    test ecx, ecx
    jle .set
    dec ecx
    mov [g_ctx_sp], ecx
    lea rax, [g_ctx_stack]
    mov rdx, [rax + rcx*8]
.set:
    mov [g_fcu_cur_ctx], rdx
    xor eax, eax
    pret
pendfunc cuCtxPopCurrent

pfunc cuCtxGetCurrent
    test rdi, rdi
    jz .iv
    mov rax, [g_fcu_cur_ctx]
    mov [rdi], rax
    xor eax, eax
    pret
.iv: mov eax, CUDA_ERROR_INVALID_VALUE
    pret
pendfunc cuCtxGetCurrent

pfunc cuCtxSetCurrent
    mov [g_fcu_cur_ctx], rdi
    xor eax, eax
    pret
pendfunc cuCtxSetCurrent

pfunc cuStreamCreate
    push rbx
    push r12
    mov rax, [g_fcu_cur_ctx]
    test rax, rax
    jz .ic
    test rdi, rdi
    jz .iv
    mov rbx, rdi
    mov r12d, esi
    mov edi, 1
    mov esi, 16
    call PLT.calloc
    test rax, rax
    jz .oom
    mov [rax], r12d
    mov rcx, [g_fcu_cur_ctx]
    mov [rax + 8], rcx
    mov [rbx], rax
    xor eax, eax
    pop r12
    pop rbx
    pret
.ic: mov eax, CUDA_ERROR_INVALID_CONTEXT
    pop r12
    pop rbx
    pret
.iv: mov eax, CUDA_ERROR_INVALID_VALUE
    pop r12
    pop rbx
    pret
.oom: mov eax, CUDA_ERROR_OUT_OF_MEMORY
    pop r12
    pop rbx
    pret
pendfunc cuStreamCreate

pfunc cuStreamSynchronize
    call PLT.cuCtxSynchronize
    pret
pendfunc cuStreamSynchronize

pfunc cuStreamDestroy
    call PLT.free
    xor eax, eax
    pret
pendfunc cuStreamDestroy


include 'libcuda_ext_s2.inc'
include 'libcuda_ext_s3.inc'
