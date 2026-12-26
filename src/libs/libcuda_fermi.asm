; =============================================================================
; libcuda_fermi.asm - 100% Pure FASM2 Drop-in libcuda.so.1 Core Driver API
; =============================================================================
format ELF64
include 'pic_abi.inc'

CUDA_SUCCESS               = 0
CUDA_ERROR_INVALID_VALUE   = 1
CUDA_ERROR_OUT_OF_MEMORY   = 2
CUDA_ERROR_NOT_INITIALIZED = 3
CUDA_ERROR_NO_DEVICE       = 100
CUDA_ERROR_INVALID_DEVICE  = 101
CUDA_ERROR_INVALID_IMAGE   = 200
CUDA_ERROR_INVALID_CONTEXT = 201
CUDA_ERROR_LAUNCH_FAILED   = 719

extrn calloc
extrn free
extrn getenv
extrn snprintf
extrn clock_gettime
extrn fermi_open
extrn fermi_close
extrn fermi_boost
extrn fermi_sync
extrn fermi_alloc
extrn fermi_free
extrn fermi_dma_copy
extrn fermi_load_code
extrn fermi_launch
extrn cuMemcpyHtoDAsync
extrn cuMemcpyDtoHAsync

section '.bss' writeable align 8
plobj g_inited
    rd 1
    rd 1
pendobj g_inited
pobj g_fcu_cur_ctx
    rq 1
pendobj g_fcu_cur_ctx

section '.rodata' align 8
plobj k_dev_name
    db 'Fermi-Servigon NVIDIA GF108M (NVS 5400M, sm_21)', 0
pendobj k_dev_name
plobj k_env_sock
    db 'FERMI_SOCK', 0
pendobj k_env_sock
plobj k_def_sock
    db '/tmp/fermi_drv.sock', 0
pendobj k_def_sock
align 8
plobj k_inv_1e6
    dq 0x3EB0C6F7A0B5ED8D
pendobj k_inv_1e6

section '.text' executable align 16

pfunc fcu_cur_gpu
    mov rax, [g_fcu_cur_ctx]
    test rax, rax
    jz .r
    mov rax, [rax]
.r: pret
pendfunc fcu_cur_gpu

plfunc cu_mono_ns
    sub rsp, 16
    mov edi, 1                  ; CLOCK_MONOTONIC
    mov rsi, rsp
    call PLT.clock_gettime
    mov rax, [rsp]
    imul rax, 1000000000
    add rax, [rsp + 8]
    add rsp, 16
    pret
pendfunc cu_mono_ns

pfunc cuInit
    mov dword [g_inited], 1
    xor eax, eax
    pret
pendfunc cuInit

pfunc cuDeviceGetCount
    cmp dword [g_inited], 0
    je .ni
    test rdi, rdi
    jz .iv
    mov dword [rdi], 1
    xor eax, eax
    pret
.ni: mov eax, CUDA_ERROR_NOT_INITIALIZED
    pret
.iv: mov eax, CUDA_ERROR_INVALID_VALUE
    pret
pendfunc cuDeviceGetCount

pfunc cuDeviceGet
    cmp dword [g_inited], 0
    je .ni
    test rdi, rdi
    jz .id
    test esi, esi
    jnz .id
    mov dword [rdi], 0
    xor eax, eax
    pret
.ni: mov eax, CUDA_ERROR_NOT_INITIALIZED
    pret
.id: mov eax, CUDA_ERROR_INVALID_DEVICE
    pret
pendfunc cuDeviceGet

pfunc cuDeviceGetName
    cmp dword [g_inited], 0
    je .ni
    test rdi, rdi
    jz .iv
    test esi, esi
    jle .iv
    test edx, edx
    jnz .iv
    movsxd rsi, esi
    lea rdx, [k_dev_name]
    xor eax, eax
    call PLT.snprintf
    xor eax, eax
    pret
.ni: mov eax, CUDA_ERROR_NOT_INITIALIZED
    pret
.iv: mov eax, CUDA_ERROR_INVALID_VALUE
    pret
pendfunc cuDeviceGetName

pfunc cuDeviceTotalMem
    cmp dword [g_inited], 0
    je .ni
    test rdi, rdi
    jz .iv
    test esi, esi
    jnz .iv
    mov qword [rdi], FERMI_TOTAL_VRAM
    xor eax, eax
    pret
.ni: mov eax, CUDA_ERROR_NOT_INITIALIZED
    pret
.iv: mov eax, CUDA_ERROR_INVALID_VALUE
    pret
pendfunc cuDeviceTotalMem

pfunc cuCtxCreate
    push rbx
    push r12
    cmp dword [g_inited], 0
    je .ni
    test rdi, rdi
    jz .iv
    test edx, edx
    jnz .iv
    mov r12, rdi
    lea rdi, [k_env_sock]
    call PLT.getenv
    test rax, rax
    jnz .op
    lea rax, [k_def_sock]

include 'libcuda_fermi_s2.inc'
