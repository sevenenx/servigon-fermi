/* fermi_glsl_cfg.c - Real sm_21 Structured Control Flow (SSY/PBK/BRA/BRK/KIL) */
#include "fermi_sc.h"
#include "fermi_sc_sass_ext.h"

#include <string.h>

/* Evaluates condition expression -> sets predicate P0 (supports optional parens & !) */
static void _eval_cond_p0(fsc_glsl_ctx_t *c) {
    int inv = 0;
    if (c->tok == FT_BANG) { inv = 1; fsc_lex_next(c); }
    fsc_val_t a = fsc_parse_expr(c);
    /* If fsc_parse_cond_expr already emitted fsetp into P0, nothing more needed unless negated!
     * If expression had no comparison operator (e.g. float x), test x != 0.0! */
    uint64_t last = c->n_insns ? c->insns[c->n_insns - 1] : 0ULL;
    int is_fsetp = (c->n_insns > 0 && (last & 0xFFULL) == 0x00ULL &&
                    (last >> 60) == 2ULL && ((last >> 48) & 0xFULL) == 0xEULL);
    if (!is_fsetp) {
        uint32_t z = fsc_alloc_r(c);
        fsc_emit(c, fsc_mov32i(z, 0));
        fsc_emit(c, fsc_fsetp(inv ? 2U : 5U, 0, a.r[0], z));
    } else if (inv) {
        /* Flip comparison code (1<->6, 2<->5, 3<->4) */
        static const uint32_t flip[7] = { 0, 6, 5, 4, 3, 2, 1 };
        uint32_t cc = (uint32_t)((c->insns[c->n_insns - 1] >> 55) & 7U);
        c->insns[c->n_insns - 1] = (c->insns[c->n_insns - 1] & ~(0xFULL << 55)) | ((uint64_t)flip[cc] << 55);
    }
}

/* Parse: if (cond) stmt [else stmt] with hardware warp-reconvergent SSY + NOP.S */
static void _parse_if(fsc_glsl_ctx_t *c) {
    fsc_lex_next(c); /* consume 'if' */
    if (c->tok != FT_LPAR) { c->err = -40; return; }
    fsc_lex_next(c);
    uint32_t save_r = c->next_r;
    _eval_cond_p0(c);
    c->next_r = save_r;
    if (c->tok != FT_RPAR) { c->err = -41; return; }
    fsc_lex_next(c);

    size_t ssy_idx = c->n_insns;
    fsc_emit(c, fsc_ssy(0));
    size_t br_false = c->n_insns;
    fsc_emit(c, fsc_bra_p(0, 1, 0)); /* @!P0 BRA else_or_end */

    fsc_parse_stmt(c);

    if (c->tok == FT_ID && strcmp(c->id, "else") == 0) {
        fsc_lex_next(c); size_t br_end = c->n_insns; fsc_emit(c, fsc_bra(0));
        fsc_patch_rel(c->insns, br_false, c->n_insns); fsc_parse_stmt(c);
        size_t end_idx = c->n_insns; fsc_emit(c, fsc_nop_s());
        fsc_patch_rel(c->insns, br_end, end_idx); fsc_patch_rel(c->insns, ssy_idx, end_idx + 1);
    } else {
        size_t end_idx = c->n_insns; fsc_emit(c, fsc_nop_s());
        fsc_patch_rel(c->insns, br_false, end_idx); fsc_patch_rel(c->insns, ssy_idx, end_idx + 1);
    }
}

/* Parse: while (cond) stmt using hardware PBK + @!P0 BRK + BRA + NOP.S */
static void _parse_while(fsc_glsl_ctx_t *c) {
    fsc_lex_next(c); /* consume 'while' */
    if (c->tok != FT_LPAR || c->n_loops >= 8) { c->err = -42; return; }
    fsc_lex_next(c);

    size_t pbk_idx = c->n_insns;
    fsc_emit(c, fsc_pbk(0));
    size_t head_idx = c->n_insns;
    uint32_t save_r = c->next_r;
    _eval_cond_p0(c);
    c->next_r = save_r;
    if (c->tok != FT_RPAR) { c->err = -43; return; }
    fsc_lex_next(c);

    fsc_emit(c, fsc_brk_p(0, 1)); /* @!P0 BRK -> exits loop cleanly via PBK stack! */
    fsc_loop_t *lp = &c->loops[c->n_loops++];
    lp->n_cont = 0;

    fsc_parse_stmt(c);

    size_t back_idx = c->n_insns;
    for (int i = 0; i < lp->n_cont; i++) fsc_patch_rel(c->insns, lp->cont_patches[i], head_idx);
    c->n_loops--;
    fsc_emit(c, fsc_bra(0));
    fsc_patch_rel(c->insns, back_idx, head_idx);

    size_t end_idx = c->n_insns;
    fsc_emit(c, fsc_nop());
    fsc_patch_rel(c->insns, pbk_idx, end_idx);
}

