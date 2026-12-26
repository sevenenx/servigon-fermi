; vk_spirv_sm21_p6_s3.inc (continuation of vk_spirv_sm21_p6.inc)
.p2_done:
    mov rdi, rbx
    mov rsi, OP_MEMBAR_SYS
    call spv_emit1
    test eax, eax
    jnz .e1
    mov rdi, rbx
    mov rsi, OP_EXIT
    call spv_emit1
    test eax, eax
    jnz .e1
    xor r13d, r13d
.fx_lp:
    cmp r13d, [rbx + ST_NFIX]
    jge .fx_ok
    mov rax, r13
    shl rax, 4
    mov ecx, [rbx + ST_FIXES + rax + 8]
    mov edx, [rbx + ST_LPOS + rcx * 4]
    test edx, edx
    js .e1
    movzx r8d, byte [rbx + ST_FIXES + rax + 12]
    add edx, r8d
    mov rdi, [rbx + ST_OUT]
    mov rsi, [rbx + ST_FIXES + rax]
    call sp_patch_rel
    inc r13d
    jmp .fx_lp
.fx_ok:
    mov rax, [rbx + ST_N]
    mov rdx, [rbx + ST_OUTN]
    mov [rdx], rax
    mov eax, [rbx + ST_NEXTR]
    cmp eax, 24
    jae .g_hi
    mov eax, 24
    jmp .g_st
.g_hi:
    cmp eax, 63
    jbe .g_st
    mov eax, 63
.g_st:
    mov rdx, [rbx + ST_OUTGPR]
    mov [rdx], eax
    xor r12d, r12d
    jmp .free_ret
.e1:
    mov r12d, -1
.free_ret:
    mov rdi, rbx
    call PLT.free
    mov eax, r12d
    jmp .ret
.e0:
    mov eax, -1
.ret:
    add rsp, 56
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    pret
pendfunc vk_compile_spirv_to_sm21

; int fsc_compile_spirv(w=rdi, nw=rsi, vp_ref=rdx, out=rcx)
pfunc fsc_compile_spirv
    push rbx
    push r12
    push r13
    push r14
    push r15
    sub rsp, 24                 ; [rsp]=n, tmp[2048] allocated on heap (r15)
    test rdi, rdi
    jz .e0
    cmp rsi, 5
    jb .e0
    cmp dword [rdi], 0x07230203
    jne .e0
    test rcx, rcx
    jz .e0
    mov rbx, rdi                ; w
    mov r12, rsi                ; nw
    mov r13, rdx                ; vp_ref
    mov r14, rcx                ; out
    mov edi, 1
    mov esi, 16384
    call PLT.calloc
    test rax, rax
    jz .e0
    mov r15, rax                ; heap tmp[2048]
    mov rdi, r14
    xor esi, esi
    mov edx, SZ_PROG
    call PLT.memset
    mov qword [rsp], 0
    ; Push 4 stack args (32B -> keeps rsp%16==0!)
    lea rax, [r14 + PR_GPR]
    push rax
    lea rax, [r14 + PR_LZ]
    push rax
    lea rax, [r14 + PR_LY]
    push rax
    lea rax, [r14 + PR_LX]
    push rax
    mov rdi, rbx
    mov rsi, r12
    mov rdx, r15                ; tmp
    mov ecx, FSC_MAX_INSNS
    lea r8, [rsp + 32]          ; &n
    lea r9, [r14 + PR_STAGE]
    call vk_compile_spirv_to_sm21
    add rsp, 32
    test eax, eax
    jnz .e1
    cmp dword [r14 + PR_STAGE], FSC_STAGE_COMP
    jne .gfx
    mov rdx, [rsp]
    shl rdx, 3
    mov [r14 + PR_BYTES], rdx
    mov dword [r14 + PR_SHMEM], 256
    mov rdi, r14
    mov rsi, r15
    call PLT.memcpy
    xor ebx, ebx
    jmp .free_ret
.gfx:
    mov rdi, rbx
    mov rsi, r12
    mov edx, [r14 + PR_STAGE]
    mov rcx, r13
    mov r8, r14
    call PLT.fsc_compile_spirv_gfx
    mov ebx, eax
    jmp .free_ret
.e1:
    mov ebx, -1
.free_ret:
    mov rdi, r15
    call PLT.free
    mov eax, ebx
    jmp .ret
.e0:
    mov eax, -1
.ret:
    add rsp, 24
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    pret
pendfunc fsc_compile_spirv
