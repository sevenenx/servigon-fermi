; fermi_disp_dcb_p2.inc - fdcb_parse_vbios implementation

; int fdcb_parse_vbios(const char *vbios_path, fdcb_info_t *out)
; Locals (5 callee=40B, sub rsp, 312 -> 352B aligned):
;  [rsp+0..255]=func_line[256], [rsp+256]=got, [rsp+264]=dcb, [rsp+268]=hlen,
;  [rsp+272]=nent, [rsp+276]=rlen, [rsp+280]=i2c_off, [rsp+284]=gpio_off,
;  [rsp+288]=conn_off
pfunc fdcb_parse_vbios
    push rbx
    push r12
    push r13
    push r14
    push r15
    sub rsp, 312
    test rdi, rdi
    jz .err1
    test rsi, rsi
    jz .err1
    mov rbx, rdi                ; vbios_path
    mov r12, rsi                ; out
    mov rdi, r12
    xor esi, esi
    mov edx, SZ_FDCB_INFO
    call PLT.memset
    mov rdi, rbx
    lea rsi, [k_rb]
    call PLT.fopen
    test rax, rax
    jz .err2
    mov r13, rax                ; fp
    mov rdi, r13
    xor esi, esi
    mov edx, 2                  ; SEEK_END
    call PLT.fseek
    mov rdi, r13
    call PLT.ftell
    mov r14, rax                ; sz
    mov rdi, r13
    xor esi, esi
    xor edx, edx                ; SEEK_SET
    call PLT.fseek
    cmp r14, 0x100
    jl .err3
    cmp r14, 262144
    jg .err3
    mov rdi, r14
    call PLT.malloc
    test rax, rax
    jz .err4
    mov r15, rax                ; rom
    mov rdi, r15
    mov esi, 1
    mov rdx, r14
    mov rcx, r13
    call PLT.fread
    mov [rsp + 256], rax        ; got
    mov rdi, r13
    call PLT.fclose
    mov r14, [rsp + 256]        ; r14 = got
    cmp r14, 0x100
    jb .err5
    cmp byte [r15], 0x55
    jne .err5
    cmp byte [r15 + 1], 0xAA
    jne .err5
    movzx eax, word [r15 + 0x36]
    mov [rsp + 264], eax        ; dcb
    lea rcx, [rax + 28]
    cmp rcx, r14
    ja .err6
    movzx edx, byte [r15 + rax]
    mov [r12 + DF_DCB_VER], dl
    movzx edx, byte [r15 + rax + 1]
    mov [rsp + 268], edx        ; hlen
    movzx ecx, byte [r15 + rax + 2]
    mov [rsp + 272], ecx        ; nent
    movzx ecx, byte [r15 + rax + 3]
    mov [rsp + 276], ecx        ; rlen
    movzx ecx, word [r15 + rax + 4]
    mov [rsp + 280], ecx        ; i2c_off
    xor ecx, ecx
    cmp edx, 12
    jb .no_gpio_off
    movzx ecx, word [r15 + rax + 10]
.no_gpio_off:
    mov [rsp + 284], ecx        ; gpio_off
    xor ecx, ecx
    cmp edx, 22
    jb .no_conn_off
    movzx ecx, word [r15 + rax + 20]
.no_conn_off:
    mov [rsp + 288], ecx        ; conn_off
    mov rdi, rsp
    mov esi, 0xFF
    mov edx, 256
    call PLT.memset
    ; Parse GPIO table
    mov eax, [rsp + 284]        ; gpio_off
    test eax, eax
    jz .parse_outs
    lea rcx, [rax + 8]
    cmp rcx, r14
    ja .parse_outs
    movzx r8d, byte [r15 + rax + 1]  ; gh
    movzx r9d, byte [r15 + rax + 2]  ; gn
    movzx r10d, byte [r15 + rax + 3] ; gr
    add rax, r8                      ; base = gpio_off + gh
    xor ecx, ecx                     ; i = 0
.gpio_loop:
    cmp ecx, r9d
    jae .parse_outs
    lea rdx, [rax + 4]
    cmp rdx, r14
    ja .parse_outs
    mov edx, [r15 + rax]             ; v
    mov esi, edx
    shr esi, 8
    and esi, 0xFF                    ; fn
    cmp esi, 0xFF
    je .gpio_next
    and edx, 0x1F
    mov [rsp + rsi], dl
.gpio_next:
    add rax, r10
    inc ecx
    jmp .gpio_loop

.parse_outs:
    mov eax, [rsp + 264]             ; dcb
    mov edx, [rsp + 268]             ; hlen
    add rax, rdx                     ; o = dcb + hlen
    mov r9d, [rsp + 272]             ; nent
    mov r10d, [rsp + 276]            ; rlen
    xor ecx, ecx                     ; i = 0
.out_loop:
    cmp ecx, r9d
    jae .parse_conns
    mov edx, [r12 + DF_N_OUTS]
    cmp edx, FDCB_MAX_OUTS
    jae .parse_conns
    lea rsi, [rax + 8]
    cmp rsi, r14
    ja .parse_conns
    mov esi, [r15 + rax]             ; c0
    mov edi, [r15 + rax + 4]         ; c1
    mov ebx, esi
    and ebx, 0x0F                    ; ty
    cmp ebx, 0x0F
    je .out_next
    cmp ebx, 0x0E
    je .out_next
    mov r8d, esi
    or r8d, edi
    jz .out_next
    mov r8d, edx
    inc edx
    mov [r12 + DF_N_OUTS], edx
    shl r8, 4                        ; * 16 (SZ_FDCB_OUT)
    lea r8, [r12 + DF_OUTS + r8]
    mov [r8 + DO_IDX], cl
    mov [r8 + DO_TYPE], bl
    mov edx, esi
    shr edx, 4
    and edx, 0x0F
    mov [r8 + DO_I2C_IDX], dl
    mov edx, esi
    shr edx, 8
    and edx, 0x0F
    mov [r8 + DO_HEADS], dl
    mov edx, esi
    shr edx, 12
    and edx, 0x0F
    mov [r8 + DO_CONN_IDX], dl
    mov edx, esi
    shr edx, 20
    and edx, 0x03
    mov [r8 + DO_LOC], dl
    mov edx, esi
    shr edx, 24
    and edx, 0x0F
    mov [r8 + DO_ORS], dl
    mov [r8 + DO_RAW0], esi
    mov [r8 + DO_RAW1], edi
.out_next:
    add rax, r10
    inc ecx
    jmp .out_loop

include 'fermi_disp_dcb_p3.inc'
