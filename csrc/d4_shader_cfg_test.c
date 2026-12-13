/* d4_shader_cfg_test.c - Live GF108M Verification of Shader Compiler v4 (CFG/Bitops/dFdx/SPIR-V) */
#include "fermi.h"
#include "fermi_sc.h"
#include "fermi_math_c.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define CHK(c, m) do { if (!(c)) { fprintf(stderr, "[FAIL] %s @ %d\n", (m), __LINE__); exit(1); } } while (0)
static double _ms(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return t.tv_sec*1e3 + t.tv_nsec*1e-6; }

static void _run_quad(fermi_ctx_t *g, fermi_3d_state_t *st, const char *vsrc, const char *fsrc,
                      const float *fcb, uint32_t fnw, const float clr[4], uint8_t *out, double *ms) {
    fsc_prog_t vp, fp;
    double t0 = _ms();
    int ev = fsc_compile_glsl(vsrc, FSC_STAGE_VP, NULL, &vp);
    int ef = fsc_compile_glsl(fsrc, FSC_STAGE_FP, &vp, &fp);
    if (ev || ef) { fprintf(stderr, "[FAIL] compile ev=%d ef=%d\n", ev, ef); exit(1); }
    *ms = _ms() - t0;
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
    d.fp_cb0 = (const uint32_t *)fcb; d.fp_cb0_words = fnw; d.v_stride = 64;
    CHK(fermi_3d_render_custom(g, st, &d, 1, clr, 0x3D, 1, NULL) == 0, "render quad");
    CHK(fermi_3d_read_rgba(g, st, out) == 0, "read RGBA");
    fermi_free(g, d.mesh.v_va); fermi_free(g, d.mesh.i_va);
}

static void _test_spirv_cfg_compute(fermi_ctx_t *g) {
    /* SPIR-V Compute with divergent loop count:
     * iters = (a[gid] & 7) + 1; acc = 0; for (cnt = 0; cnt < iters; cnt++) acc += a[gid];
     * out[gid] = acc ^ 0x55;   (tests OpLoopMerge + SSY/NOP.S + OpIAdd + OpBitwiseAnd/Xor!) */
    const uint32_t spv[] = {
        0x07230203U, 0x00010000U, 0, 48, 0,
        (4U<<16)|15U, 5, 1, 0x6E69616DU, (6U<<16)|16U, 1, 17, 64, 1, 1,
        (4U<<16)|71U, 10, 33, 0, (4U<<16)|71U, 11, 33, 1,
        (4U<<16)|59U, 2, 10, 12, (4U<<16)|59U, 2, 11, 12,
        (4U<<16)|43U, 3, 14, 0U, (4U<<16)|43U, 3, 15, 1U,
        (4U<<16)|43U, 3, 16, 7U, (4U<<16)|43U, 3, 17, 0x55U,
        (2U<<16)|248U, 30,                          /* %30 = entry */
        (4U<<16)|59U, 2, 12, 7, (4U<<16)|59U, 2, 13, 7, /* func vars acc(%12), cnt(%13) */
        (4U<<16)|61U, 3, 20, 10,                    /* %20 = a[gid] */
        (5U<<16)|199U, 3, 21, 20, 16,               /* %21 = a[gid] & 7 */
        (5U<<16)|128U, 3, 22, 21, 15,               /* %22 = iters = (a[gid] & 7) + 1 */
        (3U<<16)|62U, 12, 14, (3U<<16)|62U, 13, 14, /* acc = 0; cnt = 0 */
        (2U<<16)|249U, 31,                          /* OpBranch %31 (emits SSY %33 once!) */
        (2U<<16)|248U, 31,                          /* %31 = loop header */
        (4U<<16)|61U, 3, 23, 13,                    /* %23 = cnt */
        (5U<<16)|177U, 4, 24, 23, 22,               /* %24 = cnt < iters */
        (4U<<16)|246U, 33, 31, 0,                   /* OpLoopMerge %33 %31 0 */
        (4U<<16)|250U, 24, 32, 33,                  /* OpBranchConditional %24 %32 %33 */
        (2U<<16)|248U, 32,                          /* %32 = loop body */
        (4U<<16)|61U, 3, 25, 12,                    /* %25 = acc */
        (5U<<16)|128U, 3, 26, 25, 20,               /* %26 = acc + a[gid] */
        (3U<<16)|62U, 12, 26,                       /* acc = %26 */
        (4U<<16)|61U, 3, 27, 13,                    /* %27 = cnt */
        (5U<<16)|128U, 3, 28, 27, 15,               /* %28 = cnt + 1 */
        (3U<<16)|62U, 13, 28,                       /* cnt = %28 */
        (2U<<16)|249U, 31,                          /* OpBranch %31 (back-edge) */
        (2U<<16)|248U, 33,                          /* %33 = merge (NOP.S) */
        (4U<<16)|61U, 3, 29, 12,                    /* %29 = acc */
        (5U<<16)|198U, 3, 34, 29, 17,               /* %34 = acc ^ 0x55 */
        (3U<<16)|62U, 11, 34, (1U<<16)|253U         /* out[gid] = %34; return */
    };
    const uint32_t N = 1024;
    uint64_t va = fermi_alloc(g, N*4, 4096, 0), vo = fermi_alloc(g, N*4, 4096, 0);
    uint32_t ha[1024], ho[1024];
    for (uint32_t i = 0; i < N; i++) ha[i] = i + 3U;
    fermi_write(g, va, ha, N*4);
    struct { uint64_t a, o, p0, p1; uint32_t n; } cb = { va, vo, 0, 0, N };
    fsc_prog_t p;
    CHK(fsc_compile_spirv(spv, sizeof(spv)/4, NULL, &p) == 0, "compile SPIR-V CFG loop");
    uint32_t koff = 0; CHK(fermi_load_code(g, p.bin, p.bytes, &koff) == 0, "upload SPIR-V CFG");
    CHK(fermi_launch(g, koff, N/64, 1, 1, 64, 1, 1, p.gpr, 0, &cb, 36, 0, NULL) == 0, "launch SPIR-V CFG");
    fermi_read(g, vo, ho, N*4);
    for (uint32_t i = 0; i < N; i++) {
        uint32_t iters = (ha[i] & 7U) + 1U;
        uint32_t exp = (iters * ha[i]) ^ 0x55U;
        if (ho[i] != exp) { fprintf(stderr, "[FAIL] SPV CFG[%u] got=%u exp=%u\n", i, ho[i], exp); exit(1); }
    }
    printf("[PASS] Shader 5 (SPIR-V Divergent Loop+OpLoopMerge+Bitwise XOR): 1024/1024 bit-exact!\n");
    fermi_free(g, va); fermi_free(g, vo);
}

