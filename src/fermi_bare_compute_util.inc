; =============================================================================
; fermi_bare_compute_util.inc - VRAM Mapping & Live Output Verification Helpers
; =============================================================================

; bc_map_vram_range(rdi=num_4k_pages) - zeroes channel tables & maps BC_VA_WORK..
bc_map_vram_range:
    push rbx
    push r12
    mov r12, rdi
    lea rbx, [bc_zero_pages]
.zlp:
    mov rsi, qword [rbx]
    test rsi, rsi
    jz .zdone
    lea rdi, [hal_ctx]
    call pramin_zero_4k
    add rbx, 8
    jmp .zlp
.zdone:
    mov rdi, BC_VRAM_SPT
    mov esi, GF100_PDE_PTSZ_16M
    call fermi_pde_encode_spt
    mov rdx, rax
    lea rdi, [hal_ctx]
    mov rsi, BC_VRAM_PD + 4*8
    call pramin_wr64
    xor rbx, rbx
.pg_lp:
    cmp rbx, r12
    jae .done
    mov rax, rbx
    shl rax, 12
    lea rdi, [BC_VRAM_WORK + rax]
    mov esi, GF100_TARGET_VRAM
    mov edx, GF100_PTE_PRESENT
    cmp rbx, 0x40
    jb .pte_user
    cmp rbx, 0xA0
    jae .pte_user
    or edx, GF100_PTE_SUPERVISOR
.pte_user:
    call fermi_pte_encode
    mov rdx, rax
    lea rdi, [hal_ctx]
    lea rsi, [BC_VRAM_SPT + rbx*8]
    call pramin_wr64
    inc rbx
    jmp .pg_lp
.done:
    pop r12
    pop rbx
    ret

; bc_poll_and_verify_live() -> eax (0=PASS, 15=timeout, 21=mismatch)
bc_poll_and_verify_live:
    mov ecx, 2000000
.wait_f:
    push rcx
    lea rdi, [hal_ctx]
    mov rsi, BC_VRAM_WORK + 0x5000
    call pramin_rd32
    pop rcx
    cmp eax, BC_FENCE_SEQ
    je .chk_out
    pause
    dec ecx
    jnz .wait_f
    mov eax, 15
    ret
.chk_out:
    xor ecx, ecx
.out_lp:
    push rcx
    lea rdi, [hal_ctx]
    lea rsi, [BC_VRAM_WORK + 0x4000 + rcx*4]
    call pramin_rd32
    pop rcx
    lea edx, [0x1337BE00 + ecx]
    cmp eax, edx
    jne .bad
    inc ecx
    cmp ecx, 32
    jb .out_lp
    xor eax, eax
    ret
.bad:
    mov eax, 21
    ret
