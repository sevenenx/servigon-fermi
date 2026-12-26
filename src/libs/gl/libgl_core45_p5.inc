; =============================================================================
; libgl_core45_p5.inc - Sync Fences, Debug Callbacks & BC4 Channel Decoder
; =============================================================================

pfunc glFenceSync
    call PLT.fglx_cur
    test rax, rax
    jz .ret_s
    cmp dword [rax + CTX_DIRTY], 0
    je .ret_s
    cmp dword [rax + CTX_ST3D_RDY], 0
    je .ret_s
    mov rdi, rax
    cmp qword [rax + CTX_CORE], 0
    je .ffp
    cmp dword [rax + CTX_N_DRAWS], 0
    jne .ffp
    xor esi, esi
    call PLT.fgl_core_flush
    jmp .ret_s
.ffp:
    call PLT.fglx_flush_frame
.ret_s:
    mov eax, 0xF54C0001
    pret
pendfunc glFenceSync

pfunc glClientWaitSync
    push rbx
    sub rsp, 24                 ; [0]=gns
    call PLT.fglx_cur
    test rax, rax
    jz .done
    mov rbx, rax
    mov qword [rsp], 0
    mov rdi, [rbx + CTX_GPU]
    mov rsi, rsp
    xor edx, edx
    call PLT.fermi_sync
    mov rcx, [rbx + CTX_CORE]
    test rcx, rcx
    jz .done
    mov eax, [rcx + CR_PQRY]
    test eax, eax
    jz .done
    mov rdx, [rsp]
    test rdx, rdx
    jz .done
    mov [rcx + CR_QNS + rax*8], rdx
    mov [rcx + CR_LGPU_NS], rdx
    mov dword [rcx + CR_PQRY], 0
.done:
    mov eax, GL_ALREADY_SIGNALED
    add rsp, 24
    pop rbx
    pret
pendfunc glClientWaitSync

pfunc glWaitSync
    call glClientWaitSync
    pret
pendfunc glWaitSync

pfunc glDeleteSync
    pret
pendfunc glDeleteSync

pfunc glDebugMessageCallback
    pret
pendfunc glDebugMessageCallback

pfunc glDebugMessageControl
    pret
pendfunc glDebugMessageControl

; static void _dec_bc4_chan(const uint8_t blk[8], uint8_t out[16])
plfunc _dec_bc4_chan
    sub rsp, 16                 ; [0..7]=pal[8]
    movzx r9d, byte [rdi]
    movzx r10d, byte [rdi + 1]
    mov [rsp], r9b
    mov [rsp + 1], r10b
    xor ecx, ecx                ; i = 0..5
.lp:
    mov eax, 6
    sub eax, ecx
    imul eax, r9d
    lea edx, [ecx + 1]
    imul edx, r10d
    add eax, edx
    xor edx, edx
    mov r11d, 7
    div r11d
    mov [rsp + 2 + rcx], al
    inc ecx
    cmp ecx, 6
    jb .lp
    movzx r8d, word [rdi + 6]
    shl r8, 32
    mov eax, [rdi + 2]
    or r8, rax                  ; 48-bit index stream
    xor ecx, ecx                ; p = 0..15
.lo:
    mov eax, r8d
    and eax, 7
    mov al, [rsp + rax]
    mov [rsi + rcx], al
    shr r8, 3
    inc ecx
    cmp ecx, 16
    jb .lo
    add rsp, 16
    pret
pendfunc _dec_bc4_chan

include 'libgl_core45_p5b.inc'
include 'libgl_core45_p6.inc'
