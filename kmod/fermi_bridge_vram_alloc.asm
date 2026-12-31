; =============================================================================
; fermi_bridge_vram_alloc.asm - Pure FASM2 Ring-0 Per-FD 480 MiB VRAM Heap (v6.0)
; =============================================================================
format ELF64
include 'kmod_offsets.inc'
include 'kmod_abi.inc'
include 'fermi_bridge_defs.inc'

extrn mutex_lock
extrn mutex_unlock
extrn mutex_init_generic
extrn __kmalloc_noprof
extrn kfree
extrn pci_iomap_wc_range
extrn pci_iounmap
extrn dma_alloc_attrs
extrn dma_free_attrs
extrn fermi_mmu_tlb_flush_ch0
extrn fermi_vram_rd32
extrn fermi_fence_wait_seq
extrn fermi_pm_idle_start
extrn fermi_pm_idle_stop
extrn _copy_from_user
extrn _copy_to_user

section '.text' executable align 16

; int fermi_compute_claim_nl(rdi=fdev, rsi=ctx) -> eax (0=owned, -EBUSY=busy)
; Caller MUST hold FDEV_PFIFO_LOCK! Guarantees exclusive Ch0 CODE/CB0/VRAM ownership.
kfunc fermi_compute_claim_nl
    test rsi, rsi
    jz .einval
    mov rax, [rdi + FDEV_COMPUTE_OWNER]
    cmp rax, rsi
    je .ok
    test rax, rax
    jnz .ebusy
    mov [rdi + FDEV_COMPUTE_OWNER], rsi
.ok: xor eax, eax
    kret
.ebusy: mov eax, -EBUSY
    kret
.einval: mov eax, -EINVAL
    kret
kendfunc fermi_compute_claim_nl

; static u64 vram_find_free_va_nl(rbx=fdev, r13=size, r14=align) -> rax=va or 0
klfunc vram_find_free_va_nl
    push r12
    push r15
    mov r12, [rbx + FDEV_VRAM_SLOTS]
    test r12, r12
    jz .fail
    mov r8, FERMI_VRAM_HEAP_VA
    mov r9, FERMI_VRAM_LIN_END  ; 0x44000000 (240M BAR1 + 192M Upper mapped linear DDR3)
.restart:
    lea rax, [r14 - 1]
    add r8, rax
    not rax
    and r8, rax
    lea r10, [r8 + r13]
    cmp r10, r8
    jb .fail
    cmp r10, r9
    ja .fail
    cmp r8, FERMI_VRAM_GAP_END  ; skip unmapped 16 MiB hole [0x37000000..0x38000000)!
    jae .gap_ok
    cmp r10, FERMI_VRAM_GAP_START
    jbe .gap_ok
    mov r8, FERMI_VRAM_GAP_END
    jmp .restart
.gap_ok:
    xor ecx, ecx
.scan:
    cmp ecx, FERMI_VRAM_SLOTS_MAX
    jae .ok
    imul r15, rcx, SZ_VRAM_SLOT
    cmp qword [r12 + r15 + VSLOT_OWNER], 0
    je .nxt
    mov rax, [r12 + r15 + VSLOT_VA]
    mov rdx, [r12 + r15 + VSLOT_SIZE]
    add rdx, rax
    cmp rax, r10
    jae .nxt
    cmp r8, rdx
    jae .nxt
    mov r8, rdx
    jmp .restart
.nxt:
    inc ecx
    jmp .scan
.ok:
    cmp r8, FERMI_VRAM_HEAP_VA  ; invariant: allocator never returns below heap base (0x28000000)
    jb .fail
    mov rax, r8
    jmp .ret
.fail:
    xor eax, eax
.ret:
    pop r15
    pop r12
    kret
kendfunc vram_find_free_va_nl

; int fermi_vram_alloc_exec(rdi=kreq, rdx=ctx)
kfunc fermi_vram_alloc_exec
    push rbx
    push r12
    push r13
    push r14
    push r15
    mov r12, rdi
    mov r15, rdx
    mov rbx, [r15 + FCTX_FDEV]
    test rbx, rbx
    jz .enodev
    mov r13, [r12 + UVALLOC_SIZE]
    test r13, r13
    jz .einval
    cmp r13, FERMI_VRAM_HEAP_SIZE
    ja .enomem
    add r13, 4095
    and r13, -4096
    mov r14, [r12 + UVALLOC_ALIGN]
    cmp r14, 4096
    jae .chk_pow2
    mov r14d, 4096
.chk_pow2:
    lea rax, [r14 - 1]
    test r14, rax
    jnz .einval
    cmp r14, 0x00100000
    ja .einval
    lea rdi, [rbx + FDEV_PFIFO_LOCK]
    call PLT.mutex_lock
    mov rdi, rbx
    mov rsi, r15
    call fermi_compute_claim_nl
    test eax, eax
    js .unlk_err
    mov rcx, [rbx + FDEV_VRAM_SLOTS]
    test rcx, rcx
    jz .unlk_enodev
    xor edx, edx
.find_slot:
    cmp edx, FERMI_VRAM_SLOTS_MAX
    jae .unlk_enomem
    imul rax, rdx, SZ_VRAM_SLOT
    cmp qword [rcx + rax + VSLOT_OWNER], 0
    je .got_slot
    inc edx
    jmp .find_slot
.got_slot:
    push rdx
    call vram_find_free_va_nl
    pop rdx
    test rax, rax
    jz .unlk_enomem
    mov rcx, [rbx + FDEV_VRAM_SLOTS]
    imul rdx, rdx, SZ_VRAM_SLOT
    mov [rcx + rdx + VSLOT_VA], rax
    mov [rcx + rdx + VSLOT_SIZE], r13
    mov [rcx + rdx + VSLOT_OWNER], r15
    add [rbx + FDEV_VRAM_USED], r13
    mov [r12 + UVALLOC_SIZE], r13
    mov [r12 + UVALLOC_GPU_VA], rax
    lea rdi, [rbx + FDEV_PFIFO_LOCK]
    call PLT.mutex_unlock
    xor eax, eax
    jmp .ret
.unlk_err:
    mov r13d, eax
    lea rdi, [rbx + FDEV_PFIFO_LOCK]
    call PLT.mutex_unlock
    mov eax, r13d
    jmp .ret
.unlk_enodev:
    mov eax, -ENODEV
    jmp .unlk_err
.enodev: mov eax, -ENODEV
    jmp .ret
.unlk_enomem:
    mov eax, -ENOMEM
    jmp .unlk_err
.enomem: mov eax, -ENOMEM
    jmp .ret
.einval: mov eax, -EINVAL
.ret:
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    kret
kendfunc fermi_vram_alloc_exec

include 'fermi_bridge_vram_alloc_p2.inc'
include 'fermi_bridge_vram_alloc_p3.inc'
kmod_noexec_stack