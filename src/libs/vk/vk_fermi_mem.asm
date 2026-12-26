; =============================================================================
; vk_fermi_mem.asm - Vulkan 1.1+ Memory, Buffers, Images, Shaders & Pipelines
; =============================================================================
format ELF64
include 'pic_abi.inc'
include 'vk_defs.inc'

extrn calloc
extrn free
extrn fermi_gtt_alloc
extrn fermi_gtt_free
extrn fermi_alloc
extrn fermi_free
extrn fermi_read
extrn fermi_write
extrn fermi_load_code
extrn fermi_sync
extrn fermi_adv_detile_rt
extrn fsc_compile_spirv
extrn vk_fermi_parse_gfx_pipe

section '.text' executable align 16

pfunc vk_fermi_AllocMem
    push rbx
    push r12
    push r13
    push r14
    mov r12, rdi                ; d
    mov r13, rsi                ; ai
    mov r14, rcx                ; out
    mov edi, 1
    mov esi, SZ_VK_MEM
    call PLT.calloc
    test rax, rax
    jz .oom
    mov rbx, rax                ; m
    mov rax, [r13 + 0x10]       ; ai->allocationSize
    mov [rbx + VKM_SIZE], rax
    mov [rbx + VKM_DEV], r12
    cmp dword [r13 + 0x18], 1   ; ai->memoryTypeIndex == 1
    jne .vram
    mov rdi, [r12 + VKD_GPU]
    mov rsi, [rbx + VKM_SIZE]
    lea rdx, [rbx + VKM_GTT]
    call PLT.fermi_gtt_alloc
    test eax, eax
    jnz .vram
    mov dword [rbx + VKM_IS_GTT], 1
    mov rax, [rbx + VKM_GTT + GTT_VA]
    mov [rbx + VKM_VA], rax
    mov rax, [rbx + VKM_GTT + GTT_CPU]
    mov [rbx + VKM_MAPPED], rax
    mov [r14], rbx
    xor eax, eax
    jmp .ret
.vram:
    mov rdi, [r12 + VKD_GPU]
    mov rsi, [rbx + VKM_SIZE]
    mov edx, 4096
    xor ecx, ecx
    call PLT.fermi_alloc
    test rax, rax
    jz .dev_oom
    mov [rbx + VKM_VA], rax
    mov [r14], rbx
    xor eax, eax
    jmp .ret
.dev_oom:
    mov rdi, rbx
    call PLT.free
    mov eax, VK_ERROR_OUT_OF_DEVICE_MEMORY
    jmp .ret
.oom:
    mov eax, VK_ERROR_OUT_OF_HOST_MEMORY
.ret:
    pop r14
    pop r13
    pop r12
    pop rbx
    pret
pendfunc vk_fermi_AllocMem

pfunc vk_fermi_FreeMem
    push rbx
    push r12
    test rsi, rsi
    jz .done
    mov r12, rdi                ; d
    mov rbx, rsi                ; m
    cmp dword [rbx + VKM_IS_GTT], 0
    je .vram
    mov rdi, [r12 + VKD_GPU]
    lea rsi, [rbx + VKM_GTT]
    call PLT.fermi_gtt_free
    jmp .fr
.vram:
    mov rdi, [rbx + VKM_MAPPED]
    call PLT.free
    mov rdi, [r12 + VKD_GPU]
    mov rsi, [rbx + VKM_VA]
    call PLT.fermi_free
.fr:
    mov rdi, rbx
    call PLT.free
.done:
    pop r12
    pop rbx
    pret
pendfunc vk_fermi_FreeMem

include 'vk_fermi_mem_p2.inc'
include 'vk_fermi_mem_p3.inc'
include 'vk_fermi_mem_p4.inc'
include 'vk_fermi_mem_p5.inc'
include 'vk_fermi_mem_p6.inc'
pic_noexec_stack