int main(int argc, char **argv) {
    setvbuf(stdout, NULL, _IONBF, 0);
    const char *sock = (argc > 1) ? argv[1] : "/tmp/fermi_d4_test.sock";
    const char *raw_out = (argc > 2) ? argv[2] : "/tmp/fermi_d4_raymarch.rgba";
    fermi_ctx_t *g = fermi_open(sock); CHK(g != NULL, "fermi_open");
    fermi_boost(g, 1U);
    fermi_3d_state_t st;
    CHK(fermi_3d_init(g, &st, 256, 256, FERMI_DEFAULT_DIST_DIR) == 0, "3d_init");
    uint8_t *fb = (uint8_t *)malloc(256 * 256 * 4);
    const char *vp = "#version 330 core\nlayout(location=0) in vec4 a_pos; layout(location=3) in vec4 a_uv;"
                     "out vec2 v_uv; void main(){ gl_Position = a_pos; v_uv = a_uv.xy; }";
    double ms = 0;
    const float blk[4] = { 0, 0, 0, 1 }, mag[4] = { 1, 0, 1, 1 };

    /* Shader 3: Integer Bitwise (&, ^) Procedural XOR Checkerboard */
    printf("[RUN] Shader 3 (Bitwise)...\n");
    const char *fp_bit =
        "varying vec2 v_uv; void main(){\n"
        "  int gx = v_uv.x * 8.0; int gy = v_uv.y * 8.0;\n"
        "  int c = (gx ^ gy) & 1;\n"
        "  gl_FragColor = vec4(c, c, c, 1.0);\n"
        "}";
    _run_quad(g, &st, vp, fp_bit, NULL, 0, blk, fb, &ms);
    uint8_t *b00 = fb + (16 * 256 + 16) * 4, *b10 = fb + (16 * 256 + 48) * 4, *b11 = fb + (48 * 256 + 48) * 4;
    CHK(b00[0] > 245 && b10[0] < 10 && b11[0] > 245, "Shader 3 Bitwise XOR/AND checker");
    printf("[PASS] Shader 3 (Int F2I+LOP ^/&+I2F XOR Checker): %.2f ms, (0,0)=%u (1,0)=%u (1,1)=%u\n",
           ms, b00[0], b10[0], b11[0]);

    /* Shader 4: Hardware QUADOP Screen-Space Derivatives dFdx / dFdy */
    printf("[RUN] Shader 4 (dFdx/dFdy)...\n");
    const char *fp_df =
        "varying vec2 v_uv; void main(){\n"
        "  float dx = abs(dFdx(v_uv.x)) * 256.0;\n"
        "  float dy = abs(dFdy(v_uv.y)) * 256.0;\n"
        "  gl_FragColor = vec4(clamp(dx, 0.0, 1.0), clamp(dy, 0.0, 1.0), 0.25, 1.0);\n"
        "}";
    _run_quad(g, &st, vp, fp_df, NULL, 0, blk, fb, &ms);
    uint8_t *dfp = fb + (128 * 256 + 128) * 4;
    CHK(dfp[0] > 235 && dfp[1] > 235 && dfp[2] > 50 && dfp[2] < 80, "Shader 4 dFdx/dFdy QUADOP");
    printf("[PASS] Shader 4 (HW QUADOP dFdx/dFdy): %.2f ms, px=(%u,%u,%u)\n", ms, dfp[0], dfp[1], dfp[2]);

    /* Shader 2: if / else + hardware KIL (discard) circular cutout */
    printf("[RUN] Shader 2 (if/else + KIL)...\n");
    const char *fp_kil =
        "varying vec2 v_uv; void main(){\n"
        "  vec2 d = v_uv - vec2(0.5, 0.5); float r2 = dot(d, d);\n"
        "  if (r2 < 0.04) discard;\n"
        "  if (r2 < 0.14) gl_FragColor = vec4(0.1, 0.92, 0.2, 1.0);\n"
        "  else gl_FragColor = vec4(0.1, 0.25, 0.95, 1.0);\n"
        "}";
    _run_quad(g, &st, vp, fp_kil, NULL, 0, mag, fb, &ms);
    uint8_t *k_in = fb + (128 * 256 + 128) * 4, *k_ring = fb + (128 * 256 + 200) * 4, *k_out = fb + (16 * 256 + 16) * 4;
    CHK(k_in[0] > 240 && k_in[1] < 15 && k_in[2] > 240, "Shader 2 KIL center stays magenta clear");
    CHK(k_ring[1] > 210 && k_ring[0] < 45, "Shader 2 green ring");
    CHK(k_out[2] > 220 && k_out[0] < 45, "Shader 2 blue outer");
    printf("[PASS] Shader 2 (if/else + HW KIL discard): %.2f ms, hole=(%u,%u,%u) ring=(%u,%u,%u) out=(%u,%u,%u)\n",
           ms, k_in[0], k_in[1], k_in[2], k_ring[0], k_ring[1], k_ring[2], k_out[0], k_out[1], k_out[2]);

    /* Shader 5: SPIR-V CFG Compute */
    printf("[RUN] Shader 5 (SPIR-V CFG)...\n");
    _test_spirv_cfg_compute(g);

    /* Shader 1: 3D Raymarching Sphere (for loop + if/break + if/else Phong shading!) */
    printf("[RUN] Shader 1 (Raymarch for+break)...\n");
    const char *fp_rm =
        "#version 330 core\nin vec2 v_uv; layout(location=0) out vec4 fragColor;\n"
        "void main(){\n"
        "  vec2 uv = v_uv * 2.0 - vec2(1.0, 1.0);\n"
        "  vec3 ro = vec3(0.0, 0.0, 2.2);\n"
        "  vec3 rd = normalize(vec3(uv.x, uv.y, -1.6));\n"
        "  float t = 0.0; float hit = 0.0;\n"
        "  for (float i = 0.0; i < 24.0; i += 1.0) {\n"
        "    vec3 p = ro + rd * t;\n"
        "    float d = length(p) - 0.72;\n"
        "    if (d < 0.004) { hit = 1.0; break; }\n"
        "    t += d;\n"
        "    if (t > 5.0) break;\n"
        "  }\n"
        "  if (hit > 0.5) {\n"
        "    vec3 p = ro + rd * t;\n"
        "    vec3 n = normalize(p);\n"
        "    vec3 l = normalize(vec3(0.6, 0.75, 0.8));\n"
        "    float diff = max(dot(n, l), 0.0);\n"
        "    vec3 r = reflect(-l, n);\n"
        "    float sp = pow(max(dot(r, -rd), 0.0), 16.0);\n"
        "    vec3 col = vec3(0.12, 0.45, 0.92) * (0.18 + 0.82 * diff) + vec3(sp);\n"
        "    fragColor = vec4(clamp(col, 0.0, 1.0), 1.0);\n"
        "  } else {\n"
        "    fragColor = vec4(0.06, 0.09 + 0.18 * v_uv.y, 0.22 + 0.15 * v_uv.y, 1.0);\n"
        "  }\n"
        "}";
    _run_quad(g, &st, vp, fp_rm, NULL, 0, blk, fb, &ms);
    FILE *fp = fopen(raw_out, "wb"); CHK(fp != NULL, "open raw_out");
    fwrite(fb, 1, 256 * 256 * 4, fp); fclose(fp);
    uint8_t *ctr = fb + (112 * 256 + 144) * 4, *bg = fb + (16 * 256 + 16) * 4;
    CHK(ctr[2] > 170 && ctr[0] > 40 && bg[2] < 110 && bg[0] < 35, "Shader 1 Raymarch hit vs sky");
    printf("[PASS] Shader 1 (3D Raymarching for+break+if/else): %.2f ms, sphere=(%u,%u,%u) sky=(%u,%u,%u)\n",
           ms, ctr[0], ctr[1], ctr[2], bg[0], bg[1], bg[2]);

    free(fb); fermi_boost(g, 0U); fermi_close(g);
    return 0;
}
