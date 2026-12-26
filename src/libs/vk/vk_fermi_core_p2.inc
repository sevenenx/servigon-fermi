; =============================================================================
; vk_fermi_core_p2.inc - Physical Device Query Functions
; =============================================================================

plfunc vk_destroy_inst
    push rbx
    sub rsp, 8
    test rdi, rdi
    jz .done
    mov rbx, rdi
    mov rdi, [rbx + VKI_PHYS]
    call PLT.free
    mov rdi, rbx
    call PLT.free
.done:
    add rsp, 8
    pop rbx
    pret
pendfunc vk_destroy_inst

plfunc vk_enum_phys_devs
    test rdx, rdx
    jnz .have
    mov dword [rsi], 1
    xor eax, eax
    pret
.have:
    cmp dword [rsi], 0
    jne .ok
    mov eax, VK_INCOMPLETE
    pret
.ok:
    mov rax, [rdi + VKI_PHYS]
    mov [rdx], rax
    mov dword [rsi], 1
    xor eax, eax
    pret
pendfunc vk_enum_phys_devs

plfunc vk_get_phys_props
    push rbx
    mov rbx, rsi
    mov rdi, rbx
    xor eax, eax
    mov ecx, SZ_VKPP / 8
    rep stosq
    mov dword [rbx + VKPP_APIVER], VK_API_VER_1_1
    mov dword [rbx + VKPP_DRVVER], VK_DRV_VER_4_0
    mov dword [rbx + VKPP_VENDOR], 0x10DE
    mov dword [rbx + VKPP_DEVID], 0x0DEF
    mov dword [rbx + VKPP_DEVTYPE], 2
    lea rdi, [rbx + VKPP_NAME]
    lea rsi, [k_dev_name]
    mov ecx, 34
    rep movsb
    mov rax, [k_uuid]
    mov [rbx + VKPP_UUID], rax
    mov rax, [k_uuid + 8]
    mov [rbx + VKPP_UUID + 8], rax
    mov dword [rbx + VKPP_LIMITS + 0], 4096
    mov dword [rbx + VKPP_LIMITS + 4], 4096
    mov dword [rbx + VKPP_LIMITS + 12], 4096
    mov dword [rbx + VKPP_LIMITS + 412], 5
    mov dword [rbx + VKPP_LIMITS + 416], 5
    pop rbx
    pret
pendfunc vk_get_phys_props

plfunc vk_get_phys_props2
    add rsi, 16
    call vk_get_phys_props
    pret
pendfunc vk_get_phys_props2

plfunc vk_get_phys_feats
    mov rdi, rsi
    xor eax, eax
    mov ecx, 55                 ; 220 / 4
    rep stosd
    mov dword [rsi + 16], 1
    mov dword [rsi + 44], 1
    mov dword [rsi + 56], 1
    mov dword [rsi + 76], 1
    mov dword [rsi + 96], 1
    pret
pendfunc vk_get_phys_feats

plfunc vk_get_phys_feats2
    add rsi, 16
    call vk_get_phys_feats
    pret
pendfunc vk_get_phys_feats2

plfunc vk_get_phys_mem_props
    push rbx
    sub rsp, 8
    mov rbx, rsi
    mov rdi, rbx
    xor eax, eax
    mov ecx, SZ_VKMP / 8
    rep stosq
    mov dword [rbx + VKMP_HCNT], 1
    mov qword [rbx + VKMP_HEAPS + 0], FERMI_TOTAL_VRAM
    mov dword [rbx + VKMP_HEAPS + 8], 1
    mov dword [rbx + VKMP_TCNT], 1
    mov dword [rbx + VKMP_TYPES + 0], 7
    mov dword [rbx + VKMP_TYPES + 4], 0
    lea rdi, [k_fermi0]
    mov esi, 6                  ; R_OK | W_OK
    call PLT.access
    test eax, eax
    jnz .done
    mov dword [rbx + VKMP_HCNT], 2
    mov qword [rbx + VKMP_HEAPS + 16], FERMI_GTT_BYTES
    mov dword [rbx + VKMP_HEAPS + 24], 0
    mov dword [rbx + VKMP_TCNT], 2
    mov dword [rbx + VKMP_TYPES + 8], 14
    mov dword [rbx + VKMP_TYPES + 12], 1
.done:
    add rsp, 8
    pop rbx
    pret
pendfunc vk_get_phys_mem_props

plfunc vk_get_phys_mem_props2
    add rsi, 16
    call vk_get_phys_mem_props
    pret
pendfunc vk_get_phys_mem_props2

plfunc vk_get_qfam_props
    test rdx, rdx
    jnz .have
    mov dword [rsi], 1
    pret
.have:
    cmp dword [rsi], 1
    jb .done
    mov dword [rdx + 0], 7
    mov dword [rdx + 4], 1
    mov dword [rdx + 8], 64
    mov dword [rdx + 12], 1
    mov dword [rdx + 16], 1
    mov dword [rdx + 20], 1
    mov dword [rsi], 1
.done:
    pret
pendfunc vk_get_qfam_props

plfunc vk_get_qfam_props2
    test rdx, rdx
    jnz .have
    mov dword [rsi], 1
    pret
.have:
    cmp dword [rsi], 1
    jb .done
    add rdx, 16
    call vk_get_qfam_props
.done:
    pret
pendfunc vk_get_qfam_props2
