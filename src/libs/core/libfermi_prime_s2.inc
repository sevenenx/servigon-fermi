.ret:
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    pret
pendfunc copy_swiz_rows

plfunc unpack_1x1
    lea r9, [g_lut565]
    cmp edx, ecx
    jne .rows
    mov eax, ecx
    imul rax, r8
    xor r10d, r10d
.fl:
    cmp r10, rax
    jae .r
    movzx r11d, word [rsi + r10*2]
    mov r11d, [r9 + r11*4]
    mov [rdi + r10*4], r11d
    inc r10
    jmp .fl
.rows:
    xor r10d, r10d
.yl:
    cmp r10d, r8d
    jae .r
    xor r11d, r11d
.xl:
    cmp r11d, ecx
    jae .yn
    movzx eax, word [rsi + r11*2]
    mov eax, [r9 + rax*4]
    mov [rdi + r11*4], eax
    inc r11d
    jmp .xl
.yn:
    lea rsi, [rsi + rdx*2]
    lea rdi, [rdi + rcx*4]
    inc r10d
    jmp .yl
.r: pret
pendfunc unpack_1x1

plfunc unpack_2x2
    push rbx
    lea r8, [g_lut565]
    mov r9d, edx
    shr r9d, 1                  ; hw
    shr ecx, 1                  ; hh
    mov ebx, edx
    shl ebx, 2                  ; w*4 (row stride)
.yl:
    test ecx, ecx
    jz .r
    lea r11, [rdi + rbx]
    xor r10d, r10d
.xl:
    cmp r10d, r9d
    jae .yn
    movzx eax, word [rsi + r10*2]
    mov eax, [r8 + rax*4]
    mov [rdi + r10*8], eax
    mov [rdi + r10*8 + 4], eax
    mov [r11 + r10*8], eax
    mov [r11 + r10*8 + 4], eax
    inc r10d
    jmp .xl
.yn:
    lea rsi, [rsi + r9*2]
    lea rdi, [rdi + rbx*2]
    dec ecx
    jmp .yl
.r: pop rbx
    pret
pendfunc unpack_2x2

include 'libfermi_prime_p2.inc'
pic_noexec_stack
