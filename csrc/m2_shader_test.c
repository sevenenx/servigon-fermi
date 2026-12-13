/* m2_shader_test.c - Live GF108M Verification of 7 Dynamic GLSL + SPIR-V Shaders */
#include "fermi.h"
#include "fermi_sc.h"
#include "fermi_math_c.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define CHK(c, m) do { if (!(c)) { fprintf(stderr, "[FAIL] %s @ %d\n", (m), __LINE__); exit(1); } } while (0)
static double _ms(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return t.tv_sec*1e3 + t.tv_nsec*1e-6; }

static void _run_glsl_quad(fermi_ctx_t *g, fermi_3d_state_t *st, const char *vsrc, const char *fsrc,
                           const float *vcb, uint32_t vnw, const float *fcb, uint32_t fnw,
                           uint32_t tslot, uint8_t *out_rgba, double *compile_ms) {
    fsc_prog_t vp, fp;
    double t0 = _ms();
    CHK(fsc_compile_glsl(vsrc, FSC_STAGE_VP, NULL, &vp) == 0, "compile GLSL VP");
    CHK(fsc_compile_glsl(fsrc, FSC_STAGE_FP, &vp, &fp) == 0, "compile GLSL FP");
    *compile_ms = _ms() - t0;
    CHK(*compile_ms < 5.0, "GLSL compile < 5 ms");
    uint32_t voff = 0, foff = 0;
    CHK(fermi_load_code(g, vp.bin, vp.bytes, &voff) == 0, "upload VP");
    CHK(fermi_load_code(g, fp.bin, fp.bytes, &foff) == 0, "upload FP");
    float qv[4 * 16] = {
        -1,-1,0,1, 0,0,1,0, 1,0,0,1, 0,0,0,0,   1,-1,0,1, 0,0,1,0, 0,1,0,1, 1,0,0,0,
         1, 1,0,1, 0,0,1,0, 0,0,1,1, 1,1,0,0,  -1, 1,0,1, 0,0,1,0, 1,1,0,1, 0,1,0,0
    };
    uint32_t qi[6] = { 0, 1, 2, 0, 2, 3 };
    fermi_3d_draw_t d; memset(&d, 0, sizeof(d));
    d.mesh.v_va = fermi_alloc(g, sizeof(qv), 256, 0); d.mesh.v_bytes = sizeof(qv);
    d.mesh.i_va = fermi_alloc(g, sizeof(qi), 256, 0); d.mesh.i_bytes = sizeof(qi); d.mesh.i_count = 6;
    fermi_write(g, d.mesh.v_va, qv, sizeof(qv)); fermi_write(g, d.mesh.i_va, qi, sizeof(qi));
    d.vp_off = voff; d.vp_gpr = vp.gpr; d.fp_off = foff; d.fp_gpr = fp.gpr;
    d.vp_cb0 = (const uint32_t *)vcb; d.vp_cb0_words = vnw;
    d.fp_cb0 = (const uint32_t *)fcb; d.fp_cb0_words = fnw;
    d.tex_slot = tslot; d.v_stride = 64;
    float clr[4] = { 0, 0, 0, 1 };
    CHK(fermi_3d_render_custom(g, st, &d, 1, clr, 0x3D, 1, NULL) == 0, "render custom GLSL");
    CHK(fermi_3d_read_rgba(g, st, out_rgba) == 0, "read custom RGBA");
    fermi_free(g, d.mesh.v_va); fermi_free(g, d.mesh.i_va);
}

