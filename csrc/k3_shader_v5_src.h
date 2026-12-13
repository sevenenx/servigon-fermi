/* k3_shader_v5_src.h - 10 GLSL 4.50 & SPIR-V 1.3 Conformance Shaders for Gate K3 */
#ifndef K3_SHADER_V5_SRC_H
#define K3_SHADER_V5_SRC_H

#include <stdint.h>

/* 1. Cook-Torrance PBR BRDF: struct + user fn + pow/exp/log/clamp/mix/normalize */
static const char *K3_SH1_PBR_COMP =
    "#version 450\n"
    "layout(local_size_x = 64) in;\n"
    "struct Mat { float rough; float metal; vec3 albedo; };\n"
    "layout(std430, binding = 0) buffer Out { float res[]; };\n"
    "float fresnel(float ct, float f0) {\n"
    "    float m = clamp(1.0 - ct, 0.0, 1.0);\n"
    "    return f0 + (1.0 - f0) * pow(m, 5.0);\n"
    "}\n"
    "void main() {\n"
    "    float i = gl_GlobalInvocationID.x;\n"
    "    Mat mt = Mat(0.25, 0.5, vec3(0.8, 0.4, 0.2));\n"
    "    float f = fresnel(0.5, mix(0.04, mt.albedo.x, mt.metal));\n"
    "    float k = exp(log(mt.rough + 1.0));\n"
    "    res[i] = f * k;\n"
    "}\n";

/* 2. Skeletal Skinning VP: dynamic UBO mat4 bones[4] + weights[4] */
static const char *K3_SH2_SKIN_VP =
    "#version 450\n"
    "layout(location = 0) in vec4 a_pos;\n"
    "layout(location = 1) in vec4 a_col;\n"
    "layout(binding = 1) uniform Bones { mat4 bones[4]; vec4 weights[4]; };\n"
    "out vec4 v_col;\n"
    "void main() {\n"
    "    float b = a_col.x;\n"
    "    vec4 p = bones[b] * a_pos;\n"
    "    v_col = vec4(p.x, p.y, weights[b].x, 1.0);\n"
    "    gl_Position = vec4(a_pos.x, a_pos.y, 0.0, 1.0);\n"
    "}\n";

/* 3. GL_COMPUTE_SHADER Particle Physics via SSBO + barrier() */
static const char *K3_SH3_PARTICLES =
    "#version 450\n"
    "layout(local_size_x = 64) in;\n"
    "shared float smem[64];\n"
    "layout(std430, binding = 0) buffer Pos { vec4 pos[]; };\n"
    "layout(std430, binding = 1) buffer Vel { vec4 vel[]; };\n"
    "uniform float dt;\n"
    "void main() {\n"
    "    float i = gl_GlobalInvocationID.x;\n"
    "    vec4 p = pos[i]; vec4 v = vel[i];\n"
    "    barrier();\n"
    "    pos[i] = vec4(p.x + v.x * dt, p.y + v.y * dt - 4.9 * dt * dt, p.z + v.z * dt, 1.0);\n"
    "}\n";

/* 4. Geometry-Shader GPU Expansion (1 seed -> 4 quad vertices in output SSBO) */
static const char *K3_SH4_GS_GRASS =
    "#version 450\n"
    "layout(local_size_x = 64, max_vertices = 4) in;\n"
    "layout(std430, binding = 0) buffer Seeds { vec4 seeds[]; };\n"
    "layout(std430, binding = 1) buffer OutV  { vec4 outv[]; };\n"
    "void main() {\n"
    "    float i = gl_GlobalInvocationID.x;\n"
    "    vec4 s = seeds[i]; float b = i * 4.0;\n"
    "    outv[b]       = vec4(s.x - 0.1, s.y,       s.z, 1.0);\n"
    "    outv[b + 1.0] = vec4(s.x + 0.1, s.y,       s.z, 1.0);\n"
    "    outv[b + 2.0] = vec4(s.x + 0.1, s.y + s.w, s.z, 1.0);\n"
    "    outv[b + 3.0] = vec4(s.x - 0.1, s.y + s.w, s.z, 1.0);\n"
    "}\n";

