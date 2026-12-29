; =============================================================================
; libwayland_egl_fermi.asm - 100% Pure FASM2 Drop-in libwayland-egl.so.1
; Standard Wayland-EGL window ABI for Firefox WebRender / GTK4 / WebGL 2!
; Layout (40B): [0]=version(3), [4]=width, [8]=height, [12]=dx, [16]=dy,
;               [20]=attached_w, [24]=attached_h, [32]=wl_surface*
; =============================================================================
format ELF64
include 'pic_abi.inc'

extrn calloc
extrn free

section '.text' executable align 16

; struct wl_egl_window *wl_egl_window_create(struct wl_surface *surface, int width, int height)
pfunc wl_egl_window_create
    push rbx
    push r12
    push r13
    sub rsp, 8
    test esi, esi
    jle .null
    test edx, edx
    jle .null
    mov rbx, rdi
    mov r12d, esi
    mov r13d, edx
    mov edi, 1
    mov esi, 48
    call PLT.calloc
    test rax, rax
    jz .null
    mov qword [rax + 0], 3      ; version = 3 (Wayland 1.15+ ABI)
    mov [rax + 8], r12d         ; width
    mov [rax + 12], r13d        ; height
    mov [rax + 24], r12d        ; attached_width
    mov [rax + 28], r13d        ; attached_height
    mov [rax + 32], rbx         ; wl_surface*
    jmp .ret
.null:
    xor eax, eax
.ret:
    add rsp, 8
    pop r13
    pop r12
    pop rbx
    pret
pendfunc wl_egl_window_create

; void wl_egl_window_destroy(struct wl_egl_window *win)
pfunc wl_egl_window_destroy
    test rdi, rdi
    jz .r
    call PLT.free
.r: pret
pendfunc wl_egl_window_destroy

; void wl_egl_window_resize(win, width, height, dx, dy)
pfunc wl_egl_window_resize
    test rdi, rdi
    jz .r
    test esi, esi
    jle .r
    test edx, edx
    jle .r
    mov [rdi + 8], esi
    mov [rdi + 12], edx
    mov [rdi + 16], ecx
    mov [rdi + 20], r8d
    mov [rdi + 24], esi
    mov [rdi + 28], edx
.r: pret
pendfunc wl_egl_window_resize

; void wl_egl_window_get_attached_size(win, int *width, int *height)
pfunc wl_egl_window_get_attached_size
    test rdi, rdi
    jz .r
    test rsi, rsi
    jz .h
    mov eax, [rdi + 24]
    mov [rsi], eax
.h: test rdx, rdx
    jz .r
    mov eax, [rdi + 28]
    mov [rdx], eax
.r: pret
pendfunc wl_egl_window_get_attached_size

pic_noexec_stack
