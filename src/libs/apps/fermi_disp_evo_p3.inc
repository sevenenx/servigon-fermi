; fermi_disp_evo_p3.inc - fevo_run_scanout_test implementation

; int fevo_run_scanout_test(gpu, m, sor_idx, sink_connected, rep)
; Locals (5 callee=40B, sub rsp, 824 -> 864B aligned):
;  [rsp+0..511]=core_pb[128], [rsp+512..767]=base_pb[64], [rsp+768]=cap(4),
;  [rsp+772]=sor_idx(4), [rsp+776]=sink_conn(4), [rsp+780]=pitch(4),
;  [rsp+784]=fsz(8), [rsp+792]=evo_pb_va(8), [rsp+800]=pix_bytes(8), [rsp+808]=tmp(8)
pfunc fevo_run_scanout_test
    push rbx
    push r12
    push r13
    push r14
    push r15
    sub rsp, 824
    test rdi, rdi
    jz .e1
    test rsi, rsi
    jz .e1
    test r8, r8
    jz .e1
    mov rbx, rdi                ; gpu
    mov r12, rsi                ; m
    mov [rsp + 772], edx        ; sor_idx
    mov [rsp + 776], ecx        ; sink_connected
    mov r13, r8                 ; rep
    mov rdi, r13
    xor esi, esi
    mov edx, SZ_FEVO_REPORT
    call PLT.memset
    lea rdi, [r13 + ER_MODE]
    mov rsi, r12
    mov edx, SZ_FEVO_MODE
    call PLT.memcpy
    mov eax, [rsp + 776]
    mov [r13 + ER_SINK_CONN], eax
    mov dword [rsp + 768], 0
    mov rdi, rbx
    mov esi, 0x610000
    lea rdx, [rsp + 768]
    call PLT.fermi_disp_rd32
    test eax, eax
    jnz .e2
    mov eax, [rsp + 768]
    shr eax, 16
    mov [r13 + ER_EVO_CLASS], eax
    ; pitch = ((hactive * 4) + 255) & ~255
    mov eax, [r12 + EM_HACTIVE]
    shl eax, 2
    add eax, 255
    and eax, not 255
    mov [rsp + 780], eax
    mov [r13 + ER_FB_PITCH], eax
    mov ecx, [r12 + EM_VACTIVE]
    imul rax, rcx
    mov [rsp + 784], rax        ; fsz
    mov rdi, rbx
    mov rsi, rax
    mov edx, 4096
    xor ecx, ecx
    call PLT.fermi_alloc
    mov [r13 + ER_FB_VA0], rax
    mov rdi, rbx
    mov rsi, [rsp + 784]
    mov edx, 4096
    xor ecx, ecx
    call PLT.fermi_alloc
    mov [r13 + ER_FB_VA1], rax
    mov rdi, rbx
    mov esi, 8192
    mov edx, 4096
    xor ecx, ecx
    call PLT.fermi_alloc
    mov [rsp + 792], rax        ; evo_pb_va
    cmp qword [r13 + ER_FB_VA0], 0
    je .e3
    cmp qword [r13 + ER_FB_VA1], 0
    je .e3
    test rax, rax
    jz .e3
    ; Allocate tmp pixel buffer & upload SMPTE bars for FB0 & FB1
    mov eax, [r12 + EM_HACTIVE]
    mov ecx, [r12 + EM_VACTIVE]
    imul rax, rcx
    shl rax, 2
    mov [rsp + 800], rax        ; pix_bytes
    mov rdi, rax
    call PLT.malloc
    test rax, rax
    jz .e4
    mov [rsp + 808], rax        ; tmp
    xor r14d, r14d              ; f = 0, 1
.fb_l:
    cmp r14d, 2
    jge .fb_done
    mov rdi, [rsp + 808]
    mov esi, [r12 + EM_HACTIVE]
    mov edx, [r12 + EM_VACTIVE]
    mov ecx, r14d
    call evo_fill_smpte_bars
    mov rdi, rbx
    mov rsi, [r13 + ER_FB_VA0 + r14*8]
    mov rdx, [rsp + 808]
    mov rcx, [rsp + 800]
    call PLT.fermi_write
    inc r14d
    jmp .fb_l
.fb_done:
    mov rdi, [rsp + 808]
    call PLT.free
    ; Build & upload EVO Core & Base pushbuffers
    mov rdi, rsp
    mov rsi, r12
    mov rdx, [r13 + ER_FB_VA0]
    mov ecx, [rsp + 780]
    mov r8d, [rsp + 772]
    call fevo_build_core_pb
    mov [r13 + ER_CORE_PB_DW], eax
    lea rdi, [rsp + 512]
    mov rsi, [r13 + ER_FB_VA1]
    mov edx, [r12 + EM_HACTIVE]
    mov ecx, [r12 + EM_VACTIVE]
    mov r8d, [rsp + 780]
    call fevo_build_base_flip_pb
    mov [r13 + ER_BASE_PB_DW], eax
    mov rdi, rbx
    mov rsi, [rsp + 792]
    mov rdx, rsp
    mov ecx, [r13 + ER_CORE_PB_DW]
    shl ecx, 2
    call PLT.fermi_write
    mov rdi, rbx
    mov rsi, [rsp + 792]
    add rsi, 4096
    lea rdx, [rsp + 512]
    mov ecx, [r13 + ER_BASE_PB_DW]
    shl ecx, 2
    call PLT.fermi_write

include 'fermi_disp_evo_p3b.inc'
