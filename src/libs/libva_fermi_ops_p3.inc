; libva_fermi_ops_p3.inc - fva_ren_pic, fva_end_pic & VAImage ops

pfunc fva_ren_pic
    push rbx
    push r12
    push r13
    push r14
    push r15
    sub rsp, 136                ; [rsp+0..56]=launch, [64..103]=cb, [104]=nb, [112]=bs, [120]=tmp
    mov rbx, [rdi + OFF_VAC_DRV]
    mov eax, [rbx + VD_CURTGT]
    test eax, eax
    jz .err
    cmp eax, FVA_MAX_SURF
    jae .err
    imul rax, rax, SZ_VSURF
    lea r12, [rbx + VD_SURFS + rax] ; dst
    mov [rsp + 112], rdx        ; bs
    mov [rsp + 104], ecx        ; nb
    xor r13d, r13d              ; i = 0
.loop:
    cmp r13d, [rsp + 104]
    jge .ok
    mov rax, [rsp + 112]
    mov eax, [rax + r13*4]
    test eax, eax
    jz .next
    cmp eax, FVA_MAX_BUF
    jae .next
    imul rax, rax, SZ_VBUF
    lea r14, [rbx + VD_BUFS + rax] ; b
    cmp dword [r14 + VB_USED], 0
    je .next
    cmp dword [r14 + VB_TYPE], VAProcPipelineParameterBufferType
    jne .chk_slice
    cmp qword [r14 + VB_SIZE], SZ_VAPPB
    jb .next
    mov r15, [r14 + VB_DATA]    ; pp
    mov eax, [r15]              ; pp->surface
    test eax, eax
    jz .next
    cmp eax, FVA_MAX_SURF
    jae .next
    imul rcx, rax, SZ_VSURF
    lea rcx, [rbx + VD_SURFS + rcx] ; src
    cmp dword [rcx + VS_USED], 0
    je .next
    mov edx, [r15 + OFF_VAPPB_FFL]
    test edx, 1
    jz .not_deint
    cmp dword [rcx + VS_FOURCC], VA_FOURCC_NV12
    jne .imm_deint
    cmp dword [r12 + VS_FOURCC], VA_FOURCC_NV12
    jne .imm_deint
    mov [r12 + VS_PSRC], eax
    mov eax, 1
    mov esi, 3
    test edx, 2
    cmovnz eax, esi
    mov [r12 + VS_PMODE], eax
    jmp .next
.imm_deint:
    mov dword [r12 + VS_PSRC], 0
    mov rdi, rbx
    mov rsi, rcx
    mov ecx, edx
    shr ecx, 1
    and ecx, 1
    mov rdx, r12
    call gpu_deint
    jmp .next
.not_deint:
    cmp dword [rcx + VS_FOURCC], VA_FOURCC_NV12
    jne .chk_r2n
    cmp dword [r12 + VS_FOURCC], VA_FOURCC_BGRX
    jne .chk_r2n
    mov dword [r12 + VS_PSRC], 0
    mov eax, [rcx + VS_PSRC]
    test eax, eax
    jz .plain_n2r
    cmp eax, FVA_MAX_SURF
    jae .plain_n2r
    imul rdx, rax, SZ_VSURF
    lea rsi, [rbx + VD_SURFS + rdx]
    cmp dword [rsi + VS_USED], 0
    je .plain_n2r
    mov rdi, rbx
    mov rdx, r12
    mov ecx, [rcx + VS_PMODE]
    call gpu_nv12_to_xrgb
    jmp .next
.plain_n2r:
    mov rdi, rbx
    mov rsi, rcx
    mov rdx, r12
    xor ecx, ecx
    call gpu_nv12_to_xrgb
    jmp .next
.chk_r2n:
    cmp dword [rcx + VS_FOURCC], VA_FOURCC_BGRX
    jne .copy_s
    cmp dword [r12 + VS_FOURCC], VA_FOURCC_NV12
    jne .copy_s
    mov dword [r12 + VS_PSRC], 0
    mov rdi, rbx
    mov rsi, rcx
    mov rdx, r12
    call gpu_xrgb_to_nv12
    jmp .next
.copy_s:
    mov [rsp + 120], rcx
    mov rdi, rbx
    mov rsi, rcx
    call fva_materialize_deint
    mov rcx, [rsp + 120]
    mov dword [r12 + VS_PSRC], 0
    mov rax, [rcx + VS_SIZE]
    cmp rax, [r12 + VS_SIZE]
    cmova rax, [r12 + VS_SIZE]
    mov rdi, [rbx + VD_GPU]
    mov rsi, [rcx + VS_GPUVA]
    mov rdx, [r12 + VS_GPUVA]
    mov rcx, rax
    xor r8d, r8d
    xor r9d, r9d
    call PLT.fermi_dma_copy
    jmp .next
.chk_slice:
    cmp dword [r14 + VB_TYPE], VASliceDataBufferType
    jne .next
    cmp qword [r14 + VB_SIZE], 16
    jb .next
    mov r15, [r14 + VB_DATA]    ; hdr
    cmp dword [r15], 0x46494443
    jne .next
    mov eax, [r15 + 4]          ; n_blocks
    test eax, eax
    jz .next
    shl rax, 8                  ; bsz = n_blocks * 256
    mov r14, rax                ; save bsz
    lea rcx, [rax*2]
    cmp [rbx + VD_SCRSZ], rcx
    jae .scr_ok
    mov rsi, [rbx + VD_SCRVA]
    test rsi, rsi
    jz .scr_alloc
    mov rdi, [rbx + VD_GPU]
    call PLT.fermi_free
.scr_alloc:
    mov rdi, [rbx + VD_GPU]
    lea rsi, [r14*2]
    mov edx, 4096
    xor ecx, ecx
    call PLT.fermi_alloc
    mov [rbx + VD_SCRVA], rax
    lea rcx, [r14*2]
    mov [rbx + VD_SCRSZ], rcx
.scr_ok:
    mov rdi, [rbx + VD_GPU]
    mov rsi, [rbx + VD_SCRVA]
    lea rdx, [r15 + 16]
    mov rcx, r14
    call PLT.fermi_write
    mov rax, [rbx + VD_SCRVA]
    add rax, r14                ; pva
    cmp dword [r15 + 8], 0
    je .launch_idct
    mov rdi, [rbx + VD_GPU]
    mov rsi, rax
    lea rdx, [r15 + 16 + r14]
    mov rcx, r14
    call PLT.fermi_write

include 'libva_fermi_ops_p3_s2.inc'
include 'libva_fermi_ops_p3_s3.inc'
