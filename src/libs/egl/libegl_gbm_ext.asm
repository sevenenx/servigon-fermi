; =============================================================================
; libegl_gbm_ext.asm - Pure FASM2 EGL GBM Platform + DMA-BUF EGLImage Extension
; =============================================================================
format ELF64
include 'pic_abi.inc'
include 'gles2/gles2_defs.inc'
include 'egl_defs.inc'

extrn calloc
extrn malloc
extrn free
extrn mmap
extrn munmap
extrn dup
extrn close
extrn eglGetDisplay
extrn eglCreateWindowSurface
extrn fgl_get_current_ctx
extrn fermi_3d_upload_tex
extrn fermi_prime_init
extrn fermi_prime_present_xrgb

section '.text' executable align 16

pfunc eglGetPlatformDisplay
    mov rdi, rsi
    call PLT.eglGetDisplay
    pret
pendfunc eglGetPlatformDisplay

pfunc eglGetPlatformDisplayEXT
    mov rdi, rsi
    call PLT.eglGetDisplay
    pret
pendfunc eglGetPlatformDisplayEXT

pfunc eglCreatePlatformWindowSurface
    xor ecx, ecx
    call PLT.eglCreateWindowSurface
    pret
pendfunc eglCreatePlatformWindowSurface

pfunc eglCreatePlatformWindowSurfaceEXT
    call PLT.eglCreateWindowSurface
    pret
pendfunc eglCreatePlatformWindowSurfaceEXT

; static EGLImage _create_dmabuf_img(w, h, fourcc, fd, pitch, offset)
plfunc _create_dmabuf_img
    push rbx
    push r12
    push r13
    push r14
    push r15
    sub rsp, 24                 ; [rsp+0..20]=w,h,fourcc,fd,pitch,off
    test ecx, ecx
    js .fail
    test edi, edi
    jz .fail
    test esi, esi
    jz .fail
    test r8d, r8d
    jnz .have_p
    mov r8d, edi
    shl r8d, 2
.have_p:
    mov [rsp], edi
    mov [rsp + 4], esi
    mov [rsp + 8], edx
    mov [rsp + 12], ecx
    mov [rsp + 16], r8d
    mov [rsp + 20], r9d
    mov eax, r8d
    mov edx, esi
    imul rax, rdx
    mov edx, r9d
    add rax, rdx
    add rax, 4095
    and rax, -4096
    mov rbx, rax                ; sz
    xor edi, edi
    mov rsi, rbx
    mov edx, PROT_READ
    mov ecx, MAP_SHARED
    mov r8d, [rsp + 12]
    xor r9d, r9d
    call PLT.mmap
    cmp rax, -1
    je .fail
    mov r12, rax                ; p
    mov edi, 1
    mov esi, SZ_FEGL_IMG
    call PLT.calloc
    test rax, rax
    jnz .fill
    mov rdi, r12
    mov rsi, rbx
    call PLT.munmap
.fail:
    xor eax, eax
    jmp .done
.fill:
    mov r13, rax
    mov dword [r13 + IMG_MAGIC], FEGL_IMG_MAGIC
    mov eax, [rsp]
    mov [r13 + IMG_W], eax
    mov eax, [rsp + 4]
    mov [r13 + IMG_H], eax
    mov eax, [rsp + 8]
    mov [r13 + IMG_FOURCC], eax
    mov eax, [rsp + 16]
    mov [r13 + IMG_PITCH], eax
    mov eax, [rsp + 20]
    mov [r13 + IMG_OFFSET], eax
    mov edi, [rsp + 12]
    call PLT.dup
    mov [r13 + IMG_FD], eax
    mov [r13 + IMG_MAP_PTR], r12
    mov [r13 + IMG_MAP_SIZE], rbx
    mov rax, r13
.done:
    add rsp, 24
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    pret
pendfunc _create_dmabuf_img

pfunc eglCreateImageKHR
    cmp edx, EGL_LINUX_DMA_BUF_EXT
    jne .fail
    test r8, r8
    jz .fail
    xor edi, edi                ; w
    xor esi, esi                ; h
    xor edx, edx                ; fourcc
    mov ecx, -1                 ; fd
    xor r9d, r9d                ; off
    xor r10d, r10d              ; pitch
.loop:
    mov eax, [r8]
    cmp eax, EGL_NONE
    je .call
    mov r11d, [r8 + 4]
    cmp eax, EGL_WIDTH
    cmove edi, r11d
    cmp eax, EGL_HEIGHT
    cmove esi, r11d
    cmp eax, EGL_LINUX_DRM_FOURCC_EXT
    cmove edx, r11d
    cmp eax, EGL_DMA_BUF_PLANE0_FD_EXT
    cmove ecx, r11d
    cmp eax, EGL_DMA_BUF_PLANE0_OFF_EXT
    cmove r9d, r11d
    cmp eax, EGL_DMA_BUF_PLANE0_PITCH_EXT
    cmove r10d, r11d
    add r8, 8
    jmp .loop
.call:
    mov r8d, r10d
    call _create_dmabuf_img
    pret
.fail:
    xor eax, eax
    pret
pendfunc eglCreateImageKHR

include 'libegl_gbm_ext_p2.inc'
pic_noexec_stack
