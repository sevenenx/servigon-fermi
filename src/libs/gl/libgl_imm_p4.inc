; =============================================================================
; libgl_imm_p4.inc - OpenGL VRAM-Resident Display Lists (Gen/Delete/New/End/Call)
; =============================================================================

pfunc glGenLists
    push rbx
    sub rsp, 8
    mov ebx, edi
    call PLT.fglx_cur
    test rax, rax
    jz .z
    test ebx, ebx
    jle .z
    mov ecx, [rax + CTX_NEXT_LIST]
    lea edx, [ecx + ebx]
    cmp edx, FGLX_MAX_LISTS
    jae .z
    mov [rax + CTX_NEXT_LIST], edx
    mov eax, ecx
    jmp .r
.z: xor eax, eax
.r: add rsp, 8
    pop rbx
    pret
pendfunc glGenLists

pfunc glDeleteLists
    push rbx
    push r12
    push r13
    push r14
    mov r12d, edi               ; list
    mov r13d, esi               ; range
    call PLT.fglx_cur
    test rax, rax
    jz .r
    mov rbx, rax
    xor r14d, r14d              ; i
.l: cmp r14d, r13d
    jge .r
    lea eax, [r12d + r14d]
    test eax, eax
    jz .n
    cmp eax, FGLX_MAX_LISTS
    jae .n
    imul rcx, rax, SZ_LIST
    lea rcx, [rbx + CTX_LISTS + rcx]
    mov rsi, [rcx + LS_VA]
    test rsi, rsi
    jz .n
    push rcx
    sub rsp, 8
    mov rdi, [rbx + CTX_GPU]
    call PLT.fermi_free
    add rsp, 8
    pop rdi
    xor esi, esi
    mov edx, SZ_LIST
    call PLT.memset
.n: inc r14d
    jmp .l
.r: pop r14
    pop r13
    pop r12
    pop rbx
    pret
pendfunc glDeleteLists

pfunc glNewList
    push rbx
    push r12
    mov ebx, edi
    mov r12d, esi
    call PLT.fglx_cur
    test rax, rax
    jz .r
    test ebx, ebx
    jz .r
    cmp ebx, FGLX_MAX_LISTS
    jae .r
    mov [rax + CTX_CUR_LIST], ebx
    xor ecx, ecx
    cmp r12d, GL_COMPILE_AND_EXECUTE
    sete cl
    mov [rax + CTX_LIST_EXEC], ecx
    mov dword [rax + CTX_LIST_HMAT], 0
    mov dword [rax + CTX_REC_N], 0
.r: pop r12
    pop rbx
    pret
pendfunc glNewList

pfunc glEndList
    push rbx
    push r12
    push r13
    sub rsp, 8
    call PLT.fglx_cur
    test rax, rax
    jz .r
    mov ebx, [rax + CTX_CUR_LIST]
    test ebx, ebx
    jz .r
    mov r12, rax                ; c
    mov dword [r12 + CTX_CUR_LIST], 0
    imul rax, rbx, SZ_LIST
    lea rbx, [r12 + CTX_LISTS + rax] ; ls
    mov rsi, [rbx + LS_VA]
    test rsi, rsi
    jz .zls
    mov rdi, [r12 + CTX_GPU]
    call PLT.fermi_free
.zls:
    mov rdi, rbx
    xor esi, esi
    mov edx, SZ_LIST
    call PLT.memset
    mov eax, [r12 + CTX_REC_N]
    test eax, eax
    jz .clr_rec
    mov r13, rax
    shl r13, 6                  ; vb = rec_n * 64
    mov rdi, [r12 + CTX_GPU]
    mov rsi, r13
    mov edx, 256
    xor ecx, ecx
    call PLT.fermi_alloc
    mov [rbx + LS_VA], rax
    test rax, rax
    jz .clr_rec
    mov rdi, [r12 + CTX_GPU]
    mov rsi, rax
    mov rdx, [r12 + CTX_REC_V]
    mov rcx, r13
    call PLT.fermi_write
    mov [rbx + LS_VBY], r13d
    mov eax, [r12 + CTX_REC_N]
    mov [rbx + LS_VCNT], eax
    movups xmm0, [r12 + CTX_LIST_MAT]
    movups [rbx + LS_MAT], xmm0
    mov eax, [r12 + CTX_LIST_HMAT]
    mov [rbx + LS_HMAT], eax
    mov dword [rbx + LS_VALID], 1
.clr_rec:
    mov dword [r12 + CTX_REC_N], 0
    cmp dword [r12 + CTX_LIST_EXEC], 0
    je .r
    cmp dword [rbx + LS_VALID], 0
    je .r
    xor r8d, r8d
    cmp dword [rbx + LS_HMAT], 0
    je .q
    lea r8, [rbx + LS_MAT]
.q: mov rdi, r12
    mov rsi, [rbx + LS_VA]
    mov edx, [rbx + LS_VBY]
    mov ecx, [rbx + LS_VCNT]
    call fglx_queue_vbo
.r: add rsp, 8
    pop r13
    pop r12
    pop rbx
    pret
pendfunc glEndList

pfunc glCallList
    push rbx
    sub rsp, 8
    mov ebx, edi
    call PLT.fglx_cur
    test rax, rax
    jz .r
    test ebx, ebx
    jz .r
    cmp ebx, FGLX_MAX_LISTS
    jae .r
    imul rcx, rbx, SZ_LIST
    lea rcx, [rax + CTX_LISTS + rcx]
    cmp dword [rcx + LS_VALID], 0
    je .r
    xor r8d, r8d
    cmp dword [rcx + LS_HMAT], 0
    je .q
    lea r8, [rcx + LS_MAT]
.q: mov rdi, rax
    mov rsi, [rcx + LS_VA]
    mov edx, [rcx + LS_VBY]
    mov ecx, [rcx + LS_VCNT]
    call fglx_queue_vbo
.r: add rsp, 8
    pop rbx
    pret
pendfunc glCallList
