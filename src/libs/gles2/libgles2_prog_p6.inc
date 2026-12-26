; =============================================================================
; libgles2_prog_p6.inc - glUniform*fv & glUniformMatrix*fv (libGLESv2)
; =============================================================================

pfunc glUniform2fv
    push rbx
    push r12
    test rdx, rdx
    jz .done
    mov ebx, edi
    mov r12, rdx
    call PLT.fgl_get_current_ctx
    mov rdi, rax
    mov esi, ebx
    mov rdx, r12
    mov ecx, 2
    call _set_u
.done:
    pop r12
    pop rbx
    pret
pendfunc glUniform2fv

pfunc glUniform3fv
    push rbx
    push r12
    test rdx, rdx
    jz .done
    mov ebx, edi
    mov r12, rdx
    call PLT.fgl_get_current_ctx
    mov rdi, rax
    mov esi, ebx
    mov rdx, r12
    mov ecx, 3
    call _set_u
.done:
    pop r12
    pop rbx
    pret
pendfunc glUniform3fv

pfunc glUniform4fv
    push rbx
    push r12
    test rdx, rdx
    jz .done
    mov ebx, edi
    mov r12, rdx
    call PLT.fgl_get_current_ctx
    mov rdi, rax
    mov esi, ebx
    mov rdx, r12
    mov ecx, 4
    call _set_u
.done:
    pop r12
    pop rbx
    pret
pendfunc glUniform4fv

pfunc glUniformMatrix3fv
    push rbx
    sub rsp, 56                 ; [rsp+0..47]=float m[12]
    test rcx, rcx
    jz .done
    mov ebx, edi                ; l
    xor eax, eax
    mov [rsp], rax
    mov [rsp + 8], rax
    mov [rsp + 16], rax
    mov [rsp + 24], rax
    mov [rsp + 32], rax
    mov [rsp + 40], rax
    xor r8d, r8d                ; r = 0
.rloop:
    cmp r8d, 3
    jae .call
    xor r9d, r9d                ; k = 0
.kloop:
    cmp r9d, 3
    jae .rnext
    test dl, dl
    jz .col
    lea eax, [r8d + r8d*2]
    add eax, r9d                ; r*3 + k
    jmp .cp
.col:
    lea eax, [r9d + r9d*2]
    add eax, r8d                ; k*3 + r
.cp:
    mov eax, [rcx + rax*4]
    lea r10d, [r8d*4 + r9d]
    mov [rsp + r10*4], eax
    inc r9d
    jmp .kloop
.rnext:
    inc r8d
    jmp .rloop
.call:
    call PLT.fgl_get_current_ctx
    mov rdi, rax
    mov esi, ebx
    mov rdx, rsp
    mov ecx, 12
    call _set_u
.done:
    add rsp, 56
    pop rbx
    pret
pendfunc glUniformMatrix3fv

pfunc glUniformMatrix4fv
    push rbx
    push r12
    push r13
    sub rsp, 72                 ; [rsp+0..63]=float m[16]
    mov ebx, edi                ; l
    mov r12d, edx               ; tr
    mov r13, rcx                ; v
    call PLT.fgl_get_current_ctx
    test rax, rax
    jz .done
    test r13, r13
    jz .done
    cmp ebx, 100
    jl .leg
    xor r8d, r8d                ; r = 0
.rloop:
    cmp r8d, 4
    jae .call
    xor r9d, r9d                ; k = 0
.kloop:
    cmp r9d, 4
    jae .rnext
    test r12b, r12b
    jz .col
    lea edx, [r8d*4 + r9d]      ; r*4 + k
    jmp .cp
.col:
    lea edx, [r9d*4 + r8d]      ; k*4 + r
.cp:
    mov edx, [r13 + rdx*4]
    lea r10d, [r8d*4 + r9d]
    mov [rsp + r10*4], edx
    inc r9d
    jmp .kloop
.rnext:
    inc r8d
    jmp .rloop
.call:
    mov rdi, rax
    mov esi, ebx
    mov rdx, rsp
    mov ecx, 16
    call _set_u
    jmp .done
.leg:
    cmp ebx, 1
    jne .c2
    lea rdi, [rax + CTX_U_MVP]
    mov rsi, r13
    mov edx, 64
    call PLT.memcpy
    jmp .done
.c2:
    cmp ebx, 2
    jne .done
    lea rdi, [rax + CTX_U_MODEL]
    mov rsi, r13
    mov edx, 64
    call PLT.memcpy
.done:
    add rsp, 72
    pop r13
    pop r12
    pop rbx
    pret
pendfunc glUniformMatrix4fv
