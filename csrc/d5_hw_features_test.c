/* d5_hw_features_test.c - Live GF108M Verification: DXT1/5, Mips, Cubemap, MRT 4x, Z24S8 Stencil, Shadow + MSAA 4x */
#include "fermi_adv.h"
#include "fermi_sc.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CHK(c, m) do { if (!(c)) { fprintf(stderr, "[FAIL] %s @ %d\n", (m), __LINE__); exit(1); } } while (0)
static const char *VP_Q = "#version 330 core\nlayout(location=0) in vec4 a_pos; layout(location=3) in vec4 a_uv;"
                          "out vec2 v_uv; void main(){ gl_Position=a_pos; v_uv=a_uv.xy; }";

static void _mk_quad(fermi_ctx_t *g, float x0, float y0, float x1, float y1, float z, fermi_mesh_t *m) {
    float qv[4*16] = {
        x0,y0,z,1, 0,0,1,0, 1,1,1,1, 0,0,0,0,  x1,y0,z,1, 0,0,1,0, 1,1,1,1, 1,0,0,0,
        x1,y1,z,1, 0,0,1,0, 1,1,1,1, 1,1,0,0,  x0,y1,z,1, 0,0,1,0, 1,1,1,1, 0,1,0,0
    };
    uint32_t qi[6] = { 0,1,2, 0,2,3 };
    m->v_va = fermi_alloc(g, sizeof(qv), 256, 0); m->v_bytes = sizeof(qv);
    m->i_va = fermi_alloc(g, sizeof(qi), 256, 0); m->i_bytes = sizeof(qi); m->i_count = 6;
    fermi_write(g, m->v_va, qv, sizeof(qv)); fermi_write(g, m->i_va, qi, sizeof(qi));
}
static void _compile(fermi_ctx_t *g, const char *vs, const char *fs, uint32_t *vo, uint32_t *vg, uint32_t *fo, uint32_t *fg) {
    fsc_prog_t vp, fp;
    CHK(fsc_compile_glsl(vs, FSC_STAGE_VP, NULL, &vp) == 0 && fsc_compile_glsl(fs, FSC_STAGE_FP, &vp, &fp) == 0, "compile");
    CHK(fermi_load_code(g, vp.bin, vp.bytes, vo) == 0 && fermi_load_code(g, fp.bin, fp.bytes, fo) == 0, "load");
    *vg = vp.gpr; *fg = fp.gpr;
}
static void _blit_quad(uint8_t *dst512, const uint8_t *src256, int qx, int qy) {
    for (int y = 0; y < 256; y++) memcpy(dst512 + ((qy*256 + y)*512 + qx*256)*4, src256 + y*256*4, 256*4);
}
static void _read_bl(fermi_ctx_t *g, uint64_t bl_va, uint64_t tmp_va, uint32_t w, uint32_t h, uint8_t *out) {
    CHK(fermi_adv_detile_rt(g, bl_va, tmp_va, w, h, 4, 0) == 0 && fermi_read(g, tmp_va, out, (size_t)w*h*4U) == 0, "detile+read");
}

