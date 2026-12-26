; fermi_viewer_main.inc - main() arg parse, 3D init, textures, meshes, VP

; int main(int argc, char **argv)
; Locals (5 callee=40B, sub rsp, 1464 -> 1504B aligned):
;  [rsp+0..55]=st(56), [rsp+64..159]=ms[3](96), [rsp+160..223]=P(64),
;  [rsp+224..287]=V(64), [rsp+288..351]=VP(64), [rsp+352..927]=objs[3](576),
;  [rsp+928..967]=inf(40), [rsp+968..1103]=pm(136), [rsp+1104..1263]=title(160),
;  [rsp+1264]=sock, [rsp+1272]=sdir, [rsp+1280]=backend, [rsp+1288]=W(4),
;  [rsp+1292]=H(4), [rsp+1296]=hframes(4), [rsp+1300]=wframes(4),
;  [rsp+1304]=full_rgba(4), [rsp+1308]=tex(4), [rsp+1312]=vt, [rsp+1320]=vs,
;  [rsp+1328]=it, [rsp+1336]=is, [rsp+1344]=total_tris(4), [rsp+1348]=is_wl(4),
;  [rsp+1352]=gns(8), [rsp+1360]=gns_sum(8), [rsp+1368]=t0(8), [rsp+1376]=win(8),
;  [rsp+1384]=use_pm(4), [rsp+1388]=done(4), [rsp+1392]=xrgb(8), [rsp+1400]=raw(8),
;  [rsp+1408]=nt(4), [rsp+1412]=ns(4)
pfunc main
    push rbx
    push r12
    push r13
    push r14
    push r15
    sub rsp, 1464
    mov r12d, edi               ; argc
    mov r13, rsi                ; argv
    lea rdi, [k_env_sock]
    call PLT.getenv
    mov [rsp + 1264], rax
    lea rdi, [k_env_sdir]
    call PLT.getenv
    mov [rsp + 1272], rax
    lea rax, [k_s_auto]
    mov [rsp + 1280], rax
    mov dword [rsp + 1288], 1280
    mov dword [rsp + 1292], 720
    mov dword [rsp + 1296], 0
    mov dword [rsp + 1300], 0
    mov dword [rsp + 1304], 0
    mov ebx, 1
.arg_l:
    cmp ebx, r12d
    jge .arg_done
    mov r14, [r13 + rbx*8]
    lea eax, [ebx + 1]
    mov r15d, eax
    mov rdi, r14
    lea rsi, [k_a_sock]
    call PLT.strcmp
    test eax, eax
    jnz .a_shd
    cmp r15d, r12d
    jge .arg_n
    inc ebx
    mov rax, [r13 + rbx*8]
    mov [rsp + 1264], rax
    jmp .arg_n
.a_shd:
    mov rdi, r14
    lea rsi, [k_a_shd]
    call PLT.strcmp
    test eax, eax
    jnz .a_be
    cmp r15d, r12d
    jge .arg_n
    inc ebx
    mov rax, [r13 + rbx*8]
    mov [rsp + 1272], rax
    jmp .arg_n
.a_be:
    mov rdi, r14
    lea rsi, [k_a_be]
    call PLT.strcmp
    test eax, eax
    jnz .a_w
    cmp r15d, r12d
    jge .arg_n
    inc ebx
    mov rax, [r13 + rbx*8]
    mov [rsp + 1280], rax
    jmp .arg_n
.a_w:
    mov rdi, r14
    lea rsi, [k_a_w]
    call PLT.strcmp
    test eax, eax
    jnz .a_h
    cmp r15d, r12d
    jge .arg_n
    inc ebx
    mov rdi, [r13 + rbx*8]
    call PLT.atoi
    mov [rsp + 1288], eax
    jmp .arg_n
.a_h:
    mov rdi, r14
    lea rsi, [k_a_h]
    call PLT.strcmp
    test eax, eax
    jnz .a_hf
    cmp r15d, r12d
    jge .arg_n
    inc ebx
    mov rdi, [r13 + rbx*8]
    call PLT.atoi
    mov [rsp + 1292], eax
    jmp .arg_n
.a_hf:
    mov rdi, r14
    lea rsi, [k_a_hf]
    call PLT.strcmp
    test eax, eax
    jnz .a_wf
    cmp r15d, r12d
    jge .arg_n
    inc ebx
    mov rdi, [r13 + rbx*8]
    call PLT.atoi
    mov [rsp + 1296], eax
    jmp .arg_n
.a_wf:
    mov rdi, r14
    lea rsi, [k_a_wf]
    call PLT.strcmp
    test eax, eax
    jnz .a_fr
    cmp r15d, r12d
    jge .arg_n
    inc ebx
    mov rdi, [r13 + rbx*8]
    call PLT.atoi
    mov [rsp + 1300], eax
    jmp .arg_n
.a_fr:
    mov rdi, r14
    lea rsi, [k_a_frgba]
    call PLT.strcmp
    test eax, eax
    jnz .arg_n
    mov dword [rsp + 1304], 1
.arg_n:
    inc ebx
    jmp .arg_l
.arg_done:
    cmp qword [rsp + 1264], 0
    jne .s_ok
    lea rax, [k_def_sock]
    mov [rsp + 1264], rax
.s_ok:
    cmp qword [rsp + 1272], 0
    jne .sd_ok
    lea rax, [k_def_sdir]
    mov [rsp + 1272], rax
.sd_ok:
    mov eax, [rsp + 1296]
    or eax, [rsp + 1300]
    jnz .fr_ok
    mov dword [rsp + 1300], 60
.fr_ok:
    mov rdi, [rsp + 1264]
    call PLT.fermi_open
    test rax, rax
    jnz .open_ok
    mov rax, [GOT.stderr]
    mov rdi, [rax]
    lea rsi, [k_err_conn]
    mov rdx, [rsp + 1264]
    xor eax, eax
    call PLT.fprintf
    mov eax, 1
    jmp .ret

include 'fermi_viewer_main2.inc'
