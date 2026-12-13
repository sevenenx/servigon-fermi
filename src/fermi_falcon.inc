; =============================================================================
; fermi_falcon.inc - GF100/GF108 Falcon v1 IMEM/DMEM Microcode Loader
; Used to boot PGRAPH FECS (0x409000) and GPCCS (0x41A000) in bare-metal 3A.
; =============================================================================

NV_PGRAPH_FECS_BASE   = 0x00409000
NV_PGRAPH_GPCCS_BASE  = 0x0041A000

NV_FALCON_MAILBOX0    = 0x0040
NV_FALCON_MAILBOX1    = 0x0044
NV_FALCON_CPUCTL      = 0x0100               ; bit1=STARTCPU, bit4=HALTED
NV_FALCON_BOOTVEC     = 0x0104
NV_FALCON_DMACTL      = 0x010C
NV_FALCON_IMEMC0      = 0x0180               ; bit24=AINCW
NV_FALCON_IMEMD0      = 0x0184
NV_FALCON_IMEMT0      = 0x0188
NV_FALCON_DMEMC0      = 0x01C0               ; bit24=AINCW
NV_FALCON_DMEMD0      = 0x01C4

; falcon_upload_imem(rdi=hal_ctx, esi=base_mmio, rdx=code_ptr, ecx=dwords)
falcon_upload_imem:
    push rbx
    push r12
    push r13
    push r14
    push r15
    mov rbx, rdi                             ; hal_ctx
    mov r12d, esi                            ; base_mmio
    mov r13, rdx                             ; code_ptr
    mov r14d, ecx                            ; dwords
    ; Set IMEMC(0) = offset 0 | AINCW (bit 24)
    lea esi, [r12d + NV_FALCON_IMEMC0]
    mov edx, 0x01000000
    call hal_mmio_wr32
    xor r15d, r15d                           ; word index
.lp:
    cmp r15d, r14d
    jae .done
    ; Every 64 dwords (256 bytes), write code page tag IMEMT(0) = idx >> 6
    test r15d, 63
    jnz .wr_word
    mov edx, r15d
    shr edx, 6
    mov rdi, rbx
    lea esi, [r12d + NV_FALCON_IMEMT0]
    call hal_mmio_wr32
.wr_word:
    mov rdi, rbx
    lea esi, [r12d + NV_FALCON_IMEMD0]
    mov edx, dword [r13 + r15*4]
    call hal_mmio_wr32
    inc r15d
    jmp .lp
.done:
    ; Falcon v1 requires final 256 B IMEM block padded to 64 dwords so tag validates
.pad:
    test r15d, 63
    jz .out
    mov rdi, rbx
    lea esi, [r12d + NV_FALCON_IMEMD0]
    xor edx, edx
    call hal_mmio_wr32
    inc r15d
    jmp .pad
.out:
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    ret

; falcon_upload_dmem(rdi=hal_ctx, esi=base_mmio, rdx=data_ptr, ecx=dwords)
falcon_upload_dmem:
    push rbx
    push r12
    push r13
    push r14
    push r15
    mov rbx, rdi
    mov r12d, esi
    mov r13, rdx
    mov r14d, ecx
    lea esi, [r12d + NV_FALCON_DMEMC0]
    mov edx, 0x01000000                      ; offset 0 | AINCW
    call hal_mmio_wr32
    xor r15d, r15d
.lp:
    cmp r15d, r14d
    jae .done
    mov rdi, rbx
    lea esi, [r12d + NV_FALCON_DMEMD0]
    mov edx, dword [r13 + r15*4]
    call hal_mmio_wr32
    inc r15d
    jmp .lp
.done:
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    ret

; falcon_boot(rdi=hal_ctx, esi=base_mmio, edx=entry_pc)
falcon_boot:
    push rbx
    push r12
    push r13
    mov rbx, rdi
    mov r12d, esi
    mov r13d, edx
    lea esi, [r12d + NV_FALCON_DMACTL]
    xor edx, edx
    call hal_mmio_wr32
    mov rdi, rbx
    lea esi, [r12d + NV_FALCON_BOOTVEC]
    mov edx, r13d
    call hal_mmio_wr32
    mov rdi, rbx
    lea esi, [r12d + NV_FALCON_CPUCTL]
    mov edx, 0x00000002                      ; STARTCPU
    call hal_mmio_wr32
    pop r13
    pop r12
    pop rbx
    ret
