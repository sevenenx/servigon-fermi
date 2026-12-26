; =============================================================================
; fermi_bridge_dma.asm - Pure FASM2 Ring-0 40-Bit Host GTT Page Allocator Core
; =============================================================================
format ELF64
include 'kmod_offsets.inc'
include 'kmod_abi.inc'
include 'fermi_bridge_defs.inc'

extrn dma_map_page_attrs
extrn dma_unmap_page_attrs
extrn alloc_pages_noprof
extrn __free_pages
extrn __kvmalloc_node_noprof
extrn kvfree
extrn kfree
extrn mutex_lock
extrn mutex_unlock

section '.text' executable align 16

; void fermi_buf_release(struct kref *ref)
kfunc fermi_buf_release
    push rbx
    push r12
    push r13
    push r14
    mov rbx, rdi                ; buf (DBUF_REF == 0)
    mov r12, [rbx + DBUF_FDEV]
    mov r13d, [rbx + DBUF_NPAGES]
    xor r14d, r14d              ; i = 0
.loop:
    cmp r14d, r13d
    jae .update_stats
    mov rax, [rbx + DBUF_DMAS]
    test rax, rax
    jz .free_pg
    mov rsi, [rax + r14*8]      ; da
    test rsi, rsi
    jz .free_pg
    cmp rsi, K_DMA_ERR_VAL
    je .free_pg
    mov rdi, [r12 + FDEV_PDEV]
    add rdi, OFF_PCI_DEV_DEV
    mov edx, 4096
    mov ecx, K_DMA_BIDIR
    xor r8d, r8d
    call PLT.dma_unmap_page_attrs
.free_pg:
    mov rax, [rbx + DBUF_PAGES]
    test rax, rax
    jz .next
    mov rdi, [rax + r14*8]
    test rdi, rdi
    jz .next
    xor esi, esi
    call PLT.__free_pages
.next:
    inc r14d
    jmp .loop
.update_stats:
    lea rdi, [r12 + FDEV_GTT_LOCK]
    call PLT.mutex_lock
    mov rax, [rbx + DBUF_SIZE]
    cmp [r12 + FDEV_GTT_USED], rax
    jb .dec_bufs
    sub [r12 + FDEV_GTT_USED], rax
.dec_bufs:
    cmp dword [r12 + FDEV_ACT_BUFS], 0
    je .unlock
    dec dword [r12 + FDEV_ACT_BUFS]
.unlock:
    lea rdi, [r12 + FDEV_GTT_LOCK]
    call PLT.mutex_unlock
    mov rdi, [rbx + DBUF_DMAS]
    call PLT.kvfree
    mov rdi, [rbx + DBUF_PAGES]
    call PLT.kvfree
    mov rdi, rbx
    call PLT.kfree
    pop r14
    pop r13
    pop r12
    pop rbx
    kret
kendfunc fermi_buf_release

; void fermi_buf_put(struct fermi_dma_buf *buf)
kfunc fermi_buf_put
    lock dec dword [rdi + DBUF_REF]
    jz .do_rel
    kret
.do_rel:
    call fermi_buf_release
    kret
kendfunc fermi_buf_put

; struct fermi_dma_buf *fermi_get_buf(struct fermi_file_ctx *ctx, uint32_t h)
kfunc fermi_get_buf
    push rbx
    push r12
    test esi, esi
    jz .null
    cmp esi, FERMI_BRIDGE_MAX_BUFS
    ja .null
    mov rbx, rdi
    lea r12d, [rsi - 1]
    lea rdi, [rbx + FCTX_LOCK]
    call PLT.mutex_lock
    mov r12, [rbx + FCTX_BUFS + r12*8]
    test r12, r12
    jz .unlock
    lock inc dword [r12 + DBUF_REF]
.unlock:
    lea rdi, [rbx + FCTX_LOCK]
    call PLT.mutex_unlock
    mov rax, r12
    jmp .done
.null:
    xor eax, eax
.done:
    pop r12
    pop rbx
    kret
kendfunc fermi_get_buf

; int fermi_alloc_pages(struct fermi_dma_buf *buf)
kfunc fermi_alloc_pages
    push rbx
    push r12
    push r13
    push r14
    push r15
    mov rbx, rdi                ; buf
    mov rax, [rbx + DBUF_FDEV]
    mov r12, [rax + FDEV_PDEV]
    add r12, OFF_PCI_DEV_DEV    ; dev
    mov r13d, [rbx + DBUF_NPAGES]
    mov rdi, r13
    shl rdi, 3
    xor esi, esi                ; bucket = NULL (Linux 7.0 5-arg __kvmalloc_node_noprof)
    mov edx, 1                  ; align = 1
    mov ecx, K_GFP_KERNEL or K_GFP_ZERO
    mov r8d, K_NUMA_NO_NODE
    call PLT.__kvmalloc_node_noprof
    mov [rbx + DBUF_PAGES], rax
    test rax, rax
    jz .enomem
    mov rdi, r13
    shl rdi, 3
    xor esi, esi                ; bucket = NULL
    mov edx, 1                  ; align = 1
    mov ecx, K_GFP_KERNEL or K_GFP_ZERO
    mov r8d, K_NUMA_NO_NODE
    call PLT.__kvmalloc_node_noprof
    mov [rbx + DBUF_DMAS], rax
    test rax, rax
    jz .enomem
    xor r14d, r14d              ; i = 0
.pg_loop:
    cmp r14d, r13d
    jae .ok
    mov edi, K_GFP_KERNEL or K_GFP_ZERO
    xor esi, esi
    call PLT.alloc_pages_noprof
    test rax, rax
    jz .enomem
    mov r15, rax                ; pg
    mov rdi, r12                ; dev
    mov rsi, r15                ; pg
    xor edx, edx                ; offset = 0
    mov ecx, 4096               ; size
    mov r8d, K_DMA_BIDIR
    xor r9d, r9d                ; attrs = 0
    call PLT.dma_map_page_attrs
    cmp rax, K_DMA_ERR_VAL
    je .bad_map
    mov rcx, rax
    shr rcx, 40
    test rcx, rcx
    jnz .bad_40
    mov rcx, [rbx + DBUF_PAGES]
    mov [rcx + r14*8], r15
    mov rcx, [rbx + DBUF_DMAS]
    mov [rcx + r14*8], rax
    inc r14d
    jmp .pg_loop

include 'fermi_bridge_dma_p2.inc'
