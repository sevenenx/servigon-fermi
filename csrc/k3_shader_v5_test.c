/* k3_shader_v5_test.c - Live GF108M Execution of All 10 Shader Compiler v5 Tests */
#include "fermi_adv.h"
#include "fermi_sc.h"
#include "k3_shader_v5_src.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int _run_comp(fermi_ctx_t *gpu, const fsc_prog_t *pr, uint64_t s0, uint64_t s1,
                     uint32_t cnt, float u0) {
    uint32_t off = 0;
    if (fermi_load_code(gpu, pr->bin, pr->bytes, &off) != 0) return -1;
    uint32_t cb[32] = { 0 };
    memcpy(&cb[0], &s0, 8); memcpy(&cb[2], &s1, 8);
    if (pr->stage == FSC_STAGE_COMP && pr->cb0_bytes == 0) {
        cb[8] = cnt; /* SPIR-V compute count at CB0[0x20] */
    } else {
        cb[16] = cnt; /* GLSL compute count at CB0[64] */
        memcpy(&cb[17], &u0, 4);
    }
    uint64_t gns = 0;
    uint32_t shmem = pr->shared_bytes ? pr->shared_bytes : 256U;
    return fermi_launch(gpu, off, (cnt + 63U) / 64U, 1, 1, 64, 1, 1, pr->gpr, shmem, cb, sizeof(cb), 0, &gns);
}

static int _chk(const char *tag, float got, float exp, float tol) {
    if (fabsf(got - exp) > tol) {
        fprintf(stderr, "[K3 FAIL] %s got=%.5f exp=%.5f (tol=%.5f)\n", tag, got, exp, tol);
        return -1;
    }
    return 0;
}

