; =============================================================================
; fermi_pramin.inc - Bare-Metal 100% VRAM-Only PRAMIN Window Engine (GF100/GF108)
; Uses NV_PBUS_BAR0_WINDOW (0x1700) + BAR0+0x700000 (1 MiB window) to read/write
; all 1024 MiB of on-card DDR3 VRAM without VT-d/IOMMU and zero host-RAM DMA!
; =============================================================================

; pramin_select_vram(rdi=hal_ctx, rsi=vram_addr) -> eax=bar0_offset (or -1)
; Sets BAR0_WINDOW to 64 KiB aligned VRAM page, TARGET=VRAM(0), returns offset.
pramin_select_vram:
    push rbx
    push r12
    mov rbx, rdi
    mov r12, rsi
    mov rdx, r12
    shr rdx, 16
    and edx, 0x00FFFFFF                      ; [25:24]=0 (VRAM), [23:0]=addr>>16
    mov esi, NV_PBUS_BAR0_WINDOW
    call hal_mmio_wr32
    test eax, eax
    jnz .err
    ; Read-back flush guarantees PCIe write ordering before PRAMIN access
    mov rdi, rbx
    mov esi, NV_PBUS_BAR0_WINDOW
    call hal_mmio_rd32
    mov eax, r12d
    and eax, 0xFFFF                          ; byte offset inside 64 KiB base
    add eax, NV_PRAMIN_BASE                  ; BAR0 offset = 0x700000 + off16
    pop r12
    pop rbx
    ret
.err:
    mov eax, -1
    pop r12
    pop rbx
    ret

; pramin_rd32(rdi=hal_ctx, rsi=vram_addr) -> eax
pramin_rd32:
    push rbx
    mov rbx, rdi
    call pramin_select_vram
    cmp eax, -1
    je .bad
    mov rdi, rbx
    mov esi, eax
    call hal_mmio_rd32
    pop rbx
    ret
.bad:
    mov eax, 0xFFFFFFFF
    pop rbx
    ret

; pramin_wr32(rdi=hal_ctx, rsi=vram_addr, edx=val) -> eax (0=ok)
pramin_wr32:
    push rbx
    push r12
    mov rbx, rdi
    mov r12d, edx
    call pramin_select_vram
    cmp eax, -1
    je .bad
    mov rdi, rbx
    mov esi, eax
    mov edx, r12d
    call hal_mmio_wr32
    pop r12
    pop rbx
    ret
.bad:
    mov eax, -1
    pop r12
    pop rbx
    ret

; pramin_wr64(rdi=hal_ctx, rsi=vram_addr, rdx=val64) -> eax
pramin_wr64:
    push rbx
    push r12
    push r13
    mov rbx, rdi
    mov r12, rsi
    mov r13, rdx
    call pramin_wr32
    mov rdi, rbx
    lea rsi, [r12 + 4]
    mov rdx, r13
    shr rdx, 32
    call pramin_wr32
    pop r13
    pop r12
    pop rbx
    ret

; pramin_copy_to_vram(rdi=hal_ctx, rsi=vram_dst, rdx=cpu_src, ecx=dwords) -> eax
pramin_copy_to_vram:
    push rbx
    push r12
    push r13
    push r14
    mov rbx, rdi
    mov r12, rsi
    mov r13, rdx
    mov r14d, ecx
.lp:
    test r14d, r14d
    jz .ok
    mov rdi, rbx
    mov rsi, r12
    mov edx, dword [r13]
    call pramin_wr32
    test eax, eax
    jnz .fail
    add r12, 4
    add r13, 4
    dec r14d
    jmp .lp
.ok:
    xor eax, eax
.fail:
    pop r14
    pop r13
    pop r12
    pop rbx
    ret

; pramin_zero_4k(rdi=hal_ctx, rsi=vram_4k_addr) -> eax (0=ok)
; Fast 4 KiB VRAM page zero using a single BAR0_WINDOW selection.
pramin_zero_4k:
    push rbx
    push r12
    push r13
    mov rbx, rdi
    call pramin_select_vram
    cmp eax, -1
    je .zbad
    mov r12d, eax
    mov r13d, 1024
.zlp:
    mov rdi, rbx
    mov esi, r12d
    xor edx, edx
    call hal_mmio_wr32
    add r12d, 4
    dec r13d
    jnz .zlp
    xor eax, eax
    jmp .zout
.zbad:
    mov eax, -1
.zout:
    pop r13
    pop r12
    pop rbx
    ret

; pramin_copy_from_vram(rdi=hal_ctx, rsi=vram_src, rdx=cpu_dst, ecx=dwords) -> eax
pramin_copy_from_vram:
    push rbx
    push r12
    push r13
    push r14
    mov rbx, rdi
    mov r12, rsi
    mov r13, rdx
    mov r14d, ecx
.lp:
    test r14d, r14d
    jz .ok
    mov rdi, rbx
    mov rsi, r12
    call pramin_rd32
    mov dword [r13], eax
    add r12, 4
    add r13, 4
    dec r14d
    jmp .lp
.ok:
    xor eax, eax
    pop r14
    pop r13
    pop r12
    pop rbx
    ret
