; =============================================================================
; fermi_bridge_pfifo_p2.inc - Doorbell Ring, Watchdog & Ring-0 M2MF DMA (v6.0)
; =============================================================================

; static u32 pfifo_sync_ib_put_cold(rdi=fdev) - one-time boot/reset HW IB_PUT read
klfunc pfifo_sync_ib_put_cold
    mov rax, [rdi + FDEV_BAR1]
    mov eax, [rax + NV_USERD_IB_PUT]
    and eax, 511
    kret
kendfunc pfifo_sync_ib_put_cold

; static void pfifo_ring_nl(rbx=fdev, esi=dwords, edx=pb_va_low)
; Caches FDEV_IB_PUT in L1 RAM after one-time HW sync (0 PCIe reads per submit!)
klfunc pfifo_ring_nl
    mov r8, [rbx + FDEV_BAR1]
    mov eax, edx
    and eax, 0xFFFFFFFC
    mov edx, esi
    and edx, 0x1FFFFF
    shl edx, 10
    shl rdx, 32
    or rax, rdx
    mov ecx, [rbx + FDEV_IB_PUT]
    cmp ecx, 512
    jae .sync_put
.put_ok:
    mov [r8 + FD_BAR1_GP_OFF + rcx*8], rax
    sfence
    inc ecx
    and ecx, 511
    mov [rbx + FDEV_IB_PUT], ecx
    mov [r8 + NV_USERD_IB_PUT], ecx
    sfence
    kret
.sync_put:
    push rax
    sub rsp, 8
    mov rdi, rbx
    call pfifo_sync_ib_put_cold
    mov ecx, eax
    mov r8, [rbx + FDEV_BAR1]
    add rsp, 8
    pop rax
    jmp .put_ok
kendfunc pfifo_ring_nl

; static void pfifo_recover_nl(rbx=fdev) - Ring-0 watchdog soft-reset
klfunc pfifo_recover_nl
    mov r8, [rbx + FDEV_BAR0]
    test r8, r8
    jz .done
    mov dword [r8 + 0x040108], 0xFFFFFFFF       ; ack PBDMA0_INTR_0
    mov dword [r8 + NV_PFIFO_INTR], 0xFFFFFFFF
    mov dword [r8 + 0x400100], 0xFFFFFFFF       ; ack PGRAPH stall intr (e.g. illegal class)
    cmp dword [rbx + FDEV_MSI_EN], 0
    je .cnt
    mov rdi, rbx
    mov esi, 1
    xor edx, edx
    call PLT.fermi_bridge_irq_set
.cnt:
    mov dword [rbx + FDEV_IB_PUT], 0xFFFFFFFF ; re-sync HW IB_PUT after recovery
    mov rax, [rbx + FDEV_FENCE_SEQ]
    mov [rbx + FDEV_COMP_SEQ], rax ; clear abandoned fence so next submit & PM idle recover cleanly
    inc dword [rbx + FDEV_RESET_CNT]
.done:
    kret
kendfunc pfifo_recover_nl

; long fermi_pfifo_run_m2mf(fdev, src_va, dst_va, bytes) -> >=0 gpu_ns, <0 err
kfunc fermi_pfifo_run_m2mf
    push rbx
    push r12
    push r13
    push r14
    push r15
    sub rsp, 24                 ; [rsp]=slot_off, [rsp+8]=ts_va, [rsp+16]=ts_cpu
    mov rbx, rdi
    mov r12, rsi
    mov r13, rdx
    mov r14d, ecx
    mov r8, [rbx + FDEV_BAR1]
    test r8, r8
    jz .enodev
    mov rax, [rbx + FDEV_FENCE_SEQ]
    sub rax, [rbx + FDEV_COMP_SEQ]
    cmp rax, 12                 ; drain in-flight async ops before reusing 8-slot PB ring!
    jb .m2_bp_ok
    mov rdi, rbx
    mov rsi, [rbx + FDEV_FENCE_SEQ]
    mov edx, 2000
    call fermi_fence_wait_seq
    test eax, eax
    js .tmo
    mov r8, [rbx + FDEV_BAR1]