int main(void) {
    const char *sock = getenv("FERMI_SOCK");
    const char *sdir = getenv("FERMI_SHADER_DIR");
    fermi_ctx_t *gpu = fermi_open(sock ? sock : "/tmp/fermi_drv.sock");
    if (!gpu) return 1;
    fermi_boost(gpu, 1U);

    uint64_t b0 = fermi_alloc(gpu, 65536, 4096, 0), b1 = fermi_alloc(gpu, 65536, 4096, 0);
    fsc_prog_t pr; float fbuf[256] = { 0 };

    /* 1. Cook-Torrance PBR BRDF */
    if (fsc_compile_glsl(K3_SH1_PBR_COMP, FSC_STAGE_COMP, NULL, &pr) != 0) return 10;
    if (_run_comp(gpu, &pr, b0, 0, 64, 0.0f) != 0) return 11;
    fermi_read(gpu, b0, fbuf, 256);
    float f0 = 0.04f * 0.5f + 0.8f * 0.5f;
    float exp1 = (f0 + (1.0f - f0) * powf(0.5f, 5.0f)) * 1.25f;
    if (_chk("1_PBR_BRDF", fbuf[0], exp1, 2e-3f) != 0) return 12;

    /* 2. Skeletal Skinning VP (UBO mat4 bones[4] + weights[4] dynamic index!) */
    fsc_prog_t vp2, fp2;
    if (fsc_compile_glsl(K3_SH2_SKIN_VP, FSC_STAGE_VP, NULL, &vp2) != 0) return 20;
    static const char *FP2 = "#version 450\nin vec4 v_col; out vec4 o; void main() { o = v_col; }\n";
    if (fsc_compile_glsl(FP2, FSC_STAGE_FP, &vp2, &fp2) != 0) return 21;
    fermi_3d_state_t st;
    if (fermi_3d_init(gpu, &st, 64, 64, sdir ? sdir : FERMI_DEFAULT_DIST_DIR) != 0) return 22;
    uint32_t vp2_off = 0, fp2_off = 0;
    fermi_load_code(gpu, vp2.bin, vp2.bytes, &vp2_off); fermi_load_code(gpu, fp2.bin, fp2.bytes, &fp2_off);
    /* Bone 2 translates by (+0.5, +0.25), weight[2].x = 0.75 */
    float ubo[4 * 16 + 4 * 4] = { 0 };
    for (int b = 0; b < 4; b++) for (int d = 0; d < 4; d++) ubo[b * 16 + d * 4 + d] = 1.0f;
    ubo[2 * 16 + 0 * 4 + 3] = 0.5f; ubo[2 * 16 + 1 * 4 + 3] = 0.25f; ubo[64 + 2 * 4] = 0.75f;
    uint64_t ubo_va = fermi_alloc(gpu, 4096, 256, 0); fermi_write(gpu, ubo_va, ubo, sizeof(ubo));
    float verts[3 * 8] = { -1,-1,0,1, 2,0,0,1,  3,-1,0,1, 2,0,0,1,  -1,3,0,1, 2,0,0,1 };
    uint64_t vbo = fermi_alloc(gpu, 4096, 256, 0); fermi_write(gpu, vbo, verts, sizeof(verts));
    fermi_adv_pass_t ps; memset(&ps, 0, sizeof(ps));
    ps.w = 64; ps.h = 64; ps.n_rt = 1; ps.rt_va[0] = st.rt_bl_va; ps.clear_mask = 0x3C; ps.clear_rgba[3] = 1.0f;
    fermi_adv_draw_t dr; memset(&dr, 0, sizeof(dr));
    dr.base.mesh.v_va = vbo; dr.base.mesh.v_bytes = sizeof(verts); dr.base.vtx_count = 3; dr.base.v_stride = 32;
    dr.base.vp_off = vp2_off; dr.base.vp_gpr = vp2.gpr; dr.base.fp_off = fp2_off; dr.base.fp_gpr = fp2.gpr;
    dr.vp_ubo_va[0] = ubo_va; dr.vp_ubo_sz[0] = 512;
    uint64_t gns = 0;
    if (fermi_adv_render(gpu, &st, &ps, &dr, 1, &gns) != 0) return 23;
    fermi_adv_detile_rt(gpu, st.rt_bl_va, st.fb_va, 64, 64, 4, fermi_adv_tile_mode(64));
    uint8_t img[64 * 64 * 4]; fermi_3d_read_rgba(gpu, &st, img);
    uint8_t *mid = &img[(32 * 64 + 32) * 4];
    /* Center pixel has a_pos=(0,0,0,1) -> bone[2]*a_pos=(0.5, 0.25), weights[2].x=0.75 -> rgb~(128,64,191) */
    if (abs((int)mid[0] - 128) > 12 || abs((int)mid[1] - 64) > 12 || abs((int)mid[2] - 191) > 12) {
        fprintf(stderr, "[K3 FAIL] 2_SKIN got=(%u,%u,%u)\n", mid[0], mid[1], mid[2]); return 24;
    }

    /* 3. Compute Particle Physics (SSBO + barrier) */
    if (fsc_compile_glsl(K3_SH3_PARTICLES, FSC_STAGE_COMP, NULL, &pr) != 0) return 30;
    float p_in[64 * 4], v_in[64 * 4];
    for (int i = 0; i < 64; i++) { p_in[i*4]=1.0f; p_in[i*4+1]=10.0f; p_in[i*4+2]=0; p_in[i*4+3]=1;
                                   v_in[i*4]=2.0f; v_in[i*4+1]=3.0f;  v_in[i*4+2]=-1; v_in[i*4+3]=0; }
    fermi_write(gpu, b0, p_in, sizeof(p_in)); fermi_write(gpu, b1, v_in, sizeof(v_in));
    if (_run_comp(gpu, &pr, b0, b1, 64, 0.5f) != 0) return 31;
    fermi_read(gpu, b0, p_in, 64);
    if (_chk("3_PART_X", p_in[0], 2.0f, 1e-3f) || _chk("3_PART_Y", p_in[1], 10.275f, 1e-3f)) return 32;

    /* 4. Geometry-Shader Grass Expansion (1 seed -> 4 quad vertices) */
    if (fsc_compile_glsl(K3_SH4_GS_GRASS, FSC_STAGE_GP, NULL, &pr) != 0 || pr.gs_max_verts != 4) return 40;
    float seeds[4] = { 1.0f, 2.0f, 3.0f, 0.8f }; fermi_write(gpu, b0, seeds, sizeof(seeds));
    if (_run_comp(gpu, &pr, b0, b1, 1, 0.0f) != 0) return 41;
    fermi_read(gpu, b1, fbuf, 64);
    if (_chk("4_GS_V2X", fbuf[8], 1.1f, 1e-3f) || _chk("4_GS_V2Y", fbuf[9], 2.8f, 1e-3f)) return 42;

    /* 5. Cubic Bezier Tessellation (TCS/TES) */
    if (fsc_compile_glsl(K3_SH5_TES_BEZIER, FSC_STAGE_TES, NULL, &pr) != 0) return 50;
    float cp[16] = { 0,0,0,1,  0,4,0,1,  4,4,0,1,  4,0,0,1 }; fermi_write(gpu, b0, cp, sizeof(cp));
    if (_run_comp(gpu, &pr, b0, b1, 64, 0.0f) != 0) return 51;
    fermi_read(gpu, b1, fbuf, 64 * 16);
    if (_chk("5_TES_MIDY", fbuf[32 * 4 + 1], 3.0f, 0.05f)) return 52;

    /* 6. User Function with inout + out */
    if (fsc_compile_glsl(K3_SH6_FN_INOUT, FSC_STAGE_COMP, NULL, &pr) != 0) return 60;
    if (_run_comp(gpu, &pr, b0, 0, 64, 0.0f) != 0) return 61;
    fermi_read(gpu, b0, fbuf, 256);
    if (_chk("6_FN_INOUT", fbuf[3], 10.0f + 16.0f + 16.0f, 1e-3f)) return 62;

    /* 7. switch/case + do-while + mod/ceil/sign/refract */
    if (fsc_compile_glsl(K3_SH7_SWITCH_DO, FSC_STAGE_COMP, NULL, &pr) != 0) return 70;
    if (_run_comp(gpu, &pr, b0, 0, 64, 0.0f) != 0) return 71;
    fermi_read(gpu, b0, fbuf, 256);
    /* i=1 -> bonus=20 + sum=4 + ceil(1.2)=2 + sign(-5)=-1 + refract.y=-1.0 => 24.0! */
    if (_chk("7_SW_DO_0", fbuf[0], 14.0f, 1e-3f) || _chk("7_SW_DO_1", fbuf[1], 24.0f, 1e-3f) || _chk("7_SW_DO_2", fbuf[2], 34.0f, 1e-3f)) return 72;

    /* 8. mat2 inverse() + tan/atan/distance/inversesqrt */
    if (fsc_compile_glsl(K3_SH8_MAT_INV, FSC_STAGE_COMP, NULL, &pr) != 0) return 80;
    if (_run_comp(gpu, &pr, b0, 0, 64, 0.0f) != 0) return 81;
    fermi_read(gpu, b0, fbuf, 64);
    if (_chk("8_INV_X", fbuf[0], 2.0f, 2e-3f) || _chk("8_INV_Y", fbuf[1], 1.0f, 2e-3f) ||
        _chk("8_DIST", fbuf[2], 5.0f, 2e-3f) || _chk("8_ATAN", fbuf[3], 1.0f, 5e-3f)) return 82;

    /* 9. SPIR-V 1.3 OpPhi SSA Loop + OpSpecConstant + OpControlBarrier */
    if (fsc_compile_spirv(K3_SPV9_PHI, sizeof(K3_SPV9_PHI) / 4U, NULL, &pr) != 0) return 90;
    if (_run_comp(gpu, &pr, b0, 0, 64, 0.0f) != 0) return 91;
    fermi_read(gpu, b0, fbuf, 256);
    if (_chk("9_SPV_PHI", fbuf[7], 15.0f, 1e-3f)) return 92;

    /* 10. SPIR-V 1.3 OpFunctionCall + OpBitcast + Helper OpFunction */
    if (fsc_compile_spirv(K3_SPV10_CALL, sizeof(K3_SPV10_CALL) / 4U, NULL, &pr) != 0) return 100;
    for (int i = 0; i < 64; i++) fbuf[i] = (float)i + 1.0f;
    fermi_write(gpu, b0, fbuf, 256);
    if (_run_comp(gpu, &pr, b0, b1, 64, 0.0f) != 0) return 101;
    fermi_read(gpu, b1, fbuf, 256);
    if (_chk("10_SPV_CALL", fbuf[5], 6.0f * 2.0f + 7.0f, 1e-3f)) return 102;

    printf("K3_SHADER_V5_OK passed=10/10 pbr=%.4f skin=(%u,%u,%u) part_y=%.3f bez_mid=%.3f spv_phi=%.1f spv_call=%.1f\n",
           exp1, mid[0], mid[1], mid[2], p_in[1], fbuf[5], 15.0f, fbuf[5]);
    fermi_free(gpu, ubo_va); fermi_free(gpu, vbo); fermi_free(gpu, b0); fermi_free(gpu, b1);
    fermi_boost(gpu, 0U); fermi_close(gpu);
    return 0;
}
