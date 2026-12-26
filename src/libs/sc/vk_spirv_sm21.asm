; =============================================================================
; vk_spirv_sm21.asm - Khronos SPIR-V 1.3 v5 -> GF108M (sm_21) Compute Compiler
; =============================================================================
format ELF64
include 'pic_abi.inc'
include 'fermi_sc_defs.inc'
include 'fermi_sc_opcodes.inc'

extrn calloc
extrn free
extrn memcpy
extrn memset
extrn fsc_compile_spirv_gfx

MAX_SPV_ID   = 256
MAX_SPV_FIX  = 64
SPV_MAX_PHI  = 32
SPV_MAX_FN   = 8

; spv_phi_t (44B)
PHI_RES      = 0
PHI_REG      = 4
PHI_NP       = 8
PHI_VAL      = 12
PHI_BLK      = 28
SZ_PHI       = 44

; spv_fn_t (48B)
SFN_ID       = 0
SFN_START    = 8
SFN_END      = 16
SFN_NP       = 24
SFN_PAR      = 28
SZ_SFN       = 48

; spv_v5_tbl_t (1808B)
TBL_PHIS     = 0
TBL_NPHI     = 1408
TBL_FNS      = 1416
TBL_NFN      = 1800
SZ_TBL       = 1808

; Stack frame layout for vk_compile_spirv_to_sm21 (8424B, odd 5 pushes -> %16==8)
ST_IDS       = 0                ; spv_id_t[256] (2048B)
ST_VBIND     = 2048             ; int[256] (1024B)
ST_LPOS      = 3072             ; int[256] (1024B)
ST_LMERGE    = 4096             ; int[256] (1024B)
ST_ISMRG     = 5120             ; uint8_t[256] (256B)
ST_FIXES     = 5376             ; spv_fix_t[64] (1024B, 16B each)
ST_V5        = 6400             ; spv_v5_tbl_t (1808B)
ST_W         = 8208
ST_NW        = 8216
ST_OUT       = 8224
ST_MAXINS    = 8232
ST_OUTN      = 8240
ST_OUTSTG    = 8248
ST_LX        = 8256
ST_LY        = 8264
ST_LZ        = 8272
ST_OUTGPR    = 8280
ST_N         = 8288             ; size_t n
ST_PCHI      = 8296
ST_CURHI     = 8304
ST_RETPC     = 8312
ST_NEXTR     = 8320
ST_NFIX      = 8324
ST_STAGE     = 8328
ST_EFN       = 8332
ST_CURLBL    = 8336
ST_CALLRID   = 8340
ST_TMP0      = 8344
ST_TMP1      = 8348
ST_TMP2      = 8352
ST_TMP3      = 8356
ST_TMP4      = 8360
ST_TMP5      = 8364
SZ_SPV_FRM   = 8424

section '.text' executable align 16
include 'fermi_sc_pack.inc'

; void spv_prescan(w=rdi, nw=rsi, tbl=rdx)
plfunc spv_prescan
    push rbx
    push r12
    push r13
    push r14
    mov rbx, rdi                ; w
    mov r12, rsi                ; nw
    mov r13, rdx                ; tbl
    mov rdi, r13
    xor esi, esi
    mov edx, SZ_TBL
    call PLT.memset
    mov r14d, -1                ; cur_fn = -1
    mov rcx, 5                  ; pc = 5
.lp:
    cmp rcx, r12
    jae .done
    mov eax, [rbx + rcx * 4]
    mov edx, eax
    shr edx, 16                 ; cnt
    and eax, 0xFFFF             ; op
    test edx, edx
    jz .done
    lea r8, [rcx + rdx]
    cmp r8, r12
    ja .done
    cmp eax, 54
    jne .c55
    cmp edx, 3
    jb .nx
    mov r9d, [r13 + TBL_NFN]
    cmp r9d, SPV_MAX_FN
    jge .nx
    mov r14d, r9d
    inc r9d
    mov [r13 + TBL_NFN], r9d
    imul r10, r14, SZ_SFN
    lea r10, [r13 + TBL_FNS + r10]
    mov r11d, [rbx + rcx * 4 + 8]
    mov [r10 + SFN_ID], r11d
    mov [r10 + SFN_START], r8
    mov [r10 + SFN_END], r12
    jmp .nx
.c55:
    cmp eax, 55
    jne .c56
    cmp edx, 3
    jb .nx
    test r14d, r14d
    js .nx
    imul r10, r14, SZ_SFN
    lea r10, [r13 + TBL_FNS + r10]
    mov r9d, [r10 + SFN_NP]
    cmp r9d, 4
    jae .nx
    mov r11d, [rbx + rcx * 4 + 8]
    mov [r10 + SFN_PAR + r9 * 4], r11d
    inc r9d
    mov [r10 + SFN_NP], r9d
    jmp .nx
.c56:
    cmp eax, 56
    jne .c245
    test r14d, r14d
    js .nx
    imul r10, r14, SZ_SFN
    mov [r13 + TBL_FNS + r10 + SFN_END], rcx
    mov r14d, -1
    jmp .nx
.c245:
    cmp eax, 245
    jne .nx
    cmp edx, 5
    jb .nx
    mov r9d, [r13 + TBL_NPHI]
    cmp r9d, SPV_MAX_PHI
    jge .nx
    imul r10, r9, SZ_PHI
    inc r9d
    mov [r13 + TBL_NPHI], r9d
    lea r10, [r13 + TBL_PHIS + r10]
    mov r11d, [rbx + rcx * 4 + 8]
    mov [r10 + PHI_RES], r11d
    mov dword [r10 + PHI_NP], 0
    mov r9d, 3                  ; k = 3
.plp:
    lea r11d, [r9 + 1]
    cmp r11d, edx
    jae .nx
    mov eax, [r10 + PHI_NP]
    cmp eax, 4
    jae .nx
    lea r11, [rcx + r9]
    mov edi, [rbx + r11 * 4]
    mov [r10 + PHI_VAL + rax * 4], edi
    mov edi, [rbx + r11 * 4 + 4]
    mov [r10 + PHI_BLK + rax * 4], edi
    inc eax
    mov [r10 + PHI_NP], eax
    add r9d, 2
    jmp .plp

include 'vk_spirv_sm21_s2.inc'
