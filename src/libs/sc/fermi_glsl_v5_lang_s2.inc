; fermi_glsl_v5_lang_s2.inc (continuation of fermi_glsl_v5_lang.asm)
.after:
    cmp dword [rbx + CTX_TOK], FT_RBRC
    jne .a_s
    mov rdi, rbx
    call PLT.fsc_lex_next
.a_s:
    cmp dword [rbx + CTX_TOK], FT_SEMI
    jne .ok
    mov rdi, rbx
    call PLT.fsc_lex_next
.ok:
    xor eax, eax
    jmp .ret
.e50:
    mov dword [rbx + CTX_ERR], -50
    mov eax, -1
.ret:
    add rsp, 8
    pop r13
    pop r12
    pop rbx
    pret
pendfunc fsc_v5_parse_struct

include 'fermi_glsl_v5_lang_p2.inc'
include 'fermi_glsl_v5_lang_p3.inc'
include 'fermi_glsl_v5_lang_p4.inc'
pic_noexec_stack
