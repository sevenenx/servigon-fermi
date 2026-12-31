; =============================================================================
; fermi_bridge_mmap.asm - Pure FASM2 Ring-0 Device mmap (BAR0 / BAR1 WC / DMA)
; ZERO BAR3! Strictly only BAR0 (UC-) and BAR1 (WC) allowed.
; =============================================================================
format ELF64
include 'kmod_offsets.inc'
include 'kmod_abi.inc'
include 'fermi_bridge_defs.inc'

extrn fermi_get_buf
extrn fermi_buf_put
extrn __vma_start_write
extrn vm_insert_page
extrn pgprot_writecombine
extrn cachemode2protval
extrn cc_mkdec
extrn remap_pfn_range
extrn capable

section '.text' executable align 16

; int fermi_map_buf_pages(struct fermi_dma_buf *buf, struct vm_area_struct *vma, u32 pgoff)
kfunc fermi_map_buf_pages
    push rbx
    push r12
    push r13
    push r14
    push r15
    mov rbx, rdi                ; buf
    mov r12, rsi                ; vma
    mov r13d, edx               ; pgoff
    mov rax, [r12 + OFF_VMA_END]
    sub rax, [r12 + OFF_VMA_START]
    test rax, rax
    jz .einval
    test eax, 4095
    jnz .einval
    shr rax, 12
    mov r14d, eax               ; n
    mov ecx, [rbx + DBUF_NPAGES]
    cmp r13d, ecx
    jae .einval
    sub ecx, r13d
    cmp r14d, ecx
    ja .einval
    mov rdi, r12
    mov esi, 2
    call PLT.__vma_start_write
    mov rax, K_VM_DONTCOPY or K_VM_DONTEXPAND or K_VM_DONTDUMP
    or [r12 + OFF_VMA_FLAGS], rax
    xor r15d, r15d              ; i = 0
.loop:
    cmp r15d, r14d
    jae .ok
    mov rdi, r12
    mov rsi, r15
    shl rsi, 12
    add rsi, [r12 + OFF_VMA_START]
    mov rax, [rbx + DBUF_PAGES]
    lea ecx, [r13 + r15]
    mov rdx, [rax + rcx*8]
    call PLT.vm_insert_page
    test eax, eax
    jnz .ret
    inc r15d
    jmp .loop
.ok:
    xor eax, eax
    jmp .ret
.einval:
    mov eax, -EINVAL
.ret:
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    kret
kendfunc fermi_map_buf_pages

; int fermi_dma_mmap(struct fermi_file_ctx *ctx, struct vm_area_struct *vma)
kfunc fermi_dma_mmap
    push rbx
    push r12
    push r13
    push r14
    push r15
    mov rbx, rdi                ; ctx
    mov r12, rsi                ; vma
    mov r13, [r12 + OFF_VMA_PGOFF]
    shl r13, 12                 ; off
    mov r14, [r12 + OFF_VMA_END]
    sub r14, [r12 + OFF_VMA_START] ; len
    mov rax, FERMI_BRIDGE_MMAP_BAR0
    cmp r13, rax
    je .map_bar0
    mov rax, FERMI_BRIDGE_MMAP_BAR1
    cmp r13, rax
    je .map_bar1
    mov rax, (1 shl FERMI_BRIDGE_MMAP_SHIFT) - 1
    test r13, rax
    jnz .einval
    mov rsi, r13
    shr rsi, FERMI_BRIDGE_MMAP_SHIFT
    mov rdi, rbx
    call PLT.fermi_get_buf
    test rax, rax
    jz .enoent
    mov r15, rax
    mov rdi, r15
    mov rsi, r12
    xor edx, edx
    call fermi_map_buf_pages
    mov ebx, eax
    mov rdi, r15
    call PLT.fermi_buf_put
    mov eax, ebx
    jmp .ret
.map_bar0:
    xor r15d, r15d              ; bar = 0
    jmp .do_bar
.map_bar1:
    mov r15d, 1                 ; bar = 1 (NEVER BAR3!)
.do_bar:
    mov edi, 21                 ; CAP_SYS_ADMIN required for raw BAR0/BAR1 mmap under Ring-0!
    call PLT.capable
    test al, al
    jz .eperm
    mov rax, [rbx + FCTX_FDEV]
    mov rax, [rax + FDEV_PDEV]
    imul rcx, r15, SZ_RESOURCE
    lea rcx, [rax + rcx + OFF_PCI_RES0]
    mov r13, [rcx + OFF_RES_START] ; phys
    mov rax, [rcx + OFF_RES_END]
    test rax, rax
    jz .einval
    sub rax, r13
    inc rax                     ; blen = end - start + 1
    test r14, r14
    jz .einval
    cmp r14, rax
    ja .einval
    test r15d, r15d
    jnz .prot_wc
    mov edi, K_CACHEMODE_UCM
    call PLT.cachemode2protval
    or [r12 + OFF_VMA_PROT], rax
    mov rdi, [r12 + OFF_VMA_PROT]
    jmp .do_remap
.prot_wc:
    mov rdi, [r12 + OFF_VMA_PROT]
    call PLT.pgprot_writecombine
    mov [r12 + OFF_VMA_PROT], rax
    mov rdi, rax
.do_remap:
    call PLT.cc_mkdec
    mov r8, rax
    mov rdi, r12
    mov rsi, [r12 + OFF_VMA_START]
    mov rdx, r13
    shr rdx, 12
    mov rcx, r14
    call PLT.remap_pfn_range
    jmp .ret
.eperm:
    mov eax, -EPERM
    jmp .ret
.enoent:
    mov eax, -ENOENT
    jmp .ret
.einval:
    mov eax, -EINVAL
.ret:
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    kret
kendfunc fermi_dma_mmap

kmod_noexec_stack
