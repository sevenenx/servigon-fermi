; =============================================================================
; libgles2_draw_exp.inc - Triangle / Strip / Fan Expansion (libGLESv2)
; =============================================================================

; static uint32_t _expand_prims(params *p, uint32_t *tri_idx, uint32_t *max_v)
plfunc _expand_prims
    push rbx
    push r12
    push r13
    push r14
    push r15
    sub rsp, 24                 ; [rsp]=max_v_ptr, [rsp+8]=v0, [rsp+12]=a, [rsp+16]=b
    mov rbx, rdi                ; params
    mov r12, rsi                ; tri_idx
    mov [rsp], rdx              ; max_v_ptr
    xor r13d, r13d              ; n_idx = 0
    xor r14d, r14d              ; max_v = 0
    mov eax, [rbx]              ; mode
    cmp eax, GL_TRIANGLES
    je .tris
    cmp eax, GL_TRIANGLE_STRIP
    je .strip
    cmp eax, GL_TRIANGLE_FAN
    je .fan
    jmp .done
.tris:
    xor r15d, r15d              ; i = 0
.tl:
    lea eax, [r15d + 2]
    cmp eax, [rbx + 12]
    jge .done
    mov ecx, r15d
    call _get_vtx
    mov [rsp + 12], eax         ; a
    lea ecx, [r15d + 1]
    call _get_vtx
    mov [rsp + 16], eax         ; b
    lea ecx, [r15d + 2]
    call _get_vtx               ; d in eax
    mov ecx, [rsp + 12]
    mov edx, [rsp + 16]
    mov [r12 + r13*4], ecx
    mov [r12 + r13*4 + 4], edx
    mov [r12 + r13*4 + 8], eax
    add r13d, 3
    cmp ecx, r14d
    cmova r14d, ecx
    cmp edx, r14d
    cmova r14d, edx
    cmp eax, r14d
    cmova r14d, eax
    add r15d, 3
    jmp .tl
.strip:
    cmp dword [rbx + 12], 3
    jl .done
    xor r15d, r15d
.sl:
    lea eax, [r15d + 2]
    cmp eax, [rbx + 12]
    jge .done
    mov ecx, r15d
    call _get_vtx
    mov [rsp + 12], eax         ; a
    lea ecx, [r15d + 1]
    call _get_vtx
    mov [rsp + 16], eax         ; b
    lea ecx, [r15d + 2]
    call _get_vtx               ; d
    mov ecx, [rsp + 12]
    mov edx, [rsp + 16]
    test r15d, 1
    jz .s_even
    mov [r12 + r13*4], edx
    mov [r12 + r13*4 + 4], ecx
    jmp .s_d
.s_even:
    mov [r12 + r13*4], ecx
    mov [r12 + r13*4 + 4], edx
.s_d:
    mov [r12 + r13*4 + 8], eax
    add r13d, 3
    cmp ecx, r14d
    cmova r14d, ecx
    cmp edx, r14d
    cmova r14d, edx
    cmp eax, r14d
    cmova r14d, eax
    inc r15d
    jmp .sl
.fan:
    cmp dword [rbx + 12], 3
    jl .done
    xor ecx, ecx
    call _get_vtx
    mov [rsp + 8], eax          ; v0
    mov r14d, eax               ; max_v = v0
    mov r15d, 1
.fl:
    lea eax, [r15d + 1]
    cmp eax, [rbx + 12]
    jge .done
    mov ecx, r15d
    call _get_vtx
    mov [rsp + 16], eax         ; b
    lea ecx, [r15d + 1]
    call _get_vtx               ; d
    mov ecx, [rsp + 8]
    mov edx, [rsp + 16]
    mov [r12 + r13*4], ecx
    mov [r12 + r13*4 + 4], edx
    mov [r12 + r13*4 + 8], eax
    add r13d, 3
    cmp edx, r14d
    cmova r14d, edx
    cmp eax, r14d
    cmova r14d, eax
    inc r15d
    jmp .fl
.done:
    mov rdx, [rsp]
    mov [rdx], r14d
    mov eax, r13d
    add rsp, 24
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    pret
pendfunc _expand_prims
