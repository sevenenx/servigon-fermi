; fermi_viewer_main2.inc - 3D init, textures, meshes, headless & window loops

.open_ok:
    mov rbx, rax                ; gpu
    mov rdi, rbx
    mov esi, 1
    call PLT.fermi_boost
    mov rdi, rbx
    mov rsi, rsp                ; &st
    mov edx, [rsp + 1288]       ; W
    mov ecx, [rsp + 1292]       ; H
    mov r8, [rsp + 1272]        ; sdir
    call PLT.fermi_3d_init
    test eax, eax
    jz .init_ok
    mov rax, [GOT.stderr]
    mov rdi, [rax]
    lea rsi, [k_err_3d]
    xor eax, eax
    call PLT.fprintf
    mov eax, 1
    jmp .ret
.init_ok:
    mov edi, 256 * 256 * 4
    call PLT.malloc
    mov r12, rax                ; chk
    mov rdi, r12
    mov esi, 256
    mov edx, 256
    mov ecx, 8
    call fm_make_checker_rgba
    mov dword [rsp + 1308], 0
    sub rsp, 16
    lea rax, [rsp + 16 + 1308]
    mov [rsp], rax
    mov rdi, rbx
    lea rsi, [rsp + 16]         ; &st
    mov edx, 256
    mov ecx, 256
    mov r8, r12
    mov r9d, 1
    call PLT.fermi_3d_upload_tex
    add rsp, 16
    mov rdi, r12
    call PLT.free
    ; Build procedural torus, sphere, floor meshes
    mov qword [rsp + 1312], 0
    mov qword [rsp + 1320], 0
    mov qword [rsp + 1328], 0
    mov qword [rsp + 1336], 0
    lea rdi, [rsp + 1312]
    lea rsi, [rsp + 1328]
    mov edx, 48
    mov ecx, 24
    mov eax, 0x3F6147AE         ; 0.88f
    movd xmm0, eax
    mov eax, 0x3EAE147B         ; 0.34f
    movd xmm1, eax
    call fm_make_torus
    mov [rsp + 1408], eax       ; nt
    lea rdi, [rsp + 1320]
    lea rsi, [rsp + 1336]
    mov edx, 24
    mov ecx, 36
    mov eax, 0x3F0F5C29         ; 0.56f
    movd xmm0, eax
    mov eax, 0x3F733333         ; 0.95f
    movd xmm1, eax
    mov eax, 0x3E99999A         ; 0.30f
    movd xmm2, eax
    mov eax, 0x3E23D70A         ; 0.16f
    movd xmm3, eax
    call fm_make_sphere
    mov [rsp + 1412], eax       ; ns
    mov rdi, rbx
    lea rsi, [rsp + 64]         ; &ms[0]
    mov rdx, [rsp + 1312]
    mov ecx, 49 * 25 * 64
    mov r8, [rsp + 1328]
    mov r9d, [rsp + 1408]
    call fv_up_mesh
    mov rdi, rbx
    lea rsi, [rsp + 96]         ; &ms[1]
    mov rdx, [rsp + 1320]
    mov ecx, 25 * 37 * 64
    mov r8, [rsp + 1336]
    mov r9d, [rsp + 1412]
    call fv_up_mesh
    mov rdi, rbx
    lea rsi, [rsp + 128]        ; &ms[2]
    call fv_make_floor
    mov rdi, [rsp + 1312]
    call PLT.free
    mov rdi, [rsp + 1328]
    call PLT.free
    mov rdi, [rsp + 1320]
    call PLT.free
    mov rdi, [rsp + 1336]
    call PLT.free
    mov eax, [rsp + 1408]
    add eax, [rsp + 1412]
    add eax, 6
    xor edx, edx
    mov ecx, 3
    div ecx
    mov [rsp + 1344], eax       ; total_tris
    ; Build P, V, VP
    mov eax, [rsp + 1288]
    cvtsi2ss xmm1, rax
    mov eax, [rsp + 1292]
    cvtsi2ss xmm2, rax
    divss xmm1, xmm2            ; asp = W / H
    mov eax, 0x42380000         ; 46.0f
    movd xmm0, eax
    mov eax, 0x3DCCCCCD         ; 0.1f
    movd xmm2, eax
    mov eax, 0x41F00000         ; 30.0f
    movd xmm3, eax
    lea rdi, [rsp + 160]        ; P
    call fm_persp
    lea rdi, [rsp + 224]        ; V
    lea rsi, [k_eye]
    lea rdx, [k_ctr]
    call fm_look_at
    lea rdi, [rsp + 288]        ; VP
    lea rsi, [rsp + 160]
    lea rdx, [rsp + 224]
    call fm_mul
    ; Headless loop
    cmp dword [rsp + 1296], 0
    je .win_sec
    mov qword [rsp + 1360], 0   ; gns_sum
    mov qword [rsp + 1352], 0   ; gns
    call fv_now_s
    movsd [rsp + 1368], xmm0    ; t0
    xor r12d, r12d              ; f = 0
.hl_l:
    cmp r12d, [rsp + 1296]
    jae .hl_done
    mov eax, r12d
    cvtsi2ss xmm0, rax
    mulss xmm0, [k_f32_006]
    lea rdi, [rsp + 352]        ; objs
    lea rsi, [rsp + 64]         ; ms
    mov edx, [rsp + 1308]       ; tex
    lea rcx, [rsp + 288]        ; VP
    call fv_build_objs
    sub rsp, 32
    lea rax, [k_clr]
    mov [rsp], rax
    mov qword [rsp + 8], 1
    lea rax, [rsp + 32 + 1352]
    mov [rsp + 16], rax
    mov rdi, rbx
    lea rsi, [rsp + 32]         ; &st
    lea rdx, [rsp + 32 + 352]   ; objs
    mov ecx, 3
    lea r8, [k_light]
    lea r9, [k_eye]
    call PLT.fermi_3d_render
    add rsp, 32
    test eax, eax
    jz .hl_ok
    mov eax, 1
    jmp .ret
.hl_ok:
    mov rax, [rsp + 1352]
    add [rsp + 1360], rax
    inc r12d
    jmp .hl_l

include 'fermi_viewer_main3.inc'
