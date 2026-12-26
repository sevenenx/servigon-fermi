; =============================================================================
; libegl_fermi_p2.inc - FBO Sync, Display & Initialize for libEGL.so.1
; =============================================================================

pfunc fgl_sync_fbo_to_tex
    push rbx
    push r12
    push r13
    sub rsp, 24                 ; [rsp]=&slot arg, [rsp+16]=slot
    test rdi, rdi
    jz .done
    test esi, esi
    jz .done
    cmp esi, FGL_MAX_FBOS
    jae .done
    mov rbx, rdi
    mov eax, esi
    imul rax, rax, SZ_FGL_FBO
    lea r12, [rbx + CTX_FBOS + rax]
    cmp dword [r12 + FBO_READY], 0
    je .done
    cmp dword [r12 + FBO_DIRTY], 0
    je .done
    mov eax, [r12 + FBO_TEX_ID]
    test eax, eax
    jz .done
    cmp eax, FGL_MAX_OBJS
    jae .done
    mov eax, [r12 + FBO_W]
    mov ecx, [r12 + FBO_H]
    imul rax, rcx
    shl rax, 2
    mov rdi, rax
    call PLT.malloc
    test rax, rax
    jz .done
    mov r13, rax
    mov rdi, [rbx + CTX_GPU]
    lea rsi, [r12 + FBO_ST3D]
    mov rdx, r13
    call PLT.fermi_3d_read_rgba
    mov dword [rsp + 16], 0
    mov rdi, [rbx + CTX_GPU]
    lea rsi, [rbx + CTX_ST3D]
    mov edx, [r12 + FBO_W]
    mov ecx, [r12 + FBO_H]
    mov r8, r13
    mov r9d, 1
    lea rax, [rsp + 16]
    mov [rsp], rax
    call PLT.fermi_3d_upload_tex
    test eax, eax
    jnz .free_tmp
    mov eax, [r12 + FBO_TEX_ID]
    shl rax, 4
    mov ecx, [rsp + 16]
    mov [rbx + CTX_TEXS + rax + TEX_SLOT], ecx
    mov dword [rbx + CTX_TEXS + rax + TEX_VALID], 1
.free_tmp:
    mov rdi, r13
    call PLT.free
    mov dword [r12 + FBO_DIRTY], 0
.done:
    add rsp, 24
    pop r13
    pop r12
    pop rbx
    pret
pendfunc fgl_sync_fbo_to_tex

pfunc eglGetDisplay
    push rbx
    sub rsp, 8
    mov rbx, rdi
    mov edi, 1
    mov esi, SZ_FEGL_DPY
    call PLT.calloc
    test rax, rax
    jz .done
    mov [rax + DPY_NATIVE], rbx
    test rbx, rbx
    jz .done
    cmp dword [rbx], FGBM_DEV_MAGIC
    jne .chk_wl
    mov dword [rax + DPY_IS_GBM], 1
    jmp .done
.chk_wl:
    mov rcx, [GOT.wl_display_interface]
    cmp [rbx], rcx
    jne .x11
    mov dword [rax + DPY_IS_WL], 1
    jmp .done
.x11:
    mov dword [rax + DPY_IS_X11], 1
.done:
    add rsp, 8
    pop rbx
    pret
pendfunc eglGetDisplay

pfunc eglInitialize
    test rsi, rsi
    jz .min
    mov dword [rsi], 1
.min:
    test rdx, rdx
    jz .ok
    mov dword [rdx], 4
.ok:
    mov eax, EGL_TRUE
    pret
pendfunc eglInitialize

include 'libegl_fermi_p2b.inc'
