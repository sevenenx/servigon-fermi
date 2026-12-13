/* vk_spirv_gfx_ext.h - SPIR-V Graphics Struct/UBO, Sampler, BuiltIn & ALU Helpers */
#ifndef VK_SPIRV_GFX_EXT_H
#define VK_SPIRV_GFX_EXT_H

#include "fermi_sc.h"
#include "fermi_sc_sass_ext.h"

#define SG_MAX_ID   256
#define SG_MAX_MEMB 16

typedef struct {
    uint8_t  kind;     /* 0=none,1=in,2=out,3=unif_mat4,4=unif_vec,5=const,6=val,7=samp,8=struct_ubo */
    uint8_t  ncomp;    /* 1..4 or 16 for mat4 */
    uint8_t  bank;     /* CB bank: 0=pushconst/legacy, 1..4=UBO c[1..4] */
    uint8_t  img_dim;  /* 1=2D, 3=Cube */
    uint8_t  img_dep;  /* 1=shadow depth compare */
    uint8_t  builtin;  /* 0=none, 1=Position, 15=FragCoord, 42=InstanceIndex */
    uint16_t slot;     /* location, sampler unit, or CB byte offset */
    uint32_t cval;     /* scalar constant bits */
    uint16_t type_id;  /* struct/pointer target type ID */
    uint8_t  r[4];     /* allocated GPRs */
} sg_id_t;

typedef struct {
    uint16_t memb_off[SG_MAX_MEMB];
    uint16_t memb_ty[SG_MAX_MEMB];
    uint8_t  n_memb;
} sg_struct_t;

static inline uint32_t sg_reg(uint32_t *nr) { return (*nr < 62U) ? (*nr)++ : 61U; }
static inline void sg_emit(uint64_t *ins, size_t *np, uint64_t x) { if (*np < FSC_MAX_INSNS) ins[(*np)++] = x; }

static inline void sg_ensure_val(sg_id_t *ids, uint32_t id, uint64_t *ins, size_t *np, uint32_t *nr) {
    if (id >= SG_MAX_ID || ids[id].kind == 6) return;
    if (ids[id].kind == 5) {
        uint32_t r = sg_reg(nr);
        sg_emit(ins, np, fsc_mov32i(r, ids[id].cval));
        ids[id].kind = 6; ids[id].ncomp = 1; ids[id].r[0] = (uint8_t)r;
    }
}

static inline void sg_emit_tex(sg_id_t *ids, uint32_t rid, uint32_t sid, uint32_t cid,
                               uint32_t dref_id, uint64_t *ins, size_t *np, uint32_t *nr) {
    uint32_t unit = ids[sid].slot & 7U;
    uint32_t d4 = (*nr + 3U) & ~3U; *nr = d4 + 4U;
    if (dref_id < SG_MAX_ID) {
        sg_ensure_val(ids, dref_id, ins, np, nr);
        uint32_t uv = (*nr + 1U) & ~1U; *nr = uv + 2U;
        sg_emit(ins, np, fsc_mov(uv, ids[cid].r[0]));
        sg_emit(ins, np, fsc_mov(uv + 1U, ids[cid].r[1]));
        sg_emit(ins, np, fsc_tex2d_shadow(d4, uv, ids[dref_id].r[0], unit, unit));
        ids[rid].kind = 6; ids[rid].ncomp = 1; ids[rid].r[0] = (uint8_t)d4;
    } else if (ids[sid].img_dim == 3U) {
        uint32_t dr = (*nr + 3U) & ~3U; *nr = dr + 4U;
        sg_emit(ins, np, fsc_mov(dr, ids[cid].r[0]));
        sg_emit(ins, np, fsc_mov(dr + 1U, ids[cid].r[1]));
        sg_emit(ins, np, fsc_mov(dr + 2U, ids[cid].r[2]));
        sg_emit(ins, np, fsc_mov32i(dr + 3U, 0));
        sg_emit(ins, np, fsc_texcube(d4, dr, unit, unit));
        ids[rid].kind = 6; ids[rid].ncomp = 4;
        for (uint8_t i = 0; i < 4; i++) ids[rid].r[i] = (uint8_t)(d4 + i);
    } else {
        uint32_t uv = (*nr + 1U) & ~1U; *nr = uv + 2U;
        sg_emit(ins, np, fsc_mov(uv, ids[cid].r[0]));
        sg_emit(ins, np, fsc_mov(uv + 1U, ids[cid].r[1]));
        sg_emit(ins, np, fsc_tex2d(d4, uv, unit, unit));
        ids[rid].kind = 6; ids[rid].ncomp = 4;
        for (uint8_t i = 0; i < 4; i++) ids[rid].r[i] = (uint8_t)(d4 + i);
    }
}

static inline void sg_emit_ext(sg_id_t *ids, uint32_t rid, uint32_t ext, uint32_t aid, uint32_t bid,
                               uint64_t *ins, size_t *np, uint32_t *nr) {
    sg_ensure_val(ids, aid, ins, np, nr);
    uint8_t nc = ids[aid].ncomp ? ids[aid].ncomp : 1;
    ids[rid].kind = 6; ids[rid].ncomp = nc;
    if (ext == 69) { /* Normalize */
        uint32_t sq = sg_reg(nr), eps = sg_reg(nr), rs = sg_reg(nr);
        sg_emit(ins, np, fsc_mov32i(eps, 0x358637BDU));
        sg_emit(ins, np, fsc_fmul(sq, ids[aid].r[0], ids[aid].r[0]));
        for (uint8_t i = 1; i < nc; i++) sg_emit(ins, np, fsc_ffma(sq, ids[aid].r[i], ids[aid].r[i], sq));
        sg_emit(ins, np, fsc_fadd(rs, sq, eps)); sg_emit(ins, np, fsc_mufu(rs, rs, 5));
        for (uint8_t i = 0; i < nc; i++) { ids[rid].r[i] = (uint8_t)sg_reg(nr); sg_emit(ins, np, fsc_fmul(ids[rid].r[i], ids[aid].r[i], rs)); }
    } else if (ext == 8) { /* Floor */
        for (uint8_t i = 0; i < nc; i++) { ids[rid].r[i] = (uint8_t)sg_reg(nr); sg_emit(ins, np, fsc_floor(ids[rid].r[i], ids[aid].r[i])); }
    } else if ((ext == 37 || ext == 40) && bid < SG_MAX_ID) { /* FMin / FMax */
        sg_ensure_val(ids, bid, ins, np, nr);
        for (uint8_t i = 0; i < nc; i++) {
            ids[rid].r[i] = (uint8_t)sg_reg(nr);
            uint32_t rb = ids[bid].r[ids[bid].ncomp == 1 ? 0 : i];
            sg_emit(ins, np, ext == 40 ? fsc_fmax(ids[rid].r[i], ids[aid].r[i], rb) : fsc_fmin(ids[rid].r[i], ids[aid].r[i], rb));
        }
    }
}

#endif
