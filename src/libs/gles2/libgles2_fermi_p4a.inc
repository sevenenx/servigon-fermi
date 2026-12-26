; =============================================================================
; libgles2_fermi_p4a.inc - glDrawElements (Custom JIT + Legacy G5 Queue)
; =============================================================================

pfunc glDrawElements
    push rbx
    push r12
    push r13
    push r14
    push r15
    sub rsp, 24
    mov ebx, edi                ; mode
    mov r12d, esi               ; count
    mov r13d, edx               ; type
    mov r14, rcx                ; indices
    call PLT.fgl_get_current_ctx
    test rax, rax
    jz .done
    mov r15, rax                ; c
    cmp dword [r15 + CTX_HAS_ATTRIB_API], 0
    je .legacy
    mov eax, [r15 + CTX_CUR_PROG]
    test eax, eax
    jz .legacy
    imul rax, rax, SZ_FGL_PROG
    cmp dword [r15 + CTX_PROGS + rax + PROG_USE_CUSTOM], 0
    je .legacy
    mov rdi, r15
    mov esi, ebx
    mov edx, 1
    xor ecx, ecx
    mov r8d, r12d
    mov r9d, r13d
    mov [rsp], r14
    call PLT.fgl_submit_custom_draw
    jmp .done
.legacy:
    mov eax, [r15 + CTX_N_QUEUE]
    cmp eax, 32
    jae .done
    mov ecx, [r15 + CTX_BOUND_VBO]
    test ecx, ecx
    jz .done
    mov edx, [r15 + CTX_BOUND_IBO]
    test edx, edx
    jz .done
    lea r8d, [rax + 1]
    mov [r15 + CTX_N_QUEUE], r8d
    imul rax, rax, SZ_FERMI_3D_OBJ
    lea rbx, [r15 + CTX_QUEUE + rax]
    mov rdi, rbx
    xor eax, eax
    mov ecx, 24                 ; 192 / 8
    rep stosq
    mov eax, [r15 + CTX_BOUND_VBO]
    imul rax, rax, SZ_FGL_BUF
    mov r8, [r15 + CTX_BUFS + rax + BUF_GPU_VA]
    mov [rbx + OBJ_MESH + MESH_V_VA], r8
    mov r8d, [r15 + CTX_BUFS + rax + BUF_SIZE]
    mov [rbx + OBJ_MESH + MESH_V_BYTES], r8d
    mov eax, [r15 + CTX_BOUND_IBO]
    imul rax, rax, SZ_FGL_BUF
    mov r8, [r15 + CTX_BUFS + rax + BUF_GPU_VA]
    mov [rbx + OBJ_MESH + MESH_I_VA], r8
    mov r8d, [r15 + CTX_BUFS + rax + BUF_SIZE]
    mov [rbx + OBJ_MESH + MESH_I_BYTES], r8d
    mov [rbx + OBJ_MESH + MESH_I_COUNT], r12d
    lea rsi, [r15 + CTX_U_MVP]
    lea rdi, [rbx + OBJ_MVP]
    mov ecx, 16                 ; 128B (u_mvp + u_model)
    rep movsq
    mov eax, [r15 + CTX_U_AMBIENT]
    mov [rbx + OBJ_AMBIENT], eax
    mov eax, [r15 + CTX_U_DIFFUSE]
    mov [rbx + OBJ_DIFFUSE], eax
    mov eax, [r15 + CTX_U_SPECULAR]
    mov [rbx + OBJ_SPECULAR], eax
    mov eax, [r15 + CTX_U_TEX_WEIGHT]
    mov [rbx + OBJ_TEX_WEIGHT], eax
    mov eax, [r15 + CTX_U_ALPHA]
    mov [rbx + OBJ_ALPHA], eax
    mov eax, [r15 + CTX_DEFAULT_TEX]
    mov ecx, [r15 + CTX_BOUND_TEX]
    test ecx, ecx
    jz .set_tex
    shl rcx, 4
    cmp dword [r15 + CTX_TEXS + rcx + TEX_VALID], 0
    je .set_tex
    mov eax, [r15 + CTX_TEXS + rcx + TEX_SLOT]
.set_tex:
    mov [rbx + OBJ_TEX_SLOT], eax
    mov eax, [r15 + CTX_FLAGS]
    mov [rbx + OBJ_FLAGS], eax
    mov dword [r15 + CTX_DIRTY], 1
.done:
    add rsp, 24
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    pret
pendfunc glDrawElements
