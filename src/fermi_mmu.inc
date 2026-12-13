; =============================================================================
; fermi_mmu.inc - 40-bit 2-level GF100/GF108 GPU-MMU Page Table Builder
;   VA [39:27] -> PDE index (13 bits, 8192 entries, 128 MiB/PDE)
;   VA [26:12] -> SPT index (15 bits FULL, 12 bits for PT_SIZE_16M = 4096*4K)
;   VA [11:0]  -> 4 KiB page offset
; =============================================================================

; fermi_pde_encode_spt(rdi=spt_phys, esi=pt_size_bits) -> rax (64-bit GF100_PDE)
; Encodes Small Page Table (4 KiB) PDE: bit32=SPT_PRESENT, [63:36]=phys>>12
fermi_pde_encode_spt:
    mov rax, rdi
    shr rax, 12
    and rax, 0x0FFFFFFF
    shl rax, 36
    mov rcx, GF100_PDE_SPT_PRESENT
    or rax, rcx
    and esi, 0xC                             ; PT_SIZE bits [3:2]
    mov ecx, esi
    or rax, rcx
    ret

; fermi_pde_encode_lpt(rdi=lpt_phys) -> rax (64-bit GF100_PDE for 128K pages)
fermi_pde_encode_lpt:
    mov rax, rdi
    shr rax, 12
    and rax, 0x0FFFFFFF
    shl rax, 4
    or rax, GF100_PDE_LPT_PRESENT
    ret

; fermi_pte_encode(rdi=phys_40b, esi=target, edx=pte_flags) -> rax (GF100_PTE)
; target: 0=VRAM, 2=SYSRAM_SNOOP, 3=SYSRAM_NOSNOOP
; pte_flags: GF100_PTE_PRESENT | READ_ONLY | SUPERVISOR | ENCRYPTED
fermi_pte_encode:
    mov rax, rdi
    shr rax, 12
    and rax, 0x0FFFFFFF                      ; 28-bit PFN = 40-bit phys addr
    shl rax, 4                               ; bits [31:4]
    and edx, 0xF
    or rax, rdx                              ; bits [3:0]
    or rax, GF100_PTE_PRESENT
    and esi, 3
    mov rcx, rsi
    shl rcx, 33                              ; bits [34:33] TARGET
    or rax, rcx
    ret

; fermi_mmu_map_4k(rdi=pd_cpu, rsi=spt_cpu, rdx=spt_phys,
;                  rcx=va, r8=phys, r9d=(target<<8)|flags) -> eax (0=ok,-1=err)
; Maps a single 4 KiB page using PT_SIZE_16M (first 16 MiB of the 128M PDE).
fermi_mmu_map_4k:
    push rbx
    push r12
    push r13
    push r14
    mov r12, rdi                             ; pd_cpu
    mov r13, rsi                             ; spt_cpu
    mov r14, rcx                             ; va
    mov rbx, rcx
    shr rbx, 12
    and rbx, 0x7FFF                          ; SPT index inside 128 MiB PDE
    cmp rbx, 4096
    jae .err_range                           ; outside 16 MiB SPT window
    ; Install / refresh PDE entry for VA[39:27]
    push r8
    push r9
    mov rdi, rdx                             ; spt_phys
    mov esi, GF100_PDE_PTSZ_16M
    call fermi_pde_encode_spt
    mov rcx, r14
    shr rcx, 27
    and rcx, 0x1FFF
    mov qword [r12 + rcx*8], rax
    pop r9
    pop r8
    ; Encode and install 4 KiB PTE
    mov rdi, r8                              ; phys
    mov esi, r9d
    shr esi, 8                               ; target
    mov edx, r9d
    and edx, 0xFF                            ; flags
    call fermi_pte_encode
    mov qword [r13 + rbx*8], rax
    xor eax, eax
    jmp .done
.err_range:
    mov eax, -1
.done:
    pop r14
    pop r13
    pop r12
    pop rbx
    ret

; fermi_mmu_walk_4k(rdi=pd_cpu, rsi=spt_cpu, rdx=spt_phys, rcx=va)
;   -> rax = resolved 40-bit phys addr (or -1 if unmapped), edx = target
fermi_mmu_walk_4k:
    mov r8, rcx
    shr r8, 27
    and r8, 0x1FFF
    mov rax, qword [rdi + r8*8]              ; load PDE
    mov r9, GF100_PDE_SPT_PRESENT
    test rax, r9
    jz .unmapped
    shr rax, 36                              ; extract SPT PFN
    shl rax, 12                              ; SPT phys addr
    cmp rax, rdx
    jne .unmapped
    mov r8, rcx
    shr r8, 12
    and r8, 0x7FFF
    cmp r8, 4096
    jae .unmapped
    mov r10, qword [rsi + r8*8]              ; load PTE
    test r10, GF100_PTE_PRESENT
    jz .unmapped
    mov rdx, r10
    shr rdx, 33
    and edx, 3                               ; TARGET [34:33]
    mov rax, r10
    shr rax, 4
    and rax, 0x0FFFFFFF
    shl rax, 12                              ; 40-bit page base
    and rcx, 0xFFF
    or rax, rcx                              ; + page offset
    ret
.unmapped:
    mov rax, -1
    xor edx, edx
    ret
