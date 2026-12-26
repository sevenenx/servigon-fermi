; =============================================================================
; libglx_fermi_p5.inc - glXSwapBuffers (Tiled->GTT Fast Path) & DestroyContext
; =============================================================================

pfunc glXSwapBuffers
    push rbx
    push r12
    sub rsp, 48
    mov r12, rdi                ; dpy
    mov rbx, [g_glx_cur]
    test rbx, rbx
    jz .done
    cmp dword [rbx + CTX_ST3D_RDY], 0
    je .done
    cmp dword [rbx + CTX_DIRTY], 0
    je .do_fl
    cmp qword [rbx + CTX_CORE], 0
    je .do_fl
    cmp dword [rbx + CTX_N_DRAWS], 0
    jne .do_fl
    mov rdi, rbx
    xor esi, esi
    call PLT.fgl_core_flush
    jmp .chk_pres
.do_fl:
    mov rdi, rbx
    call fglx_flush_frame
.chk_pres:
    cmp dword [rbx + CTX_USE_XSHM], 0
    je .done
    cmp dword [rbx + CTX_PRIME + PM_READY], 0
    je .done
    test r12, r12
    jz .done
    cmp dword [rbx + CTX_RT_DIRTY], 0
    je .pres_lin
    cmp dword [rbx + CTX_PRIME + PM_TURBO_GTT], 0
    je .detile_lin
    mov rdi, [rbx + CTX_GPU]
    lea rsi, [rbx + CTX_PRIME]
    mov edx, FERMI_VA_TILED_RT
    xor ecx, ecx
    mov rax, [rbx + CTX_XIMG]
    mov r8, [rax + XIMG_DATA]
    call PLT.fermi_prime_present_tiled_xrgb
    jmp .put_img
.detile_lin:
    mov rdi, [rbx + CTX_GPU]
    mov esi, FERMI_VA_TILED_RT
    mov rdx, [rbx + CTX_ST3D + ST3D_FB_VA]
    mov ecx, [rbx + CTX_RT_W]
    mov r8d, [rbx + CTX_WIN_H]
    mov r9d, 4
    mov qword [rsp], 0
    call PLT.fermi_adv_detile_rt
    mov dword [rbx + CTX_RT_DIRTY], 0
.pres_lin:
    mov rdi, [rbx + CTX_GPU]
    lea rsi, [rbx + CTX_PRIME]
    mov rdx, [rbx + CTX_ST3D + ST3D_FB_VA]
    mov rax, [rbx + CTX_XIMG]
    mov rcx, [rax + XIMG_DATA]
    call PLT.fermi_prime_present_xrgb
.put_img:
    mov rdi, r12
    mov rsi, [rbx + CTX_WIN]
    mov rdx, [rbx + CTX_XGC]
    mov rcx, [rbx + CTX_XIMG]
    xor r8d, r8d
    xor r9d, r9d
    mov qword [rsp], 0
    mov qword [rsp + 8], 0
    mov eax, [rbx + CTX_WIN_W]
    mov [rsp + 16], rax
    mov eax, [rbx + CTX_WIN_H]
    mov [rsp + 24], rax
    mov qword [rsp + 32], 0
    call PLT.XShmPutImage
    mov rdi, r12
    call PLT.XFlush
.done:
    add rsp, 48
    pop r12
    pop rbx
    pret
pendfunc glXSwapBuffers

pfunc glXDestroyContext
    push rbx
    sub rsp, 8
    test rsi, rsi
    jz .done
    mov rbx, rsi
    cmp [g_glx_cur], rbx
    jne .no_clr
    mov qword [g_glx_cur], 0
.no_clr:
    mov rdi, rbx
    call _xshm_free
    mov rdi, rbx
    call PLT.fgl_core_destroy
    mov rdi, [rbx + CTX_GPU]
    lea rsi, [rbx + CTX_PRIME]
    call PLT.fermi_prime_fini
    mov rdi, [rbx + CTX_RAW_BUF]
    call PLT.free
    mov rdi, [rbx + CTX_REC_V]
    call PLT.free
    mov rdi, [rbx + CTX_GPU]
    call PLT.fermi_close
    mov rdi, rbx
    call PLT.free
.done:
    add rsp, 8
    pop rbx
    pret
pendfunc glXDestroyContext
