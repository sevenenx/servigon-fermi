; =============================================================================
; selftest_mmu.inc - Map & Walk 3 GF100 40-bit Pages (2x VRAM, 1x SYSMEM_SNOOP)
; =============================================================================

; selftest_setup_mmu() -> eax = walk_ok_mask (7 on full pass, <0 on error)
selftest_setup_mmu:
    push rbx
    ; Map VA_CODE -> PHYS_CODE (VRAM)
    mov rdi, [pd_cpu]
    mov rsi, [spt_cpu]
    mov rdx, [spt_phys]
    mov rcx, VA_CODE
    mov r8, PHYS_CODE
    mov r9d, (GF100_TARGET_VRAM shl 8) or GF100_PTE_PRESENT
    call fermi_mmu_map_4k
    test eax, eax
    jnz .err_map

    ; Map VA_CB0 -> PHYS_CB0 (VRAM)
    mov rdi, [pd_cpu]
    mov rsi, [spt_cpu]
    mov rdx, [spt_phys]
    mov rcx, VA_CB0
    mov r8, PHYS_CB0
    mov r9d, (GF100_TARGET_VRAM shl 8) or GF100_PTE_PRESENT
    call fermi_mmu_map_4k
    test eax, eax
    jnz .err_map

    ; Map VA_FENCE -> PHYS_FENCE (40-bit coherent SYSMEM_SNOOP)
    mov rdi, [pd_cpu]
    mov rsi, [spt_cpu]
    mov rdx, [spt_phys]
    mov rcx, VA_FENCE
    mov r8, PHYS_FENCE
    mov r9d, (GF100_TARGET_SYS_SNOOP shl 8) or GF100_PTE_PRESENT
    call fermi_mmu_map_4k
    test eax, eax
    jnz .err_map

    ; Walk all 3 pages with non-zero offsets and verify exact phys + target
    xor ebx, ebx
    mov rdi, [pd_cpu]
    mov rsi, [spt_cpu]
    mov rdx, [spt_phys]
    mov rcx, VA_CODE + 0x123
    call fermi_mmu_walk_4k
    cmp rax, PHYS_CODE + 0x123
    jne .err_walk
    cmp edx, GF100_TARGET_VRAM
    jne .err_walk
    or ebx, 1

    mov rdi, [pd_cpu]
    mov rsi, [spt_cpu]
    mov rdx, [spt_phys]
    mov rcx, VA_CB0 + 0x456
    call fermi_mmu_walk_4k
    cmp rax, PHYS_CB0 + 0x456
    jne .err_walk
    cmp edx, GF100_TARGET_VRAM
    jne .err_walk
    or ebx, 2

    mov rdi, [pd_cpu]
    mov rsi, [spt_cpu]
    mov rdx, [spt_phys]
    mov rcx, VA_FENCE + 0xF00
    call fermi_mmu_walk_4k
    mov r8, PHYS_FENCE + 0xF00
    cmp rax, r8
    jne .err_walk
    cmp edx, GF100_TARGET_SYS_SNOOP
    jne .err_walk
    or ebx, 4
    mov eax, ebx
    pop rbx
    ret
.err_map:
    mov eax, -12
    pop rbx
    ret
.err_walk:
    mov eax, -13
    pop rbx
    ret
