; =============================================================================
; fermi_run_verify.inc - Setup & Bit-Exact Silicon Verifiers for fermi-run-sm21
; =============================================================================

; Fixed offsets inside BO_VRAM (256 KiB VRAM BO)
OFF_HELLO_CODE  = 0x00000
OFF_DAXPY_CODE  = 0x01000
OFF_CB0_HELLO   = 0x02000
OFF_CB0_DAXPY   = 0x02100
OFF_M2MF_SRC    = 0x04000
OFF_M2MF_DST    = 0x05000
OFF_HELLO_OUT   = 0x06000
OFF_DAXPY_X     = 0x07000
OFF_DAXPY_Y     = 0x08000
OFF_FENCE       = 0x09000
OFF_TLS         = 0x20000
TLS_SIZE        = 0x20000                    ; 128 KiB aligned

; memcpy_bytes(rdi=dst, rsi=src, ecx=count)
memcpy_bytes:
    rep movsb
    ret

; prep_vram_inputs(rdi=vram_cpu) - uploads SASS code + M2MF & FP64 DAXPY inputs
prep_vram_inputs:
    push rbx
    mov rbx, rdi
    ; Zero first 64 KiB (code/cb0/m2mf/out/fence)
    xor eax, eax
    mov ecx, 0x10000 / 8
    rep stosq
    ; Copy hello_sm21 & daxpy_sm21 binaries into VRAM
    lea rdi, [rbx + OFF_HELLO_CODE]
    lea rsi, [k_hello_start]
    mov ecx, k_hello_end - k_hello_start
    call memcpy_bytes
    lea rdi, [rbx + OFF_DAXPY_CODE]
    lea rsi, [k_daxpy_start]
    mov ecx, k_daxpy_end - k_daxpy_start
    call memcpy_bytes
    ; Fill M2MF src (1024 dwords = 4096 B: 0xA5000000 + i)
    xor ecx, ecx
.m2_lp:
    lea eax, [0xA5000000 + ecx]
    mov dword [rbx + OFF_M2MF_SRC + rcx*4], eax
    inc ecx
    cmp ecx, 1024
    jb .m2_lp
    ; Fill DAXPY x[i] = (double)i, y[i] = (double)(i + 10) for i=0..127
    xor ecx, ecx
.dx_lp:
    cvtsi2sd xmm0, ecx
    movsd qword [rbx + OFF_DAXPY_X + rcx*8], xmm0
    lea eax, [ecx + 10]
    cvtsi2sd xmm1, eax
    movsd qword [rbx + OFF_DAXPY_Y + rcx*8], xmm1
    inc ecx
    cmp ecx, 128
    jb .dx_lp
    pop rbx
    ret

; verify_silicon_results(rdi=vram_cpu) -> eax (0=ALL PASS, else error code 1..4)
verify_silicon_results:
    ; 1. Verify GPU QUERY fence == 0xCAFEBABE
    cmp dword [rdi + OFF_FENCE], 0xCAFEBABE
    jne .e_fence
    ; 2. Verify M2MF 4096-byte hardware DMA copy
    xor ecx, ecx
.v_m2:
    lea eax, [0xA5000000 + ecx]
    cmp dword [rdi + OFF_M2MF_DST + rcx*4], eax
    jne .e_m2mf
    inc ecx
    cmp ecx, 1024
    jb .v_m2
    ; 3. Verify hello_sm21 (32 threads: 0x1337BE00 + tid)
    xor ecx, ecx
.v_hl:
    lea eax, [0x1337BE00 + ecx]
    cmp dword [rdi + OFF_HELLO_OUT + rcx*4], eax
    jne .e_hello
    inc ecx
    cmp ecx, 32
    jb .v_hl
    ; 4. Verify FP64 DAXPY (a=2.5, n=100; i<100 => 2.5*i+(i+10), i>=100 => i+10)
    movsd xmm3, qword [f64_two_half]
    xor ecx, ecx
.v_dx:
    lea eax, [ecx + 10]
    cvtsi2sd xmm1, eax                       ; orig y[i] = i + 10
    cmp ecx, 100
    jae .chk_y
    cvtsi2sd xmm0, ecx                       ; x[i] = i
    mulsd xmm0, xmm3                         ; 2.5 * x[i]
    addsd xmm1, xmm0                         ; 2.5 * x[i] + y[i]
.chk_y:
    movq rax, xmm1
    cmp qword [rdi + OFF_DAXPY_Y + rcx*8], rax
    jne .e_daxpy
    inc ecx
    cmp ecx, 128
    jb .v_dx
    xor eax, eax
    ret
.e_fence:
    mov eax, 1
    ret
.e_m2mf:
    mov eax, 2
    ret
.e_hello:
    mov eax, 3
    ret
.e_daxpy:
    mov eax, 4
    ret
