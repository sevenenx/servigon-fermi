; =============================================================================
; fermi_bridge_dma_ioc.asm - Pure FASM2 Ring-0 DMA Alloc / Pages / Free IOCTLs
; =============================================================================
format ELF64
include 'kmod_offsets.inc'
include 'kmod_abi.inc'
include 'fermi_bridge_defs.inc'

extrn fermi_buf_put
extrn fermi_get_buf
extrn fermi_alloc_pages
extrn _copy_from_user
extrn _copy_to_user
extrn __kmalloc_noprof
extrn mutex_lock
extrn mutex_unlock

section '.text' executable align 16

; long fermi_dma_ioctl_alloc(struct fermi_file_ctx *ctx, unsigned long arg)
kfunc fermi_dma_ioctl_alloc
    push rbx
    push r12
    push r13
    push r14
    push r15
    sub rsp, 56                 ; [rsp]=req(40B), [rsp+40]=slot(4B), [rsp+48]=sz(8B)
    mov rbx, rdi                ; ctx
    mov r12, rsi                ; arg
    mov r13, [rbx + FCTX_FDEV]  ; fdev
    mov rdi, rsp
    mov rsi, r12
    mov edx, SZ_UAPI_ALLOC
    call PLT._copy_from_user
    test rax, rax
    jnz .efault
    mov rax, [rsp + UALLOC_SIZE]
    test rax, rax
    jz .einval
    cmp rax, FERMI_BRIDGE_MAX_ALLOC
    ja .einval
    cmp dword [rsp + UALLOC_FLAGS], 0
    jne .einval
    add rax, 4095
    and rax, -4096              ; sz = PAGE_ALIGN(req.size)
    mov r14, rax
    lea rdi, [r13 + FDEV_GTT_LOCK]
    call PLT.mutex_lock
    mov rax, [r13 + FDEV_GTT_USED]
    add rax, r14
    cmp rax, FERMI_BRIDGE_MAX_GTT
    ja .gtt_full
    mov [r13 + FDEV_GTT_USED], rax
    inc dword [r13 + FDEV_ACT_BUFS]
    lea rdi, [r13 + FDEV_GTT_LOCK]
    call PLT.mutex_unlock
    mov edi, SZ_DMA_BUF
    mov esi, K_GFP_KERNEL or K_GFP_ZERO
    call PLT.__kmalloc_noprof
    test rax, rax
    jz .alloc_fail
    mov r15, rax                ; buf
    mov dword [r15 + DBUF_REF], 1
    mov [r15 + DBUF_FDEV], r13
    mov [r15 + DBUF_SIZE], r14
    mov rax, r14
    shr rax, 12
    mov [r15 + DBUF_NPAGES], eax
    mov rdi, r15
    call PLT.fermi_alloc_pages
    test eax, eax
    jnz .err_put
    lea rdi, [rbx + FCTX_LOCK]
    call PLT.mutex_lock
    xor ecx, ecx
.find_slot:
    cmp qword [rbx + FCTX_BUFS + rcx*8], 0
    je .got_slot
    inc ecx
    cmp ecx, FERMI_BRIDGE_MAX_BUFS
    jb .find_slot
    lea rdi, [rbx + FCTX_LOCK]
    call PLT.mutex_unlock
    mov eax, -ENOSPC
    jmp .err_put
.got_slot:
    mov [rsp + 40], ecx         ; slot
    lea eax, [rcx + 1]
    mov [r15 + DBUF_HANDLE], eax
    mov [rbx + FCTX_BUFS + rcx*8], r15
    lea rdi, [rbx + FCTX_LOCK]
    call PLT.mutex_unlock
    mov [rsp + UALLOC_SIZE], r14
    mov eax, [r15 + DBUF_HANDLE]
    mov [rsp + UALLOC_HANDLE], eax
    mov ecx, [r15 + DBUF_NPAGES]
    mov [rsp + UALLOC_NPAGES], ecx
    shl rax, FERMI_BRIDGE_MMAP_SHIFT
    mov [rsp + UALLOC_MMAP_OFF], rax
    mov rax, [r15 + DBUF_DMAS]
    mov rax, [rax]
    mov [rsp + UALLOC_FIRST_DMA], rax
    mov rdi, r12
    mov rsi, rsp
    mov edx, SZ_UAPI_ALLOC
    call PLT._copy_to_user
    test rax, rax
    jz .ok
    lea rdi, [rbx + FCTX_LOCK]
    call PLT.mutex_lock
    mov ecx, [rsp + 40]
    mov qword [rbx + FCTX_BUFS + rcx*8], 0
    lea rdi, [rbx + FCTX_LOCK]
    call PLT.mutex_unlock
    mov eax, -EFAULT
.err_put:
    movsxd r14, eax
    mov rdi, r15
    call PLT.fermi_buf_put
    mov rax, r14
    jmp .ret
.gtt_full:
    lea rdi, [r13 + FDEV_GTT_LOCK]
    call PLT.mutex_unlock
    mov rax, -ENOMEM
    jmp .ret
.alloc_fail:
    lea rdi, [r13 + FDEV_GTT_LOCK]
    call PLT.mutex_lock
    sub [r13 + FDEV_GTT_USED], r14
    dec dword [r13 + FDEV_ACT_BUFS]
    lea rdi, [r13 + FDEV_GTT_LOCK]
    call PLT.mutex_unlock
    mov rax, -ENOMEM
    jmp .ret
.einval:
    mov rax, -EINVAL
    jmp .ret
.efault:
    mov rax, -EFAULT
    jmp .ret
.ok:
    xor eax, eax
.ret:
    add rsp, 56
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    kret
kendfunc fermi_dma_ioctl_alloc

; long fermi_dma_ioctl_pages(struct fermi_file_ctx *ctx, unsigned long arg)

include 'fermi_bridge_dma_ioc_p2.inc'
