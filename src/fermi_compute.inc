; =============================================================================
; fermi_compute.inc - Silicon-Exact Class 0x90C0 (FERMI_COMPUTE_A) Launcher
; Requires: fermi_regs.inc, fermi_fifo.inc, fermi_cp_init.inc
; =============================================================================

; Descriptor offsets for pb_emit_compute_launch (64 bytes)
COMP_CODE_VA    = 0      ; qword 40-bit SASS code GPU VA
COMP_CB0_VA     = 8      ; qword 40-bit CB0 GPU VA (256B aligned)
COMP_CB0_SIZE   = 16     ; dword CB0 size in bytes (multiple of 256)
COMP_CB0_WORDS  = 20     ; dword inline u32 words to upload at CB_POS=0
COMP_CB0_SRC    = 24     ; qword CPU ptr to inline CB0 u32 words
COMP_GRID_X     = 32     ; dword gridDim.x
COMP_GRID_Y     = 36     ; dword gridDim.y
COMP_GRID_Z     = 40     ; dword gridDim.z
COMP_BLOCK_X    = 44     ; dword blockDim.x
COMP_BLOCK_Y    = 48     ; dword blockDim.y
COMP_BLOCK_Z    = 52     ; dword blockDim.z
COMP_GPR_ALLOC  = 56     ; dword GPRs per thread
COMP_SHARED_SZ  = 60     ; dword shared memory bytes

; pb_emit_compute_launch(rdi=pb_cur, rsi=comp_desc) -> rax=new pb_cur
pb_emit_compute_launch:
    push rbx
    push r12
    mov rbx, rsi
    ; 1. CB_SIZE, CB_ADDR_HIGH, CB_ADDR_LOW, CB_POS=0
    mov esi, NV_SUBCH_COMPUTE
    mov edx, NV90C0_CB_SIZE
    mov ecx, 4
    call pb_put_inc
    mov eax, [rbx + COMP_CB0_SIZE]
    mov dword [rdi + 0], eax
    mov rax, [rbx + COMP_CB0_VA]
    mov rdx, rax
    shr rdx, 32
    mov dword [rdi + 4], edx
    mov dword [rdi + 8], eax
    mov dword [rdi + 12], 0
    add rdi, 16
    ; 2. Optional inline CB_DATA upload (NONINC)
    mov r12d, [rbx + COMP_CB0_WORDS]
    test r12d, r12d
    jz .bind_cb
    push rdi
    mov edi, NV_PB_MODE_NONINC
    mov esi, NV_SUBCH_COMPUTE
    mov edx, NV90C0_CB_DATA
    mov ecx, r12d
    call pb_make_hdr
    pop rdi
    mov dword [rdi], eax
    add rdi, 4
    mov rsi, [rbx + COMP_CB0_SRC]
    xor ecx, ecx
.cb_lp:
    cmp ecx, r12d
    jae .bind_cb
    mov eax, dword [rsi + rcx*4]
    mov dword [rdi], eax
    add rdi, 4
    inc ecx
    jmp .cb_lp
.bind_cb:
    ; 3. CB_BIND (idx=0|valid) + CODE_ADDR_HIGH/LOW + FLUSH
    mov edx, NV90C0_CB_BIND
    mov eax, 1
    call pb_cp1
    mov esi, NV_SUBCH_COMPUTE
    mov edx, NV90C0_CODE_ADDR_HIGH
    mov ecx, 2
    call pb_put_inc
    mov rax, [rbx + COMP_CODE_VA]
    mov r12d, eax
    and r12d, 0x3FFFF                        ; CP_START_ID offset inside 256K arena
    and rax, -262144                         ; keep shared CODE_ADDR aligned/constant!
    mov rdx, rax
    shr rdx, 32
    mov dword [rdi + 0], edx
    mov dword [rdi + 4], eax
    add rdi, 8
    mov edx, NV90C0_FLUSH
    mov eax, NV90C0_FLUSH_ALL
    call pb_cp1
    ; 4. LOCAL allocs (0) + SHARED/THREADS/BARRIER + GPR + GRIDID
    mov esi, NV_SUBCH_COMPUTE
    mov edx, NV90C0_LOCAL_POS_ALLOC
    mov ecx, 3
    call pb_put_inc
    mov dword [rdi + 0], 0
    mov dword [rdi + 4], 0
    mov dword [rdi + 8], 0
    add rdi, 12
    mov esi, NV_SUBCH_COMPUTE
    mov edx, NV90C0_SHARED_SIZE
    mov ecx, 3
    call pb_put_inc
    mov eax, [rbx + COMP_SHARED_SZ]
    mov dword [rdi + 0], eax                 ; SHARED_SIZE
    xor ecx, ecx
    test eax, eax
    setnz cl                                 ; BARRIER_ALLOC = 1 if shared > 0
    mov eax, [rbx + COMP_BLOCK_X]
    imul eax, [rbx + COMP_BLOCK_Y]
    imul eax, [rbx + COMP_BLOCK_Z]
    mov dword [rdi + 4], eax                 ; THREADS_ALLOC
    mov dword [rdi + 8], ecx                 ; BARRIER_ALLOC
    add rdi, 12
    mov edx, NV90C0_CP_GPR_ALLOC
    mov eax, [rbx + COMP_GPR_ALLOC]
    call pb_cp1
    mov edx, NV90C0_GRIDID
    mov eax, 1
    call pb_cp1
    mov edx, NV90C0_UNK036C
    xor eax, eax
    call pb_cp1
    ; 5. BLOCKDIM_YX, BLOCKDIM_Z, CP_START_ID=0 + GRIDDIM_YX, GRIDDIM_Z
    mov esi, NV_SUBCH_COMPUTE
    mov edx, NV90C0_BLOCKDIM_YX
    mov ecx, 3
    call pb_put_inc
    mov eax, [rbx + COMP_BLOCK_Y]
    shl eax, 16
    or eax, [rbx + COMP_BLOCK_X]
    mov dword [rdi + 0], eax
    mov eax, [rbx + COMP_BLOCK_Z]
    mov dword [rdi + 4], eax
    mov dword [rdi + 8], r12d                ; CP_START_ID = code_off inside arena!
    add rdi, 12
    mov esi, NV_SUBCH_COMPUTE
    mov edx, NV90C0_GRIDDIM_YX
    mov ecx, 2
    call pb_put_inc
    mov eax, [rbx + COMP_GRID_Y]
    shl eax, 16
    or eax, [rbx + COMP_GRID_X]
    mov dword [rdi + 0], eax
    mov eax, [rbx + COMP_GRID_Z]
    mov dword [rdi + 4], eax
    add rdi, 8
    ; 6. Silicon Launch Trigger (BEGIN -> 0xA08 -> LAUNCH -> END -> 0x360)
    mov edx, NV90C0_COMPUTE_BEGIN
    xor eax, eax
    call pb_cp1
    mov edx, NV90C0_UNK0A08
    xor eax, eax
    call pb_cp1
    mov edx, NV90C0_LAUNCH
    mov eax, NV90C0_LAUNCH_ARG
    call pb_cp1
    mov edx, NV90C0_COMPUTE_END
    xor eax, eax
    call pb_cp1
    mov edx, NV90C0_UNK0360
    mov eax, 1
    call pb_cp1
    mov rax, rdi
    pop r12
    pop rbx
    ret
