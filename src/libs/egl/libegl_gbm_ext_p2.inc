; =============================================================================
; libegl_gbm_ext_p2.inc - eglCreateImage & eglDestroyImage* for libEGL.so.1
; =============================================================================

pfunc eglCreateImage
    cmp edx, EGL_LINUX_DMA_BUF_EXT
    jne .fail
    test r8, r8
    jz .fail
    xor edi, edi
    xor esi, esi
    xor edx, edx
    mov ecx, -1
    xor r9d, r9d
    xor r10d, r10d
.loop:
    mov rax, [r8]
    cmp rax, EGL_NONE
    je .call
    mov r11d, [r8 + 8]
    cmp rax, EGL_WIDTH
    cmove edi, r11d
    cmp rax, EGL_HEIGHT
    cmove esi, r11d
    cmp rax, EGL_LINUX_DRM_FOURCC_EXT
    cmove edx, r11d
    cmp rax, EGL_DMA_BUF_PLANE0_FD_EXT
    cmove ecx, r11d
    cmp rax, EGL_DMA_BUF_PLANE0_OFF_EXT
    cmove r9d, r11d
    cmp rax, EGL_DMA_BUF_PLANE0_PITCH_EXT
    cmove r10d, r11d
    add r8, 16
    jmp .loop
.call:
    mov r8d, r10d
    call _create_dmabuf_img
    pret
.fail:
    xor eax, eax
    pret
pendfunc eglCreateImage

pfunc eglDestroyImageKHR
    push rbx
    sub rsp, 8
    test rsi, rsi
    jz .false
    cmp dword [rsi + IMG_MAGIC], FEGL_IMG_MAGIC
    jne .false
    mov rbx, rsi
    mov rdi, [rbx + IMG_MAP_PTR]
    test rdi, rdi
    jz .cls
    mov rsi, [rbx + IMG_MAP_SIZE]
    call PLT.munmap
.cls:
    mov edi, [rbx + IMG_FD]
    test edi, edi
    js .fr
    call PLT.close
.fr:
    mov rdi, rbx
    call PLT.free
    mov eax, EGL_TRUE
    jmp .done
.false:
    xor eax, eax
.done:
    add rsp, 8
    pop rbx
    pret
pendfunc eglDestroyImageKHR

pfunc eglDestroyImage
    call eglDestroyImageKHR
    pret
pendfunc eglDestroyImage

include 'libegl_gbm_ext_p3.inc'
