; =============================================================================
; fermi_viewer_wl.asm - Pure FASM2 Double-Buffered Wayland wl_shm + xdg-shell
; =============================================================================
format ELF64
include 'pic_abi.inc'
include 'fermi_viewer_defs.inc'

extrn calloc
extrn free
extrn strcmp
extrn memcpy
extrn memfd_create
extrn ftruncate
extrn close
extrn mmap
extrn munmap
extrn wl_display_connect
extrn wl_display_disconnect
extrn wl_display_roundtrip
extrn wl_display_dispatch_pending
extrn wl_display_flush
extrn wl_proxy_get_version
extrn wl_proxy_marshal_flags
extrn wl_proxy_add_listener
extrn wl_proxy_destroy
extrn wl_registry_interface
extrn wl_compositor_interface
extrn wl_shm_interface
extrn wl_shm_pool_interface
extrn wl_buffer_interface
extrn wl_surface_interface
extrn wl_seat_interface
extrn wl_output_interface

section '.rodata' align 8
plobj k_memfd_name
    db 'fermi_wl_shm', 0
pendobj k_memfd_name
plobj k_app_id
    db 'fermi-viewer', 0
pendobj k_app_id

include 'fermi_viewer_xdg_str.inc'
include 'fermi_viewer_xdg_tbl.inc'

section '.text' executable align 16

; static void *wl_bind(reg, name, iface_ptr, ver)
plfunc wl_bind
    push rbx
    push r12
    push r13
    push r14
    mov rbx, rdi                ; reg
    mov r12d, esi               ; name
    mov r13, rdx                ; iface_ptr
    mov r14d, ecx               ; ver
    sub rsp, 32
    mov rax, [r13]              ; iface_ptr->name
    mov [rsp], rax
    mov eax, r14d
    mov [rsp + 8], rax
    mov qword [rsp + 16], 0
    mov rdi, rbx
    xor esi, esi                ; WL_REGISTRY_BIND
    mov rdx, r13
    mov ecx, r14d
    xor r8d, r8d
    mov r9d, r12d
    xor eax, eax
    call PLT.wl_proxy_marshal_flags
    add rsp, 32
    pop r14
    pop r13
    pop r12
    pop rbx
    pret
pendfunc wl_bind

; static void wl_destroy_op(proxy, opcode)
plfunc wl_destroy_op
    push rbx
    push r12
    mov rbx, rdi
    mov r12d, esi
    call PLT.wl_proxy_get_version
    mov rdi, rbx
    mov esi, r12d
    xor edx, edx
    mov ecx, eax
    mov r8d, WL_MARSHAL_FLAG_DESTROY
    xor eax, eax
    call PLT.wl_proxy_marshal_flags
    pop r12
    pop rbx
    pret
pendfunc wl_destroy_op

; static void wl_set_str(proxy, opcode, str)
plfunc wl_set_str
    push rbx
    push r12
    push r13
    sub rsp, 8
    mov rbx, rdi
    mov r12d, esi
    mov r13, rdx
    call PLT.wl_proxy_get_version
    mov rdi, rbx
    mov esi, r12d
    xor edx, edx
    mov ecx, eax
    xor r8d, r8d
    mov r9, r13
    xor eax, eax
    call PLT.wl_proxy_marshal_flags
    add rsp, 8
    pop r13
    pop r12
    pop rbx
    pret
pendfunc wl_set_str

; Callbacks
plfunc wl_cb_wm_ping
    push rbx
    push r12
    mov rbx, rsi                ; wm
    mov r12d, edx               ; serial
    mov rdi, rbx
    call PLT.wl_proxy_get_version
    mov rdi, rbx
    mov esi, XDG_WM_BASE_PONG
    xor edx, edx
    mov ecx, eax
    xor r8d, r8d
    mov r9d, r12d
    xor eax, eax
    call PLT.wl_proxy_marshal_flags
    pop r12
    pop rbx
    pret
pendfunc wl_cb_wm_ping

include 'fermi_viewer_wl_p1b.inc'
