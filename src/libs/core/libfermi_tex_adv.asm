; =============================================================================
; libfermi_tex_adv.asm - 100% Pure FASM2 Block-Linear DXT1/DXT5, Mips, Cube & TIC
; Async TIC/TSC & M2MF swizzle via fermi_push_raw_async for zero Frame-0 stalls!
; =============================================================================
format ELF64
include 'pic_abi.inc'
include 'fermi_core_defs.inc'

extrn malloc
extrn free
extrn memcpy
extrn fermi_alloc
extrn fermi_free
extrn fermi_write
extrn fermi_push_raw
extrn fermi_push_raw_async

section '.data' writeable align 8
plobj g_bl_cursor
    dq FERMI_VA_TILED_POOL
pendobj g_bl_cursor

section '.text' executable align 16

pfunc fermi_adv_tile_mode
    mov eax, 0x40
    cmp edi, 64
    ja .r
    mov eax, 0x30
    cmp edi, 32
    ja .r
    mov eax, 0x20
    cmp edi, 16
    ja .r
    mov eax, 0x10
    cmp edi, 8
    ja .r
    xor eax, eax
.r: pret
pendfunc fermi_adv_tile_mode

plfunc tile_y
    mov ecx, edi
    shr ecx, 4
    and ecx, 7
    mov eax, 8
    shl eax, cl
    pret
pendfunc tile_y

pfunc fermi_bl_reset
    mov qword [g_bl_cursor], FERMI_VA_TILED_POOL
    pret
pendfunc fermi_bl_reset

pfunc fermi_bl_alloc
    add rdi, 65535
    and rdi, -65536
    test rdi, rdi
    mov eax, 65536
    cmovz rdi, rax
    mov rax, [g_bl_cursor]
    lea rcx, [rax + rdi]
    mov rdx, FERMI_VA_TILED_POOL + FERMI_TILED_POOL_SZ
    cmp rcx, rdx
    jbe .ok
    mov rax, FERMI_VA_TILED_POOL
    lea rcx, [rax + rdi]
.ok:
    mov [g_bl_cursor], rcx
    pret
pendfunc fermi_bl_alloc

; static void pb_m2mf_inline(uint32_t *pb, uint32_t *n, uint64_t va, const uint32_t *w, uint32_t cnt)
pfunc fermi_pb_m2mf_inline
    mov eax, [rsi]
    lea r9, [rdi + rax*4]
    mov dword [r9], (1 shl 29) or (2 shl 16) or (SUBCH_M2MF shl 13) or (0x0238 shr 2)
    mov r10, rdx
    shr r10, 32
    mov [r9 + 4], r10d
    mov [r9 + 8], edx
    mov dword [r9 + 12], (1 shl 29) or (2 shl 16) or (SUBCH_M2MF shl 13) or (0x031C shr 2)
    lea r10d, [r8*4]
    mov [r9 + 16], r10d
    mov dword [r9 + 20], 1
    mov dword [r9 + 24], (1 shl 29) or (1 shl 16) or (SUBCH_M2MF shl 13) or (0x0300 shr 2)
    mov dword [r9 + 28], 0x00100111
    mov r10d, r8d
    and r10d, 0x1FFF
    shl r10d, 16
    or r10d, (3 shl 29) or (SUBCH_M2MF shl 13) or (0x0304 shr 2)
    mov [r9 + 32], r10d
    add r9, 36
    xor r10d, r10d
.cp: cmp r10d, r8d
    jae .dn
    mov r11d, [rcx + r10*4]
    mov [r9 + r10*4], r11d
    inc r10d
    jmp .cp
.dn:
    lea eax, [rax + r8 + 9]
    mov [rsi], eax
    pret
pendfunc fermi_pb_m2mf_inline

