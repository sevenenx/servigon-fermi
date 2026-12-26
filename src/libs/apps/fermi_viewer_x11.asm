; =============================================================================
; fermi_viewer_x11.asm - Pure FASM2 Native X11 XShm Automatic Fallback Presenter
; =============================================================================
format ELF64
include 'pic_abi.inc'
include 'fermi_viewer_defs.inc'

extrn calloc
extrn free
extrn memcpy
extrn shmget
extrn shmat
extrn shmctl
extrn shmdt
extrn XOpenDisplay
extrn XCloseDisplay
extrn XDefaultScreen
extrn XRootWindow
extrn XDefaultVisual
extrn XDefaultDepth
extrn XCreateSimpleWindow
extrn XInternAtom
extrn XSetWMProtocols
extrn XSelectInput
extrn XStoreName
extrn XMapWindow
extrn XCreateGC
extrn XFreeGC
extrn XDestroyWindow
extrn XFlush
extrn XCreateImage
extrn XPutImage
extrn XPending
extrn XNextEvent
extrn XShmQueryExtension
extrn XShmCreateImage
extrn XShmAttach
extrn XShmDetach
extrn XShmPutImage

section '.rodata' align 8
plobj k_wm_del
    db 'WM_DELETE_WINDOW', 0
pendobj k_wm_del

section '.text' executable align 16

; fv_win_t *fv_x11_open(width, height, title)
; Locals (5 callee=40B, sub rsp, 40 -> 80B aligned):
;  [rsp+0]=w, [rsp+4]=h, [rsp+8]=title, [rsp+16]=vis, [rsp+24]=depth
pfunc fv_x11_open
    push rbx
    push r12
    push r13
    push r14
    push r15
    sub rsp, 40
    mov [rsp], edi
    mov [rsp + 4], esi
    mov [rsp + 8], rdx
    xor edi, edi
    call PLT.XOpenDisplay
    test rax, rax
    jz .ret_null
    mov r12, rax                ; dpy
    mov edi, 1
    mov esi, SZ_X11_WIN
    call PLT.calloc
    test rax, rax
    jnz .got_w
    mov rdi, r12
    call PLT.XCloseDisplay
    jmp .ret_null
.got_w:
    mov rbx, rax                ; w
    mov rdi, r12
    call PLT.XDefaultScreen
    mov r13d, eax               ; scr
    mov rdi, r12
    mov esi, r13d
    call PLT.XDefaultVisual
    mov [rsp + 16], rax         ; vis
    mov rdi, r12
    mov esi, r13d
    call PLT.XDefaultDepth
    mov [rsp + 24], eax         ; depth
    mov [rbx + X1_DPY], r12
    mov eax, [rsp]
    mov [rbx + X1_W], eax
    mov eax, [rsp + 4]
    mov [rbx + X1_H], eax
    mov rdi, r12
    mov esi, r13d
    call PLT.XRootWindow
    sub rsp, 32
    mov qword [rsp], 0
    mov qword [rsp + 8], 0
    mov qword [rsp + 16], 0
    mov rdi, r12
    mov rsi, rax
    mov edx, 40
    mov ecx, 40
    mov r8d, [rsp + 32]
    mov r9d, [rsp + 36]
    call PLT.XCreateSimpleWindow
    add rsp, 32
    mov [rbx + X1_WIN], rax
    mov rdi, r12
    lea rsi, [k_wm_del]
    xor edx, edx
    call PLT.XInternAtom
    mov [rbx + X1_WM_DEL], rax
    mov rdi, r12
    mov rsi, [rbx + X1_WIN]
    lea rdx, [rbx + X1_WM_DEL]
    mov ecx, 1
    call PLT.XSetWMProtocols
    mov rdi, r12
    mov rsi, [rbx + X1_WIN]
    mov edx, X11_EVENT_MASK
    call PLT.XSelectInput
    mov rdi, r12
    mov rsi, [rbx + X1_WIN]
    mov rdx, [rsp + 8]
    call PLT.XStoreName
    mov rdi, r12
    mov rsi, [rbx + X1_WIN]
    call PLT.XMapWindow
    mov rdi, r12
    mov rsi, [rbx + X1_WIN]
    xor edx, edx
    xor ecx, ecx
    call PLT.XCreateGC
    mov [rbx + X1_GC], rax
    ; Try XShm
    mov rdi, r12
    call PLT.XShmQueryExtension
    test eax, eax
    jz .fallback
    sub rsp, 16
    mov eax, [rsp + 16]
    mov [rsp], rax
    mov eax, [rsp + 20]
    mov [rsp + 8], rax
    mov rdi, r12
    mov rsi, [rsp + 16 + 16]    ; vis
    mov edx, [rsp + 16 + 24]    ; depth
    mov ecx, X11_ZPIXMAP
    xor r8d, r8d
    lea r9, [rbx + X1_SHMINFO]
    call PLT.XShmCreateImage
    add rsp, 16
    mov [rbx + X1_IMG], rax
    test rax, rax
    jz .fallback
    movsxd rsi, dword [rax + XIMG_BPL]
    mov ecx, [rsp + 4]          ; height
    imul rsi, rcx
    mov edi, IPC_PRIVATE
    mov edx, IPC_CREAT_0600
    call PLT.shmget
    mov [rbx + X1_SHM_ID], eax
    test eax, eax
    js .fallback
    mov edi, eax
    xor esi, esi
    xor edx, edx
    call PLT.shmat
    mov [rbx + X1_SHM_ADDR], rax
    mov rcx, [rbx + X1_IMG]
    mov [rcx + XIMG_DATA], rax
    mov dword [rbx + X1_SHM_RO], 0
    cmp rax, -1
    je .fallback
    mov rdi, r12
    lea rsi, [rbx + X1_SHMINFO]
    call PLT.XShmAttach
    test eax, eax
    jz .fallback
    mov edi, [rbx + X1_SHM_ID]
    mov esi, IPC_RMID
    xor edx, edx
    call PLT.shmctl
    mov dword [rbx + X1_USE_SHM], 1
    jmp .flush

include 'fermi_viewer_x11_p2.inc'
