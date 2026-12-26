; =============================================================================
; vk_spirv_gfx.asm - Khronos SPIR-V Vertex & Fragment -> GF108M (sm_21) SASS
; =============================================================================
format ELF64
include 'pic_abi.inc'
include 'fermi_sc_defs.inc'
include 'fermi_sc_opcodes.inc'

extrn calloc
extrn free
extrn memcpy
extrn memset

SG_MAX_ID    = 256
SG_MAX_MEMB  = 16

; sg_id_t (20B)
SGID_KIND    = 0
SGID_NCOMP   = 1
SGID_BANK    = 2
SGID_DIM     = 3
SGID_DEP     = 4
SGID_BTIN    = 5
SGID_SLOT    = 6
SGID_CVAL    = 8
SGID_TYID    = 12
SGID_R       = 14
SZ_SGID      = 20

; sg_struct_t (66B)
SGST_OFF     = 0
SGST_TY      = 32
SGST_NM      = 64
SZ_SGST      = 66

; Stack frame for fsc_compile_spirv_gfx (21208B, odd 5 pushes -> %16==8)
GF_INS       = 0                ; uint64_t[2048] (16384B)
GF_TYCOMP    = 16384            ; uint8_t[256]
GF_TYDIM     = 16640            ; uint8_t[256]
GF_TYDEP     = 16896            ; uint8_t[256]
GF_DSET      = 17152            ; uint8_t[256]
GF_PTRTGT    = 17408            ; uint16_t[256] (512B)
GF_LOC       = 17920            ; int[256] (1024B)
GF_BIND      = 18944            ; int[256] (1024B)
GF_BTIN      = 19968            ; int[256] (1024B)
GF_SPH       = 20992            ; uint32_t[20] (80B)
GF_IDS       = 21072            ; sg_id_t*
GF_STYS      = 21080            ; sg_struct_t*
GF_W         = 21088            ; const uint32_t*
GF_NW        = 21096            ; size_t
GF_OUT       = 21104            ; fsc_prog_t*
GF_N         = 21112            ; size_t n
GF_STAGE     = 21120            ; uint32_t
GF_NEXTR     = 21124            ; uint32_t
GF_WREG      = 21128            ; uint32_t
GF_HASOPS    = 21132            ; int
GF_USEFC     = 21136            ; int
GF_MAXIN     = 21140            ; uint32_t
GF_MAXOUT    = 21144            ; uint32_t
GF_T0        = 21148
GF_T1        = 21152
GF_T2        = 21156
GF_T3        = 21160
GF_T4        = 21164
GF_T5        = 21168
SZ_GF_FRM    = 21208

section '.text' executable align 16
include 'fermi_sc_pack.inc'
include 'fermi_sc_sph.inc'

; uint32_t sg_reg_f(frame=rdi)
plfunc sg_reg_f
    mov eax, [rdi + GF_NEXTR]
    cmp eax, 62
    jae .cap
    lea edx, [rax + 1]
    mov [rdi + GF_NEXTR], edx
    pret
.cap:
    mov eax, 61
    pret
pendfunc sg_reg_f

; void sg_emit_f(frame=rdi, ins=rsi)
plfunc sg_emit_f
    mov rcx, [rdi + GF_N]
    cmp rcx, FSC_MAX_INSNS
    jae .r
    mov [rdi + GF_INS + rcx * 8], rsi
    inc rcx
    mov [rdi + GF_N], rcx
.r:
    pret
pendfunc sg_emit_f

; void sg_ensure_val_f(frame=rdi, id=esi)
plfunc sg_ensure_val_f
    push rbx
    push r12
    mov rbx, rdi
    cmp esi, SG_MAX_ID
    jae .r
    imul r12, rsi, SZ_SGID
    add r12, [rbx + GF_IDS]
    cmp byte [r12 + SGID_KIND], 6
    je .r
    cmp byte [r12 + SGID_KIND], 5
    jne .r
    mov rdi, rbx
    call sg_reg_f
    mov byte [r12 + SGID_KIND], 6
    mov byte [r12 + SGID_NCOMP], 1
    mov [r12 + SGID_R], al
    mov edi, eax
    mov esi, [r12 + SGID_CVAL]
    call sp_mov32i
    mov rdi, rbx
    mov rsi, rax
    call sg_emit_f
.r:
    pop r12
    pop rbx
    pret
pendfunc sg_ensure_val_f

include 'vk_spirv_gfx_p2.inc'
include 'vk_spirv_gfx_p3.inc'
include 'vk_spirv_gfx_p4.inc'
pic_noexec_stack
