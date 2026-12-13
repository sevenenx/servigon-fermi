; =============================================================================
; fermi_cp_init.inc - One-Time GF100/GF108 Class 0x90C0 Channel Compute Setup
; Exact hardware init verified against Mesa nvc0_screen_compute_setup().
; =============================================================================

; Internal helper: emit single INC1 method on subch 0 -> advances rdi+=8
pb_cp1:
    push rax
    mov esi, NV_SUBCH_COMPUTE
    mov ecx, 1
    call pb_put_inc
    pop rax
    mov dword [rdi], eax
    add rdi, 4
    ret

; pb_emit_compute_init(rdi=pb_cur, rsi=tls_va, edx=tls_sz, ecx=mp_cnt) -> rax
pb_emit_compute_init:
    push rbx
    push r12
    push r13
    mov r12, rsi                             ; tls_va
    mov r13d, edx                            ; tls_sz (0x20000 aligned)
    mov eax, ecx                             ; mp_count (2 on GF108)
    mov edx, NV90C0_MP_LIMIT
    call pb_cp1
    mov edx, NV90C0_CALL_LIMIT_LOG
    mov eax, 0xF
    call pb_cp1
    mov edx, NV90C0_UNK02A0
    mov eax, 0x8000
    call pb_cp1
    ; Global memory identity map (256 high-byte entries: 0xC0000000|(i<<16)|i)
    mov edx, NV90C0_UNK02C4
    xor eax, eax
    call pb_cp1
    push rdi
    mov edi, NV_PB_MODE_NONINC
    mov esi, NV_SUBCH_COMPUTE
    mov edx, NV90C0_GLOBAL_BASE
    mov ecx, 256
    call pb_make_hdr
    pop rdi
    mov dword [rdi], eax
    add rdi, 4
    xor ecx, ecx
.gb_lp:
    mov eax, ecx
    shl eax, 16
    or eax, ecx
    or eax, 0xC0000000
    mov dword [rdi], eax
    add rdi, 4
    inc ecx
    cmp ecx, 256
    jb .gb_lp
    mov edx, NV90C0_UNK02C4
    mov eax, 1
    call pb_cp1
    ; Local/temp stack + shared base addresses
    mov esi, NV_SUBCH_COMPUTE
    mov edx, NV90C0_TEMP_ADDR_HIGH
    mov ecx, 5
    call pb_put_inc
    mov rax, r12
    shr rax, 32
    mov dword [rdi + 0], eax                 ; TEMP_ADDR_HIGH
    mov dword [rdi + 4], r12d                ; TEMP_ADDR_LOW
    mov dword [rdi + 8], 0                   ; TEMP_SIZE_HIGH
    mov dword [rdi + 12], r13d               ; TEMP_SIZE_LOW
    mov dword [rdi + 16], 0                  ; WARP_TEMP_ALLOC = 0
    add rdi, 20
    mov edx, NV90C0_LOCAL_BASE
    mov eax, 0xFF000000
    call pb_cp1
    mov edx, NV90C0_CACHE_SPLIT
    mov eax, 3                               ; 48K_SHARED_16K_L1 (optimal tiled GEMM)
    call pb_cp1
    mov edx, NV90C0_SHARED_BASE
    mov eax, 0xFE000000
    call pb_cp1
    mov rax, rdi
    pop r13
    pop r12
    pop rbx
    ret
