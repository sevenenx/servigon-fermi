; =============================================================================
; fermi_daemon_alloc.inc - Multi-Client Global 480 MiB VRAM & Code Allocator
; Interval-scan table (256 x 24B): zero-fragmentation free & SIGKILL auto-reap!
; Entry layout (24 bytes): [0]=qword va, [8]=qword size, [16]=dword cid, [20]=pool
; Pools: 0=BAR1 [0x28000000..+240M], 1=Upper [0x38000000..+192M], 2=CODE [0..256K]
; =============================================================================

FD_ALLOC_MAX  = 256
FD_ALLOC_ENT  = 24
FD_POOL_BAR1  = 0
FD_POOL_UPPER = 1
FD_POOL_CODE  = 2

; fd_alloc_region(edi=pool, rsi=size, rdx=align, ecx=cid) -> rax (va or -1)
fd_alloc_region:
    push rbx
    push r12
    push r13
    push r14
    push r15
    mov r12d, edi                            ; pool
    mov r13, rdx                             ; align (power of 2)
    cmp r13, 256
    jae .al_ok
    mov r13, 256
.al_ok:
    lea rax, [rsi + r13 - 1]
    mov rdx, r13
    neg rdx
    and rax, rdx
    test rax, rax
    jnz .sz_ok
    mov rax, r13
.sz_ok:
    mov r14, rax                             ; aligned size
    mov r15d, ecx                            ; owner cid (1..16)
    ; Select [base, end) for pool
    mov rbx, FD_VA_HEAP
    mov r8, FD_VA_HEAP + FD_HEAP_BYTES
    cmp r12d, FD_POOL_BAR1
    je .scan_restart
    mov rbx, FD_VA_UPPER
    mov r8, FD_VA_UPPER + 0x0C000000
    cmp r12d, FD_POOL_UPPER
    je .scan_restart
    xor ebx, ebx
    mov r8, FD_CODE_MAX
.scan_restart:
    lea r9, [rbx + r14]                      ; cand_end = cand + size
    cmp r9, rbx
    jb .fail
    cmp r9, r8
    ja .fail
    lea rsi, [fd_alloc_tab]
    xor ecx, ecx
.chk_lp:
    cmp ecx, FD_ALLOC_MAX
    jae .found_fit
    cmp dword [rsi + 16], 0
    je .chk_nxt
    cmp dword [rsi + 20], r12d
    jne .chk_nxt
    mov rax, qword [rsi + 0]                 ; ent.va
    mov rdx, qword [rsi + 8]
    add rdx, rax                             ; ent.end
    cmp rax, r9                              ; ent.va >= cand_end -> no overlap
    jae .chk_nxt
    cmp rbx, rdx                             ; cand >= ent.end -> no overlap
    jae .chk_nxt
    ; Overlap! Advance cand = align_up(ent.end, align) and restart scan
    lea rbx, [rdx + r13 - 1]
    mov rax, r13
    neg rax
    and rbx, rax
    jmp .scan_restart
.chk_nxt:
    add rsi, FD_ALLOC_ENT
    inc ecx
    jmp .chk_lp
.found_fit:
    lea rsi, [fd_alloc_tab]
    xor ecx, ecx
.slot_lp:
    cmp ecx, FD_ALLOC_MAX
    jae .fail
    cmp dword [rsi + 16], 0
    je .store
    add rsi, FD_ALLOC_ENT
    inc ecx
    jmp .slot_lp
.store:
    mov qword [rsi + 0], rbx
    mov qword [rsi + 8], r14
    mov dword [rsi + 16], r15d
    mov dword [rsi + 20], r12d
    mov rax, rbx
    jmp .out
.fail:
    mov rax, -1
.out:
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    ret

; fd_free_va(rdi=va, esi=cid) -> eax (0=ok, -2=ENOENT)
fd_free_va:
    lea rdx, [fd_alloc_tab]
    xor ecx, ecx
.lp:
    cmp ecx, FD_ALLOC_MAX
    jae .nf
    cmp dword [rdx + 16], esi
    jne .nxt
    cmp qword [rdx + 0], rdi
    jne .nxt
    mov dword [rdx + 16], 0
    xor eax, eax
    ret
.nxt:
    add rdx, FD_ALLOC_ENT
    inc ecx
    jmp .lp
.nf:
    mov eax, -2
    ret

; fd_free_client(edi=cid) - reaps all VRAM + Code slots owned by dead client
fd_free_client:
    lea rdx, [fd_alloc_tab]
    xor ecx, ecx
.lp:
    cmp ecx, FD_ALLOC_MAX
    jae .done
    cmp dword [rdx + 16], edi
    jne .nxt
    mov dword [rdx + 16], 0
.nxt:
    add rdx, FD_ALLOC_ENT
    inc ecx
    jmp .lp
.done:
    push rdi
    call fd_shm_free_client
    pop rdi
    jmp fd_gtt_free_client

; fd_op_alloc() -> fills ipc_rep (q0=gpu_va, q1=size)
fd_op_alloc:
    mov esi, dword [ipc_req + FREQ_A0]       ; size
    mov edx, dword [ipc_req + FREQ_A1]       ; align
    mov edi, dword [ipc_req + FREQ_A2]       ; 0=BAR1, 1=Upper
    and edi, 1
    mov ecx, dword [fd_cur_cid]
    push rdi
    push rsi
    push rdx
    call fd_alloc_region
    pop rdx
    pop rsi
    pop rdi
    cmp rax, -1
    jne .ok
    xor edi, 1                               ; fallback to opposite linear pool
    mov ecx, dword [fd_cur_cid]
    call fd_alloc_region
    cmp rax, -1
    je .oom
.ok:
    push rax
    lea rdi, [ipc_rep]
    xor esi, esi
    call fd_fill_rep_hdr
    pop rax
    mov qword [ipc_rep + FREP_Q0], rax
    mov eax, dword [ipc_req + FREQ_A0]
    mov qword [ipc_rep + FREP_Q1], rax
    ret
.oom:
    lea rdi, [ipc_rep]
    mov esi, -12                             ; -ENOMEM
    call fd_fill_rep_hdr
    ret

; fd_op_free() -> fills ipc_rep
fd_op_free:
    mov eax, dword [ipc_req + FREQ_A1]
    shl rax, 32
    mov edx, dword [ipc_req + FREQ_A0]
    or rax, rdx
    mov rdi, rax
    mov esi, dword [fd_cur_cid]
    call fd_free_va
    mov esi, eax
    lea rdi, [ipc_rep]
    call fd_fill_rep_hdr
    ret
