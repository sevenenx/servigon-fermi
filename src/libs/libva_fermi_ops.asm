; =============================================================================
; libva_fermi_ops.asm - 100% Pure FASM2 VA-API sm_21 VideoProc, IDCT & Fused Deint
; =============================================================================
format ELF64
include 'pic_abi.inc'
include 'libva_fermi_defs.inc'

extrn calloc
extrn free
extrn memcpy
extrn fermi_alloc
extrn fermi_free
extrn fermi_write
extrn fermi_read
extrn fermi_dma_copy
extrn fermi_launch
extrn fermi_sync

section '.text' executable align 16

; static void gpu_nv12_to_xrgb(d, s, o, dmode)
plfunc gpu_nv12_to_xrgb
    push rbx
    sub rsp, 120                ; [rsp+0..56]=launch stack args, [rsp+64..111]=cb(48B)
    mov rbx, rdi
    mov rax, [rsi + VS_GPUVA]
    mov [rsp + 64], rax         ; y
    mov r8d, [rsi + VS_STRIDE]
    mov r9d, [rsi + VS_H]
    imul r8d, r9d
    add rax, r8
    mov [rsp + 72], rax         ; uv
    mov rax, [rdx + VS_GPUVA]
    mov [rsp + 80], rax         ; dst
    mov r8d, [rdx + VS_W]
    mov r9d, [rdx + VS_H]
    mov [rsp + 88], r8d         ; w
    mov [rsp + 92], r9d         ; h
    mov eax, [rsi + VS_STRIDE]
    mov [rsp + 96], eax         ; ys
    mov [rsp + 100], eax        ; uvs
    mov eax, [rdx + VS_STRIDE]
    mov [rsp + 104], eax        ; ds
    mov [rsp + 108], ecx        ; dm
    ; gx = (w/4 + 31) / 32, gy = (h/2 + 3) / 4
    mov edx, r8d
    shr edx, 2
    add edx, 31
    shr edx, 5
    mov ecx, r9d
    shr ecx, 1
    add ecx, 3
    shr ecx, 2
    mov qword [rsp], 4          ; by
    mov qword [rsp + 8], 1      ; bz
    mov qword [rsp + 16], 32    ; gpr
    mov qword [rsp + 24], 0     ; shared
    lea rax, [rsp + 64]
    mov [rsp + 32], rax         ; cb
    mov qword [rsp + 40], 48    ; sizeof(cb)
    mov qword [rsp + 48], 1     ; async
    mov qword [rsp + 56], 0     ; gpu_ns
    mov rdi, [rbx + VD_GPU]
    mov esi, [rbx + VD_KNV2RGB]
    mov r8d, 1                  ; gz
    mov r9d, 32                 ; bx
    call PLT.fermi_launch
    add rsp, 120
    pop rbx
    pret
pendfunc gpu_nv12_to_xrgb

; static void gpu_xrgb_to_nv12(d, s, o)
plfunc gpu_xrgb_to_nv12
    push rbx
    sub rsp, 120                ; [rsp+64..103]=cb(40B)
    mov rbx, rdi
    mov rax, [rsi + VS_GPUVA]
    mov [rsp + 64], rax         ; src
    mov rax, [rdx + VS_GPUVA]
    mov [rsp + 72], rax         ; y
    mov r8d, [rdx + VS_STRIDE]
    mov r9d, [rdx + VS_H]
    imul r8d, r9d
    add rax, r8
    mov [rsp + 80], rax         ; uv
    mov r8d, [rdx + VS_W]
    mov r9d, [rdx + VS_H]
    mov [rsp + 88], r8d
    mov [rsp + 92], r9d
    mov eax, [rsi + VS_STRIDE]
    mov [rsp + 96], eax         ; ss
    mov eax, [rdx + VS_STRIDE]
    mov [rsp + 100], eax        ; ys
    mov edx, r8d
    shr edx, 2
    add edx, 15
    shr edx, 4
    mov ecx, r9d
    shr ecx, 1
    add ecx, 7
    shr ecx, 3
    mov qword [rsp], 8          ; by
    mov qword [rsp + 8], 1      ; bz
    mov qword [rsp + 16], 56    ; gpr
    mov qword [rsp + 24], 0     ; shared
    lea rax, [rsp + 64]
    mov [rsp + 32], rax
    mov qword [rsp + 40], 40
    mov qword [rsp + 48], 1
    mov qword [rsp + 56], 0
    mov rdi, [rbx + VD_GPU]
    mov esi, [rbx + VD_KRGB2NV]
    mov r8d, 1
    mov r9d, 16
    call PLT.fermi_launch
    add rsp, 120
    pop rbx
    pret
pendfunc gpu_xrgb_to_nv12

; static void gpu_deint(d, s, o, mode)
plfunc gpu_deint
    push rbx
    sub rsp, 120                ; [rsp+64..95]=cb(32B)
    mov rbx, rdi
    and ecx, 1
    cmp dword [rsi + VS_FOURCC], VA_FOURCC_NV12
    jne .no_uv
    cmp dword [rdx + VS_FOURCC], VA_FOURCC_NV12
    jne .no_uv
    or ecx, 2
.no_uv:
    mov rax, [rsi + VS_GPUVA]
    mov [rsp + 64], rax
    mov rax, [rdx + VS_GPUVA]
    mov [rsp + 72], rax
    mov r8d, [rdx + VS_W]
    mov r9d, [rdx + VS_H]
    mov [rsp + 80], r8d
    mov [rsp + 84], r9d
    mov eax, [rsi + VS_STRIDE]
    mov [rsp + 88], eax
    mov [rsp + 92], ecx
    mov edx, r8d
    shr edx, 4
    add edx, 31
    shr edx, 5
    lea ecx, [r9 + 3]
    shr ecx, 2
    mov qword [rsp], 4
    mov qword [rsp + 8], 1
    mov qword [rsp + 16], 32
    mov qword [rsp + 24], 0
    lea rax, [rsp + 64]
    mov [rsp + 32], rax
    mov qword [rsp + 40], 32
    mov qword [rsp + 48], 1
    mov qword [rsp + 56], 0
    mov rdi, [rbx + VD_GPU]
    mov esi, [rbx + VD_KDEINT]
    mov r8d, 1
    mov r9d, 32
    call PLT.fermi_launch
    add rsp, 120
    pop rbx
    pret
pendfunc gpu_deint

; void fva_materialize_deint(fva_drv_t *d, fva_surf_t *s)

include 'libva_fermi_ops_s2.inc'
