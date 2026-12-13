/* vk_spirv_v5_ext.h - SPIR-V 1.3 OpPhi SSA Lowering, OpFunctionCall & Barriers */
#ifndef VK_SPIRV_V5_EXT_H
#define VK_SPIRV_V5_EXT_H

#include "fermi_sc.h"
#include "fermi_sc_sass_ext.h"

#define SPV_MAX_PHI   32
#define SPV_MAX_FUNCS 8

typedef struct {
    uint32_t res_id;
    uint32_t phi_reg;
    uint32_t n_pairs;
    uint32_t val_id[4];
    uint32_t blk_id[4];
} spv_phi_t;

typedef struct {
    uint32_t fn_id;
    size_t   start_pc;
    size_t   end_pc;
    uint32_t n_params;
    uint32_t param_id[4];
} spv_fn_t;

typedef struct {
    spv_phi_t phis[SPV_MAX_PHI];
    int       n_phi;
    spv_fn_t  fns[SPV_MAX_FUNCS];
    int       n_fn;
} spv_v5_tbl_t;

static inline void spv_v5_prescan(const uint32_t *w, size_t nw, spv_v5_tbl_t *t) {
    memset(t, 0, sizeof(*t));
    int cur_fn = -1;
    for (size_t pc = 5; pc < nw; ) {
        uint32_t cnt = w[pc] >> 16, op = w[pc] & 0xFFFFU;
        if (cnt == 0 || pc + cnt > nw) break;
        if (op == 54 && cnt >= 3 && t->n_fn < SPV_MAX_FUNCS) { /* OpFunction */
            cur_fn = t->n_fn++;
            t->fns[cur_fn].fn_id = w[pc + 2];
            t->fns[cur_fn].start_pc = pc + cnt;
            t->fns[cur_fn].end_pc = nw;
        } else if (op == 55 && cnt >= 3 && cur_fn >= 0) { /* OpFunctionParameter */
            spv_fn_t *f = &t->fns[cur_fn];
            if (f->n_params < 4) f->param_id[f->n_params++] = w[pc + 2];
        } else if (op == 56 && cur_fn >= 0) { /* OpFunctionEnd */
            t->fns[cur_fn].end_pc = pc;
            cur_fn = -1;
        } else if (op == 245 && cnt >= 5 && t->n_phi < SPV_MAX_PHI) { /* OpPhi */
            spv_phi_t *p = &t->phis[t->n_phi++];
            p->res_id = w[pc + 2];
            p->n_pairs = 0;
            for (uint32_t k = 3; k + 1 < cnt && p->n_pairs < 4; k += 2) {
                p->val_id[p->n_pairs] = w[pc + k];
                p->blk_id[p->n_pairs] = w[pc + k + 1];
                p->n_pairs++;
            }
        }
        pc += cnt;
    }
}

static inline spv_fn_t *spv_v5_find_fn(spv_v5_tbl_t *t, uint32_t fn_id) {
    for (int i = 0; i < t->n_fn; i++)
        if (t->fns[i].fn_id == fn_id) return &t->fns[i];
    return NULL;
}

#endif
