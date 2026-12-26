; vk_spirv_sm21_p2_s2.inc (continuation of vk_spirv_sm21_p2.inc)
; void spv_add_fix(frame=rdi, lid=esi, ssy=edx)
plfunc spv_add_fix
    mov eax, [rdi + ST_NFIX]
    cmp eax, MAX_SPV_FIX
    jge .r
    shl rax, 4
    mov rcx, [rdi + ST_N]
    mov [rdi + ST_FIXES + rax], rcx
    mov [rdi + ST_FIXES + rax + 8], esi
    mov [rdi + ST_FIXES + rax + 12], dl
    inc dword [rdi + ST_NFIX]
.r:
    pret
pendfunc spv_add_fix
