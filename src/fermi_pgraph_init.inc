; =============================================================================
; fermi_pgraph_init.inc - GF108 PGRAPH MMIO Primitives & Init-List Runner
; =============================================================================

BC_VA_PAGEPOOL = 0x20080000                  ; 32 KiB pagepool
BC_VA_BUNDLE   = 0x20090000                  ; 6 KiB bundle circular buffer
BC_VA_ATTRIB   = 0x200A0000                  ; 128 KiB attrib circular buffer

NV_PMC_UNK260          = 0x00000260
NV_PGRAPH_FIFO_CTL     = 0x00400500
NV_PGRAPH_STATUS       = 0x00400700
NV_PGRAPH_FECS_MTHD_D  = 0x00409500
NV_PGRAPH_FECS_MTHD_P  = 0x00409504
NV_PGRAPH_FECS_CTXSTAT = 0x00409800          ; bit31=ready/done (MIT FUC)
NV_PGRAPH_FECS_CTXSIZE = 0x00409804
NV_PGRAPH_FECS_CTXCLR  = 0x00409840          ; CC_SCRATCH_CLEAR(0)

; pgraph_wr_pairs(rdi=hal, rsi=pairs_tbl) - writes (reg32, val32) until reg=0
pgraph_wr_pairs:
    push rbx
    push r12
    mov rbx, rdi
    mov r12, rsi
.lp:
    mov esi, dword [r12]
    test esi, esi
    jz .done
    mov edx, dword [r12 + 4]
    mov rdi, rbx
    call hal_mmio_wr32
    add r12, 8
    jmp .lp
.done:
    pop r12
    pop rbx
    ret

; pgraph_mask32(rdi=hal, esi=reg, edx=clr_mask, ecx=set_bits)
pgraph_mask32:
    push rbx
    push r12
    push r13
    push r14
    mov rbx, rdi
    mov r12d, esi
    mov r13d, edx
    mov r14d, ecx
    call hal_mmio_rd32
    not r13d
    and eax, r13d
    or eax, r14d
    mov rdi, rbx
    mov esi, r12d
    mov edx, eax
    call hal_mmio_wr32
    pop r14
    pop r13
    pop r12
    pop rbx
    ret

; pgraph_wait_idle(rdi=hal, esi=live_poll)
pgraph_wait_idle:
    test esi, esi
    jz .ok
    push rbx
    mov rbx, rdi
    mov ecx, 200000
.lp:
    push rcx
    mov rdi, rbx
    mov esi, NV_PGRAPH_STATUS
    call hal_mmio_rd32
    pop rcx
    test eax, eax
    jz .done
    pause
    dec ecx
    jnz .lp
.done:
    pop rbx
.ok:
    ret

; pgraph_run_init_list(rdi=hal, rsi=list_ptr) -> rax=end_ptr
; Format: [u32 n], then n x (u32 addr, u16 cnt, u16 pitch, u32 data)
pgraph_run_init_list:
    push rbx
    push r12
    push r13
    push r14
    push r15
    mov rbx, rdi
    mov r12d, dword [rsi]
    lea r13, [rsi + 4]
.ent:
    test r12d, r12d
    jz .done
    mov r14d, dword [r13 + 0]                ; addr
    movzx r15d, word [r13 + 4]               ; cnt
.rep:
    test r15d, r15d
    jz .next
    mov rdi, rbx
    mov esi, r14d
    mov edx, dword [r13 + 8]                 ; data
    call hal_mmio_wr32
    movzx eax, word [r13 + 6]                ; pitch
    add r14d, eax
    dec r15d
    jmp .rep
.next:
    add r13, 12
    dec r12d
    jmp .ent
.done:
    mov rax, r13
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    ret
