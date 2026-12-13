; =============================================================================
; fermi_pfifo.inc - Bare-Metal GF100/GF108 VRAM INST_BLOCK, RAMFC & RUNLIST
; Requires: fermi_pfifo_hw.inc, fermi_pramin.inc
; =============================================================================

; BareChanCfg struct (48 bytes)
BCH_INST_VRAM   = 0      ; qword 4K-aligned VRAM addr of 4K INST_BLOCK
BCH_USERD_VRAM  = 8      ; qword 4K-aligned VRAM addr of 4K USERD
BCH_RUNL_VRAM   = 16     ; qword 4K-aligned VRAM addr of 4K RUNLIST
BCH_PD_VRAM     = 24     ; qword 4K-aligned VRAM addr of 64K Page Directory
BCH_GPFIFO_VA   = 32     ; qword 40-bit GPU VA of GPFIFO ring
BCH_GPFIFO_ORD  = 40     ; dword log2(gpfifo_entries), e.g. 9 => 512 entries
BCH_CHAN_ID     = 44     ; dword channel ID (0..127)

; pfifo_setup_chan_vram(rdi=hal_ctx, rsi=cfg) -> eax (0=ok)
pfifo_setup_chan_vram:
    push rbx
    push r12
    push r13
    push r14
    mov rbx, rdi                             ; hal_ctx
    mov r12, rsi                             ; BareChanCfg
    mov r13, qword [r12 + BCH_INST_VRAM]
    ; 1. Write dynamic RAMFC fields: USERD (+0x08), GPFIFO (+0x48), PDB (+0x200)
    mov rdi, rbx
    lea rsi, [r13 + 0x08]
    mov rdx, qword [r12 + BCH_USERD_VRAM]
    call pramin_wr64
    mov rax, qword [r12 + BCH_GPFIFO_VA]
    mov ecx, dword [r12 + BCH_GPFIFO_ORD]
    shl rcx, 48                              ; limit2 in Word1[31:16] = bit 48
    or rax, rcx
    mov rdi, rbx
    lea rsi, [r13 + 0x48]
    mov rdx, rax
    call pramin_wr64
    mov rdi, rbx
    lea rsi, [r13 + 0x200]
    mov rdx, qword [r12 + BCH_PD_VRAM]       ; PDB (target=0 VRAM)
    call pramin_wr64
    ; 2. Write static GF100 RAMFC & 40-bit VA_LIMIT words from ramfc_const_tbl
    lea r14, [ramfc_const_tbl]
.tbl_lp:
    mov eax, dword [r14 + 0]
    cmp eax, 0xFFFFFFFF
    je .tbl_done
    mov rdi, rbx
    lea rsi, [r13 + rax]
    mov edx, dword [r14 + 4]
    call pramin_wr32
    add r14, 8
    jmp .tbl_lp
.tbl_done:
    ; 3. Clear USERD IB_GET/IB_PUT & write 1-entry RUNLIST in VRAM
    mov rdi, rbx
    mov rsi, qword [r12 + BCH_USERD_VRAM]
    add rsi, NV_USERD_IB_GET
    xor edx, edx
    call pramin_wr64                         ; clears IB_GET (+88) & IB_PUT (+8C)
    mov eax, dword [r12 + BCH_CHAN_ID]
    mov rdx, 0x0000000400000000              ; Word1 = 0x00000004
    or rdx, rax                              ; Word0 = chan_id
    mov rdi, rbx
    mov rsi, qword [r12 + BCH_RUNL_VRAM]
    call pramin_wr64
    ; 4. Bind & start Channel in PFIFO + commit RUNLIST
    mov eax, dword [r12 + BCH_CHAN_ID]
    shl eax, 3
    lea esi, [NV_PFIFO_CH_BASE + eax]
    mov rdx, r13
    shr rdx, 12
    or edx, 0xC0000000
    mov rdi, rbx
    call hal_mmio_wr32
    mov eax, dword [r12 + BCH_CHAN_ID]
    shl eax, 3
    lea esi, [NV_PFIFO_CH_BASE + 4 + eax]
    mov edx, 0x001F0001
    mov rdi, rbx
    call hal_mmio_wr32
    mov rax, qword [r12 + BCH_RUNL_VRAM]
    shr rax, 12
    mov rdi, rbx
    mov esi, NV_PFIFO_RUNL_BASE
    mov edx, eax
    call hal_mmio_wr32
    mov rdi, rbx
    mov esi, NV_PFIFO_RUNL_SUBMIT
    mov edx, 0x01F00001
    call hal_mmio_wr32
    xor eax, eax
    pop r14
    pop r13
    pop r12
    pop rbx
    ret

; Verified GF100 RAMFC & VA_LIMIT constants (offset, value)
ramfc_const_tbl:
    dd 0x010, 0x0000FACE,  0x030, 0xFFFFF902,  0x054, 0x00000002
    dd 0x084, 0x20400000,  0x094, 0x30000FFF,  0x09C, 0x00000100
    dd 0x0A4, 0x1F1F1F1F,  0x0A8, 0x1F1F1F1F,  0x0AC, 0x0000001F
    dd 0x0B8, 0xF8000000,  0x0F8, 0x10003080,  0x0FC, 0x10000010
    dd 0x208, 0xFFFFFFFF,  0x20C, 0x000000FF,  0xFFFFFFFF, 0