/* Parse: for (init; cond; step) stmt using hardware PBK + @!P0 BRK + step + BRA + NOP.S */
static void _parse_for(fsc_glsl_ctx_t *c) {
    fsc_lex_next(c); /* consume 'for' */
    if (c->tok != FT_LPAR || c->n_loops >= 8) { c->err = -44; return; }
    fsc_lex_next(c);

    /* 1. Init statement (consumes trailing ';') */
    if (c->tok != FT_SEMI) fsc_parse_stmt(c); else fsc_lex_next(c);

    size_t pbk_idx = c->n_insns;
    fsc_emit(c, fsc_pbk(0));
    size_t head_idx = c->n_insns;

    /* 2. Condition */
    if (c->tok != FT_SEMI) {
        uint32_t save_r = c->next_r;
        _eval_cond_p0(c);
        c->next_r = save_r;
        fsc_emit(c, fsc_brk_p(0, 1));
    }
    if (c->tok != FT_SEMI) { c->err = -45; return; }
    fsc_lex_next(c);

    /* 3. Save step text pointer & skip to ')' so body compiles BEFORE step! */
    const char *step_p = c->p;
    int step_tok = c->tok;
    char step_id[64]; memcpy(step_id, c->id, sizeof(step_id));
    float step_num = c->num;
    int depth = 1;
    while (depth > 0 && c->tok != FT_EOF) {
        if (c->tok == FT_LPAR) depth++;
        else if (c->tok == FT_RPAR) { depth--; if (depth == 0) break; }
        fsc_lex_next(c);
    }
    if (c->tok != FT_RPAR) { c->err = -46; return; }
    fsc_lex_next(c);

    /* 4. Compile loop body */
    fsc_loop_t *lp = &c->loops[c->n_loops++];
    lp->n_cont = 0;
    fsc_parse_stmt(c);

    /* 5. Compile saved step expression (jump target for 'continue;') */
    size_t step_idx = c->n_insns;
    for (int i = 0; i < lp->n_cont; i++) fsc_patch_rel(c->insns, lp->cont_patches[i], step_idx);
    c->n_loops--;

    const char *after_p = c->p;
    int after_tok = c->tok;
    char after_id[64]; memcpy(after_id, c->id, sizeof(after_id));
    float after_num = c->num;

    c->p = step_p; c->tok = step_tok; memcpy(c->id, step_id, sizeof(c->id)); c->num = step_num;
    if (c->tok != FT_RPAR) fsc_parse_stmt(c);
    c->p = after_p; c->tok = after_tok; memcpy(c->id, after_id, sizeof(c->id)); c->num = after_num;

    size_t back_idx = c->n_insns; fsc_emit(c, fsc_bra(0)); fsc_patch_rel(c->insns, back_idx, head_idx);
    size_t end_idx = c->n_insns; fsc_emit(c, fsc_nop()); fsc_patch_rel(c->insns, pbk_idx, end_idx);
}

int fsc_parse_cfg_stmt(fsc_glsl_ctx_t *c) {
    if (c->tok != FT_ID) return 0;
    if (strcmp(c->id, "if") == 0) { _parse_if(c); return 1; }
    if (strcmp(c->id, "while") == 0) { _parse_while(c); return 1; }
    if (strcmp(c->id, "for") == 0) { _parse_for(c); return 1; }
    if (strcmp(c->id, "discard") == 0) {
        fsc_lex_next(c); c->out->uses_discard = 1; fsc_emit(c, fsc_kil());
        if (c->tok == FT_SEMI) fsc_lex_next(c);
        return 1;
    }
    if (strcmp(c->id, "break") == 0) {
        fsc_lex_next(c); fsc_emit(c, fsc_brk());
        if (c->tok == FT_SEMI) fsc_lex_next(c);
        return 1;
    }
    if (strcmp(c->id, "continue") == 0) {
        fsc_lex_next(c);
        if (c->n_loops > 0) {
            fsc_loop_t *lp = &c->loops[c->n_loops - 1];
            if (lp->n_cont < 16) lp->cont_patches[lp->n_cont++] = c->n_insns;
            fsc_emit(c, fsc_bra(0));
        }
        if (c->tok == FT_SEMI) fsc_lex_next(c);
        return 1;
    }
    if (fsc_v5_parse_do_switch(c)) return 1;
    if (strcmp(c->id, "return") == 0) {
        fsc_lex_next(c);
        if (c->in_fn) {
            if (c->tok != FT_SEMI) {
                uint32_t sr = c->next_r; fsc_val_t rv = fsc_parse_expr(c);
                for (int k = 0; k < c->fn_ret.type; k++)
                    fsc_emit(c, fsc_mov(c->fn_ret.r[k], rv.r[rv.type == 1 ? 0 : k]));
                c->next_r = sr;
            }
            if (c->n_fn_ret < 8) c->fn_ret_patches[c->n_fn_ret++] = c->n_insns;
            fsc_emit(c, fsc_bra(0));
        } else fsc_emit_epilogue(c);
        if (c->tok == FT_SEMI) fsc_lex_next(c);
        return 1;
    }
    return 0;
}