/* 5. Cubic Bezier Tessellation Kernel (TCS/TES evaluation) */
static const char *K3_SH5_TES_BEZIER =
    "#version 450\n"
    "layout(local_size_x = 64, vertices = 4) in;\n"
    "layout(std430, binding = 0) buffer Ctrl { vec4 cp[]; };\n"
    "layout(std430, binding = 1) buffer OutP { vec4 pts[]; };\n"
    "void main() {\n"
    "    float i = gl_GlobalInvocationID.x;\n"
    "    float t = i / 63.0; float u = 1.0 - t;\n"
    "    float b0 = u * u * u; float b1 = 3.0 * u * u * t;\n"
    "    float b2 = 3.0 * u * t * t; float b3 = t * t * t;\n"
    "    vec4 q = cp[0.0] * b0;\n"
    "    q += cp[1.0] * b1; q += cp[2.0] * b2; q += cp[3.0] * b3;\n"
    "    pts[i] = q;\n"
    "}\n";

/* 6. User Functions with inout + out parameters */
static const char *K3_SH6_FN_INOUT =
    "#version 450\n"
    "layout(local_size_x = 64) in;\n"
    "layout(std430, binding = 0) buffer Out { float res[]; };\n"
    "void accSq(inout float acc, float x, out float sq) {\n"
    "    sq = x * x; acc = acc + sq;\n"
    "}\n"
    "void main() {\n"
    "    float i = gl_GlobalInvocationID.x;\n"
    "    float a = 10.0; float s = 0.0;\n"
    "    accSq(a, i + 1.0, s);\n"
    "    res[i] = a + s;\n"
    "}\n";

/* 7. switch/case + do-while + mod/ceil/sign/refract */
static const char *K3_SH7_SWITCH_DO =
    "#version 450\n"
    "layout(local_size_x = 64) in;\n"
    "layout(std430, binding = 0) buffer Out { float res[]; };\n"
    "void main() {\n"
    "    float i = gl_GlobalInvocationID.x;\n"
    "    float m = mod(i, 3.0); float bonus = 0.0;\n"
    "    switch (m) {\n"
    "        case 0.0: bonus = 10.0; break;\n"
    "        case 1.0: bonus = 20.0; break;\n"
    "        default:  bonus = 30.0; break;\n"
    "    }\n"
    "    float k = 0.0; float sum = 0.0;\n"
    "    do { sum += 1.0; k += 1.0; } while (k < 4.0);\n"
    "    vec3 rf = refract(vec3(0.0, -1.0, 0.0), vec3(0.0, 1.0, 0.0), 0.75);\n"
    "    res[i] = bonus + sum + ceil(1.2) + sign(-5.0) + rf.y;\n"
    "}\n";

/* 8. mat2 transpose() + inverse() + tan/atan/distance/inversesqrt */
static const char *K3_SH8_MAT_INV =
    "#version 450\n"
    "layout(local_size_x = 64) in;\n"
    "layout(std430, binding = 0) buffer Out { vec4 res[]; };\n"
    "void main() {\n"
    "    float i = gl_GlobalInvocationID.x;\n"
    "    mat2 m = mat2(2.0, 1.0, 1.0, 1.0);\n"
    "    vec2 sol = inverse(m) * vec2(5.0, 3.0);\n"
    "    float d = distance(vec2(0.0, 0.0), vec2(3.0, 4.0));\n"
    "    float a = atan(tan(0.5)) + inversesqrt(4.0);\n"
    "    res[i] = vec4(sol.x, sol.y, d, a);\n"
    "}\n";

