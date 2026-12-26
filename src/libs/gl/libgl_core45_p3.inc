; =============================================================================
; libgl_core45_p3.inc - Indirect Dispatch/Draw & Memory Barrier
; =============================================================================

pfunc glDispatchComputeIndirect
    push rbx
    sub rsp, 8
    mov rbx, rdi
    call PLT.fglx_cur
    mov rdi, rax
    call PLT.fgl_core_get
    test rax, rax
    jz .r
    mov ecx, [rax + CR_BINDIR]
    test ecx, ecx
    jz .r
    imul rcx, rcx, SZ_BUF
    mov rax, [rax + CR_BUFS + rcx + BUF_CPU]
    test rax, rax
    jz .r
    add rax, rbx
    mov edi, [rax]
    mov esi, [rax + 4]
    mov edx, [rax + 8]
    call glDispatchCompute
.r: add rsp, 8
    pop rbx
    pret
pendfunc glDispatchComputeIndirect

pfunc glMemoryBarrier
    call PLT.fglx_cur
    test rax, rax
    jz .r
    mov rdi, [rax + CTX_GPU]
    xor esi, esi
    xor edx, edx
    call PLT.fermi_sync
.r: pret
pendfunc glMemoryBarrier

pfunc glDrawArraysInstancedBaseInstance
    call PLT.glDrawArraysInstanced
    pret
pendfunc glDrawArraysInstancedBaseInstance

pfunc glMultiDrawElementsIndirect
    push rbx
    push r12
    push r13
    push r14
    push r15
    sub rsp, 24                 ; [0]=mode, [4]=type, [8]=cnt, [16]=st
    mov [rsp + 0], edi
    mov [rsp + 4], esi
    mov r12, rdx                ; indir
    mov [rsp + 8], ecx          ; cnt
    mov r13d, r8d               ; stride
    call PLT.fglx_cur
    mov rdi, rax
    call PLT.fgl_core_get
    mov r14, r12                ; base = indir
    test rax, rax
    jz .chk_b
    mov ecx, [rax + CR_BINDIR]
    test ecx, ecx
    jz .chk_b
    imul rcx, rcx, SZ_BUF
    mov rdx, [rax + CR_BUFS + rcx + BUF_CPU]
    test rdx, rdx
    jz .chk_b
    lea r14, [rdx + r12]
.chk_b:
    test r14, r14
    jz .done
    mov eax, 20
    test r13d, r13d
    jle .st_ok
    mov eax, r13d
.st_ok:
    mov [rsp + 16], rax         ; st
    xor r15d, r15d              ; i = 0
.l: cmp r15d, [rsp + 8]
    jge .done
    mov rax, r15
    imul rax, [rsp + 16]
    lea rbx, [r14 + rax]        ; cmd
    mov edi, [rsp + 0]
    mov esi, [rbx]              ; cmd[0]
    mov edx, [rsp + 4]
    mov ecx, [rbx + 8]          ; cmd[2]
    shl rcx, 2
    mov r8d, [rbx + 4]          ; cmd[1]
    test r8d, r8d
    jnz .ci
    mov r8d, 1
.ci: call PLT.glDrawElementsInstanced
    inc r15d
    jmp .l
.done:
    add rsp, 24
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    pret
pendfunc glMultiDrawElementsIndirect

include 'libgl_core45_p3b.inc'
