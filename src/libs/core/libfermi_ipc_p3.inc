; libfermi_ipc_p3.inc - Telemetry, Code Load, Launch, Sync & Push Raw

pfunc fermi_info
    push rbx
    sub rsp, 40                 ; [rsp]=rep(32B)
    mov rbx, rsi
    mov esi, FIPC_OP_INFO
    xor edx, edx
    xor ecx, ecx
    xor r8d, r8d
    mov r9, rsp
    call fermi_rpc
    test eax, eax
    jnz .r
    test rbx, rbx
    jz .r
    mov ecx, [rsp + REP_THERM]
    mov [rbx], ecx
    mov ecx, [rsp + REP_MHZ]
    mov [rbx + 4], ecx
    mov ecx, [rsp + REP_AUX]
    mov [rbx + 8], ecx
    mov rcx, [rsp + REP_Q0]
    mov [rbx + 16], rcx
    mov rcx, [rsp + REP_Q1]
    mov [rbx + 24], rcx
    mov qword [rbx + 32], FERMI_TOTAL_VRAM
.r: add rsp, 40
    pop rbx
    pret
pendfunc fermi_info

pfunc fermi_stats
    push rbx
    sub rsp, 40
    mov rbx, rsi
    mov esi, FIPC_OP_STATS
    xor edx, edx
    xor ecx, ecx
    xor r8d, r8d
    mov r9, rsp
    call fermi_rpc
    test eax, eax
    jnz .r
    test rbx, rbx
    jz .r
    mov ecx, [rsp + REP_THERM]
    mov [rbx + ST_THERM], ecx
    mov ecx, [rsp + REP_MHZ]
    mov [rbx + ST_MHZ], ecx
    mov ecx, [rsp + REP_AUX]
    mov [rbx + ST_DMAS], ecx
    mov rcx, [rsp + REP_Q0]
    mov [rbx + ST_LAUNCHES], rcx
    mov rcx, [rsp + REP_Q1]
    mov [rbx + ST_GPU_NS], rcx
.r: add rsp, 40
    pop rbx
    pret
pendfunc fermi_stats

pfunc fermi_mem_info
    push rbx
    sub rsp, 40
    mov rbx, rsi
    mov esi, FIPC_OP_MEM_INFO
    xor edx, edx
    xor ecx, ecx
    xor r8d, r8d
    mov r9, rsp
    call fermi_rpc
    test eax, eax
    jnz .r
    test rbx, rbx
    jz .r
    mov ecx, [rsp + REP_THERM]
    mov [rbx + MI_THERM], ecx
    mov ecx, [rsp + REP_MHZ]
    mov [rbx + MI_MHZ], ecx
    mov edx, [rsp + REP_AUX]
    mov ecx, edx
    shr ecx, 16
    mov [rbx + MI_CLIENTS], ecx
    mov ecx, edx
    shr ecx, 8
    and ecx, 0xFF
    mov [rbx + MI_PMAUTO], ecx
    and edx, 0xFF
    mov [rbx + MI_BOOST], edx
    mov rcx, [rsp + REP_Q0]
    mov [rbx + MI_USED], rcx
    mov rcx, [rsp + REP_Q1]
    mov [rbx + MI_TOTAL], rcx
.r: add rsp, 40
    pop rbx
    pret
pendfunc fermi_mem_info

pfunc fermi_boost
    sub rsp, 48
    mov qword [rsp], 0
    mov qword [rsp + 8], 0
    mov qword [rsp + 16], 0
    mov qword [rsp + 24], 0
    mov qword [rsp + 32], 0
    mov [rsp], esi
    mov esi, FIPC_OP_BOOST
    mov rdx, rsp
    xor ecx, ecx
    xor r8d, r8d
    xor r9d, r9d
    call fermi_rpc
    add rsp, 48
    pret
pendfunc fermi_boost

pfunc fermi_shutdown
    mov esi, FIPC_OP_SHUTDN
    xor edx, edx
    xor ecx, ecx
    xor r8d, r8d
    xor r9d, r9d
    call fermi_rpc
    pret
pendfunc fermi_shutdown

pfunc fermi_load_code
    push rbx
    sub rsp, 88                 ; [rsp]=a[10](40B), [rsp+48]=rep(32B)
    test rdi, rdi
    jz .ei
    test rsi, rsi
    jz .ei
    test rdx, rdx
    jz .ei
    cmp rdx, 0x40000
    ja .ei
    mov rbx, rcx
    mov qword [rsp], 0
    mov qword [rsp + 8], 0
    mov qword [rsp + 16], 0
    mov qword [rsp + 24], 0
    mov qword [rsp + 32], 0
    mov [rsp], edx
    mov rcx, rsi                ; sass
    mov r8, rdx                 ; bytes
    mov esi, FIPC_OP_CODE_ALLOC
    mov rdx, rsp
    lea r9, [rsp + 48]
    call fermi_rpc
    test eax, eax
    jnz .r
    test rbx, rbx
    jz .r
    mov ecx, [rsp + 48 + REP_AUX]
    mov [rbx], ecx
    jmp .r
.ei: mov eax, -EINVAL
.r: add rsp, 88
    pop rbx
    pret
pendfunc fermi_load_code

pfunc fermi_load_kernel_file
    push rbx
    push r12
    push r13
    push r14
    push r15
    sub rsp, 8
    mov rbx, rdi                ; ctx
    mov r12, rdx                ; code_off*
    mov rdi, rsi
    lea rsi, [k_rb]
    call PLT.fopen
    test rax, rax
    jnz .op
    call PLT.__errno_location
    mov eax, [rax]
    neg eax
    jmp .ret

include 'libfermi_ipc_p3_s2.inc'
include 'libfermi_ipc_p3_s3.inc'
