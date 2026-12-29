pfunc fva_materialize_deint
    push rbx
    sub rsp, 8
    test rsi, rsi
    jz .done
    mov eax, [rsi + VS_PSRC]
    test eax, eax
    jz .done
    cmp eax, FVA_MAX_SURF
    jae .done
    imul rax, rax, SZ_VSURF
    lea rcx, [rdi + VD_SURFS + rax]
    cmp dword [rcx + VS_USED], 0
    je .done
    mov rbx, rsi
    mov rdx, rsi                ; o = s
    mov rsi, rcx                ; src
    mov ecx, [rbx + VS_PMODE]
    shr ecx, 1
    and ecx, 1
    call gpu_deint
    mov dword [rbx + VS_PSRC], 0
    mov dword [rbx + VS_PMODE], 0
.done:
    add rsp, 8
    pop rbx
    pret
pendfunc fva_materialize_deint

include 'libva_fermi_ops_p2.inc'
include 'libva_fermi_ops_p3.inc'
pic_noexec_stack
