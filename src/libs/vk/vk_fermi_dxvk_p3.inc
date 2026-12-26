; =============================================================================
; vk_fermi_dxvk_p3.inc - QueryPool Create, Results, PTIMER Timestamps & Reset
; =============================================================================

plfunc vk_create_qp
    push rbx
    push r12
    mov rbx, rsi                ; ci
    mov r12, rcx                ; out
    mov edi, 1
    mov esi, SZ_VKQP
    call PLT.calloc
    test rax, rax
    jz .oom
    mov edx, 2
    mov ecx, 64
    test rbx, rbx
    jz .st
    mov edx, [rbx + 0x14]       ; queryType
    mov r8d, [rbx + 0x18]       ; queryCount
    cmp r8d, 64
    cmovb ecx, r8d
.st:
    mov [rax + VKQP_TYPE], edx
    mov [rax + VKQP_CNT], ecx
    mov [r12], rax
    xor eax, eax
    jmp .ret
.oom:
    mov eax, VK_ERROR_OUT_OF_HOST_MEMORY
.ret:
    pop r12
    pop rbx
    pret
pendfunc vk_create_qp

plfunc vk_get_qp_res
    push rbx
    push r12
    test rsi, rsi
    jz .ok
    test r9, r9
    jz .ok
    mov r10d, [rbp + 24]        ; fl
    mov r11, [rbp + 16]         ; stride
    test r11, r11
    jnz .st_ok
    mov r11d, 4
    test r10d, 1                ; is64
    jz .chk_av
    mov r11d, 8
.chk_av:
    test r10d, 4                ; avail
    jz .st_ok
    shl r11, 1
.st_ok:
    xor ebx, ebx                ; i = 0
.lp:
    cmp ebx, ecx
    jae .ok
    lea eax, [rdx + rbx]
    cmp eax, [rsi + VKQP_CNT]
    jae .ok
    mov r12, [rsi + VKQP_VAL + rax*8] ; v
    mov rax, rbx
    imul rax, r11
    add rax, r9                 ; dst
    test r10d, 1
    jz .v32
    mov [rax], r12
    test r10d, 4
    jz .nx
    mov qword [rax + 8], 1
    jmp .nx
.v32:
    mov [rax], r12d
    test r10d, 4
    jz .nx
    mov dword [rax + 4], 1
.nx:
    inc ebx
    jmp .lp
.ok:
    xor eax, eax
    pop r12
    pop rbx
    pret
pendfunc vk_get_qp_res

pfunc vk_fermi_exec_write_ts
    push rbx
    push r12
    sub rsp, 16
    test rsi, rsi
    jz .done
    cmp edx, [rsi + VKQP_CNT]
    jae .done
    mov rbx, rsi                ; q
    mov r12d, edx               ; qidx
    test r12d, r12d
    jz .ts0
    mov qword [rsp], 0          ; ptimer = 0
    mov rdi, [rdi + VKD_GPU]
    mov rsi, rsp
    xor edx, edx
    call PLT.fermi_sync
    mov rax, [rsp]
    mov ecx, 10000
    test rax, rax
    cmovz rax, rcx
    add rax, [rbx + VKQP_VAL]   ; q->val[0] + ptimer
    mov [rbx + VKQP_VAL + r12*8], rax
    jmp .done
.ts0:
    mov edi, 1                  ; CLOCK_MONOTONIC
    mov rsi, rsp
    call PLT.clock_gettime
    imul rax, [rsp], 1000000000
    add rax, [rsp + 8]
    mov [rbx + VKQP_VAL], rax
.done:
    add rsp, 16
    pop r12
    pop rbx
    pret
pendfunc vk_fermi_exec_write_ts

pfunc vk_fermi_exec_reset_qp
    test rdi, rdi
    jz .done
    xor ecx, ecx                ; i = 0
.lp:
    cmp ecx, edx
    jae .done
    lea eax, [rsi + rcx]
    cmp eax, [rdi + VKQP_CNT]
    jae .done
    mov qword [rdi + VKQP_VAL + rax*8], 0
    inc ecx
    jmp .lp
.done:
    pret
pendfunc vk_fermi_exec_reset_qp

include 'vk_fermi_dxvk_p4.inc'
include 'vk_fermi_dxvk_p5.inc'
