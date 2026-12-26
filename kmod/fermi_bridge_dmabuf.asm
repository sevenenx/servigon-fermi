; =============================================================================
; fermi_bridge_dmabuf.asm - Pure FASM2 Ring-0 Linux dma-buf Exporter (DMA_BUF)
; =============================================================================
format ELF64
include 'kmod_offsets.inc'
include 'kmod_abi.inc'
include 'fermi_bridge_defs.inc'

extrn __this_module
extrn fermi_get_buf
extrn fermi_buf_put
extrn fermi_map_buf_pages
extrn __kmalloc_noprof
extrn kfree
extrn sg_alloc_table_from_pages_segment
extrn sg_free_table
extrn dma_map_sgtable
extrn dma_unmap_sg_attrs
extrn dma_buf_export
extrn dma_buf_fd
extrn dma_buf_put
extrn _copy_from_user
extrn _copy_to_user

section '.rodata' align 8
klobj str_exp_name
    db 'fermi_bridge_dmabuf', 0
kendobj str_exp_name

align 8
klobj fermi_db_ops
    sfield fermi_db_ops, OFF_DBOPS_MAP,   dq fermi_db_map
    sfield fermi_db_ops, OFF_DBOPS_UNMAP, dq fermi_db_unmap
    sfield fermi_db_ops, OFF_DBOPS_REL,   dq fermi_db_release
    sfield fermi_db_ops, OFF_DBOPS_BEGIN, dq fermi_db_sync
    sfield fermi_db_ops, OFF_DBOPS_END,   dq fermi_db_sync
    sfield fermi_db_ops, OFF_DBOPS_MMAP,  dq fermi_db_mmap
    send   fermi_db_ops, SZ_DMABUF_OPS
kendobj fermi_db_ops

section '.text' executable align 16

; static struct sg_table *fermi_db_map(att, dir)
klfunc fermi_db_map
    push rbx
    push r12
    push r13
    push r14
    mov rbx, rdi                ; att
    mov r12d, esi               ; dir
    mov rax, [rbx + OFF_ATT_DMABUF]
    mov r13, [rax + OFF_DMABUF_PRIV] ; buf
    mov edi, SZ_SG_TABLE
    mov esi, K_GFP_KERNEL or K_GFP_ZERO
    call PLT.__kmalloc_noprof
    test rax, rax
    jz .enomem
    mov r14, rax                ; sgt
    sub rsp, 16                 ; 7th arg = GFP_KERNEL (aligned!)
    mov qword [rsp], K_GFP_KERNEL
    mov rdi, r14
    mov rsi, [r13 + DBUF_PAGES]
    mov edx, [r13 + DBUF_NPAGES]
    xor ecx, ecx
    mov r8, [r13 + DBUF_SIZE]
    mov r9d, 0xFFFFFFFF
    call PLT.sg_alloc_table_from_pages_segment
    add rsp, 16
    test eax, eax
    jnz .err_kfree
    mov rdi, [rbx + OFF_ATT_DEV]
    mov rsi, r14
    mov edx, r12d
    xor ecx, ecx
    call PLT.dma_map_sgtable
    test eax, eax
    jnz .err_sg
    mov rax, r14
    jmp .ret
.err_sg:
    movsxd rbx, eax
    mov rdi, r14
    call PLT.sg_free_table
    mov rdi, r14
    call PLT.kfree
    mov rax, rbx
    jmp .ret
.err_kfree:
    movsxd rbx, eax
    mov rdi, r14
    call PLT.kfree
    mov rax, rbx
    jmp .ret
.enomem:
    mov rax, -ENOMEM
.ret:
    pop r14
    pop r13
    pop r12
    pop rbx
    kret
kendfunc fermi_db_map

; static void fermi_db_unmap(att, sgt, dir)
klfunc fermi_db_unmap
    push rbx
    mov rbx, rsi                ; sgt
    mov rdi, [rdi + OFF_ATT_DEV]
    mov rsi, [rbx + OFF_SGT_SGL]
    mov ecx, edx                ; dir
    mov edx, [rbx + OFF_SGT_ORIGNENTS]
    xor r8d, r8d
    call PLT.dma_unmap_sg_attrs
    mov rdi, rbx
    call PLT.sg_free_table
    mov rdi, rbx
    call PLT.kfree
    pop rbx
    kret
kendfunc fermi_db_unmap

klfunc fermi_db_mmap
    mov rdi, [rdi + OFF_DMABUF_PRIV]
    mov rdx, [rsi + OFF_VMA_PGOFF]
    mov rax, rdx
    shr rax, 32
    test rax, rax
    jnz .bad_pgoff
    call PLT.fermi_map_buf_pages
    kret
.bad_pgoff:
    mov eax, -EINVAL
    kret
kendfunc fermi_db_mmap

klfunc fermi_db_sync
    xor eax, eax
    kret
kendfunc fermi_db_sync

klfunc fermi_db_release
    mov rdi, [rdi + OFF_DMABUF_PRIV]
    test rdi, rdi
    jz .done
    call PLT.fermi_buf_put
.done:
    kret
kendfunc fermi_db_release

; long fermi_dmabuf_ioctl_export(ctx, arg)

include 'fermi_bridge_dmabuf_p2.inc'
