; =============================================================================
; libgles2_draw_p3.inc - Scratch VRAM Upload & Draw Queueing (libGLESv2)
; =============================================================================

    mov rax, [rbx + CTX_SCRATCH_VBO_VA]
    add rax, [rbx + CTX_SCRATCH_VBO_POS]
    mov [rsp + 56], rax         ; v_va
    mov rcx, [rbx + CTX_SCRATCH_IBO_VA]
    add rcx, [rbx + CTX_SCRATCH_IBO_POS]
    mov [rsp + 64], rcx         ; i_va
    mov rdi, [rbx + CTX_GPU]
    mov rsi, rax
    mov rdx, [rsp + 72]
    mov rcx, [rsp + 40]
    call PLT.fermi_write
    mov rdi, [rbx + CTX_GPU]
    mov rsi, [rsp + 64]
    mov rdx, r14
    mov rcx, [rsp + 48]
    call PLT.fermi_write
    mov rax, [rbx + CTX_SCRATCH_VBO_POS]
    add rax, [rsp + 40]
    add rax, 255
    and rax, -256
    mov [rbx + CTX_SCRATCH_VBO_POS], rax
    mov rax, [rbx + CTX_SCRATCH_IBO_POS]
    add rax, [rsp + 48]
    add rax, 255
    and rax, -256
    mov [rbx + CTX_SCRATCH_IBO_POS], rax
    mov rdi, [rsp + 72]
    call PLT.free
    mov rdi, r14
    call PLT.free
    ; Queue custom 0x9197 draw with snapshot of VP/FP CB0
    mov r15d, [rbx + CTX_N_CDRAWS]
    lea eax, [r15d + 1]
    mov [rbx + CTX_N_CDRAWS], eax
    imul rax, r15, SZ_FERMI_3D_DRW
    lea r13, [rbx + CTX_CDRAWS + rax] ; dr
    mov rdi, r13
    xor eax, eax
    mov ecx, SZ_FERMI_3D_DRW / 8 ; 12 qwords
    rep stosq
    mov rax, r15
    shl rax, 8                  ; di * 256
    lea r14, [rbx + CTX_CCB_VP + rax]
    mov rdi, r14
    lea rsi, [r12 + PROG_VP_CB0]
    mov ecx, 32                 ; 256B
    rep movsq
    mov rax, r15
    shl rax, 8
    lea rdi, [rbx + CTX_CCB_FP + rax]
    mov [rsp + 72], rdi         ; save ccb_fp[di]
    lea rsi, [r12 + PROG_FP_CB0]
    mov ecx, 32                 ; 256B
    rep movsq
    mov rax, [rsp + 56]
    mov [r13 + DRW_MESH + MESH_V_VA], rax
    mov eax, [rsp + 40]
    mov [r13 + DRW_MESH + MESH_V_BYTES], eax
    mov rax, [rsp + 64]
    mov [r13 + DRW_MESH + MESH_I_VA], rax
    mov eax, [rsp + 48]
    mov [r13 + DRW_MESH + MESH_I_BYTES], eax
    mov eax, [rsp + 36]
    mov [r13 + DRW_MESH + MESH_I_COUNT], eax
    mov eax, [r12 + PROG_VP_OFF]
    mov [r13 + DRW_VP_OFF], eax
    mov eax, [r12 + PROG_VP_GPR]
    mov [r13 + DRW_VP_GPR], eax
    mov eax, [r12 + PROG_FP_OFF]
    mov [r13 + DRW_FP_OFF], eax
    mov eax, [r12 + PROG_FP_GPR]
    mov [r13 + DRW_FP_GPR], eax
    mov [r13 + DRW_VP_CB0], r14
    mov dword [r13 + DRW_VP_CB0_W], 64
    mov rax, [rsp + 72]
    mov [r13 + DRW_FP_CB0], rax
    mov dword [r13 + DRW_FP_CB0_W], 64
    mov dword [r13 + DRW_V_STRIDE], 64
    mov eax, [rbx + CTX_DEFAULT_TEX]
    mov ecx, [rbx + CTX_BOUND_TEX]
    test ecx, ecx
    jz .set_tex
    shl rcx, 4
    cmp dword [rbx + CTX_TEXS + rcx + TEX_VALID], 0
    je .set_tex
    mov eax, [rbx + CTX_TEXS + rcx + TEX_SLOT]
.set_tex:
    mov [r13 + DRW_TEX_SLOT], eax
    mov eax, [rbx + CTX_FLAGS]
    mov [r13 + DRW_FLAGS], eax
    mov dword [rbx + CTX_DIRTY], 1
