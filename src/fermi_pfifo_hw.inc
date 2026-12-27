; =============================================================================
; fermi_pfifo_hw.inc - GF100/GF108 PFIFO BAR0 Init & Hardwired HOST Semaphore
; Authoritative source: Linux nvkm/engine/fifo/gf100.c & envytools nv_object.xml
; =============================================================================

NV_PFIFO_PBDMA_PMC_EN  = 0x00000204
NV_PFIFO_INTR          = 0x00002100
NV_PFIFO_INTR_EN       = 0x00002140
NV_PFIFO_EN            = 0x00002200
NV_PFIFO_PBDMA_EN      = 0x00002204
NV_PFIFO_ENG_PBDMA0    = 0x00002208
NV_PFIFO_BAR1_BASE     = 0x00002254
NV_PFIFO_RUNL_BASE     = 0x00002270
NV_PFIFO_RUNL_SUBMIT   = 0x00002274
NV_PFIFO_RUNL_STATUS   = 0x0000227C
NV_PFIFO_ENG_INTR_EN   = 0x00002628
NV_PFIFO_PREEMPT       = 0x00002634
NV_PFIFO_RUNL_INTR     = 0x00002A00
NV_PFIFO_PBDMA_MAP_EN  = 0x00002A04
NV_PFIFO_CH_BASE       = 0x00003000          ; + ch*8 = bind, +4 = ctrl/start
NV_PBDMA0_INTR         = 0x00040108
NV_PBDMA0_INTR_EN      = 0x0004010C
NV_PBDMA0_HALT_MASK    = 0x0004013C

; GF100 Hardwired HOST SEMAPHORE Methods (zero firmware needed!)
NV_HOST_SEM_ADDR_HIGH  = 0x0010
NV_HOST_SEM_ADDR_LOW   = 0x0014
NV_HOST_SEM_SEQUENCE   = 0x0018
NV_HOST_SEM_TRIGGER    = 0x001C
NV_HOST_SEM_REL_SHORT  = 0x01000002          ; ACTION=RELEASE(2) | SHORT(bit24)

; pfifo_reset_hw(rdi=hal_ctx) - stops ch0 & pulses PGRAPH+PFIFO (0x1100) cleanly!
pfifo_reset_hw:
    push rbx
    mov rbx, rdi
    mov esi, NV_PFIFO_CH_BASE + 4
    xor edx, edx
    call hal_mmio_wr32
    mov rdi, rbx
    mov esi, NV_PFIFO_PREEMPT
    xor edx, edx
    call hal_mmio_wr32
    mov rdi, rbx
    mov esi, NV_PFIFO_CH_BASE
    xor edx, edx
    call hal_mmio_wr32
    mov rdi, rbx
    mov esi, NV_PMC_ENABLE
    call hal_mmio_rd32
    push rax
    mov edx, eax
    and edx, not 0x1100                      ; reset BOTH PGRAPH(12) + PFIFO(8) before PT zero!
    mov rdi, rbx
    mov esi, NV_PMC_ENABLE
    call hal_mmio_wr32
    mov ecx, 50000
.d1:
    pause
    dec ecx
    jnz .d1
    pop rdx
    or edx, 0x1100
    mov rdi, rbx
    mov esi, NV_PMC_ENABLE
    call hal_mmio_wr32
    mov ecx, 50000
.d2:
    pause
    dec ecx
    jnz .d2
    mov rdi, rbx
    mov esi, NV_PFIFO_INTR
    mov edx, 0xFFFFFFFF                      ; clear any latched PFIFO/MMU fault bits
    call hal_mmio_wr32
    pop rbx
    ret

; pfifo_init_hw(rdi=hal_ctx, rsi=userd_bar1_addr) -> eax (0=ok)
pfifo_init_hw:
    push rbx
    push r12
    push r13
    mov rbx, rdi
    mov r12, rsi
    ; Stop & unbind ch0 cleanly before re-init
    mov esi, NV_PFIFO_CH_BASE + 4
    xor edx, edx
    call hal_mmio_wr32
    mov rdi, rbx
    mov esi, NV_PFIFO_CH_BASE
    xor edx, edx
    call hal_mmio_wr32
    ; Probe valid PBDMA mask via 0x000204 (GF108 has 1 PBDMA; GF100 has 3)
    mov rdi, rbx
    mov esi, NV_PFIFO_PBDMA_PMC_EN
    mov edx, 0x00000007
    call hal_mmio_wr32
    mov rdi, rbx
    mov esi, NV_PFIFO_PBDMA_PMC_EN
    call hal_mmio_rd32
    mov r13d, eax
    mov rdi, rbx
    mov esi, NV_PFIFO_PBDMA_EN
    mov edx, r13d
    call hal_mmio_wr32
    and r13d, 7
    cmp r13d, 7
    jne .skip_eng_map
    mov rdi, rbx
    mov esi, NV_PFIFO_ENG_PBDMA0
    mov edx, 0xFFFFFFFE
    call hal_mmio_wr32
.skip_eng_map:
    mov rdi, rbx
    mov esi, NV_PFIFO_PBDMA_MAP_EN
    mov edx, 0xBFFFFFFF
    call hal_mmio_wr32
    mov rdi, rbx
    mov esi, NV_PFIFO_EN
    mov edx, 0x00000001
    call hal_mmio_wr32
    mov rax, r12
    shr rax, 12
    or eax, 0x10000000
    mov rdi, rbx
    mov esi, NV_PFIFO_BAR1_BASE
    mov edx, eax
    call hal_mmio_wr32
    mov rdi, rbx
    mov esi, NV_PFIFO_RUNL_INTR
    mov edx, 0xFFFFFFFF
    call hal_mmio_wr32
    mov rdi, rbx
    mov esi, NV_PFIFO_INTR
    mov edx, 0xFFFFFFFF
    call hal_mmio_wr32
    mov rdi, rbx
    mov esi, NV_PFIFO_INTR_EN
    mov edx, 0x7FFFFFFF
    call hal_mmio_wr32
    mov rdi, rbx
    mov esi, NV_PFIFO_ENG_INTR_EN
    mov edx, 0x00000001
    call hal_mmio_wr32
    ; gf100_runq_init: clear halt mask bits 28 & 8 in 0x04013C
    mov rdi, rbx
    mov esi, NV_PBDMA0_HALT_MASK
    call hal_mmio_rd32
    and eax, 0xEFFFFEFF
    mov rdi, rbx
    mov esi, NV_PBDMA0_HALT_MASK
    mov edx, eax
    call hal_mmio_wr32
    mov rdi, rbx
    mov esi, NV_PBDMA0_INTR
    mov edx, 0xFFFFFFFF
    call hal_mmio_wr32
    mov rdi, rbx
    mov esi, NV_PBDMA0_INTR_EN
    mov edx, 0xFFFFFEFF
    call hal_mmio_wr32
    xor eax, eax
    pop r13
    pop r12
    pop rbx
    ret

; pb_emit_host_semaphore(rdi=pb_cur, rsi=fence_va, edx=seq) -> rax=new pb_cur
pb_emit_host_semaphore:
    push rsi
    push rdx
    xor esi, esi
    mov edx, NV_HOST_SEM_ADDR_HIGH
    mov ecx, 4
    call pb_put_inc
    pop rdx
    pop rsi
    mov rax, rsi
    shr rax, 32
    mov dword [rdi + 0], eax
    mov dword [rdi + 4], esi
    mov dword [rdi + 8], edx
    mov dword [rdi + 12], NV_HOST_SEM_REL_SHORT
    lea rax, [rdi + 16]
    ret
