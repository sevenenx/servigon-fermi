; =============================================================================
; libgles2_fermi_p4.inc - Vertex Attribs & glDrawArrays for libGLESv2.so.2
; =============================================================================

pfunc glEnableVertexAttribArray
    push rbx
    sub rsp, 8
    mov ebx, edi
    call PLT.fgl_get_current_ctx
    test rax, rax
    jz .done
    cmp ebx, 8
    jae .done
    mov ecx, ebx
    shl rcx, 5
    mov dword [rax + CTX_ATTRIBS + rcx + ATTR_ENABLED], 1
    mov dword [rax + CTX_HAS_ATTRIB_API], 1
.done:
    add rsp, 8
    pop rbx
    pret
pendfunc glEnableVertexAttribArray

pfunc glDisableVertexAttribArray
    push rbx
    sub rsp, 8
    mov ebx, edi
    call PLT.fgl_get_current_ctx
    test rax, rax
    jz .done
    cmp ebx, 8
    jae .done
    mov ecx, ebx
    shl rcx, 5
    mov dword [rax + CTX_ATTRIBS + rcx + ATTR_ENABLED], 0
.done:
    add rsp, 8
    pop rbx
    pret
pendfunc glDisableVertexAttribArray

pfunc glVertexAttribPointer
    push rbx
    push r12
    push r13
    push r14
    push r15
    sub rsp, 8
    mov ebx, edi                ; i
    mov r12d, esi               ; sz
    mov r13d, edx               ; ty
    mov r14d, r8d               ; st
    mov r15, r9                 ; ptr
    call PLT.fgl_get_current_ctx
    test rax, rax
    jz .done
    cmp ebx, 8
    jae .done
    mov ecx, ebx
    shl rcx, 5
    lea rdx, [rax + CTX_ATTRIBS + rcx]
    mov [rdx + ATTR_SIZE], r12d
    mov [rdx + ATTR_TYPE], r13d
    mov [rdx + ATTR_STRIDE], r14d
    mov [rdx + ATTR_OFFSET], r15
    mov ecx, [rax + CTX_BOUND_VBO]
    mov [rdx + ATTR_VBO], ecx
    mov dword [rax + CTX_HAS_ATTRIB_API], 1
.done:
    add rsp, 8
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    pret
pendfunc glVertexAttribPointer

pfunc glDrawArrays
    push rbx
    push r12
    push r13
    sub rsp, 24
    mov ebx, edi                ; mode
    mov r12d, esi               ; first
    mov r13d, edx               ; count
    call PLT.fgl_get_current_ctx
    test rax, rax
    jz .done
    mov rdi, rax
    mov esi, ebx
    xor edx, edx
    mov ecx, r12d
    mov r8d, r13d
    xor r9d, r9d
    mov qword [rsp], 0
    call PLT.fgl_submit_custom_draw
.done:
    add rsp, 24
    pop r13
    pop r12
    pop rbx
    pret
pendfunc glDrawArrays

include 'libgles2_fermi_p4a.inc'
include 'libgles2_fermi_p4b.inc'
