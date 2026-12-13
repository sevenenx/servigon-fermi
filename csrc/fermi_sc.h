/* fermi_sc.h - Unified SPIR-V 1.3 & GLSL 4.50 v5 -> GF108M (sm_21) Shader Compiler */
#ifndef FERMI_SC_H
#define FERMI_SC_H

#include <stddef.h>
#include <stdint.h>

#define FSC_STAGE_VP   0U
#define FSC_STAGE_TCS  1U
#define FSC_STAGE_TES  2U
#define FSC_STAGE_GP   3U
#define FSC_STAGE_FP   4U
#define FSC_STAGE_COMP 5U

#define FSC_MAX_VARS   96
#define FSC_MAX_INSNS  2048
#define FSC_MAX_BIN    (80 + FSC_MAX_INSNS * 8)

enum {
    FSC_VK_NONE = 0, FSC_VK_ATTR = 1, FSC_VK_UNIF = 2, FSC_VK_VARY = 3,
    FSC_VK_LOCAL = 4, FSC_VK_SAMP = 5, FSC_VK_OUT = 6, FSC_VK_SSBO = 7
};
enum {
    FSC_TY_FLOAT = 1, FSC_TY_VEC2 = 2, FSC_TY_VEC3 = 3, FSC_TY_VEC4 = 4,
    FSC_TY_MAT2 = 6, FSC_TY_MAT3 = 9, FSC_TY_MAT4 = 16,
    FSC_TY_SAMP2D = 20, FSC_TY_SAMPCUBE = 21, FSC_TY_SAMPSHADOW = 22
};

typedef struct {
    char     name[32];
    uint8_t  kind;     /* FSC_VK_* */
    uint8_t  type;     /* FSC_TY_* */
    uint8_t  bank;     /* CB bank: 0=default CB0, 1..7=UBO/SSBO binding */
    uint8_t  arr_len;  /* 0=scalar/vec/mat, >0=array element count */
    uint16_t slot;     /* attr idx, cb byte off, varying idx, or sampler/ssbo unit */
    uint8_t  regs[4];  /* GPRs holding components */
} fsc_var_t;

typedef struct {
    char    name[32];
    uint8_t n_fields;
    char    f_name[8][24];
    uint8_t f_type[8];
} fsc_struct_t;

typedef struct {
    char        name[32];
    uint8_t     ret_type;
    uint8_t     n_params;
    char        p_name[6][24];
    uint8_t     p_type[6];
    uint8_t     p_qual[6]; /* 0=in, 1=out, 2=inout */
    const char *body_p;
} fsc_fn_t;

typedef struct {
    uint8_t   bin[FSC_MAX_BIN];
    size_t    bytes;
    uint32_t  stage;
    uint32_t  gpr;
    uint32_t  local_x, local_y, local_z;
    uint32_t  n_attrs, n_unifs, n_varys, n_ssbos;
    fsc_var_t attrs[8];
    fsc_var_t unifs[32];
    fsc_var_t varys[8];
    fsc_var_t ssbos[8];
    uint32_t  cb0_bytes;
    uint32_t  mrt_mask;
    uint32_t  shared_bytes;
    uint32_t  gs_max_verts;
    int       uses_fragcoord;
    int       uses_discard;
} fsc_prog_t;

enum {
    FT_EOF = 0, FT_ID, FT_NUM,
    FT_LPAR, FT_RPAR, FT_LBRC, FT_RBRC, FT_LBRK, FT_RBRK,
    FT_SEMI, FT_COMMA, FT_DOT, FT_QMARK, FT_COLON,
    FT_ADD, FT_SUB, FT_MUL, FT_DIV, FT_MOD, FT_EQ,
    FT_ADDEQ, FT_SUBEQ, FT_MULEQ, FT_DIVEQ, FT_INC, FT_DEC,
    FT_LT, FT_LE, FT_GT, FT_GE, FT_EQEQ, FT_NEQ,
    FT_BAND, FT_BOR, FT_BXOR, FT_SHL, FT_SHR, FT_BANG,
    FT_ANDAND, FT_OROR
};

