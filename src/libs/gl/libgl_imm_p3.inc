; =============================================================================
; libgl_imm_p3.inc - glNormal/Color/TexCoord/Vertex Immediate Attributes
; =============================================================================

pfunc glNormal3f
    sub rsp, 16
    movss [rsp], xmm0
    movss [rsp + 4], xmm1
    movss [rsp + 8], xmm2
    call PLT.fglx_cur
    test rax, rax
    jz .r
    mov ecx, [rsp]
    mov [rax + CTX_CUR_NRM], ecx
    mov ecx, [rsp + 4]
    mov [rax + CTX_CUR_NRM + 4], ecx
    mov ecx, [rsp + 8]
    mov [rax + CTX_CUR_NRM + 8], ecx
.r: add rsp, 16
    pret
pendfunc glNormal3f

pfunc glColor3f
    sub rsp, 16
    movss [rsp], xmm0
    movss [rsp + 4], xmm1
    movss [rsp + 8], xmm2
    mov dword [rsp + 12], 0x3F800000
    call PLT.fglx_cur
    test rax, rax
    jz .r
    movups xmm0, [rsp]
    movups [rax + CTX_CUR_COL], xmm0
.r: add rsp, 16
    pret
pendfunc glColor3f

pfunc glColor4f
    sub rsp, 16
    movss [rsp], xmm0
    movss [rsp + 4], xmm1
    movss [rsp + 8], xmm2
    movss [rsp + 12], xmm3
    call PLT.fglx_cur
    test rax, rax
    jz .r
    movups xmm0, [rsp]
    movups [rax + CTX_CUR_COL], xmm0
.r: add rsp, 16
    pret
pendfunc glColor4f

pfunc glColor3fv
    test rdi, rdi
    jz .r
    movss xmm0, [rdi]
    movss xmm1, [rdi + 4]
    movss xmm2, [rdi + 8]
    call glColor3f
.r: pret
pendfunc glColor3fv

pfunc glColor4fv
    test rdi, rdi
    jz .r
    movss xmm0, [rdi]
    movss xmm1, [rdi + 4]
    movss xmm2, [rdi + 8]
    movss xmm3, [rdi + 12]
    call glColor4f
.r: pret
pendfunc glColor4fv

pfunc glTexCoord2f
    sub rsp, 16
    movss [rsp], xmm0
    movss [rsp + 4], xmm1
    call PLT.fglx_cur
    test rax, rax
    jz .r
    mov ecx, [rsp]
    mov [rax + CTX_CUR_UV], ecx
    mov ecx, [rsp + 4]
    mov [rax + CTX_CUR_UV + 4], ecx
.r: add rsp, 16
    pret
pendfunc glTexCoord2f

pfunc glVertex3f
    sub rsp, 80                 ; [0..63]=v, [64..75]=x,y,z
    movss [rsp + 64], xmm0
    movss [rsp + 68], xmm1
    movss [rsp + 72], xmm2
    call PLT.fglx_cur
    test rax, rax
    jz .r
    cmp dword [rax + CTX_IN_BEGIN], 0
    je .r
    mov ecx, [rsp + 64]
    mov [rsp + 0], ecx
    mov ecx, [rsp + 68]
    mov [rsp + 4], ecx
    mov ecx, [rsp + 72]
    mov [rsp + 8], ecx
    mov dword [rsp + 12], 0x3F800000
    mov ecx, [rax + CTX_CUR_NRM]
    mov [rsp + 16], ecx
    mov ecx, [rax + CTX_CUR_NRM + 4]
    mov [rsp + 20], ecx
    mov ecx, [rax + CTX_CUR_NRM + 8]
    mov [rsp + 24], ecx
    mov dword [rsp + 28], 0
    movups xmm0, [rax + CTX_CUR_COL]
    movups [rsp + 32], xmm0
    mov rcx, [rax + CTX_CUR_UV]
    mov [rsp + 48], rcx
    mov qword [rsp + 56], 0
    mov rdi, rax
    mov rsi, rsp
    call _push_v
.r: add rsp, 80
    pret
pendfunc glVertex3f

pfunc glVertex2f
    pxor xmm2, xmm2
    call glVertex3f
    pret
pendfunc glVertex2f

pfunc glVertex3d
    cvtsd2ss xmm0, xmm0
    cvtsd2ss xmm1, xmm1
    cvtsd2ss xmm2, xmm2
    call glVertex3f
    pret
pendfunc glVertex3d

include 'libgl_imm_p3b.inc'
include 'libgl_imm_p4.inc'
