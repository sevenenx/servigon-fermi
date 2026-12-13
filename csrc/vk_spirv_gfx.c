/* vk_spirv_gfx.c - Khronos SPIR-V Vertex & Fragment (UBO/Cube/Shadow/Instancing) -> sm_21 SASS */
#include "vk_spirv_gfx_ext.h"

#include <stdlib.h>
#include <string.h>

int fsc_compile_spirv_gfx(const uint32_t *w, size_t nw, uint32_t stage,
                          const fsc_prog_t *vp_ref, fsc_prog_t *out) {
    (void)vp_ref;
    sg_id_t *ids = (sg_id_t *)calloc(SG_MAX_ID, sizeof(*ids));
    sg_struct_t *stys = (sg_struct_t *)calloc(SG_MAX_ID, sizeof(*stys));
    if (!ids || !stys) { free(ids); free(stys); return -1; }
    uint8_t ty_comp[SG_MAX_ID] = {0}, ty_dim[SG_MAX_ID] = {0}, ty_dep[SG_MAX_ID] = {0}, has_dset[SG_MAX_ID] = {0};
    uint16_t ptr_tgt[SG_MAX_ID] = {0};
    int loc[SG_MAX_ID], bind[SG_MAX_ID], btin[SG_MAX_ID];
    for (int i = 0; i < SG_MAX_ID; i++) { loc[i] = -1; bind[i] = -1; btin[i] = -1; }

    int has_ops = 0, uses_fragcoord = 0;
    uint32_t max_in = 0, max_out = 0;
    for (size_t pc = 5; pc < nw; ) {
        uint32_t cnt = w[pc] >> 16, op = w[pc] & 0xFFFFU;
        if (cnt == 0 || pc + cnt > nw) { free(ids); free(stys); return -1; }
        if ((op == 21 || op == 22) && cnt >= 3 && w[pc + 1] < SG_MAX_ID) ty_comp[w[pc + 1]] = 1;
        else if (op == 23 && cnt >= 4 && w[pc + 1] < SG_MAX_ID) ty_comp[w[pc + 1]] = (uint8_t)w[pc + 3];
        else if (op == 24 && cnt >= 4 && w[pc + 1] < SG_MAX_ID) ty_comp[w[pc + 1]] = 16;
        else if (op == 25 && cnt >= 5 && w[pc + 1] < SG_MAX_ID) { ty_dim[w[pc + 1]] = (uint8_t)w[pc + 3]; ty_dep[w[pc + 1]] = (uint8_t)w[pc + 4]; }
        else if (op == 27 && cnt >= 3 && w[pc + 1] < SG_MAX_ID && w[pc + 2] < SG_MAX_ID) { ty_dim[w[pc + 1]] = ty_dim[w[pc + 2]]; ty_dep[w[pc + 1]] = ty_dep[w[pc + 2]]; }
        else if (op == 30 && cnt >= 2 && w[pc + 1] < SG_MAX_ID) {
            sg_struct_t *st = &stys[w[pc + 1]]; st->n_memb = (uint8_t)(cnt - 2 > SG_MAX_MEMB ? SG_MAX_MEMB : cnt - 2);
            for (uint8_t m = 0; m < st->n_memb; m++) st->memb_ty[m] = (uint16_t)w[pc + 2 + m];
        } else if (op == 32 && cnt >= 4 && w[pc + 1] < SG_MAX_ID && w[pc + 3] < SG_MAX_ID) {
            ptr_tgt[w[pc + 1]] = (uint16_t)w[pc + 3]; ty_comp[w[pc + 1]] = ty_comp[w[pc + 3]];
            ty_dim[w[pc + 1]] = ty_dim[w[pc + 3]]; ty_dep[w[pc + 1]] = ty_dep[w[pc + 3]];
        } else if (op == 71 && cnt >= 4 && w[pc + 1] < SG_MAX_ID) {
            if (w[pc + 2] == 30) loc[w[pc + 1]] = (int)w[pc + 3];
            else if (w[pc + 2] == 33) bind[w[pc + 1]] = (int)w[pc + 3];
            else if (w[pc + 2] == 34) has_dset[w[pc + 1]] = 1;
            else if (w[pc + 2] == 11) btin[w[pc + 1]] = (int)w[pc + 3];
        } else if (op == 72 && cnt >= 5 && w[pc + 1] < SG_MAX_ID && w[pc + 2] < SG_MAX_MEMB && w[pc + 3] == 35) {
            stys[w[pc + 1]].memb_off[w[pc + 2]] = (uint16_t)w[pc + 4];
        } else if ((op == 43 || op == 50) && cnt >= 4 && w[pc + 2] < SG_MAX_ID) {
            ids[w[pc + 2]].kind = 5; ids[w[pc + 2]].ncomp = 1; ids[w[pc + 2]].cval = w[pc + 3];
        } else if (op == 59 && cnt >= 4 && w[pc + 2] < SG_MAX_ID) {
            uint32_t id = w[pc + 2], sc = w[pc + 3], pty = w[pc + 1] < SG_MAX_ID ? w[pc + 1] : 0;
            uint16_t tgt = ptr_tgt[pty]; uint8_t nc = ty_comp[pty] ? ty_comp[pty] : 4;
            ids[id].ncomp = nc; ids[id].type_id = tgt;
            if (sc == 1) {
                ids[id].kind = 1; ids[id].slot = (uint16_t)(loc[id] >= 0 ? loc[id] : 0);
                if (btin[id] == 15) { ids[id].builtin = 15; uses_fragcoord = 1; }
                else if (btin[id] == 42) { ids[id].builtin = 42; ids[id].ncomp = 1; }
                else if ((uint32_t)ids[id].slot + 1U > max_in) max_in = (uint32_t)ids[id].slot + 1U;
            } else if (sc == 3) {
                ids[id].kind = 2; ids[id].slot = (btin[id] == 0) ? 0xFFFFU : (uint16_t)(loc[id] >= 0 ? loc[id] : 0);
                if (btin[id] != 0 && (uint32_t)ids[id].slot + 1U > max_out) max_out = (uint32_t)ids[id].slot + 1U;
            } else if (sc == 2 && (has_dset[id] || (tgt < SG_MAX_ID && stys[tgt].n_memb > 0))) {
                ids[id].kind = 8; ids[id].bank = (uint8_t)(1U + (bind[id] >= 0 ? (bind[id] & 3) : 0)); ids[id].slot = 0;
            } else if (sc == 2 || sc == 9) {
                ids[id].kind = (nc == 16) ? 3 : 4; ids[id].bank = 0;
                ids[id].slot = (uint16_t)(bind[id] >= 0 ? bind[id] * 16 : 0);
            } else if (sc == 0) {
                ids[id].kind = 7; ids[id].slot = (uint16_t)(bind[id] >= 0 ? bind[id] : 0);
                ids[id].img_dim = ty_dim[pty] ? ty_dim[pty] : 1; ids[id].img_dep = ty_dep[pty];
            }
        } else if (op == 61 || op == 62) has_ops = 1;
        pc += cnt;
    }
    if (!has_ops) { out->bytes = 0; out->gpr = 32; free(ids); free(stys); return 0; }

    uint64_t ins[FSC_MAX_INSNS]; size_t n = 0;
    uint32_t next_r = (stage == FSC_STAGE_FP) ? 4U : 0U, w_reg = 0;
    if (stage == FSC_STAGE_FP) { w_reg = sg_reg(&next_r); sg_emit(ins, &n, fsc_ipa_pass(w_reg, 0x07CU)); sg_emit(ins, &n, fsc_mufu(w_reg, w_reg, 4)); }

    for (size_t pc = 5; pc < nw; ) {
        uint32_t cnt = w[pc] >> 16, op = w[pc] & 0xFFFFU;
        if ((op == 65 || op == 66) && cnt >= 5 && w[pc + 2] < SG_MAX_ID && w[pc + 3] < SG_MAX_ID) {
            uint32_t rid = w[pc + 2], base = w[pc + 3], idx_id = w[pc + 4];
            ids[rid] = ids[base];
            uint32_t midx = (idx_id < SG_MAX_ID && ids[idx_id].kind == 5) ? ids[idx_id].cval : 0;
            if (ids[base].kind == 8 && ids[base].type_id < SG_MAX_ID && midx < stys[ids[base].type_id].n_memb) {
                uint16_t mty = stys[ids[base].type_id].memb_ty[midx];
                ids[rid].slot = (uint16_t)(ids[base].slot + stys[ids[base].type_id].memb_off[midx]);
                ids[rid].ncomp = (mty < SG_MAX_ID && ty_comp[mty]) ? ty_comp[mty] : 4;
                ids[rid].kind = (ids[rid].ncomp == 16) ? 3 : 4;
            } else {
                ids[rid].slot = (uint16_t)(ids[base].slot + midx * 16U);
                if (w[pc + 1] < SG_MAX_ID && ty_comp[w[pc + 1]]) ids[rid].ncomp = ty_comp[w[pc + 1]];
                if (ids[rid].kind == 3 && ids[rid].ncomp <= 4) ids[rid].kind = 4;
                if (ids[rid].kind == 4 && ids[rid].ncomp == 16) ids[rid].kind = 3;
            }
        } else if (op == 61 && cnt >= 4 && w[pc + 2] < SG_MAX_ID && w[pc + 3] < SG_MAX_ID) {
            sg_id_t *pv = &ids[w[pc + 3]], *rv = &ids[w[pc + 2]];
            if (pv->kind == 3 || pv->kind == 7) { *rv = *pv; }
            else {
                uint8_t nc = (w[pc + 1] < SG_MAX_ID && ty_comp[w[pc + 1]]) ? ty_comp[w[pc + 1]] : pv->ncomp;
                if (nc == 0 || nc > 4) nc = 4;
                rv->kind = 6; rv->ncomp = nc;
                for (uint8_t i = 0; i < nc; i++) {
                    rv->r[i] = (uint8_t)sg_reg(&next_r);
                    if (pv->kind == 1 && pv->builtin == 42) sg_emit(ins, &n, fsc_ald32(rv->r[i], 0x2F8U));
                    else if (pv->kind == 1 && pv->builtin == 15) sg_emit(ins, &n, fsc_ipa_pass(rv->r[i], 0x070U + i * 4U));
                    else if (pv->kind == 1 && stage == FSC_STAGE_VP) sg_emit(ins, &n, fsc_ald32(rv->r[i], 0x080U + pv->slot * 16U + i * 4U));
                    else if (pv->kind == 1) sg_emit(ins, &n, fsc_ipa_mul(rv->r[i], 0x080U + pv->slot * 16U + i * 4U, w_reg));
                    else if (pv->kind == 4) sg_emit(ins, &n, fsc_ldc32_bank(rv->r[i], pv->bank, pv->slot + i * 4U));
                }
            }
        } else if (op == 62 && cnt >= 3 && w[pc + 1] < SG_MAX_ID && w[pc + 2] < SG_MAX_ID) {
            sg_ensure_val(ids, w[pc + 2], ins, &n, &next_r);
            sg_id_t *pv = &ids[w[pc + 1]], *vv = &ids[w[pc + 2]];
            if (pv->kind == 2 && stage == FSC_STAGE_VP) {
                uint32_t base = (pv->slot == 0xFFFFU) ? 0x070U : (0x080U + pv->slot * 16U);
                for (uint8_t i = 0; i < vv->ncomp && i < 4; i++) sg_emit(ins, &n, fsc_ast32(base + i * 4U, vv->r[i]));
            } else if (pv->kind == 2 && stage == FSC_STAGE_FP) {
                for (uint8_t i = 0; i < vv->ncomp && i < 4; i++) sg_emit(ins, &n, fsc_mov(i, vv->r[i]));
            }
        } else if (op == 79 && cnt >= 6 && w[pc + 2] < SG_MAX_ID) { /* OpVectorShuffle */
            uint32_t rid = w[pc + 2], v1 = w[pc + 3], v2 = w[pc + 4]; ids[rid].kind = 6; uint8_t k = 0;
            for (uint32_t a = 5; a < cnt && k < 4; a++) {
                uint32_t idx = w[pc + a];
                ids[rid].r[k++] = (idx < ids[v1].ncomp) ? ids[v1].r[idx] : ids[v2].r[(idx - ids[v1].ncomp) & 3U];
            }
            ids[rid].ncomp = k;
        } else if (op == 80 && cnt >= 4 && w[pc + 2] < SG_MAX_ID) { /* OpCompositeConstruct */
            uint32_t rid = w[pc + 2]; ids[rid].kind = 6; uint8_t k = 0;
            for (uint32_t a = 3; a < cnt && k < 4; a++) {
                sg_ensure_val(ids, w[pc + a], ins, &n, &next_r);
                for (uint8_t j = 0; j < ids[w[pc + a]].ncomp && k < 4; j++) ids[rid].r[k++] = ids[w[pc + a]].r[j];
            }
            ids[rid].ncomp = k;
        } else if (op == 81 && cnt >= 5 && w[pc + 2] < SG_MAX_ID) { /* OpCompositeExtract */
            ids[w[pc + 2]].kind = 6; ids[w[pc + 2]].ncomp = 1; ids[w[pc + 2]].r[0] = ids[w[pc + 3]].r[w[pc + 4] & 3U];
        } else if (op == 82 && cnt >= 6 && w[pc + 2] < SG_MAX_ID) { /* OpCompositeInsert */
            sg_ensure_val(ids, w[pc + 3], ins, &n, &next_r); ids[w[pc + 2]] = ids[w[pc + 4]];
            ids[w[pc + 2]].r[w[pc + 5] & 3U] = ids[w[pc + 3]].r[0];
        } else if (op == 124 && cnt >= 4 && w[pc + 2] < SG_MAX_ID) { /* OpBitcast */
            sg_ensure_val(ids, w[pc + 3], ins, &n, &next_r); ids[w[pc + 2]] = ids[w[pc + 3]];
        } else if ((op == 110 || op == 111 || op == 127) && cnt >= 4 && w[pc + 2] < SG_MAX_ID) {
            uint32_t rid = w[pc + 2], aid = w[pc + 3]; sg_ensure_val(ids, aid, ins, &n, &next_r);
            ids[rid].kind = 6; ids[rid].ncomp = ids[aid].ncomp;
            for (uint8_t i = 0; i < ids[rid].ncomp; i++) {
                ids[rid].r[i] = (uint8_t)sg_reg(&next_r);
                if (op == 110) sg_emit(ins, &n, fsc_f2i_s32(ids[rid].r[i], ids[aid].r[i]));
                else if (op == 111) sg_emit(ins, &n, fsc_i2f_s32(ids[rid].r[i], ids[aid].r[i]));
                else sg_emit(ins, &n, fsc_fneg(ids[rid].r[i], ids[aid].r[i]));
            }
        } else if (op == 145 && cnt >= 5 && w[pc + 2] < SG_MAX_ID) { /* OpMatrixTimesVector */
            uint32_t rid = w[pc + 2], mid = w[pc + 3], vid = w[pc + 4], t = sg_reg(&next_r);
            ids[rid].kind = 6; ids[rid].ncomp = 4;
            for (int row = 0; row < 4; row++) {
                uint32_t acc = sg_reg(&next_r), rb = ids[mid].slot + (uint32_t)row * 16U;
                sg_emit(ins, &n, fsc_ldc32_bank(t, ids[mid].bank, rb)); sg_emit(ins, &n, fsc_fmul(acc, t, ids[vid].r[0]));
                for (int col = 1; col < 4; col++) {
                    sg_emit(ins, &n, fsc_ldc32_bank(t, ids[mid].bank, rb + (uint32_t)col * 4U));
                    sg_emit(ins, &n, fsc_ffma(acc, t, ids[vid].r[col], acc));
                }
                ids[rid].r[row] = (uint8_t)acc;
            }
        } else if ((op == 129 || op == 131 || op == 133 || op == 136 || op == 142 || op == 198 || op == 199) && cnt >= 5 && w[pc + 2] < SG_MAX_ID) {
            uint32_t rid = w[pc + 2], aid = w[pc + 3], bid = w[pc + 4];
            sg_ensure_val(ids, aid, ins, &n, &next_r); sg_ensure_val(ids, bid, ins, &n, &next_r);
            uint8_t nc = ids[aid].ncomp > ids[bid].ncomp ? ids[aid].ncomp : ids[bid].ncomp;
            ids[rid].kind = 6; ids[rid].ncomp = nc;
            uint32_t s_rcp = 0;
            if (op == 136 && ids[bid].ncomp == 1) { s_rcp = sg_reg(&next_r); sg_emit(ins, &n, fsc_mufu(s_rcp, ids[bid].r[0], 4)); }
            for (uint8_t i = 0; i < nc; i++) {
                uint32_t ra = ids[aid].r[ids[aid].ncomp == 1 ? 0 : i], rb = ids[bid].r[ids[bid].ncomp == 1 ? 0 : i];
                ids[rid].r[i] = (uint8_t)sg_reg(&next_r);
                if (op == 129) sg_emit(ins, &n, fsc_fadd(ids[rid].r[i], ra, rb));
                else if (op == 131) sg_emit(ins, &n, fsc_fsub(ids[rid].r[i], ra, rb));
                else if (op == 136) { uint32_t rcp = s_rcp ? s_rcp : sg_reg(&next_r); if (!s_rcp) sg_emit(ins, &n, fsc_mufu(rcp, rb, 4)); sg_emit(ins, &n, fsc_fmul(ids[rid].r[i], ra, rcp)); }
                else if (op == 198) sg_emit(ins, &n, fsc_lop(ids[rid].r[i], ra, rb, 2));
                else if (op == 199) sg_emit(ins, &n, fsc_lop(ids[rid].r[i], ra, rb, 0));
                else sg_emit(ins, &n, fsc_fmul(ids[rid].r[i], ra, rb));
            }
        } else if (op == 148 && cnt >= 5 && w[pc + 2] < SG_MAX_ID) {
            uint32_t rid = w[pc + 2], aid = w[pc + 3], bid = w[pc + 4], d = sg_reg(&next_r);
            sg_emit(ins, &n, fsc_fmul(d, ids[aid].r[0], ids[bid].r[0]));
            for (uint8_t i = 1; i < ids[aid].ncomp; i++) sg_emit(ins, &n, fsc_ffma(d, ids[aid].r[i], ids[bid].r[i], d));
            ids[rid].kind = 6; ids[rid].ncomp = 1; ids[rid].r[0] = (uint8_t)d;
        } else if ((op == 87 || op == 88 || op == 89 || op == 95) && cnt >= 5 && w[pc + 2] < SG_MAX_ID) {
            sg_emit_tex(ids, w[pc + 2], w[pc + 3], w[pc + 4], (op == 89 && cnt >= 6) ? w[pc + 5] : SG_MAX_ID, ins, &n, &next_r);
        } else if (op == 12 && cnt >= 6 && w[pc + 2] < SG_MAX_ID) {
            sg_emit_ext(ids, w[pc + 2], w[pc + 4], w[pc + 5], cnt >= 7 ? w[pc + 6] : SG_MAX_ID, ins, &n, &next_r);
        }
        pc += cnt;
    }
    sg_emit(ins, &n, fsc_exit());

    uint32_t sph[20];
    if (stage == FSC_STAGE_VP) fsc_write_sph_vp(sph, max_in ? max_in : 1U, max_out);
    else { fsc_write_sph_fp(sph, max_in); if (uses_fragcoord) sph[5] |= 0xF0000000U; }
    memcpy(out->bin, sph, 80); memcpy(out->bin + 80, ins, n * 8U);
    out->bytes = 80U + n * 8U;
    out->gpr = next_r < 20U ? 20U : ((next_r + 3U) & ~3U);
    if (out->gpr > 63U) out->gpr = 63U;
    free(ids); free(stys);
    return 0;
}
