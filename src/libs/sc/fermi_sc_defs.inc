; =============================================================================
; fermi_sc_defs.inc - LP64 Struct Offsets & Constants for Shader Compiler v5
; =============================================================================

; Shader stages
FSC_STAGE_VP      = 0
FSC_STAGE_TCS     = 1
FSC_STAGE_TES     = 2
FSC_STAGE_GP      = 3
FSC_STAGE_FP      = 4
FSC_STAGE_COMP    = 5

; Limits
FSC_MAX_VARS      = 96
FSC_MAX_INSNS     = 2048
FSC_MAX_BIN       = 16464

; Variable kinds (FSC_VK_*)
FSC_VK_NONE       = 0
FSC_VK_ATTR       = 1
FSC_VK_UNIF       = 2
FSC_VK_VARY       = 3
FSC_VK_LOCAL      = 4
FSC_VK_SAMP       = 5
FSC_VK_OUT        = 6
FSC_VK_SSBO       = 7

; Types (FSC_TY_*)
FSC_TY_FLOAT      = 1
FSC_TY_VEC2       = 2
FSC_TY_VEC3       = 3
FSC_TY_VEC4       = 4
FSC_TY_MAT2       = 6
FSC_TY_MAT3       = 9
FSC_TY_MAT4       = 16
FSC_TY_SAMP2D     = 20
FSC_TY_SAMPCUBE   = 21
FSC_TY_SAMPSHADOW = 22

; Lexer tokens (FT_*)
FT_EOF            = 0
FT_ID             = 1
FT_NUM            = 2
FT_LPAR           = 3
FT_RPAR           = 4
FT_LBRC           = 5
FT_RBRC           = 6
FT_LBRK           = 7
FT_RBRK           = 8
FT_SEMI           = 9
FT_COMMA          = 10
FT_DOT            = 11
FT_QMARK          = 12
FT_COLON          = 13
FT_ADD            = 14
FT_SUB            = 15
FT_MUL            = 16
FT_DIV            = 17
FT_MOD            = 18
FT_EQ             = 19
FT_ADDEQ          = 20
FT_SUBEQ          = 21
FT_MULEQ          = 22
FT_DIVEQ          = 23
FT_INC            = 24
FT_DEC            = 25
FT_LT             = 26
FT_LE             = 27
FT_GT             = 28
FT_GE             = 29
FT_EQEQ           = 30
FT_NEQ            = 31
FT_BAND           = 32
FT_BOR            = 33
FT_BXOR           = 34
FT_SHL            = 35
FT_SHR            = 36
FT_BANG           = 37
FT_ANDAND         = 38
FT_OROR           = 39

; fsc_var_t (42 bytes)
VAR_NAME          = 0
VAR_KIND          = 32
VAR_TYPE          = 33
VAR_BANK          = 34
VAR_ARRLEN        = 35
VAR_SLOT          = 36
VAR_REGS          = 38
SZ_VAR            = 42

; fsc_struct_t (233 bytes)
STC_NAME          = 0
STC_NFIELDS       = 32
STC_FNAME         = 33
STC_FTYPE         = 225
SZ_STRUCT         = 233

; fsc_fn_t (200 bytes)
FN_NAME           = 0
FN_RETTYPE        = 32
FN_NPARAMS        = 33
FN_PNAME          = 34
FN_PTYPE          = 178
FN_PQUAL          = 184
FN_BODYP          = 192
SZ_FN             = 200

; fsc_prog_t (18888 bytes)
PR_BIN            = 0
PR_BYTES          = 16464
PR_STAGE          = 16472
PR_GPR            = 16476
PR_LX             = 16480
PR_LY             = 16484
PR_LZ             = 16488
PR_NATTRS         = 16492
PR_NUNIFS         = 16496
PR_NVARYS         = 16500
PR_NSSBOS         = 16504
PR_ATTRS          = 16508
PR_UNIFS          = 16844
PR_VARYS          = 18188
PR_SSBOS          = 18524
PR_CB0            = 18860
PR_MRT            = 18864
PR_SHMEM          = 18868
PR_GSMV           = 18872
PR_FRAGCOORD      = 18876
PR_DISCARD        = 18880
SZ_PROG           = 18888

; fsc_val_t (28 bytes)
VAL_TYPE          = 0
VAL_R             = 1
VAL_CBOFF         = 6
VAL_BANK          = 8
VAL_ISMAT         = 9
VAL_ARRLEN        = 10
VAL_MATR          = 11
SZ_VAL            = 28

; fsc_loop_t (136 bytes)
LP_CONT           = 0
LP_NCONT          = 128
SZ_LOOP           = 136

; fsc_glsl_ctx_t (26056 bytes)
CTX_P             = 0
CTX_TOK           = 8
CTX_ID            = 12
CTX_NUM           = 76
CTX_STAGE         = 80
CTX_INSNS         = 88
CTX_NINSNS        = 16472
CTX_NEXTR         = 16480
CTX_MAXR          = 16484
CTX_WREG          = 16488
CTX_VARS          = 16492
CTX_NVARS         = 20524
CTX_STRUCTS       = 20528
CTX_NSTRUCTS      = 22392
CTX_FNS           = 22400
CTX_NFNS          = 24800
CTX_INFN          = 24804
CTX_FNRET         = 24808
CTX_FNPATCH       = 24840
CTX_NFNRET        = 24904
CTX_OUT           = 24912
CTX_VPREF         = 24920
CTX_POSR          = 24928
CTX_COLR          = 24932
CTX_MRTR          = 24936
CTX_HASPOS        = 24952
CTX_HASCOL        = 24956
CTX_LOOPS         = 24960
CTX_NLOOPS        = 26048
CTX_ERR           = 26052
SZ_CTX            = 26056