/* 9. SPIR-V 1.3 OpPhi SSA Loop + OpSpecConstant + OpControlBarrier (GLCompute) */
#define SPW(op, cnt) (((uint32_t)(cnt) << 16) | (uint32_t)(op))
static const uint32_t K3_SPV9_PHI[] = {
    0x07230203U, 0x00010300U, 0U, 64U, 0U,
    SPW(15, 4), 5, 1, 0x6E69616DU,          /* OpEntryPoint GLCompute %1 "main" */
    SPW(16, 6), 1, 17, 64, 1, 1,            /* LocalSize 64 1 1 */
    SPW(71, 4), 10, 33, 0,                  /* Decorate %10 Binding 0 (out SSBO) */
    SPW(59, 4), 2, 10, 2,                   /* OpVariable %10 Uniform (SSBO 0) */
    SPW(43, 4), 3, 20, 0,                   /* const int 0 */
    SPW(43, 4), 3, 21, 1,                   /* const int 1 */
    SPW(50, 4), 3, 22, 5,                   /* OpSpecConstant int 5 (iterations!) */
    SPW(43, 4), 4, 23, 0x40400000U,         /* const float 3.0f */
    SPW(43, 4), 4, 24, 0x00000000U,         /* const float 0.0f */
    SPW(54, 5), 5, 1, 0, 6,                 /* OpFunction %1 (main) */
    SPW(248, 2), 30,                        /* OpLabel %30 (entry) */
    SPW(224, 4), 2, 2, 0,                   /* OpControlBarrier */
    SPW(249, 2), 31,                        /* OpBranch %31 (loop header) */
    SPW(248, 2), 31,                        /* OpLabel %31 (loop header) */
    SPW(245, 7), 3, 40, 20, 30, 42, 32,     /* %40 = OpPhi i: 0 from %30, %42 from %32 */
    SPW(245, 7), 4, 41, 24, 30, 43, 32,     /* %41 = OpPhi acc: 0.0 from %30, %43 from %32 */
    SPW(176, 5), 7, 44, 40, 22,             /* %44 = SLessThan %40 %22 (i < 5) */
    SPW(246, 4), 33, 32, 0,                 /* OpLoopMerge %33 %32 None */
    SPW(250, 4), 44, 32, 33,                /* OpBranchConditional %44 %32 %33 */
    SPW(248, 2), 32,                        /* OpLabel %32 (body) */
    SPW(128, 5), 3, 42, 40, 21,             /* %42 = IAdd %40 1 */
    SPW(129, 5), 4, 43, 41, 23,             /* %43 = FAdd %41 3.0f */
    SPW(249, 2), 31,                        /* OpBranch %31 */
    SPW(248, 2), 33,                        /* OpLabel %33 (exit) */
    SPW(65, 5), 2, 45, 10, 20,              /* OpAccessChain %45 %10 0 */
    SPW(62, 3), 45, 41,                     /* OpStore %45 %41 (= 15.0f!) */
    SPW(253, 1), SPW(56, 1)                 /* OpReturn; OpFunctionEnd */
};

/* 10. SPIR-V 1.3 OpFunctionCall + OpBitcast + Helper OpFunction (GLCompute) */
static const uint32_t K3_SPV10_CALL[] = {
    0x07230203U, 0x00010300U, 0U, 64U, 0U,
    SPW(15, 4), 5, 1, 0x6E69616DU,          /* OpEntryPoint GLCompute %1 "main" */
    SPW(16, 6), 1, 17, 64, 1, 1,
    SPW(71, 4), 10, 33, 0,                  /* SSBO 0 (in) */
    SPW(71, 4), 11, 33, 1,                  /* SSBO 1 (out) */
    SPW(59, 4), 2, 10, 2, SPW(59, 4), 2, 11, 2,
    SPW(43, 4), 3, 20, 0,
    SPW(43, 4), 4, 21, 0x40000000U,         /* 2.0f */
    SPW(43, 4), 4, 22, 0x40E00000U,         /* 7.0f */
    /* Helper function %2(x) -> x * 2.0f + 7.0f */
    SPW(54, 5), 4, 2, 0, 8,
    SPW(55, 3), 4, 30,                      /* param %30 */
    SPW(248, 2), 31,
    SPW(133, 5), 4, 32, 30, 21,             /* %32 = x * 2.0f */
    SPW(129, 5), 4, 33, 32, 22,             /* %33 = %32 + 7.0f */
    SPW(254, 2), 33,                        /* OpReturnValue %33 */
    SPW(56, 1),
    /* Entry %1 */
    SPW(54, 5), 5, 1, 0, 6,
    SPW(248, 2), 40,
    SPW(65, 5), 2, 41, 10, 20,
    SPW(61, 4), 4, 42, 41,                  /* load in[gid] */
    SPW(124, 4), 4, 43, 42,                 /* OpBitcast */
    SPW(57, 5), 4, 44, 2, 43,               /* OpFunctionCall %2(%43) */
    SPW(65, 5), 2, 45, 11, 20,
    SPW(62, 3), 45, 44,                     /* store out[gid] */
    SPW(253, 1), SPW(56, 1)
};
#undef SPW

#endif