static void _test_spirv_compute(fermi_ctx_t *g) {
    /* Shader 6: SPIR-V Compute: out[i] = clamp(sin(a[i]) * 2.0 + b[i], -0.5, 0.5) */
    const uint32_t spv6[] = {
        0x07230203U, 0x00010000U, 0, 36, 0,
        (4U<<16)|15U, 5, 1, 0x6E69616DU, (6U<<16)|16U, 1, 17, 64, 1, 1,
        (4U<<16)|71U, 10, 33, 0, (4U<<16)|71U, 11, 33, 1, (4U<<16)|71U, 12, 33, 2,
        (4U<<16)|59U, 2, 10, 12, (4U<<16)|59U, 2, 11, 12, (4U<<16)|59U, 2, 12, 12,
        (4U<<16)|43U, 3, 13, 0x40000000U, (4U<<16)|43U, 3, 14, 0xBF000000U, (4U<<16)|43U, 3, 15, 0x3F000000U,
        (4U<<16)|61U, 3, 20, 10, (4U<<16)|61U, 3, 21, 11,
        (6U<<16)|12U, 3, 22, 9, 13, 20,             /* Sin(%20) */
        (5U<<16)|133U, 3, 23, 22, 13,               /* * 2.0 */
        (5U<<16)|129U, 3, 24, 23, 21,               /* + b[i] */
        (8U<<16)|12U, 3, 25, 9, 43, 24, 14, 15,     /* Clamp(-0.5, 0.5) */
        (3U<<16)|62U, 12, 25, (1U<<16)|253U
    };
    /* Shader 7: SPIR-V Compute: out[i] = mix(pow(a[i], 2.0), b[i], 0.25) */
    const uint32_t spv7[] = {
        0x07230203U, 0x00010000U, 0, 36, 0,
        (4U<<16)|15U, 5, 1, 0x6E69616DU, (6U<<16)|16U, 1, 17, 64, 1, 1,
        (4U<<16)|71U, 10, 33, 0, (4U<<16)|71U, 11, 33, 1, (4U<<16)|71U, 12, 33, 2,
        (4U<<16)|59U, 2, 10, 12, (4U<<16)|59U, 2, 11, 12, (4U<<16)|59U, 2, 12, 12,
        (4U<<16)|43U, 3, 13, 0x40000000U, (4U<<16)|43U, 3, 14, 0x3E800000U,
        (4U<<16)|61U, 3, 20, 10, (4U<<16)|61U, 3, 21, 11,
        (7U<<16)|12U, 3, 22, 9, 26, 20, 13,         /* Pow(a, 2.0) */
        (8U<<16)|12U, 3, 23, 9, 46, 22, 21, 14,     /* Mix(pow, b, 0.25) */
        (3U<<16)|62U, 12, 23, (1U<<16)|253U
    };
    const uint32_t N = 1024;
    uint64_t va = fermi_alloc(g, N*4, 4096, 0), vb = fermi_alloc(g, N*4, 4096, 0), vo = fermi_alloc(g, N*4, 4096, 0);
    float ha[1024], hb[1024], ho[1024];
    for (uint32_t i = 0; i < N; i++) { ha[i] = 0.5f + (float)i * 0.005f; hb[i] = -0.3f + (float)(i & 15) * 0.05f; }
    fermi_write(g, va, ha, N*4); fermi_write(g, vb, hb, N*4);
    struct { uint64_t a, b, o, pad; uint32_t n; } cb = { va, vb, vo, 0, N };
    for (int s = 0; s < 2; s++) {
        fsc_prog_t p;
        CHK(fsc_compile_spirv(s == 0 ? spv6 : spv7, s == 0 ? sizeof(spv6)/4 : sizeof(spv7)/4, NULL, &p) == 0, "compile spv comp");
        uint32_t koff = 0; CHK(fermi_load_code(g, p.bin, p.bytes, &koff) == 0, "upload spv comp");
        CHK(fermi_launch(g, koff, N/64, 1, 1, 64, 1, 1, p.gpr, 0, &cb, 36, 0, NULL) == 0, "launch spv comp");
        fermi_read(g, vo, ho, N*4);
        for (uint32_t i = 0; i < N; i++) {
            float exp = (s == 0) ? fminf(0.5f, fmaxf(-0.5f, sinf(ha[i]) * 2.0f + hb[i]))
                                 : (powf(ha[i], 2.0f) * 0.75f + hb[i] * 0.25f);
            CHK(fabsf(ho[i] - exp) < 2e-3f, s == 0 ? "SPIR-V Sin+Clamp mismatch" : "SPIR-V Pow+Mix mismatch");
        }
        printf("[PASS] Shader %d (SPIR-V Compute %s) 1024 floats verified live on GF108M!\n",
               s + 6, s == 0 ? "Sin+Clamp" : "Pow+Mix");
    }
    fermi_free(g, va); fermi_free(g, vb); fermi_free(g, vo);
}