int main(int argc, char **argv) {
    setvbuf(stdout, NULL, _IONBF, 0);
    const char *sock = argc > 1 ? argv[1] : "/tmp/fermi_d5_test.sock";
    const char *raw_out = argc > 2 ? argv[2] : "/tmp/fermi_d5_showcase.rgba";
    fermi_ctx_t *g = fermi_open(sock); CHK(g != NULL, "fermi_open");
    fermi_boost(g, 1U); fermi_bl_reset();
    fermi_3d_state_t st; CHK(fermi_3d_init(g, &st, 256, 256, FERMI_DEFAULT_DIST_DIR) == 0, "3d_init");
    uint64_t lin_va = fermi_alloc(g, 256*256*4, 4096, 0);
    uint8_t *fb = (uint8_t *)malloc(256*256*4), *out512 = (uint8_t *)calloc(512*512*4, 1);
    fermi_mesh_t fsq; _mk_quad(g, -1,-1, 1,1, 0.5f, &fsq);

    /* 1. Hardware S3TC/DXT1 (8x) + DXT5 (4x) + 6-Level Mipmap Chain (64x64) */
    uint8_t dxt1[16*16*8], dxt5[16*16*16], mip0[64*64*4];
    for (int by = 0; by < 16; by++) for (int bx = 0; bx < 16; bx++) {
        uint8_t *b1 = dxt1 + (by*16 + bx)*8, *b5 = dxt5 + (by*16 + bx)*16;
        int chk = ((bx >> 1) ^ (by >> 1)) & 1;
        uint16_t c0 = chk ? 0xF800U : 0x001FU, c1 = chk ? 0xFFE0U : 0x07FFU, g0 = 0x07E0U, g1 = 0x03E0U;
        uint32_t idx = 0x55AA00FFU;
        memcpy(b1, &c0, 2); memcpy(b1+2, &c1, 2); memcpy(b1+4, &idx, 4);
        b5[0] = 240; b5[1] = 40; memset(b5+2, 0, 6); memcpy(b5+8, &g0, 2); memcpy(b5+10, &g1, 2); memset(b5+12, 0, 4);
    }
    for (int y = 0; y < 64; y++) for (int x = 0; x < 64; x++) {
        uint8_t *p = mip0 + (y*64 + x)*4; int c = ((x >> 3) ^ (y >> 3)) & 1;
        p[0] = c ? 255 : 0; p[1] = 20; p[2] = c ? 0 : 255; p[3] = 255;
    }
    fermi_adv_tex_t t_dxt1, t_dxt5, t_mip;
    CHK(fermi_tex_upload_dxt(g, &st, 64, 64, FERMI_TEX_DXT1, dxt1, sizeof(dxt1), 0, &t_dxt1) == 0, "up DXT1");
    CHK(fermi_tex_upload_dxt(g, &st, 64, 64, FERMI_TEX_DXT5, dxt5, sizeof(dxt5), 0, &t_dxt5) == 0, "up DXT5");
    CHK(fermi_tex_upload_mips(g, &st, 64, 64, mip0, 6, &t_mip) == 0, "up Mips");
    const char *fp_tex =
        "#version 330 core\nin vec2 v_uv; layout(binding=0) uniform sampler2D u1; layout(binding=1) uniform sampler2D u5;"
        "layout(binding=2) uniform sampler2D um; out vec4 c; void main(){\n"
        "  if (v_uv.y > 0.5) { if (v_uv.x < 0.5) c = texture2D(u1, v_uv*2.0); else { vec4 d=texture2D(u5, v_uv*2.0); c=vec4(d.rgb*d.a,1.0); } }\n"
        "  else { float lod = v_uv.x < 0.5 ? 0.0 : 4.0; c = textureLod(um, v_uv*2.0, lod); } }";
    uint32_t vo, vg, fo, fg; _compile(g, VP_Q, fp_tex, &vo, &vg, &fo, &fg);
    fermi_adv_pass_t p; memset(&p, 0, sizeof(p)); p.w = 256; p.h = 256; p.n_rt = 1; p.clear_mask = 0x3D;
    fermi_adv_draw_t d; memset(&d, 0, sizeof(d));
    d.base.mesh = fsq; d.base.vp_off = vo; d.base.vp_gpr = vg; d.base.fp_off = fo; d.base.fp_gpr = fg; d.base.v_stride = 64;
    d.has_tex_units = 1; for (int i = 0; i < 8; i++) d.tex_units[i] = 0xFFFFFFFFU;
    d.tex_units[0] = t_dxt1.tic_slot; d.tex_units[1] = t_dxt5.tic_slot; d.tex_units[2] = t_mip.tic_slot;
    CHK(fermi_adv_render(g, &st, &p, &d, 1, NULL) == 0, "render DXT+Mip");
    _read_bl(g, FERMI_VA_TILED_RT, lin_va, 256, 256, fb); _blit_quad(out512, fb, 0, 1);
    uint8_t *d1a = fb + (32*256+16)*4, *d1b = fb + (32*256+36)*4, *d5p = fb + (32*256+192)*4;
    uint8_t *m0p = fb + (184*256+8)*4, *m3p = fb + (184*256+184)*4;
    printf("[1/5] DXT1/DXT5+Mip: d1a=(%u,%u,%u) d1b=(%u,%u,%u) d5=(%u,%u,%u) m0=(%u,%u,%u) m3=(%u,%u,%u)\n",
           d1a[0],d1a[1],d1a[2], d1b[0],d1b[1],d1b[2], d5p[0],d5p[1],d5p[2], m0p[0],m0p[1],m0p[2], m3p[0],m3p[1],m3p[2]);
    CHK(abs((int)d1a[0] - (int)d1b[0]) > 150 && d5p[1] > 200 && d5p[0] < 30, "DXT1/DXT5 HW decode");
    CHK((m0p[0] > 230 || m0p[2] > 230) && m3p[0] > 90 && m3p[0] < 165 && m3p[2] > 90 && m3p[2] < 165, "Mipmap LOD0 vs LOD3");

    /* 2. Hardware Cubemap (samplerCube: 6 distinct faces reflected on shiny sphere) */
    static const uint8_t fcol[6][4] = { {245,45,45,255},{40,235,235,255},{45,235,65,255},{235,45,235,255},{55,95,250,255},{250,220,40,255} };
    uint8_t *fbuf[6]; const void *fptrs[6];
    for (int f = 0; f < 6; f++) {
        fbuf[f] = (uint8_t *)malloc(32*32*4); fptrs[f] = fbuf[f];
        for (int y = 0; y < 32; y++) for (int x = 0; x < 32; x++) {
            uint8_t *px = fbuf[f] + (y*32 + x)*4; int b = (x < 2 || x > 29 || y < 2 || y > 29);
            px[0] = b ? 255 : fcol[f][0]; px[1] = b ? 255 : fcol[f][1]; px[2] = b ? 255 : fcol[f][2]; px[3] = 255;
        }
    }
    fermi_adv_tex_t t_cube; CHK(fermi_tex_upload_cube(g, &st, 32, fptrs, &t_cube) == 0, "up Cube");
    for (int f = 0; f < 6; f++) free(fbuf[f]);
    const char *fp_cube =
        "#version 330 core\nin vec2 v_uv; layout(binding=0) uniform samplerCube u_env; out vec4 c; void main(){\n"
        "  vec2 q = v_uv * 2.0 - vec2(1.0, 1.0); float r2 = dot(q, q);\n"
        "  if (r2 < 0.52) { vec3 n = normalize(vec3(q.x, q.y, sqrt(max(0.52 - r2, 0.001))));\n"
        "    c = textureCube(u_env, reflect(vec3(0.0, 0.0, -1.0), n)); }\n"
        "  else { c = textureCube(u_env, vec3(q.x, q.y, -0.75)) * 0.65; } }";
    _compile(g, VP_Q, fp_cube, &vo, &vg, &fo, &fg);
    d.base.vp_off = vo; d.base.vp_gpr = vg; d.base.fp_off = fo; d.base.fp_gpr = fg; d.tex_units[0] = t_cube.tic_slot;
    CHK(fermi_adv_render(g, &st, &p, &d, 1, NULL) == 0, "render Cube");
    _read_bl(g, FERMI_VA_TILED_RT, lin_va, 256, 256, fb); _blit_quad(out512, fb, 1, 0);
    uint8_t *cr = fb + (128*256+205)*4, *cl = fb + (128*256+51)*4, *ct = fb + (51*256+128)*4, *cc = fb + (128*256+128)*4;
    printf("[2/5] Cubemap: +X=(%u,%u,%u) -X=(%u,%u,%u) +Y=(%u,%u,%u) +Z=(%u,%u,%u)\n",
           cr[0],cr[1],cr[2], cl[0],cl[1],cl[2], ct[0],ct[1],ct[2], cc[0],cc[1],cc[2]);
    CHK(cr[0] > 200 && cl[1] > 180 && cl[2] > 180 && ct[1] > 180 && cc[2] > 200, "Cubemap +X/-X/+Y/+Z faces");

    /* 3. Hardware MRT (4x Simultaneous Render Targets: Deferred G-Buffer RT0..RT3) */
    const char *fp_mrt =
        "#version 330 core\nin vec2 v_uv; layout(location=0) out vec4 g0; layout(location=1) out vec4 g1;"
        "layout(location=2) out vec4 g2; layout(location=3) out vec4 g3; void main(){\n"
        "  g0 = vec4(0.95, 0.2, 0.1, 1.0); g1 = vec4(0.1, 0.9, 0.2, 1.0); g2 = vec4(0.1, 0.2, 0.95, 1.0); g3 = vec4(0.9, 0.8, 0.1, 1.0); }";
    _compile(g, VP_Q, fp_mrt, &vo, &vg, &fo, &fg);
    p.n_rt = 4; d.base.vp_off = vo; d.base.vp_gpr = vg; d.base.fp_off = fo; d.base.fp_gpr = fg;
    CHK(fermi_adv_render(g, &st, &p, &d, 1, NULL) == 0, "render MRT 4x");
    uint8_t mpx[4][4];
    for (int rt = 0; rt < 4; rt++) {
        _read_bl(g, FERMI_VA_TILED_RT + (uint64_t)rt * 0x00400000ULL, lin_va, 256, 256, fb);
        memcpy(mpx[rt], fb + (128*256+128)*4, 4);
    }
    printf("[3/5] MRT 4x: RT0=(%u,%u,%u) RT1=(%u,%u,%u) RT2=(%u,%u,%u) RT3=(%u,%u,%u)\n",
           mpx[0][0],mpx[0][1],mpx[0][2], mpx[1][0],mpx[1][1],mpx[1][2], mpx[2][0],mpx[2][1],mpx[2][2], mpx[3][0],mpx[3][1],mpx[3][2]);
    CHK(mpx[0][0] > 230 && mpx[1][1] > 215 && mpx[2][2] > 230 && mpx[3][0] > 215 && mpx[3][1] > 190, "MRT 4x RT0..RT3");

    /* 4. Hardware Stencil (Z24S8 @ 0x50800000, kind=0x11) */
    const char *fp_col = "uniform vec4 u_c; void main(){ gl_FragColor = u_c; }";
    _compile(g, VP_Q, fp_col, &vo, &vg, &fo, &fg);
    fermi_mesh_t box; _mk_quad(g, -0.55f,-0.55f, 0.55f,0.55f, 0.5f, &box);
    float c_navy[4] = {0.08f,0.12f,0.28f,1}, c_mask[4] = {0.2f,0.2f,0.3f,1}, c_gold[4] = {1.0f,0.82f,0.15f,1};
    memset(&p, 0, sizeof(p)); p.w = 256; p.h = 256; p.n_rt = 1; p.use_z24s8 = 1;
    memcpy(p.clear_rgba, c_navy, 16); p.clear_mask = 0x3F; p.clear_stencil = 0;
    p.stencil_en = 1; p.stencil_func = 0x207U; p.stencil_ref = 1; p.stencil_mask = 0xFF; p.stencil_wmask = 0xFF;
    p.stencil_fail = p.stencil_zfail = p.stencil_zpass = 0x1E01U;
    memset(&d, 0, sizeof(d)); d.base.mesh = box; d.base.vp_off = vo; d.base.vp_gpr = vg; d.base.fp_off = fo; d.base.fp_gpr = fg;
    d.base.fp_cb0 = (const uint32_t *)c_mask; d.base.fp_cb0_words = 4; d.base.v_stride = 64;
    CHK(fermi_adv_render(g, &st, &p, &d, 1, NULL) == 0, "stencil write");
    p.clear_mask = 0; p.stencil_func = 0x202U; p.stencil_wmask = 0; p.stencil_fail = p.stencil_zfail = p.stencil_zpass = 0x1E00U;
    d.base.mesh = fsq; d.base.fp_cb0 = (const uint32_t *)c_gold;
    CHK(fermi_adv_render(g, &st, &p, &d, 1, NULL) == 0, "stencil test");
    _read_bl(g, FERMI_VA_TILED_RT, lin_va, 256, 256, fb); _blit_quad(out512, fb, 1, 1);
    uint8_t *sin_p = fb + (128*256+128)*4, *sout_p = fb + (16*256+16)*4;
    CHK(sin_p[0] > 240 && sin_p[1] > 190 && sout_p[0] < 35 && sout_p[2] > 55, "Z24S8 Stencil mask");
    printf("[PASS] 4/5 HW Z24S8 Stencil: inside=(%u,%u,%u) outside=(%u,%u,%u)\n", sin_p[0],sin_p[1],sin_p[2], sout_p[0],sout_p[1],sout_p[2]);

    /* 5. Hardware Shadow Map (R32F -> TEX.2D.DC sampler2DShadow) + Hardware MSAA 4x + Resolve */
    uint64_t sh_va = fermi_bl_alloc(256*256*4*2), ms_va = fermi_bl_alloc(512*512*4*2);
    const char *fp_sh = "void main(){ gl_FragColor = vec4(gl_FragCoord.z, 0.0, 0.0, 1.0); }";
    uint32_t svo, svg, sfo, sfg, cvo, cvg, cfo, cfg;
    _compile(g, VP_Q, fp_sh, &svo, &svg, &sfo, &sfg);
    _compile(g, VP_Q, fp_col, &cvo, &cvg, &cfo, &cfg);
    fermi_mesh_t occ; _mk_quad(g, -0.35f,-0.35f, 0.35f,0.35f, 0.25f, &occ);
    memset(&p, 0, sizeof(p)); p.w = 256; p.h = 256; p.n_rt = 1; p.rt_va[0] = sh_va; p.rt_fmt[0] = FERMI_RT_FMT_R32F;
    p.clear_rgba[0] = 1.0f; p.clear_mask = 0x3D;
    memset(&d, 0, sizeof(d)); d.base.mesh = occ; d.base.vp_off = svo; d.base.vp_gpr = svg; d.base.fp_off = sfo; d.base.fp_gpr = sfg; d.base.v_stride = 64;
    CHK(fermi_adv_render(g, &st, &p, &d, 1, NULL) == 0, "render shadow map");
    uint32_t sh_slot = 0;
    CHK(fermi_tex_create_rt_view(g, &st, sh_va, 256, 256, 0, 1, 1, 1, &sh_slot) == 0, "shadow TIC");
    const char *fp_lit =
        "#version 330 core\nin vec2 v_uv; layout(binding=0) uniform sampler2DShadow u_sh; out vec4 c; void main(){\n"
        "  vec2 suv = vec2(v_uv.x, 1.0 - v_uv.y); float lit = shadow2D(u_sh, vec3(suv.x, suv.y, 0.72)).x;\n"
        "  float b = 0.22 + 0.78 * lit; c = vec4(0.85 * b, 0.90 * b, 0.98 * b, 1.0); }";
    _compile(g, VP_Q, fp_lit, &vo, &vg, &fo, &fg);
    float tv[3*16] = { -0.88f,-0.75f,0.2f,1, 0,0,1,0, 1,1,1,1, 0,0,0,0,  0.12f,-0.55f,0.2f,1, 0,0,1,0, 1,1,1,1, 1,0,0,0,
                       -0.38f, 0.85f,0.2f,1, 0,0,1,0, 1,1,1,1, 0.5f,1,0,0 };
    uint32_t ti[3] = { 0,1,2 };
    fermi_mesh_t tri = { .v_va = fermi_alloc(g, sizeof(tv), 256, 0), .v_bytes = sizeof(tv),
                         .i_va = fermi_alloc(g, sizeof(ti), 256, 0), .i_bytes = sizeof(ti), .i_count = 3 };
    fermi_write(g, tri.v_va, tv, sizeof(tv)); fermi_write(g, tri.i_va, ti, sizeof(ti));
    float c_red[4] = { 0.95f, 0.25f, 0.12f, 1.0f };
    memset(&p, 0, sizeof(p)); p.w = 256; p.h = 256; p.n_rt = 1; p.rt_va[0] = ms_va; p.msaa4 = 1; p.clear_mask = 0x3D;
    fermi_adv_draw_t d2[2]; memset(d2, 0, sizeof(d2));
    d2[0].base.mesh = fsq; d2[0].base.vp_off = vo; d2[0].base.vp_gpr = vg; d2[0].base.fp_off = fo; d2[0].base.fp_gpr = fg;
    d2[0].base.v_stride = 64; d2[0].has_tex_units = 1; for (int i = 0; i < 8; i++) d2[0].tex_units[i] = 0xFFFFFFFFU;
    d2[0].tex_units[0] = sh_slot;
    d2[1].base.mesh = tri; d2[1].base.vp_off = cvo; d2[1].base.vp_gpr = cvg; d2[1].base.fp_off = cfo; d2[1].base.fp_gpr = cfg;
    d2[1].base.fp_cb0 = (const uint32_t *)c_red; d2[1].base.fp_cb0_words = 4; d2[1].base.v_stride = 64;
    CHK(fermi_adv_render(g, &st, &p, d2, 2, NULL) == 0 && fermi_adv_resolve_msaa4(g, &st, ms_va, FERMI_VA_TILED_RT, 256, 256) == 0, "MSAA4+Shadow");
    _read_bl(g, FERMI_VA_TILED_RT, lin_va, 256, 256, fb); _blit_quad(out512, fb, 0, 0);
    int aa_px = 0;
    for (int y = 40; y < 220; y++) for (int x = 15; x < 165; x++) {
        uint8_t *q = fb + (y*256 + x)*4;
        if (q[0] > 70 && q[0] < 215 && abs((int)q[0] - (int)q[2]) > 30) aa_px++;
    }
    uint8_t *sh_dark = fb + (128*256+155)*4, *sh_lit = fb + (20*256+20)*4;
    printf("[5/5] Shadow+MSAA4: lit=(%u,%u,%u) shadow=(%u,%u,%u) aa_edge_px=%d\n",
           sh_lit[0],sh_lit[1],sh_lit[2], sh_dark[0],sh_dark[1],sh_dark[2], aa_px);
    CHK(aa_px > 25 && sh_lit[2] > 210 && sh_dark[0] < 70 && sh_dark[1] < 70 && sh_dark[2] < 75, "MSAA4 AA edge + Shadow darkness");

    FILE *f = fopen(raw_out, "wb"); CHK(f != NULL, "open raw_out");
    fwrite(out512, 1, 512*512*4, f); fclose(f);
    free(fb); free(out512); fermi_boost(g, 0U); fermi_close(g);
    return 0;
}