.m2_bp_ok:
    mov r15, [rbx + FDEV_FENCE_SEQ]
    add r15, 2
    mov [rbx + FDEV_FENCE_SEQ], r15
    mov rax, [rbx + FDEV_FENCE_CPU]
    mov edx, FERMI_FENCE_GTT_VA
    test rax, rax
    jnz .ts_ok
    lea rax, [r8 + FD_BAR1_TS_OFF]
    mov edx, FD_VA_TS
.ts_ok:
    mov [rsp + 8], rdx
    mov [rsp + 16], rax
    mov eax, [rbx + FDEV_PB_SLOT]
    mov ecx, eax
    inc ecx
    and ecx, 7
    mov [rbx + FDEV_PB_SLOT], ecx
    shl eax, 14                 ; rotating 8 x 16 KiB PB slot!
    mov [rsp + 0], rax
    lea rdi, [r8 + FD_BAR1_3DPB_OFF + rax]
    mov rdx, [rsp + 8]
    lea ecx, [r15d - 1]
    xor r8d, r8d
    call pfifo_emit_ts
    mov rdi, rax
    mov dword [rdi + 0], 0x2002408E
    mov rax, r13
    shr rax, 32
    mov dword [rdi + 4], eax
    mov dword [rdi + 8], r13d
    mov dword [rdi + 12], 0x200640C3
    mov rax, r12
    shr rax, 32
    mov dword [rdi + 16], eax
    mov dword [rdi + 20], r12d
    ; 0x9039 LINE_LENGTH_IN is 18-bit (<= 256 KiB): split >64 KiB into 64 KiB or 4 KiB lines!
    mov eax, r14d               ; line_len = bytes (when <= 65536)
    mov ecx, 1                  ; lines = 1
    cmp r14d, 65536
    jbe .m2_dim
    test r14d, 65535
    jnz .m2_4k
    mov eax, 65536
    mov ecx, r14d
    shr ecx, 16
    jmp .m2_dim
.m2_4k:
    mov eax, 4096
    mov ecx, r14d
    shr ecx, 12
.m2_dim:
    mov dword [rdi + 24], eax   ; PITCH_IN
    mov dword [rdi + 28], eax   ; PITCH_OUT
    mov dword [rdi + 32], eax   ; LINE_LENGTH_IN (<= 65536!)
    mov dword [rdi + 36], ecx   ; LINE_COUNT (<= 1024)
    mov dword [rdi + 40], 0x200140C0
    mov dword [rdi + 44], 0x00000110
    mov dword [rdi + 48], 0x20010087 ; NV90C0_MEM_BARRIER (0x021C)
    mov dword [rdi + 52], 0x00001011 ; L2 -> PCIe SYS coherent flush before end fence!
    add rdi, 56
    mov rdx, [rsp + 8]
    add rdx, 16
    mov ecx, r15d
    mov r8d, [rbx + FDEV_IRQ_ARMED]
    call pfifo_emit_ts
    mov r8, [rbx + FDEV_BAR1]
    mov rdx, [rsp + 0]
    lea rcx, [r8 + FD_BAR1_3DPB_OFF + rdx]
    sub rax, rcx
    shr eax, 2
    mov esi, eax
    add edx, FD_VA_3D_PB
    call pfifo_ring_nl
    mov rdi, rbx
    mov esi, r15d
    mov edx, 2000
    call fermi_fence_wait_seq
    test eax, eax
    js .tmo
    mov r8, [rsp + 16]
    mov rax, [r8 + 24]
    sub rax, [r8 + 8]
    jmp .ret
.tmo:
    call pfifo_recover_nl
    mov rax, -ETIMEDOUT
    jmp .ret
.enodev:
    mov rax, -ENODEV
.ret:
    add rsp, 24
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    kret
kendfunc fermi_pfifo_run_m2mf

include 'fermi_bridge_pfifo_p3.inc'