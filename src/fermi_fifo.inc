; =============================================================================
; fermi_fifo.inc - GF100/GF108 Pushbuffer, GPFIFO IB, 0x9039 DMA & Query Fence
; =============================================================================

; Descriptor offsets for pb_emit_m2mf_copy (24 bytes)
M2MF_SRC_VA     = 0      ; qword 40-bit source GPU VA
M2MF_DST_VA     = 8      ; qword 40-bit dest GPU VA
M2MF_BYTES      = 16     ; dword bytes per line
M2MF_LINES      = 20     ; dword line count (>= 1)

; pb_make_hdr(edi=mode, esi=subch, edx=method, ecx=count_or_val) -> eax
pb_make_hdr:
    and edi, 7
    shl edi, 29
    and ecx, 0x1FFF
    shl ecx, 16
    and esi, 7
    shl esi, 13
    shr edx, 2
    and edx, 0x0FFF
    mov eax, edi
    or eax, ecx
    or eax, esi
    or eax, edx
    ret

; gpfifo_make_entry(rdi=pb_va, esi=dwords, edx=flags) -> rax (64-bit IB entry)
gpfifo_make_entry:
    mov eax, edi
    and eax, 0xFFFFFFFC                      ; Word0: ADDRESS_LOW [31:2]
    shr rdi, 32
    and edi, 0xFF                            ; Word1[7:0]: ADDRESS_HIGH [39:32]
    and esi, 0x1FFFFF
    shl esi, 10                              ; Word1[30:10]: SIZE in dwords
    or edi, esi
    or edi, edx                              ; flags (NOT_MAIN / NO_PREFETCH)
    shl rdi, 32
    or rax, rdi
    ret

; Internal helper: emit INC(subch, mthd, cnt) header at [rdi], advance rdi+=4
pb_put_inc:
    push rdi
    mov edi, NV_PB_MODE_INC
    call pb_make_hdr
    pop rdi
    mov dword [rdi], eax
    add rdi, 4
    ret

; pb_emit_bind(rdi=pb_cur, esi=subch, edx=class_id) -> rax=new pb_cur
pb_emit_bind:
    push rdx
    mov edx, NV_MTHD_SET_OBJECT
    mov ecx, 1
    call pb_put_inc
    pop rdx
    mov dword [rdi], edx
    lea rax, [rdi + 4]
    ret

; pb_emit_m2mf_copy(rdi=pb_cur, rsi=m2mf_desc) -> rax=new pb_cur
pb_emit_m2mf_copy:
    push rbx
    mov rbx, rsi
    ; OFFSET_OUT_HIGH, OFFSET_OUT_LOW (2 words)
    mov esi, NV_SUBCH_M2MF
    mov edx, NV9039_OFFSET_OUT_HIGH
    mov ecx, 2
    call pb_put_inc
    mov rax, [rbx + M2MF_DST_VA]
    mov rdx, rax
    shr rdx, 32
    mov dword [rdi], edx
    mov dword [rdi + 4], eax
    add rdi, 8
    ; OFFSET_IN_HIGH..LINE_COUNT (6 consecutive words: 0x30C..0x320)
    mov esi, NV_SUBCH_M2MF
    mov edx, NV9039_OFFSET_IN_HIGH
    mov ecx, 6
    call pb_put_inc
    mov rax, [rbx + M2MF_SRC_VA]
    mov rdx, rax
    shr rdx, 32
    mov dword [rdi + 0], edx                 ; OFFSET_IN_HIGH
    mov dword [rdi + 4], eax                 ; OFFSET_IN_LOW
    mov eax, [rbx + M2MF_BYTES]
    mov dword [rdi + 8], eax                 ; PITCH_IN
    mov dword [rdi + 12], eax                ; PITCH_OUT
    mov dword [rdi + 16], eax                ; LINE_LENGTH_IN
    mov eax, [rbx + M2MF_LINES]
    mov dword [rdi + 20], eax                ; LINE_COUNT
    add rdi, 24
    ; EXEC = LINEAR_IN | LINEAR_OUT
    mov esi, NV_SUBCH_M2MF
    mov edx, NV9039_EXEC
    mov ecx, 1
    call pb_put_inc
    mov dword [rdi], NV9039_EXEC_LINEAR_IN or NV9039_EXEC_LINEAR_OUT
    lea rax, [rdi + 4]
    pop rbx
    ret

; pb_emit_query_fence(rdi=pb_cur, esi=subch, rdx=fence_va, ecx=seq) -> rax
pb_emit_query_fence:
    mov r8d, NV90C0_QUERY_WRITE_SHORT
    jmp pb_emit_query_raw

; pb_emit_query_ts(rdi=pb_cur, esi=subch, rdx=ts16_va, ecx=seq) -> rax
; Writes 16-byte GPU hardware report { u32 seq, u32 0, u64 ptimer_ns }
pb_emit_query_ts:
    xor r8d, r8d                             ; MODE=WRITE(0), SHORT=0 -> 16B TS
pb_emit_query_raw:
    push rdx
    push rcx
    push r8
    mov edx, NV90C0_QUERY_ADDR_HIGH
    mov ecx, 4
    call pb_put_inc
    pop r8
    pop rcx
    pop rdx
    mov rax, rdx
    shr rax, 32
    mov dword [rdi + 0], eax                 ; QUERY_ADDR_HIGH
    mov dword [rdi + 4], edx                 ; QUERY_ADDR_LOW
    mov dword [rdi + 8], ecx                 ; QUERY_SEQUENCE
    mov dword [rdi + 12], r8d                ; QUERY_GET
    lea rax, [rdi + 16]
    ret
