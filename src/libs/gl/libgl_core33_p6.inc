; =============================================================================
; libgl_core33_p6.inc - _queue_core_draw (Part 1: Geometry, Shaders & CB0)
; =============================================================================

plfunc _queue_core_draw
    push rbx
    push r12
    push r13
    push r14
    push r15
    sub rsp, 56                 ; [0]=mode,[4]=first,[8]=cnt,[12]=idxed,[16]=inst,[20]=di,[24]=vby,[28]=nv
    mov [rsp + 0], edi
    mov [rsp + 4], esi
    mov [rsp + 8], edx
    mov [rsp + 12], ecx
    mov [rsp + 16], r8d
    call PLT.fglx_cur
    mov rbx, rax                ; c
    mov rdi, rax
    call fgl_core_get
    test rax, rax
    jz .done
    mov r12, rax                ; k
    mov eax, [r12 + CR_CPROG]
    test eax, eax
    jz .done
    cmp eax, FGL_MAX_PROGS
    jae .done
    imul rax, rax, SZ_PROG
    lea r13, [r12 + CR_PROGS + rax] ; pr
    cmp dword [r13 + PR_LINKED], 0
    je .done
    mov eax, [r12 + CR_N_ADV]
    cmp eax, FGL_MAX_ADV
    jae .done
    mov [rsp + 20], eax         ; idx
    inc eax
    mov [r12 + CR_N_ADV], eax
    mov eax, [rsp + 4]
    add eax, [rsp + 8]
    mov [rsp + 28], eax         ; nv = first + cnt
    cmp dword [rsp + 12], 0
    je .mk_ad
    mov ecx, [r12 + CR_BEBO]
    test ecx, ecx
    jz .mk_ad
    imul rcx, rcx, SZ_BUF
    mov rdx, [r12 + CR_BUFS + rcx + BUF_CPU]
    test rdx, rdx
    jz .mk_ad
    xor eax, eax                ; nv = 0
    xor ecx, ecx                ; i = 0
    mov r8d, [rsp + 8]          ; cnt
.scan_ib:
    cmp ecx, r8d
    jge .ib_done
    mov r9d, [rdx + rcx*4]
    inc r9d
    cmp r9d, eax
    jbe .ib_n
    mov eax, r9d
.ib_n:
    inc ecx
    jmp .scan_ib
.ib_done:
    mov [rsp + 28], eax
.mk_ad:
    mov eax, [rsp + 20]
    imul rax, rax, SZ_ADVD
    lea r14, [r12 + CR_ADVD + rax] ; ad
    mov rdi, r14
    xor esi, esi
    mov edx, SZ_ADVD
    call PLT.memset
    mov dword [rsp + 24], 0     ; vbytes
    mov edx, [rsp + 28]
    test edx, edx
    jnz .nv_ok
    mov edx, 1
.nv_ok:
    mov rdi, rbx
    mov rsi, r12
    lea rcx, [rsp + 24]
    call _pack_vao
    mov [r14 + D3_VVA], rax
    mov eax, [rsp + 24]
    mov [r14 + D3_VBY], eax
    cmp dword [rsp + 12], 0
    je .non_idx
    mov ecx, [r12 + CR_BEBO]
    test ecx, ecx
    jz .non_idx
    imul rcx, rcx, SZ_BUF
    mov rax, [r12 + CR_BUFS + rcx + BUF_VA]
    mov [r14 + D3_IVA], rax
    mov eax, [r12 + CR_BUFS + rcx + BUF_SIZE]
    mov [r14 + D3_IBY], eax
    mov eax, [rsp + 8]
    mov [r14 + D3_ICNT], eax
    jmp .set_sh
.non_idx:
    mov eax, [rsp + 4]
    mov [r14 + D3_FVTX], eax
    mov eax, [rsp + 8]
    mov [r14 + D3_VCNT], eax
.set_sh:
    mov eax, [r13 + PR_VP_OFF]
    mov [r14 + D3_VPO], eax
    mov eax, [r13 + PR_VP + FP_GPR]
    mov [r14 + D3_VPG], eax
    mov eax, [r13 + PR_FP_OFF]
    mov [r14 + D3_FPO], eax
    mov eax, [r13 + PR_FP + FP_GPR]
    mov [r14 + D3_FPG], eax
    mov eax, [rsp + 20]
    shl rax, 8
    lea r15, [r12 + CR_ADV_VPCB + rax]
    mov rdi, r15
    lea rsi, [r13 + PR_VP_CB0]
    mov edx, 256
    call PLT.memcpy
    mov [r14 + D3_VPCB], r15
    mov eax, [r13 + PR_VP_CBW]
    mov [r14 + D3_VPW], eax
    mov eax, [rsp + 20]
    shl rax, 8
    lea r15, [r12 + CR_ADV_FPCB + rax]
    mov rdi, r15
    lea rsi, [r13 + PR_FP_CB0]
    mov edx, 256
    call PLT.memcpy
    mov [r14 + D3_FPCB], r15
    mov eax, [r13 + PR_FP_CBW]
    mov [r14 + D3_FPW], eax
    mov eax, [rbx + CTX_FLAGS]
    mov [r14 + D3_FLG], eax
    mov dword [r14 + D3_VSTR], 64
    mov dword [r14 + AD_HTU], 1

include 'libgl_core33_p6b.inc'
include 'libgl_core33_p7.inc'
