; =============================================================================
; libgl_core45_p2b.inc - glDispatchCompute (sm_21 Compute + SSBO CB0)
; =============================================================================

pfunc glDispatchCompute
    push rbx
    push r12
    push r13
    push r14
    push r15
    sub rsp, 344                ; [0..63]=args, [64]=gns, [72]=pr, [80..335]=cb(256B)
    mov r12d, edi               ; gx
    mov r13d, esi               ; gy
    mov r14d, edx               ; gz
    call PLT.fglx_cur
    mov rbx, rax                ; c
    mov rdi, rax
    call PLT.fgl_core_get
    test rax, rax
    jz .done
    mov r15, rax                ; k
    mov eax, [r15 + CR_CPROG]
    test eax, eax
    jz .done
    cmp eax, FGL_MAX_PROGS
    jae .done
    imul rax, rax, SZ_PROG
    lea rax, [r15 + CR_PROGS + rax] ; pr
    cmp dword [rax + PR_LINKED], 0
    je .done
    cmp dword [rax + PR_IS_COMP], 0
    je .done
    mov [rsp + 72], rax         ; save pr
    lea rdi, [rsp + 80]
    xor esi, esi
    mov edx, 256
    call PLT.memset
    lea rdi, [rsp + 80]
    lea rsi, [r15 + CR_SSBOVA]
    mov edx, 64
    call PLT.memcpy
    mov rax, [rsp + 72]         ; pr
    mov ecx, [rax + PR_CS + FP_LX]
    test ecx, ecx
    jnz .lx_ok
    mov ecx, 64
.lx_ok:
    mov r8d, [rax + PR_CS + FP_LY]
    test r8d, r8d
    jnz .ly_ok
    mov r8d, 1
.ly_ok:
    mov r9d, [rax + PR_CS + FP_LZ]
    test r9d, r9d
    jnz .lz_ok
    mov r9d, 1
.lz_ok:
    mov edx, r12d
    imul edx, ecx
    imul edx, r13d
    imul edx, r8d
    imul edx, r14d
    imul edx, r9d
    mov [rsp + 80 + 64], edx    ; cb[16]
    mov [rsp + 0], r8           ; by
    mov [rsp + 8], r9           ; bz
    mov r9d, ecx                ; bx
    push r9
    sub rsp, 8
    mov edx, [rax + PR_VP_CBW]
    cmp edx, 17
    jbe .cp16
    sub edx, 17
    shl edx, 2
    jmp .do_cp
.cp16:
    mov edx, 64
.do_cp:
    lea rdi, [rsp + 16 + 80 + 68] ; &cb[17]
    lea rsi, [rax + PR_VP_CB0 + 68]
    call PLT.memcpy
    add rsp, 8
    pop r9                      ; bx
    mov rax, [rsp + 72]         ; pr
    mov qword [rsp + 64], 0     ; gns = 0
    mov ecx, [rax + PR_CS + FP_GPR]
    mov [rsp + 16], rcx         ; gpr
    mov ecx, [rax + PR_CS + FP_SHB]
    test ecx, ecx
    jnz .sh_ok
    mov ecx, 256
.sh_ok:
    mov [rsp + 24], rcx         ; shared
    lea rcx, [rsp + 80]
    mov [rsp + 32], rcx         ; cb
    mov qword [rsp + 40], 256   ; sizeof(cb)
    mov qword [rsp + 48], 0     ; async = 0
    lea rcx, [rsp + 64]
    mov [rsp + 56], rcx         ; &gns
    mov rdi, [rbx + CTX_GPU]
    mov esi, [rax + PR_CS_OFF]
    mov edx, r12d               ; gx
    mov ecx, r13d
    test ecx, ecx
    jnz .gy_ok
    mov ecx, 1
.gy_ok:
    mov r8d, r14d
    test r8d, r8d
    jnz .gz_ok
    mov r8d, 1
.gz_ok:
    call PLT.fermi_launch
    mov rax, [rsp + 64]
    add [r15 + CR_LGPU_NS], rax
.done:
    add rsp, 344
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    pret
pendfunc glDispatchCompute
