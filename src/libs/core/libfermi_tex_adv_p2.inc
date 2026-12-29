; libfermi_tex_adv_p2.inc - DXT1/DXT5, Mipmaps, Cubemaps & RT/Shadow Views

; int fermi_tex_upload_dxt(ctx, st, w, h, dxt_fmt, blocks, block_bytes, linear, out)
pfunc fermi_tex_upload_dxt
    push rbx
    push r12
    push r13
    push r14
    push r15
    sub rsp, 136                ; [rsp]=arg7, [rsp+16]=tic(32B), [rsp+48]=tsc(32B), [rsp+80..127]=locals
    mov rbx, rdi                ; ctx
    mov r12, rsi                ; st
    mov [rsp + 80], edx         ; w
    mov [rsp + 84], ecx         ; h
    mov [rsp + 88], r8d         ; dxt_fmt
    mov [rsp + 96], r9          ; blocks
    mov eax, 8
    mov esi, 16
    cmp r8d, FERMI_TEX_DXT5
    cmove eax, esi              ; bsz
    lea edi, [rdx + 3]
    shr edi, 2                  ; nbx
    imul edi, eax               ; src_pitch
    mov [rsp + 92], edi
    lea r13d, [rcx + 3]
    shr r13d, 2                 ; nby
    mov eax, edi
    imul rax, r13               ; need_bytes
    cmp [rbp + 16], rax         ; block_bytes
    jb .ei
    mov r14, rax                ; need_bytes
    mov edi, r13d
    call fermi_adv_tile_mode
    mov r15d, eax               ; tm
    mov rdi, rbx
    mov rsi, r14
    mov edx, 256
    xor ecx, ecx
    call PLT.fermi_alloc
    test rax, rax
    jz .om
    mov [rsp + 104], rax        ; tmp
    mov rdi, rbx
    mov rsi, rax
    mov rdx, [rsp + 96]
    mov rcx, r14
    call PLT.fermi_write
    mov edi, r15d
    call tile_y
    lea ecx, [r13 + rax - 1]
    neg eax
    and ecx, eax                ; align(nby, tile_y)
    mov eax, [rsp + 92]
    add eax, 63
    and eax, -64                ; bl_pitch
    mov [rsp + 112], eax
    imul rdi, rax, 1
    imul rdi, rcx
    call fermi_bl_alloc
    mov r14, rax                ; bl_va
    mov [rsp], r15              ; tm (arg7)
    mov rdi, rbx
    mov rsi, [rsp + 104]
    mov edx, [rsp + 92]
    mov rcx, r14
    mov r8d, [rsp + 112]
    mov r9d, r13d
    call m2mf_swizzle
    mov [rsp + 120], rax
    mov rdi, rbx
    mov rsi, [rsp + 104]        ; tmp
    call PLT.fermi_free
    mov rax, [rsp + 120]
    test eax, eax
    jnz .ret
    mov r13d, [r12 + OFF_3D_NTIC]
    inc dword [r12 + OFF_3D_NTIC]
    mov eax, [rsp + 88]
    and eax, 0x3F
    or eax, 0x2C692480
    mov [rsp + 16], eax
    mov [rsp + 20], r14d
    mov rax, r14
    shr rax, 32
    and eax, 0xFF
    mov ecx, r15d
    and ecx, 0xF0
    shl ecx, 18
    or eax, ecx
    or eax, 0xD0004000
    mov [rsp + 24], eax
    mov dword [rsp + 28], 0x00300000
    mov eax, [rsp + 80]
    or eax, 0x80000000
    mov [rsp + 32], eax
    mov eax, [rsp + 84]
    or eax, 0x00010000
    mov [rsp + 36], eax
    mov dword [rsp + 40], 0x03000000
    mov dword [rsp + 44], 0
    mov qword [rsp + 48], 0
    mov qword [rsp + 56], 0
    mov qword [rsp + 64], 0
    mov qword [rsp + 72], 0
    mov eax, 0x51
    mov ecx, 0x62
    cmp dword [rbp + 24], 0     ; linear_filter
    cmovnz eax, ecx
    mov [rsp + 52], eax
    mov rdi, rbx
    mov esi, r13d
    lea rdx, [rsp + 16]
    lea rcx, [rsp + 48]
    call write_tic_tsc
    test eax, eax
    jnz .ret
    mov rcx, [rbp + 32]         ; out*
    test rcx, rcx
    jz .ret
    mov [rcx], r13d
    mov edx, [rsp + 80]
    mov [rcx + 4], edx
    mov edx, [rsp + 84]
    mov [rcx + 8], edx
    mov dword [rcx + 12], 1
    mov dword [rcx + 16], 0
    mov [rcx + 20], r15d
    mov [rcx + 24], r14
    jmp .ret
.ei: mov eax, -EINVAL
    jmp .ret
.om: mov eax, -ENOMEM
.ret:
    add rsp, 136
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    pret
pendfunc fermi_tex_upload_dxt

plfunc box_downsample
    push rbx
    push r12
    push r13
    push r14
    push r15
    sub rsp, 24                 ; [rsp]=dw, [rsp+4]=dh, [rsp+8]=sw, [rsp+12]=sh, [rsp+16]=y
    mov [rsp + 8], esi          ; sw
    mov [rsp + 12], edx         ; sh
    mov eax, esi
    shr eax, 1
    mov r8d, 1
    cmp esi, 1
    cmovbe eax, r8d
    mov [rsp], eax              ; dw
    mov eax, edx
    shr eax, 1
    cmp edx, 1
    cmovbe eax, r8d
    mov [rsp + 4], eax          ; dh
    mov r14, rdi                ; src
    mov r15, rcx                ; dst
    mov dword [rsp + 16], 0     ; y = 0
.yl:
    mov eax, [rsp + 16]
    cmp eax, [rsp + 4]
    jae .done
    lea r8d, [rax*2]            ; y0
    lea r9d, [r8 + 1]           ; y1
    cmp r9d, [rsp + 12]
    cmovae r9d, r8d
    imul r8d, [rsp + 8]         ; y0 * sw
    imul r9d, [rsp + 8]         ; y1 * sw
    mov r10d, eax
    imul r10d, [rsp]            ; y * dw
    xor r11d, r11d              ; x = 0

include 'libfermi_tex_adv_p2_s2.inc'
include 'libfermi_tex_adv_p2_s3.inc'
include 'libfermi_tex_adv_p2_s4.inc'
include 'libfermi_tex_adv_p2_s5.inc'
