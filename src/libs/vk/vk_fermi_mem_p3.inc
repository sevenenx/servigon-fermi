; =============================================================================
; vk_fermi_mem_p3.inc - Images & ImageViews
; =============================================================================

pfunc vk_fermi_CreateImg
    push rbx
    push r12
    mov rbx, rsi                ; ci
    mov r12, rcx                ; out
    mov edi, 1
    mov esi, SZ_VK_IMG
    call PLT.calloc
    test rax, rax
    jz .oom
    mov edx, [rbx + 0x1C]       ; extent.width
    mov [rax + VKIM_W], edx
    mov edx, [rbx + 0x20]       ; extent.height
    mov [rax + VKIM_H], edx
    mov ecx, [rbx + 0x18]       ; format
    mov [rax + VKIM_FMT], ecx
    mov edx, [rbx + 0x28]       ; mipLevels
    mov r8d, 1
    test edx, edx
    cmovz edx, r8d
    mov [rax + VKIM_MIPS], edx
    mov edx, [rbx + 0x2C]       ; arrayLayers
    mov r9d, edx
    test edx, edx
    cmovz edx, r8d
    mov [rax + VKIM_LAYERS], edx
    mov edx, [rbx + 0x30]       ; samples
    test edx, edx
    cmovz edx, r8d
    mov [rax + VKIM_SAMPLES], edx
    mov r10d, [rbx + 0x10]      ; flags
    mov [rax + VKIM_FLAGS], r10d
    mov edx, [rbx + 0x38]       ; usage
    mov [rax + VKIM_USAGE], edx
    xor edx, edx
    cmp ecx, 100
    je .r32
    cmp ecx, 126
    je .r32
    cmp ecx, 129
    jne .nr32
.r32:
    mov edx, 1
.nr32:
    mov [rax + VKIM_IS_R32F], edx
    xor edx, edx
    test r10d, 0x10
    jnz .cb
    cmp r9d, 6
    jne .ncb
.cb:
    mov edx, 1
.ncb:
    mov [rax + VKIM_IS_CUBE], edx
    mov [r12], rax
    xor eax, eax
    jmp .ret
.oom:
    mov eax, VK_ERROR_OUT_OF_HOST_MEMORY
.ret:
    pop r12
    pop rbx
    pret
pendfunc vk_fermi_CreateImg

pfunc vk_fermi_DestroyImg
    mov rdi, rsi
    call PLT.free
    pret
pendfunc vk_fermi_DestroyImg

pfunc vk_fermi_GetImgReq
    mov eax, [rsi + VKIM_W]
    mov ecx, [rsi + VKIM_H]
    imul rax, rcx
    shl rax, 2
    mov ecx, [rsi + VKIM_LAYERS]
    mov r8d, 1
    test ecx, ecx
    cmovz ecx, r8d
    imul rax, rcx
    add rax, 4095
    and rax, -4096
    mov [rdx + 0], rax
    mov qword [rdx + 8], 4096
    mov dword [rdx + 16], 1
    pret
pendfunc vk_fermi_GetImgReq

pfunc vk_fermi_BindImg
    mov [rsi + VKIM_MEM], rdx
    mov rax, [rdx + VKM_VA]
    add rax, rcx
    mov [rsi + VKIM_VA], rax
    xor eax, eax
    pret
pendfunc vk_fermi_BindImg

pfunc vk_fermi_CreateImgView
    push rbx
    push r12
    mov rbx, rsi                ; ci
    mov r12, rcx                ; out
    mov edi, 1
    mov esi, SZ_VK_IV
    call PLT.calloc
    test rax, rax
    jz .oom
    mov rdx, [rbx + 0x18]       ; ci->image
    mov [rax + VKIV_IMG], rdx
    mov edx, [rbx + 0x20]       ; ci->viewType
    mov [rax + VKIV_TYPE], edx
    mov edx, [rbx + 0x24]       ; ci->format
    mov [rax + VKIV_FMT], edx
    mov [r12], rax
    xor eax, eax
    jmp .ret
.oom:
    mov eax, VK_ERROR_OUT_OF_HOST_MEMORY
.ret:
    pop r12
    pop rbx
    pret
pendfunc vk_fermi_CreateImgView

pfunc vk_fermi_DestroyImgView
    mov rdi, rsi
    call PLT.free
    pret
pendfunc vk_fermi_DestroyImgView