typedef struct {
    uint8_t  type;
    uint8_t  r[4];
    uint16_t cb_off;
    uint8_t  bank;
    uint8_t  is_mat;
    uint8_t  arr_len;
    uint8_t  mat_r[16]; /* local mat2/3/4 registers when is_mat==2 */
} fsc_val_t;

typedef struct {
    size_t cont_patches[16];
    int    n_cont;
} fsc_loop_t;

typedef struct {
    const char *p;
    int         tok;
    char        id[64];
    float       num;
    uint32_t    stage;
    uint64_t    insns[FSC_MAX_INSNS];
    size_t      n_insns;
    uint32_t    next_r;
    uint32_t    max_r;
    uint32_t    w_reg;
    fsc_var_t   vars[FSC_MAX_VARS];
    uint32_t    n_vars;
    fsc_struct_t structs[8];
    uint32_t    n_structs;
    fsc_fn_t    fns[12];
    uint32_t    n_fns;
    int         in_fn;
    fsc_val_t   fn_ret;
    size_t      fn_ret_patches[8];
    int         n_fn_ret;
    fsc_prog_t *out;
    const fsc_prog_t *vp_ref;
    uint8_t     pos_r[4];
    uint8_t     col_r[4];
    uint8_t     mrt_r[4][4];
    int         has_pos, has_col;
    fsc_loop_t  loops[8];
    int         n_loops;
    int         err;
} fsc_glsl_ctx_t;

/* Public API */
int  fsc_compile_glsl(const char *src, uint32_t stage, const fsc_prog_t *vp_ref, fsc_prog_t *out);
int  fsc_compile_spirv(const uint32_t *words, size_t nwords, const fsc_prog_t *vp_ref, fsc_prog_t *out);
const fsc_var_t *fsc_find_unif(const fsc_prog_t *p, const char *name);
const fsc_var_t *fsc_find_attr(const fsc_prog_t *p, const char *name);

/* Internal GLSL module hooks */
void       fsc_lex_next(fsc_glsl_ctx_t *c);
int        fsc_parse_type(const char *id);
uint32_t   fsc_alloc_r(fsc_glsl_ctx_t *c);
uint32_t   fsc_alloc_r_aligned(fsc_glsl_ctx_t *c, uint32_t align);
void       fsc_emit(fsc_glsl_ctx_t *c, uint64_t ins);
fsc_var_t *fsc_find_var(fsc_glsl_ctx_t *c, const char *name);
int        fsc_parse_globals(fsc_glsl_ctx_t *c);
fsc_val_t  fsc_parse_expr(fsc_glsl_ctx_t *c);
fsc_val_t  fsc_parse_cond_expr(fsc_glsl_ctx_t *c);
void       fsc_emit_builtin(fsc_glsl_ctx_t *c, const char *fn, fsc_val_t args[4], int nargs, fsc_val_t *res);
int        fsc_emit_v5_builtin(fsc_glsl_ctx_t *c, const char *fn, fsc_val_t args[4], int nargs, fsc_val_t *res);
void       fsc_parse_stmt(fsc_glsl_ctx_t *c);
int        fsc_parse_cfg_stmt(fsc_glsl_ctx_t *c);
void       fsc_emit_epilogue(fsc_glsl_ctx_t *c);

/* v5 Language & Stage Extensions */
int        fsc_v5_parse_struct(fsc_glsl_ctx_t *c);
int        fsc_v5_parse_fn_def(fsc_glsl_ctx_t *c, int ret_ty, const char *name);
int        fsc_v5_call_fn(fsc_glsl_ctx_t *c, const char *name, fsc_val_t args[6], char arg_names[6][32], int na, fsc_val_t *res);
int        fsc_v5_find_struct(fsc_glsl_ctx_t *c, const char *name);
int        fsc_v5_decl_struct_var(fsc_glsl_ctx_t *c, int si);
int        fsc_v5_parse_do_switch(fsc_glsl_ctx_t *c);
int        fsc_v5_compile_compute(const char *src, uint32_t stage, fsc_prog_t *out);

/* Internal SPIR-V Graphics hook */
int fsc_compile_spirv_gfx(const uint32_t *w, size_t nw, uint32_t stage,
                          const fsc_prog_t *vp_ref, fsc_prog_t *out);

#endif