; static int m2mf_swizzle(ctx, src_lin, src_pitch, dst_bl, bl_pitch, rows, tm)
plfunc m2mf_swizzle
    sub rsp, 128
    mov eax, [rbp + 16]         ; 7th arg = tm
    mov dword [rsp], (1 shl 29) or (5 shl 16) or (SUBCH_M2MF shl 13) or (0x0220 shr 2)
    mov [rsp + 4], eax          ; tm
    mov [rsp + 8], r8d          ; bl_pitch
    mov [rsp + 12], r9d         ; rows
    mov dword [rsp + 16], 1
    mov dword [rsp + 20], 0
    mov dword [rsp + 24], (1 shl 29) or (2 shl 16) or (SUBCH_M2MF shl 13) or (0x0238 shr 2)
    mov rax, rcx
    shr rax, 32
    mov [rsp + 28], eax
    mov [rsp + 32], ecx
    mov dword [rsp + 36], (1 shl 29) or (2 shl 16) or (SUBCH_M2MF shl 13) or (0x030C shr 2)
    mov rax, rsi
    shr rax, 32
    mov [rsp + 40], eax
    mov [rsp + 44], esi
    mov dword [rsp + 48], (1 shl 29) or (1 shl 16) or (SUBCH_M2MF shl 13) or (0x0314 shr 2)
    mov [rsp + 52], edx         ; src_pitch
    mov dword [rsp + 56], (1 shl 29) or (2 shl 16) or (SUBCH_M2MF shl 13) or (0x034C shr 2)
    mov dword [rsp + 60], 0
    mov dword [rsp + 64], 0
    mov dword [rsp + 68], (1 shl 29) or (2 shl 16) or (SUBCH_M2MF shl 13) or (0x031C shr 2)
    mov [rsp + 72], edx         ; src_pitch
    mov [rsp + 76], r9d         ; rows
    mov dword [rsp + 80], (1 shl 29) or (1 shl 16) or (SUBCH_M2MF shl 13) or (0x0300 shr 2)
    mov dword [rsp + 84], 0x00100010
    mov rsi, rsp
    mov edx, 22
    xor ecx, ecx
    call PLT.fermi_push_raw
    add rsp, 128
    pret
pendfunc m2mf_swizzle

; static int write_tic_tsc(ctx, slot, tic[8], tsc[8]) -> ASYNC!
plfunc write_tic_tsc
    push rbx
    push r12
    push r13
    push r14
    sub rsp, 272                ; [rsp]=pb[64](256B), [rsp+256]=n(4B)
    mov rbx, rdi
    mov r12d, esi               ; slot
    mov r13, rdx                ; tic
    mov r14, rcx                ; tsc
    mov dword [rsp + 256], 0
    mov rdi, rsp
    lea rsi, [rsp + 256]
    mov edx, r12d
    shl rdx, 5
    add rdx, VA_TIC
    mov rcx, r13
    mov r8d, 8
    call fermi_pb_m2mf_inline
    mov rdi, rsp
    lea rsi, [rsp + 256]
    mov edx, r12d
    shl rdx, 5
    add rdx, VA_TSC
    mov rcx, r14
    mov r8d, 8
    call fermi_pb_m2mf_inline
    mov eax, [rsp + 256]
    lea rcx, [rsp + rax*4]
    mov dword [rcx], (1 shl 29) or (1 shl 16) or (SUBCH_3D shl 13) or (0x1334 shr 2)
    mov dword [rcx + 4], 0
    mov dword [rcx + 8], (1 shl 29) or (1 shl 16) or (SUBCH_3D shl 13) or (0x1330 shr 2)
    mov dword [rcx + 12], 0
    mov dword [rcx + 16], (1 shl 29) or (1 shl 16) or (SUBCH_3D shl 13) or (0x1338 shr 2)
    mov dword [rcx + 20], 0
    add eax, 6
    mov rdi, rbx
    mov rsi, rsp
    mov edx, eax
    call PLT.fermi_push_raw_async
    add rsp, 272
    pop r14
    pop r13
    pop r12
    pop rbx
    pret
pendfunc write_tic_tsc

include 'libfermi_tex_adv_p2.inc'
pic_noexec_stack
