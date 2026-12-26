; fermi_display_p3.inc - main() arg parsing, VBIOS/MMIO/AUX probe
; Locals (1688B): dcb[0..591], ports[592..1407], mode[1408..1455], er[1456..1583],
; regs[1584..1623], sock[1624], vbios[1632], flags[1640..1663]
pfunc main
    push rbx
    push r12
    push r13
    push r14
    push r15
    sub rsp, 1688
    mov r12d, edi               ; argc
    mov r13, rsi                ; argv
    lea rdi, [k_env_sock]
    call PLT.getenv
    test rax, rax
    jnz .have_s
    lea rax, [k_def_sock]
.have_s:
    mov [rsp + 1624], rax       ; sock
    lea rax, [k_def_vbios]
    mov [rsp + 1632], rax       ; vbios
    xor eax, eax
    mov [rsp + 1640], eax       ; as_json = 0
    mov dword [rsp + 1644], 1   ; do_aux = 1
    mov [rsp + 1648], rax       ; do_evo = do_train = 0
    mov [rsp + 1656], rax       ; watch_s = use_1080p = 0
    mov ebx, 1                  ; i = 1
.arg_l:
    cmp ebx, r12d
    jge .arg_done
    mov r14, [r13 + rbx*8]
    mov rdi, r14
    lea rsi, [k_a_help]
    call PLT.strcmp
    test eax, eax
    jz .show_help
    mov rdi, r14
    lea rsi, [k_a_h]
    call PLT.strcmp
    test eax, eax
    jnz .a_json
.show_help:
    lea rdi, [k_usage]
    xor eax, eax
    call PLT.printf
    xor eax, eax
    jmp .ret
.a_json:
    mov rdi, r14
    lea rsi, [k_a_json]
    call PLT.strcmp
    test eax, eax
    jnz .a_noaux
    mov dword [rsp + 1640], 1
    jmp .arg_next
.a_noaux:
    mov rdi, r14
    lea rsi, [k_a_noaux]
    call PLT.strcmp
    test eax, eax
    jnz .a_evo
    mov dword [rsp + 1644], 0
    jmp .arg_next
.a_evo:
    mov rdi, r14
    lea rsi, [k_a_evo]
    call PLT.strcmp
    test eax, eax
    jnz .a_train
    mov dword [rsp + 1648], 1
    jmp .arg_next
.a_train:
    mov rdi, r14
    lea rsi, [k_a_train]
    call PLT.strcmp
    test eax, eax
    jnz .a_1080p
    mov dword [rsp + 1652], 1
    jmp .arg_next
.a_1080p:
    mov rdi, r14
    lea rsi, [k_a_1080p]
    call PLT.strcmp
    test eax, eax
    jnz .a_watch
    mov dword [rsp + 1660], 1
    jmp .arg_next
.a_watch:
    mov rdi, r14
    lea rsi, [k_a_watch]
    call PLT.strcmp
    test eax, eax
    jnz .a_sock
    lea eax, [ebx + 1]
    cmp eax, r12d
    jge .arg_next
    inc ebx
    mov rdi, [r13 + rbx*8]
    call PLT.atoi
    mov [rsp + 1656], eax
    jmp .arg_next
.a_sock:
    mov rdi, r14
    lea rsi, [k_a_sock]
    call PLT.strcmp
    test eax, eax
    jnz .a_vbios
    lea eax, [ebx + 1]
    cmp eax, r12d
    jge .arg_next
    inc ebx
    mov rax, [r13 + rbx*8]
    mov [rsp + 1624], rax
    jmp .arg_next
.a_vbios:
    mov rdi, r14
    lea rsi, [k_a_vbios]
    call PLT.strcmp
    test eax, eax
    jnz .arg_next
    lea eax, [ebx + 1]
    cmp eax, r12d
    jge .arg_next
    inc ebx
    mov rax, [r13 + rbx*8]
    mov [rsp + 1632], rax
.arg_next:
    inc ebx
    jmp .arg_l
.arg_done:
    mov rdi, [rsp + 1632]
    mov rsi, rsp                ; &dcb
    call PLT.fdcb_parse_vbios
    test eax, eax
    jz .vbios_ok
    mov rax, [GOT.stderr]
    mov rdi, [rax]
    lea rsi, [k_err_vbios]
    mov rdx, [rsp + 1632]
    xor eax, eax
    call PLT.fprintf
    mov eax, 1
    jmp .ret
.vbios_ok:
    mov rdi, [rsp + 1624]
    call PLT.fermi_open
    test rax, rax
    jnz .open_ok
    mov rax, [GOT.stderr]
    mov rdi, [rax]
    lea rsi, [k_err_conn]
    mov rdx, [rsp + 1624]
    xor eax, eax
    call PLT.fprintf
    mov eax, 2
    jmp .ret
.open_ok:
    mov rbx, rax                ; gpu
    cmp dword [rsp + 1656], 0
    jle .no_watch
    mov rdi, rbx
    mov esi, [rsp + 1656]
    call disp_watch_hpd
    mov rdi, rbx
    call PLT.fermi_close
    xor eax, eax
    jmp .ret
.no_watch:
    lea rdi, [rsp + 1584]
    xor esi, esi
    mov edx, 40
    call PLT.memset
    mov rdi, rbx
    mov esi, 0x610000
    lea rdx, [rsp + 1584]
    call PLT.fermi_disp_rd32
    mov rdi, rbx
    mov esi, 0x610200
    lea rdx, [rsp + 1588]
    call PLT.fermi_disp_rd32
    mov rdi, rbx
    mov esi, 0x610210
    lea rdx, [rsp + 1592]
    call PLT.fermi_disp_rd32
    mov rdi, rbx
    mov esi, 0x610220
    lea rdx, [rsp + 1596]
    call PLT.fermi_disp_rd32
    mov rdi, rbx
    mov esi, 0x00E104
    lea rdx, [rsp + 1600]
    call PLT.fermi_disp_rd32
    mov rdi, rbx
    mov esi, 0x00E108
    lea rdx, [rsp + 1604]
    call PLT.fermi_disp_rd32

include 'fermi_display_p4.inc'
