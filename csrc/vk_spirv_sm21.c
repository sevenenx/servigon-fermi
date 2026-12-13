/* vk_spirv_sm21.c - Khronos SPIR-V 1.3 v5 -> GF108M (sm_21) Compute (OpPhi/Fn/Bar) */
#include "fermi_sc.h"
#include "fermi_sc_sass_ext.h"
#include "vk_fermi_internal.h"
#include "vk_spirv_v5_ext.h"

#include <string.h>

#define MAX_SPV_ID  256
#define MAX_SPV_FIX 64

typedef struct { int kind; uint32_t val; } spv_id_t; /* 0=none,1=ssbo,2=push,3=const,4=gpr,5=var */
typedef struct { size_t insn_idx; uint32_t lbl_id; uint8_t is_ssy; } spv_fix_t;

static uint32_t _spv_cmp_code(uint32_t op, int *is_int) {
    *is_int = 0;
    if (op == 184) return 1; else if (op == 180) return 2; else if (op == 188) return 3;
    if (op == 186) return 4; else if (op == 182) return 5; else if (op == 190) return 6;
    *is_int = 1;
    if (op == 176 || op == 177) return 1; else if (op == 170) return 2; else if (op == 178 || op == 179) return 3;
    if (op == 172 || op == 173) return 4; else if (op == 171) return 5; else if (op == 174 || op == 175) return 6;
    return 0;
}

static void _emit_phi_moves(const spv_v5_tbl_t *v5, uint32_t cur_blk, spv_id_t *ids,
                            uint64_t *out, size_t *n, size_t max_ins, uint32_t *next_r) {
    for (int i = 0; i < v5->n_phi; i++) {
        const spv_phi_t *p = &v5->phis[i];
        for (uint32_t k = 0; k < p->n_pairs; k++) {
            if (p->blk_id[k] != cur_blk || p->val_id[k] >= MAX_SPV_ID || *n >= max_ins) continue;
            spv_id_t *src = &ids[p->val_id[k]];
            if (src->kind == 3) out[(*n)++] = fsc_mov32i(p->phi_reg, src->val);
            else if (src->kind == 4) out[(*n)++] = fsc_mov(p->phi_reg, src->val);
            else (void)next_r;
        }
    }
}