int main(int argc, char **argv) {
    const char *sock = (argc > 1) ? argv[1] : "/tmp/fermi_m2_test.sock";
    fermi_ctx_t *g = fermi_open(sock); CHK(g != NULL, "fermi_open");
    fermi_boost(g, 1U);
    fermi_3d_state_t st;
    CHK(fermi_3d_init(g, &st, 128, 128, FERMI_DEFAULT_DIST_DIR) == 0, "3d_init");
    uint8_t chk[64*64*4]; fm_make_checker_rgba(chk, 64, 64, 4);
    uint32_t tslot = 0; fermi_3d_upload_tex(g, &st, 64, 64, chk, 0, &tslot);
    uint8_t *fb = (uint8_t *)malloc(128 * 128 * 4);
    double ms = 0;

    /* Shader 1: GLSL Procedural Plasma (sin/cos/mix + uniform float u_time) */
    const char *vp1 = "attribute vec4 a_pos; attribute vec4 a_n; attribute vec4 a_c; attribute vec4 a_uv;"
                      "varying vec2 v_uv; void main(){ gl_Position = a_pos; v_uv = a_uv.xy; }";
    const char *fp1 = "uniform float u_time; varying vec2 v_uv; void main(){"
                      "float r = 0.5 + 0.5 * sin(v_uv.x * 6.28318 + u_time);"
                      "float b = 0.5 + 0.5 * cos(v_uv.y * 6.28318);"
                      "gl_FragColor = vec4(r, mix(0.2, 0.8, v_uv.x), b, 1.0); }";
    float t_u = 1.0f;
    _run_glsl_quad(g, &st, vp1, fp1, NULL, 0, &t_u, 1, tslot, fb, &ms);
    uint8_t *p1 = fb + (64 * 128 + 32) * 4; /* u=0.25, v=0.5 -> sin(pi/2+1)=0.54, r~0.77, g~0.35, b~0 */
    CHK(p1[0] > 170 && p1[1] > 70 && p1[1] < 115 && p1[2] < 25, "Shader 1 plasma pixel check");
    printf("[PASS] Shader 1 (GLSL Plasma sin/cos/mix): compiled %.2f ms, px=(%u,%u,%u)\n", ms, p1[0], p1[1], p1[2]);

    /* Shader 2: GLSL Wave-Deformed VP + Dual-Light Phong FP (mat4*vec4, normalize, dot, reflect, pow) */
    const char *vp2 = "attribute vec4 a_pos; attribute vec4 a_n; attribute vec4 a_c; attribute vec4 a_uv;"
                      "uniform mat4 u_mvp; uniform float u_amp; varying vec3 v_n; void main(){"
                      "vec4 p = a_pos; p.y += u_amp * sin(a_pos.x * 2.0); gl_Position = u_mvp * p; v_n = a_n.xyz; }";
    const char *fp2 = "uniform vec3 u_l1; uniform vec3 u_c1; varying vec3 v_n; void main(){"
                      "vec3 n = normalize(v_n); float d = max(dot(n, normalize(u_l1)), 0.0);"
                      "vec3 r = reflect(-normalize(u_l1), n); float sp = pow(max(dot(r, vec3(0.0,0.0,1.0)), 0.0), 8.0);"
                      "gl_FragColor = vec4(clamp(u_c1 * d + vec3(sp), 0.0, 1.0), 1.0); }";
    float vcb2[20]; fm_ident(vcb2); vcb2[16] = 0.05f;
    float fcb2[8] = { 0.0f, 0.0f, 1.0f, 0.0f,  0.2f, 0.9f, 0.3f, 0.0f };
    _run_glsl_quad(g, &st, vp2, fp2, vcb2, 20, fcb2, 8, tslot, fb, &ms);
    uint8_t *p2 = fb + (64 * 128 + 64) * 4;
    CHK(p2[0] > 235 && p2[1] > 235 && p2[2] > 235, "Shader 2 Phong specular peak");
    printf("[PASS] Shader 2 (GLSL Wave VP + Phong Reflect/Pow FP): compiled %.2f ms, px=(%u,%u,%u)\n", ms, p2[0], p2[1], p2[2]);

    /* Shader 3: GLSL Textured + Custom Tint (texture2D + swizzles) */
    const char *fp3 = "uniform sampler2D u_tex; uniform vec3 u_tint; varying vec2 v_uv; void main(){"
                      "vec4 t = texture2D(u_tex, v_uv); gl_FragColor = vec4(t.rgb * u_tint, 1.0); }";
    float fcb3[4] = { 1.0f, 0.5f, 0.25f, 0.0f };
    _run_glsl_quad(g, &st, vp1, fp3, NULL, 0, fcb3, 4, tslot, fb, &ms);
    uint8_t *p3a = fb + (16 * 128 + 16) * 4, *p3b = fb + (16 * 128 + 48) * 4;
    CHK(abs((int)p3a[0] - (int)p3b[0]) > 140, "Shader 3 HW texture2D + tint contrast");
    printf("[PASS] Shader 3 (GLSL texture2D + Tint): compiled %.2f ms, A=(%u,%u,%u) B=(%u,%u,%u)\n", ms, p3a[0], p3a[1], p3a[2], p3b[0], p3b[1], p3b[2]);

    /* Shader 4: GLSL Conditional Ternary (FSETP + SELP split screen) */
    const char *fp4 = "varying vec2 v_uv; void main(){"
                      "gl_FragColor = v_uv.x > 0.5 ? vec4(1.0, 0.15, 0.1, 1.0) : vec4(0.1, 0.25, 1.0, 1.0); }";
    _run_glsl_quad(g, &st, vp1, fp4, NULL, 0, NULL, 0, tslot, fb, &ms);
    uint8_t *p4l = fb + (64 * 128 + 24) * 4, *p4r = fb + (64 * 128 + 104) * 4;
    CHK(p4l[2] > 230 && p4l[0] < 40 && p4r[0] > 230 && p4r[2] < 40, "Shader 4 FSETP+SELP split");
    printf("[PASS] Shader 4 (GLSL FSETP+SELP Ternary): compiled %.2f ms, L=(%u,%u,%u) R=(%u,%u,%u)\n", ms, p4l[0], p4l[1], p4l[2], p4r[0], p4r[1], p4r[2]);

    /* Shader 5: Real SPIR-V Graphics (Vertex OpMatrixTimesVector + Fragment OpDot + Normalize) */
    const uint32_t spv_vp[] = {
        0x07230203U, 0x00010000U, 0, 40, 0, (4U<<16)|15U, 0, 1, 0x6E69616DU,
        (3U<<16)|22U, 2, 32, (4U<<16)|23U, 3, 2, 4, (4U<<16)|24U, 4, 3, 4,
        (4U<<16)|71U, 10, 30, 0, (4U<<16)|71U, 11, 30, 2, (4U<<16)|71U, 12, 11, 0, (4U<<16)|71U, 13, 30, 0, (4U<<16)|71U, 14, 33, 0,
        (4U<<16)|59U, 3, 10, 1, (4U<<16)|59U, 3, 11, 1, (4U<<16)|59U, 3, 12, 3, (4U<<16)|59U, 3, 13, 3, (4U<<16)|59U, 4, 14, 2,
        (4U<<16)|61U, 3, 20, 10, (4U<<16)|61U, 3, 21, 11, (4U<<16)|61U, 4, 22, 14,
        (5U<<16)|145U, 3, 23, 22, 20, (3U<<16)|62U, 12, 23, (3U<<16)|62U, 13, 21, (1U<<16)|253U
    };
    const uint32_t spv_fp[] = {
        0x07230203U, 0x00010000U, 0, 40, 0, (4U<<16)|15U, 4, 1, 0x6E69616DU,
        (3U<<16)|22U, 2, 32, (4U<<16)|23U, 3, 2, 4,
        (4U<<16)|71U, 10, 30, 0, (4U<<16)|71U, 11, 30, 0, (4U<<16)|71U, 12, 33, 0,
        (4U<<16)|59U, 3, 10, 1, (4U<<16)|59U, 3, 11, 3, (4U<<16)|59U, 3, 12, 2,
        (4U<<16)|61U, 3, 20, 10, (4U<<16)|61U, 3, 21, 12,
        (5U<<16)|133U, 3, 22, 20, 21, (3U<<16)|62U, 11, 22, (1U<<16)|253U
    };
    fsc_prog_t svp, sfp;
    CHK(fsc_compile_spirv(spv_vp, sizeof(spv_vp)/4, NULL, &svp) == 0 && svp.bytes > 80, "compile SPIR-V VP");
    CHK(fsc_compile_spirv(spv_fp, sizeof(spv_fp)/4, &svp, &sfp) == 0 && sfp.bytes > 80, "compile SPIR-V FP");
    uint32_t svoff = 0, sfoff = 0;
    CHK(fermi_load_code(g, svp.bin, svp.bytes, &svoff) == 0 && fermi_load_code(g, sfp.bin, sfp.bytes, &sfoff) == 0, "up spv gfx");
    float qv5[4*16] = { -1,-1,0,1, 0,0,1,0, 1,0.5f,0.2f,1, 0,0,0,0,  1,-1,0,1, 0,0,1,0, 1,0.5f,0.2f,1, 1,0,0,0,
                         1, 1,0,1, 0,0,1,0, 1,0.5f,0.2f,1, 1,1,0,0, -1, 1,0,1, 0,0,1,0, 1,0.5f,0.2f,1, 0,1,0,0 };
    uint32_t qi5[6] = { 0,1,2, 0,2,3 };
    fermi_3d_draw_t d5; memset(&d5, 0, sizeof(d5));
    d5.mesh.v_va = fermi_alloc(g, sizeof(qv5), 256, 0); d5.mesh.v_bytes = sizeof(qv5);
    d5.mesh.i_va = fermi_alloc(g, sizeof(qi5), 256, 0); d5.mesh.i_bytes = sizeof(qi5); d5.mesh.i_count = 6;
    fermi_write(g, d5.mesh.v_va, qv5, sizeof(qv5)); fermi_write(g, d5.mesh.i_va, qi5, sizeof(qi5));
    float idm[16], mulc[4] = { 0.8f, 1.0f, 1.0f, 1.0f }, clr5[4] = { 0,0,0,1 }; fm_ident(idm);
    d5.vp_off = svoff; d5.vp_gpr = svp.gpr; d5.fp_off = sfoff; d5.fp_gpr = sfp.gpr;
    d5.vp_cb0 = (const uint32_t *)idm; d5.vp_cb0_words = 16; d5.fp_cb0 = (const uint32_t *)mulc; d5.fp_cb0_words = 4;
    CHK(fermi_3d_render_custom(g, &st, &d5, 1, clr5, 0x3D, 1, NULL) == 0, "render SPIR-V gfx");
    fermi_3d_read_rgba(g, &st, fb);
    uint8_t *p5 = fb + (64 * 128 + 64) * 4;
    CHK(p5[0] > 190 && p5[0] < 215 && p5[1] > 115 && p5[1] < 140 && p5[2] > 40 && p5[2] < 65, "Shader 5 SPIR-V Gfx pixel");
    printf("[PASS] Shader 5 (SPIR-V Vertex+Fragment -> SPHv2+sm_21): px=(%u,%u,%u)\n", p5[0], p5[1], p5[2]);
    fermi_free(g, d5.mesh.v_va); fermi_free(g, d5.mesh.i_va);

    _test_spirv_compute(g);
    free(fb); fermi_boost(g, 0U); fermi_close(g);
    return 0;
}
