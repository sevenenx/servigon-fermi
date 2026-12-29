; =============================================================================
; libfermi_vram.asm - 100% Pure FASM2 480 MiB VRAM Allocator & 0x9039 DMA
; =============================================================================
format ELF64
include 'pic_abi.inc'
include 'fermi_core_defs.inc'

extrn fermi_rpc
extrn fermi_rpc_noreply
extrn fermi_flush_tx
extrn fermi_sock_write
extrn fermi_sock_read
extrn fermi_gtt_stage_write
extrn fermi_gtt_stage_read
extrn fermi_v60_userptr_dma

section '.text' executable align 16

pfunc fermi_alloc
    sub rsp, 96                 ; [rsp]=a[10](40B), [rsp+48]=rep(32B)
    test rdi, rdi
    jz .zero
    test rsi, rsi
    jz .zero
    cmp rsi, 0x10000000
    ja .zero
    mov qword [rsp], 0
    mov qword [rsp + 8], 0
    mov qword [rsp + 16], 0
    mov qword [rsp + 24], 0
    mov qword [rsp + 32], 0
    mov [rsp], esi
    cmp rdx, 256
    mov eax, 256
    cmovb edx, eax
    mov [rsp + 4], edx
    xor eax, eax
    test ecx, ecx
    setnz al
    mov [rsp + 8], eax
    mov esi, FIPC_OP_ALLOC
    mov rdx, rsp
    xor ecx, ecx
    xor r8d, r8d
    lea r9, [rsp + 48]
    call PLT.fermi_rpc
    test eax, eax
    jnz .zero
    mov rax, [rsp + 48 + REP_Q0]
    add rsp, 96
    pret
.zero:
    xor eax, eax
    add rsp, 96
    pret
pendfunc fermi_alloc

pfunc fermi_free
    sub rsp, 48
    test rdi, rdi
    jz .ei
    test rsi, rsi
    jz .ei
    mov qword [rsp], 0
    mov qword [rsp + 8], 0
    mov qword [rsp + 16], 0
    mov qword [rsp + 24], 0
    mov qword [rsp + 32], 0
    mov [rsp], esi
    shr rsi, 32
    mov [rsp + 4], esi
    mov esi, FIPC_OP_FREE
    mov rdx, rsp
    xor ecx, ecx
    xor r8d, r8d
    xor r9d, r9d
    call PLT.fermi_rpc
    add rsp, 48
    pret
.ei: mov eax, -EINVAL
    add rsp, 48
    pret
pendfunc fermi_free

; int fermi_dma_copy(ctx, src_va, dst_va, size, async_flag, gpu_ns*)
pfunc fermi_dma_copy
    push rbx
    push r12
    push r13
    push r14
    push r15
    sub rsp, 120                ; [rsp]=a[10](40B), [48]=rep(32B), [80]=tot, [88]=pos, [96]=async, [104]=chunk
    mov rbx, rdi
    mov r12, rsi                ; src_va
    mov r13, rdx                ; dst_va
    mov r14, rcx                ; size
    mov [rsp + 96], r8d         ; async_flag
    mov r15, r9                 ; gpu_ns*
    mov qword [rsp + 80], 0     ; tot
    mov qword [rsp + 88], 0     ; pos
.l: mov rcx, [rsp + 88]
    cmp rcx, r14
    jae .ok
    mov rax, r14
    sub rax, rcx                ; chunk
    cmp rax, 0x04000000
    jbe .c2
    mov eax, 0x04000000
.c2: cmp rax, 65536
    jbe .c3
    and rax, -512
.c3: mov [rsp + 104], rax       ; save chunk
    mov r8, r12
    add r8, rcx                 ; s
    mov r9, r13
    add r9, rcx                 ; d
    mov [rsp + 0], r8d
    mov [rsp + 4], r9d
    mov [rsp + 8], eax
    mov dword [rsp + 12], 1
    shr r8, 32
    mov [rsp + 16], r8d
    shr r9, 32
    mov [rsp + 20], r9d
    mov qword [rsp + 24], 0
    mov qword [rsp + 32], 0
    cmp dword [rsp + 96], 0
    je .sync_dma
    test r15, r15
    jnz .async_rep
    mov rdi, rbx
    mov esi, FIPC_OP_DMA_ASYNC
    mov rdx, rsp
    xor ecx, ecx
    xor r8d, r8d
    call PLT.fermi_rpc_noreply
    mov rcx, [rsp + 104]
    test eax, eax
    jnz .ret
    add [rsp + 88], rcx
    jmp .l
.async_rep:
    mov esi, FIPC_OP_DMA_ASYNC
    jmp .do_rpc
.sync_dma:
    mov esi, FIPC_OP_DMA_CPY
.do_rpc:
    mov rdi, rbx
    mov rdx, rsp
    xor ecx, ecx
    xor r8d, r8d
    lea r9, [rsp + 48]
    call PLT.fermi_rpc
    mov rcx, [rsp + 104]
    test eax, eax
    jnz .ret
    mov rdx, [rsp + 48 + REP_Q0]
    add [rsp + 80], rdx
    add [rsp + 88], rcx
    jmp .l
.ok:
    test r15, r15
    jz .z
    mov rax, [rsp + 80]
    mov [r15], rax
.z: xor eax, eax
.ret:
    add rsp, 120
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    pret
pendfunc fermi_dma_copy


include 'libfermi_vram_s2.inc'
include 'libfermi_vram_s3.inc'