int vk_compile_spirv_to_sm21(const uint32_t *w, size_t nw, uint64_t *out, size_t max_ins,
                             size_t *out_n, uint32_t *out_stage, uint32_t *lx, uint32_t *ly,
                             uint32_t *lz, uint32_t *out_gpr) {
    if (nw < 5 || w[0] != 0x07230203U) return -1;
    uint32_t stage = 5, entry_fn = 0, cur_lbl = 0;
    *lx = 64; *ly = 1; *lz = 1;
    spv_id_t ids[MAX_SPV_ID];
    int var_bind[MAX_SPV_ID], lbl_pos[MAX_SPV_ID], loop_merge[MAX_SPV_ID];
    uint8_t is_merge[MAX_SPV_ID];
    spv_fix_t fixes[MAX_SPV_FIX]; int n_fix = 0;
    spv_v5_tbl_t v5;
    spv_v5_prescan(w, nw, &v5);
    memset(ids, 0, sizeof(ids)); memset(is_merge, 0, sizeof(is_merge));
    for (int i = 0; i < MAX_SPV_ID; i++) { var_bind[i] = -1; lbl_pos[i] = -1; loop_merge[i] = -1; }

    for (size_t pc = 5; pc < nw; ) {
        uint32_t cnt = w[pc] >> 16, op = w[pc] & 0xFFFFU;
        if (cnt == 0 || pc + cnt > nw) return -1;
        if (op == 15 && cnt >= 3) { stage = w[pc + 1]; entry_fn = w[pc + 2]; }
        else if (op == 16 && cnt >= 6 && w[pc + 2] == 17) { *lx = w[pc + 3]; *ly = w[pc + 4]; *lz = w[pc + 5]; }
        else if (op == 71 && cnt >= 4 && w[pc + 2] == 33 && w[pc + 1] < MAX_SPV_ID) var_bind[w[pc + 1]] = (int)w[pc + 3];
        else if (op == 59 && cnt >= 4 && w[pc + 2] < MAX_SPV_ID) {
            uint32_t id = w[pc + 2], sc = w[pc + 3];
            if (sc == 9) { ids[id].kind = 2; ids[id].val = 0; }
            else if (var_bind[id] >= 0) { ids[id].kind = 1; ids[id].val = (uint32_t)var_bind[id]; }
        } else if ((op == 43 || op == 50) && cnt >= 4 && w[pc + 2] < MAX_SPV_ID) {
            ids[w[pc + 2]].kind = 3; ids[w[pc + 2]].val = w[pc + 3];
        } else if ((op == 41 || op == 42 || op == 48 || op == 49) && cnt >= 3 && w[pc + 2] < MAX_SPV_ID) {
            ids[w[pc + 2]].kind = 3; ids[w[pc + 2]].val = (op == 41 || op == 48) ? 1U : 0U;
        } else if (op == 248 && cnt >= 2 && w[pc + 1] < MAX_SPV_ID) cur_lbl = w[pc + 1];
        else if (op == 246 && cnt >= 2 && cur_lbl < MAX_SPV_ID && w[pc + 1] < MAX_SPV_ID) loop_merge[cur_lbl] = (int)w[pc + 1];
        pc += cnt;
    }
    *out_stage = stage;
    if (stage != 5) { *out_n = 0; *out_gpr = 32; return 0; }

    size_t n = 0; uint32_t next_r = 10;
    for (int i = 0; i < v5.n_phi; i++) {
        v5.phis[i].phi_reg = next_r++;
        if (v5.phis[i].res_id < MAX_SPV_ID) { ids[v5.phis[i].res_id].kind = 4; ids[v5.phis[i].res_id].val = v5.phis[i].phi_reg; }
    }
    #define EMIT(x) do { if (n >= max_ins) return -1; out[n++] = (x); } while (0)
    #define ADD_FIX(lid, ssy) do { if (n_fix < MAX_SPV_FIX) { fixes[n_fix].insn_idx = n; fixes[n_fix].lbl_id = (lid); fixes[n_fix].is_ssy = (ssy); n_fix++; } } while (0)
    #define ENSURE_REG(id, ro) do { \
        if ((id) >= MAX_SPV_ID) return -1; \
        if (ids[(id)].kind == 3) { uint32_t _tr = next_r++; EMIT(fsc_mov32i(_tr, ids[(id)].val)); ids[(id)].kind = 4; ids[(id)].val = _tr; } \
        if (ids[(id)].kind != 4) { return -1; } (ro) = ids[(id)].val; \
    } while (0)

    EMIT(fsc_s2r(0, 0x25)); EMIT(fsc_s2r(1, 0x29)); EMIT(fsc_s2r(2, 0x21)); EMIT(fsc_imad(0, 0, 1, 2));
    EMIT(fsc_ldc32(1, 0x20)); EMIT(fsc_isetp(6, 0, 0, 1)); EMIT(fsc_exit_p(0));
    EMIT(fsc_shl(2, 0, 2)); EMIT(fsc_shr(3, 0, 30));

    size_t pc_lo = 5, pc_hi = nw;
    spv_fn_t *ef = entry_fn ? spv_v5_find_fn(&v5, entry_fn) : NULL;
    if (ef) { pc_lo = ef->start_pc; pc_hi = ef->end_pc; }
    size_t ret_pc = 0, cur_hi = pc_hi; uint32_t call_rid = 0; cur_lbl = 0;

    for (size_t pc = pc_lo; pc < cur_hi; ) {
        uint32_t cnt = w[pc] >> 16, op = w[pc] & 0xFFFFU;
        if (op == 57 && cnt >= 4 && w[pc + 2] < MAX_SPV_ID) { /* OpFunctionCall inline */
            spv_fn_t *cf = spv_v5_find_fn(&v5, w[pc + 3]);
            if (cf && !ret_pc) {
                for (uint32_t a = 0; a < cf->n_params && pc + 4 + a < pc + cnt; a++) {
                    uint32_t ar; ENSURE_REG(w[pc + 4 + a], ar);
                    ids[cf->param_id[a]].kind = 4; ids[cf->param_id[a]].val = ar;
                }
                ret_pc = pc + cnt; call_rid = w[pc + 2]; cur_hi = cf->end_pc; pc = cf->start_pc; continue;
            }
        } else if (op == 254 && cnt >= 2 && ret_pc) { /* OpReturnValue from inlined fn */
            uint32_t rv; ENSURE_REG(w[pc + 1], rv);
            ids[call_rid].kind = 4; ids[call_rid].val = rv;
            pc = ret_pc; ret_pc = 0; cur_hi = pc_hi; continue;
        } else if (op == 59 && cnt >= 4 && w[pc + 2] < MAX_SPV_ID && w[pc + 3] == 7) {
            ids[w[pc + 2]].kind = 5; ids[w[pc + 2]].val = next_r++;
        } else if ((op == 65 || op == 66) && cnt >= 5 && w[pc + 2] < MAX_SPV_ID && w[pc + 3] < MAX_SPV_ID) {
            ids[w[pc + 2]] = ids[w[pc + 3]];
            if (ids[w[pc + 3]].kind == 2 && w[pc + 4] < MAX_SPV_ID && ids[w[pc + 4]].kind == 3) ids[w[pc + 2]].val = ids[w[pc + 4]].val;
        } else if (op == 61 && cnt >= 4 && w[pc + 2] < MAX_SPV_ID && w[pc + 3] < MAX_SPV_ID) {
            uint32_t rid = w[pc + 2], ptr = w[pc + 3], rd = next_r++;
            if (ids[ptr].kind == 1) { EMIT(fsc_ldc64(4, ids[ptr].val * 8U)); EMIT(fsc_iadd_cc(4, 4, 2)); EMIT(fsc_iadd_x(5, 5, 3)); EMIT(fsc_ld32(rd, 4)); }
            else if (ids[ptr].kind == 2) EMIT(fsc_ldc32(rd, 0x24U + ids[ptr].val * 4U));
            else if (ids[ptr].kind == 5) EMIT(fsc_mov(rd, ids[ptr].val));
            else return -1;
            ids[rid].kind = 4; ids[rid].val = rd;
        } else if (op == 62 && cnt >= 3 && w[pc + 1] < MAX_SPV_ID) {
            uint32_t rv; ENSURE_REG(w[pc + 2], rv);
            if (ids[w[pc + 1]].kind == 1) { EMIT(fsc_ldc64(4, ids[w[pc + 1]].val * 8U)); EMIT(fsc_iadd_cc(4, 4, 2)); EMIT(fsc_iadd_x(5, 5, 3)); EMIT(fsc_st32(4, rv)); }
            else if (ids[w[pc + 1]].kind == 5) EMIT(fsc_mov(ids[w[pc + 1]].val, rv));
        } else if (op == 248 && cnt >= 2 && w[pc + 1] < MAX_SPV_ID && !ret_pc) {
            cur_lbl = w[pc + 1]; lbl_pos[cur_lbl] = (int)n;
            if (is_merge[cur_lbl]) EMIT(fsc_nop_s());
        } else if (op == 247 && cnt >= 2 && w[pc + 1] < MAX_SPV_ID) {
            is_merge[w[pc + 1]] = 1; ADD_FIX(w[pc + 1], 1); EMIT(fsc_ssy(0));
        } else if (op == 246 && cnt >= 2 && w[pc + 1] < MAX_SPV_ID) { is_merge[w[pc + 1]] = 1;
        } else if (op == 249 && cnt >= 2 && w[pc + 1] < MAX_SPV_ID) {
            _emit_phi_moves(&v5, cur_lbl, ids, out, &n, max_ins, &next_r);
            uint32_t dst = w[pc + 1];
            if (lbl_pos[dst] < 0 && loop_merge[dst] >= 0) { is_merge[loop_merge[dst]] = 1; ADD_FIX((uint32_t)loop_merge[dst], 1); EMIT(fsc_ssy(0)); }
            ADD_FIX(dst, 0); EMIT(fsc_bra(0));
        } else if (op == 250 && cnt >= 4 && w[pc + 2] < MAX_SPV_ID && w[pc + 3] < MAX_SPV_ID) {
            _emit_phi_moves(&v5, cur_lbl, ids, out, &n, max_ins, &next_r);
            ADD_FIX(w[pc + 2], 0); EMIT(fsc_bra_p(0, 0, 0)); ADD_FIX(w[pc + 3], 0); EMIT(fsc_bra(0));
        } else if (op == 224) { EMIT(fsc_bar_sync(0));
        } else if (op == 225) { EMIT(fsc_membar_gl());
        } else if (op == 124 && cnt >= 4 && w[pc + 2] < MAX_SPV_ID) { /* OpBitcast */
            uint32_t ra; ENSURE_REG(w[pc + 3], ra); ids[w[pc + 2]].kind = 4; ids[w[pc + 2]].val = ra;
        } else if ((op == 128 || op == 129 || op == 131 || op == 133 || op == 136 || (op >= 197 && op <= 199)) && cnt >= 5) {
            uint32_t rid = w[pc + 2], ra, rb, rd = next_r++;
            ENSURE_REG(w[pc + 3], ra); ENSURE_REG(w[pc + 4], rb);
            if (op == 128) EMIT(fsc_iadd(rd, ra, rb)); else if (op == 129) EMIT(fsc_fadd(rd, ra, rb));
            else if (op == 131) EMIT(fsc_fsub(rd, ra, rb)); else if (op == 133) EMIT(fsc_fmul(rd, ra, rb));
            else if (op == 136) { uint32_t t = next_r++; EMIT(fsc_mufu(t, rb, 4)); EMIT(fsc_fmul(rd, ra, t)); }
            else EMIT(fsc_lop(rd, ra, rb, op == 199 ? 0U : (op == 197 ? 1U : 2U)));
            ids[rid].kind = 4; ids[rid].val = rd;
        } else if ((op == 110 || op == 111 || op == 127) && cnt >= 4) {
            uint32_t rid = w[pc + 2], ra, rd = next_r++; ENSURE_REG(w[pc + 3], ra);
            EMIT(op == 127 ? fsc_fneg(rd, ra) : (op == 110 ? fsc_f2i_s32(rd, ra) : fsc_i2f_s32(rd, ra)));
            ids[rid].kind = 4; ids[rid].val = rd;
        } else if (op == 169 && cnt >= 6) {
            uint32_t rid = w[pc + 2], ra, rb, rd = next_r++; ENSURE_REG(w[pc + 4], ra); ENSURE_REG(w[pc + 5], rb);
            EMIT(fsc_selp(rd, ra, rb, 0)); ids[rid].kind = 4; ids[rid].val = rd;
        } else if (op >= 170 && op <= 190 && cnt >= 5) {
            int is_i = 0; uint32_t cc = _spv_cmp_code(op, &is_i);
            if (cc) { uint32_t ra, rb; ENSURE_REG(w[pc + 3], ra); ENSURE_REG(w[pc + 4], rb); EMIT(is_i ? fsc_isetp(cc, 0, ra, rb) : fsc_fsetp(cc, 0, ra, rb)); }
        } else if (op == 12 && cnt >= 6) {
            uint32_t rid = w[pc + 2], ext = w[pc + 4], ra, rb, rc, rd = next_r++; ENSURE_REG(w[pc + 5], ra);
            if (ext == 4) EMIT(fsc_fabs(rd, ra));
            else if (ext == 13 || ext == 14) { uint32_t t = next_r++; EMIT(fsc_presin(t, ra)); EMIT(fsc_mufu(rd, t, ext == 13 ? 1U : 0U)); }
            else if (ext == 32) EMIT(fsc_mufu(rd, ra, 5));
            else if (ext == 31) { uint32_t t = next_r++; EMIT(fsc_mufu(t, ra, 5)); EMIT(fsc_mufu(rd, t, 4)); }
            else if (ext == 26 && cnt >= 7) { uint32_t t = next_r++, p = next_r++; ENSURE_REG(w[pc + 6], rb); EMIT(fsc_mufu(t, ra, 3)); EMIT(fsc_fmul(t, t, rb)); EMIT(fsc_preex2(p, t)); EMIT(fsc_mufu(rd, p, 2)); }
            else if ((ext == 37 || ext == 40) && cnt >= 7) { ENSURE_REG(w[pc + 6], rb); EMIT(ext == 40 ? fsc_fmax(rd, ra, rb) : fsc_fmin(rd, ra, rb)); }
            else if (ext == 43 && cnt >= 8) { uint32_t t = next_r++; ENSURE_REG(w[pc + 6], rb); ENSURE_REG(w[pc + 7], rc); EMIT(fsc_fmax(t, ra, rb)); EMIT(fsc_fmin(rd, t, rc)); }
            else if (ext == 46 && cnt >= 8) { uint32_t t = next_r++; ENSURE_REG(w[pc + 6], rb); ENSURE_REG(w[pc + 7], rc); EMIT(fsc_fsub(t, rb, ra)); EMIT(fsc_ffma(rd, t, rc, ra)); }
            else if (ext == 50 && cnt >= 8) { ENSURE_REG(w[pc + 6], rb); ENSURE_REG(w[pc + 7], rc); EMIT(fsc_ffma(rd, ra, rb, rc)); }
            else return -1;
            ids[rid].kind = 4; ids[rid].val = rd;
        }
        pc += cnt;
    }
    EMIT(fsc_membar_sys()); EMIT(fsc_exit());
    for (int i = 0; i < n_fix; i++) {
        int pos = lbl_pos[fixes[i].lbl_id]; if (pos < 0) return -1;
        fsc_patch_rel(out, fixes[i].insn_idx, (size_t)pos + (size_t)fixes[i].is_ssy);
    }
    *out_n = n; *out_gpr = next_r < 24 ? 24 : (next_r > 63 ? 63 : next_r);
    return 0;
}

int fsc_compile_spirv(const uint32_t *w, size_t nw, const fsc_prog_t *vp_ref, fsc_prog_t *out) {
    if (!w || nw < 5 || w[0] != 0x07230203U || !out) return -1;
    memset(out, 0, sizeof(*out));
    uint64_t tmp[FSC_MAX_INSNS]; size_t n = 0;
    if (vk_compile_spirv_to_sm21(w, nw, tmp, FSC_MAX_INSNS, &n, &out->stage,
                                 &out->local_x, &out->local_y, &out->local_z, &out->gpr) != 0) return -1;
    if (out->stage == FSC_STAGE_COMP) { memcpy(out->bin, tmp, n * 8U); out->bytes = n * 8U; out->shared_bytes = 256U; return 0; }
    return fsc_compile_spirv_gfx(w, nw, out->stage, vp_ref, out);
}
