; =============================================================================
; libfermi_v51_perf.asm - v5.1 Zero-Socket GTT Staging, Dirty-Rect & RT Swap
; =============================================================================
format ELF64
include 'pic_abi.inc'
include 'fermi_core_defs.inc'

extrn memcpy
extrn fermi_gtt_alloc
extrn fermi_dma_copy
extrn fermi_push_raw_async
extrn fermi_adv_tile_mode

section '.text' executable align 16

; static int ensure_gtt_stage(ctx) -> eax (1=ready, 0=unavail)
plfunc ensure_gtt_stage
    push rbx
    sub rsp, 8
    mov rbx, rdi
    mov eax, [rbx + OFF_FC_GTT_OK]
    test eax, eax
    jg .ready
    jl .no
    mov rdi, rbx
    mov esi, FERMI_STAGE_BYTES  ; 4 MiB persistent PCIe GTT staging buffer!
    lea rdx, [rbx + OFF_FC_GTT_ST]
    call PLT.fermi_gtt_alloc
    test eax, eax
    jnz .fail
    mov dword [rbx + OFF_FC_GTT_OK], 1
.ready:
    mov eax, 1
    jmp .ret
.fail:
    mov dword [rbx + OFF_FC_GTT_OK], -1
.no:
    xor eax, eax
.ret:
    add rsp, 8
    pop rbx
    pret
pendfunc ensure_gtt_stage

; int fermi_gtt_stage_write(ctx, gpu_va, src, size) -> 0=ok, <0=err, 1=fallback
pfunc fermi_gtt_stage_write
    push rbx
    push r12
    push r13
    push r14
    push r15
    sub rsp, 24                 ; [rsp]=chunk, 16B aligned!
    mov rbx, rdi
    mov r12, rsi
    mov r13, rdx
    mov r14, rcx
    call ensure_gtt_stage
    test eax, eax
    jz .fb
    xor r15d, r15d
.lp:
    cmp r15, r14
    jae .ok
    mov rcx, r14
    sub rcx, r15
    cmp rcx, FERMI_STAGE_BYTES
    jbe .c2
    mov ecx, FERMI_STAGE_BYTES
.c2:
    cmp rcx, 65536
    jbe .c3
    and rcx, -4096
.c3:
    mov [rsp], rcx
    mov rdi, [rbx + OFF_FC_GTT_ST + GTT_CPU]
    lea rsi, [r13 + r15]
    mov rdx, rcx
    call PLT.memcpy
    mov rcx, [rsp]
    mov rdi, rbx
    mov rsi, [rbx + OFF_FC_GTT_ST + GTT_VA]
    lea rdx, [r12 + r15]
    xor r8d, r8d
    xor r9d, r9d
    call PLT.fermi_dma_copy
    test eax, eax
    jnz .ret
    add r15, [rsp]
    jmp .lp
.ok:
    xor eax, eax
    jmp .ret
.fb:
    mov eax, 1
.ret:
    add rsp, 24
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    pret
pendfunc fermi_gtt_stage_write

; int fermi_gtt_stage_read(ctx, gpu_va, dst, size) -> 0=ok, <0=err, 1=fallback
pfunc fermi_gtt_stage_read
    push rbx
    push r12
    push r13
    push r14
    push r15
    sub rsp, 24
    mov rbx, rdi
    mov r12, rsi
    mov r13, rdx
    mov r14, rcx
    call ensure_gtt_stage
    test eax, eax
    jz .fb
    xor r15d, r15d
.lp:
    cmp r15, r14
    jae .ok
    mov rcx, r14
    sub rcx, r15
    cmp rcx, FERMI_STAGE_BYTES
    jbe .c2
    mov ecx, FERMI_STAGE_BYTES
.c2:
    cmp rcx, 65536
    jbe .c3
    and rcx, -4096
.c3:
    mov [rsp], rcx
    mov rdi, rbx
    lea rsi, [r12 + r15]
    mov rdx, [rbx + OFF_FC_GTT_ST + GTT_VA]
    xor r8d, r8d
    xor r9d, r9d
    call PLT.fermi_dma_copy
    test eax, eax
    jnz .ret
    mov rdx, [rsp]
    lea rdi, [r13 + r15]
    mov rsi, [rbx + OFF_FC_GTT_ST + GTT_CPU]
    call PLT.memcpy
    add r15, [rsp]
    jmp .lp
.ok:
    xor eax, eax
    jmp .ret
.fb:
    mov eax, 1
.ret:
    add rsp, 24
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    pret
pendfunc fermi_gtt_stage_read

; void fermi_3d_set_dirty_rect(ctx, x, y, w, h) - w==0 disables partial scissor/detile
pfunc fermi_3d_set_dirty_rect
    test rdi, rdi
    jz .r
    mov [rdi + OFF_FC_DRECT + 0], esi
    mov [rdi + OFF_FC_DRECT + 4], edx
    mov [rdi + OFF_FC_DRECT + 8], ecx
    mov [rdi + OFF_FC_DRECT + 12], r8d
.r: pret
pendfunc fermi_3d_set_dirty_rect

; void fermi_3d_swap_rt(fermi_3d_state_t *st) - double-buffer RT0_A <-> RT0_B!
pfunc fermi_3d_swap_rt
    test rdi, rdi
    jz .r
    mov rax, FERMI_VA_TILED_RT
    mov rcx, FERMI_VA_TILED_RT + 0x00800000
    cmp [rdi + OFF_3D_RTBL], rax
    cmove rax, rcx
    mov [rdi + OFF_3D_RTBL], rax
.r: pret
pendfunc fermi_3d_swap_rt

include 'libfermi_detile_rect.inc'
pic_noexec_stack
