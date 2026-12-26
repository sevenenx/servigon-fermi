; vk_spirv_sm21_s2.inc (continuation of vk_spirv_sm21.asm)
.nx:
    mov rcx, r8
    jmp .lp
.done:
    pop r14
    pop r13
    pop r12
    pop rbx
    pret
pendfunc spv_prescan

; spv_fn_t *spv_find_fn(tbl=rdi, fn_id=esi)
plfunc spv_find_fn
    xor ecx, ecx
    mov edx, [rdi + TBL_NFN]
.lp:
    cmp ecx, edx
    jge .nf
    imul rax, rcx, SZ_SFN
    cmp [rdi + TBL_FNS + rax + SFN_ID], esi
    je .hit
    inc ecx
    jmp .lp
.hit:
    lea rax, [rdi + TBL_FNS + rax]
    pret
.nf:
    xor eax, eax
    pret
pendfunc spv_find_fn

include 'vk_spirv_sm21_p2.inc'
include 'vk_spirv_sm21_p3.inc'
include 'vk_spirv_sm21_p4.inc'
pic_noexec_stack
