; =============================================================================
; libgl_imm_p1b.inc - fglx_queue_vbo (FFP Draw Queue Builder)
; =============================================================================

; void fglx_queue_vbo(c, va, vbytes, vcnt, mat_override)
pfunc fglx_queue_vbo
    push rbx
    push r12
    push r13
    push r14
    push r15
    sub rsp, 72                 ; [0..63]=mvp, [64]=di
    test rdi, rdi
    jz .r
    test rsi, rsi
    jz .r
    test ecx, ecx
    jz .r
    cmp dword [rdi + CTX_N_DRAWS], FGLX_MAX_DRAWS
    jae .r
    mov rbx, rdi                ; c
    mov r12, rsi                ; va
    mov r13d, edx               ; vbytes
    mov r14d, ecx               ; vcnt
    mov r15, r8                 ; mat_override
    mov rdi, rsp
    mov eax, [rbx + CTX_PROJ_TOP]
    shl rax, 6
    lea rsi, [rbx + CTX_PROJ + rax]
    mov eax, [rbx + CTX_MV_TOP]
    shl rax, 6
    lea rdx, [rbx + CTX_MV + rax]
    call PLT.fglx_cm_mul
    mov eax, [rbx + CTX_N_DRAWS]
    lea ecx, [rax + 1]
    mov [rbx + CTX_N_DRAWS], ecx
    mov [rsp + 64], eax         ; di
    shl rax, 7                  ; di * 128 (32*4)
    lea rdi, [rbx + CTX_CB_VP + rax]
    mov rsi, rsp
    call _transpose4
    mov eax, [rsp + 64]
    shl rax, 7
    lea rdi, [rbx + CTX_CB_VP + rax + 64]
    mov ecx, [rbx + CTX_MV_TOP]
    shl rcx, 6
    lea rsi, [rbx + CTX_MV + rcx]
    call _transpose4
    mov eax, [rsp + 64]
    shl rax, 6                  ; di * 64 (16*4)
    lea rdx, [rbx + CTX_CB_FP + rax]
    movups xmm0, [rbx + CTX_LIGHT0]
    movups [rdx], xmm0
    test r15, r15
    jnz .have_m
    lea r15, [rbx + CTX_MAT_COL]
.have_m:
    movups xmm0, [r15]
    movups [rdx + 16], xmm0
    xor eax, eax
    cmp dword [rbx + CTX_LIT_ON], 0
    je .lit0
    mov eax, 0x3F800000
.lit0:
    mov [rdx + 32], eax
    mov eax, [rsp + 64]
    imul rax, rax, SZ_3DDRAW
    lea r15, [rbx + CTX_DRAWS + rax]
    mov rdi, r15
    xor esi, esi
    mov edx, SZ_3DDRAW
    call PLT.memset
    mov [r15 + D3_VVA], r12
    mov [r15 + D3_VBY], r13d
    mov [r15 + D3_VCNT], r14d
    mov dword [r15 + D3_VSTR], 64
    mov eax, [rbx + CTX_FFP_VPO]
    mov [r15 + D3_VPO], eax
    mov eax, [rbx + CTX_FFP_VPG]
    mov [r15 + D3_VPG], eax
    mov eax, [rbx + CTX_FFP_FPO]
    mov [r15 + D3_FPO], eax
    mov eax, [rbx + CTX_FFP_FPG]
    mov [r15 + D3_FPG], eax
    mov eax, [rsp + 64]
    mov rcx, rax
    shl rcx, 7
    lea rdx, [rbx + CTX_CB_VP + rcx]
    mov [r15 + D3_VPCB], rdx
    mov dword [r15 + D3_VPW], 32
    shl rax, 6
    lea rdx, [rbx + CTX_CB_FP + rax]
    mov [r15 + D3_FPCB], rdx
    mov dword [r15 + D3_FPW], 12
    mov eax, [rbx + CTX_DEF_TEX]
    mov [r15 + D3_TEX], eax
    mov eax, [rbx + CTX_FLAGS]
    mov [r15 + D3_FLG], eax
    mov dword [rbx + CTX_DIRTY], 1
.r: add rsp, 72
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    pret
pendfunc fglx_queue_vbo
