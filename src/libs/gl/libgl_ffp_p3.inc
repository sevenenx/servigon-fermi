; =============================================================================
; libgl_ffp_p3.inc - Disable, DepthMask, Matrix Stack, Frustum, Ortho
; =============================================================================

pfunc glDisable
    push rbx
    sub rsp, 8
    mov ebx, edi
    call PLT.fglx_cur
    test rax, rax
    jz .r
    cmp ebx, GL_CULL_FACE
    je .b0
    cmp ebx, GL_BLEND
    je .b1
    cmp ebx, GL_DEPTH_TEST
    je .b2
    cmp ebx, GL_LIGHTING
    je .lit
    cmp ebx, GL_STENCIL_TEST
    jne .r
    mov rdi, rax
    call PLT.fgl_core_get
    test rax, rax
    jz .r
    mov dword [rax + CR_STEN], 0
    jmp .r
.b0: and dword [rax + CTX_FLAGS], -2
    jmp .r
.b1: and dword [rax + CTX_FLAGS], -3
    jmp .r
.b2: and dword [rax + CTX_FLAGS], -5
    jmp .r
.lit: mov dword [rax + CTX_LIT_ON], 0
.r: add rsp, 8
    pop rbx
    pret
pendfunc glDisable

pfunc glDepthMask
    push rbx
    sub rsp, 8
    movzx ebx, dil
    call PLT.fglx_cur
    test rax, rax
    jz .r
    test ebx, ebx
    jz .clr
    or dword [rax + CTX_FLAGS], 8
    jmp .r
.clr:
    and dword [rax + CTX_FLAGS], -9
.r: add rsp, 8
    pop rbx
    pret
pendfunc glDepthMask

pfunc glMatrixMode
    push rbx
    sub rsp, 8
    mov ebx, edi
    call PLT.fglx_cur
    test rax, rax
    jz .r
    mov [rax + CTX_MAT_MODE], ebx
.r: add rsp, 8
    pop rbx
    pret
pendfunc glMatrixMode

pfunc glLoadIdentity
    call PLT.fglx_cur
    test rax, rax
    jz .r
    mov rdi, rax
    call _cur_mat
    mov rdi, rax
    call fglx_cm_ident
.r: pret
pendfunc glLoadIdentity

pfunc glLoadMatrixf
    push rbx
    sub rsp, 8
    mov rbx, rdi
    call PLT.fglx_cur
    test rax, rax
    jz .r
    test rbx, rbx
    jz .r
    mov rdi, rax
    call _cur_mat
    movups xmm0, [rbx]
    movups xmm1, [rbx + 16]
    movups xmm2, [rbx + 32]
    movups xmm3, [rbx + 48]
    movups [rax], xmm0
    movups [rax + 16], xmm1
    movups [rax + 32], xmm2
    movups [rax + 48], xmm3
.r: add rsp, 8
    pop rbx
    pret
pendfunc glLoadMatrixf

pfunc glMultMatrixf
    push rbx
    sub rsp, 8
    mov rbx, rdi
    call PLT.fglx_cur
    test rax, rax
    jz .r
    test rbx, rbx
    jz .r
    mov rdi, rax
    call _cur_mat
    mov rdi, rax
    mov rsi, rax
    mov rdx, rbx
    call fglx_cm_mul
.r: add rsp, 8
    pop rbx
    pret
pendfunc glMultMatrixf

pfunc glPushMatrix
    call PLT.fglx_cur
    test rax, rax
    jz .r
    cmp dword [rax + CTX_MAT_MODE], GL_PROJECTION
    je .proj
    mov ecx, [rax + CTX_MV_TOP]
    cmp ecx, 31
    jge .r
    mov rdx, rcx
    shl rdx, 6
    lea rsi, [rax + CTX_MV + rdx]
    lea rdi, [rsi + 64]
    movups xmm0, [rsi]
    movups xmm1, [rsi + 16]
    movups xmm2, [rsi + 32]
    movups xmm3, [rsi + 48]
    movups [rdi], xmm0
    movups [rdi + 16], xmm1
    movups [rdi + 32], xmm2
    movups [rdi + 48], xmm3
    inc ecx
    mov [rax + CTX_MV_TOP], ecx
    pret
.proj:
    mov ecx, [rax + CTX_PROJ_TOP]
    cmp ecx, 15
    jge .r
    mov rdx, rcx
    shl rdx, 6
    lea rsi, [rax + CTX_PROJ + rdx]
    lea rdi, [rsi + 64]
    movups xmm0, [rsi]
    movups xmm1, [rsi + 16]
    movups xmm2, [rsi + 32]
    movups xmm3, [rsi + 48]
    movups [rdi], xmm0
    movups [rdi + 16], xmm1
    movups [rdi + 32], xmm2
    movups [rdi + 48], xmm3
    inc ecx
    mov [rax + CTX_PROJ_TOP], ecx
.r: pret
pendfunc glPushMatrix

pfunc glPopMatrix
    call PLT.fglx_cur
    test rax, rax
    jz .r
    cmp dword [rax + CTX_MAT_MODE], GL_PROJECTION
    je .proj
    mov ecx, [rax + CTX_MV_TOP]
    test ecx, ecx
    jle .r
    dec ecx
    mov [rax + CTX_MV_TOP], ecx
    pret
.proj:
    mov ecx, [rax + CTX_PROJ_TOP]
    test ecx, ecx
    jle .r
    dec ecx
    mov [rax + CTX_PROJ_TOP], ecx
.r: pret
pendfunc glPopMatrix
