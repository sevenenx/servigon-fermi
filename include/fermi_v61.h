/* fermi_v61.h - Fermi 6.1 Compute Batch, Capability Discovery, Telemetry V1 & Builtin Loader */
#ifndef FERMI_V61_H
#define FERMI_V61_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define FERMI_ABI_V61             0x00060100U
#define FERMI_ABI_V62             0x00060200U

/* Flags for sgemm_rect_sm21.bin & sgemm_rect4x4_sm21.bin CB0[0x24] */
#define FERMI_SGEMM_TRANS_B       0x01U  /* NT: B is [N x K] */
#define FERMI_SGEMM_ADD_BIAS      0x02U  /* + bias[col] */
#define FERMI_SGEMM_TRANS_A       0x04U  /* TN: A is [K x M] */
#define FERMI_SGEMM_BETA_ADD_C    0x08U  /* in-VRAM C += A*B */

/* 64-byte descriptor for fermi_launch_batch() */
typedef struct {
    uint32_t    code_off;
    uint32_t    gx, gy, gz;
    uint32_t    bx, by, bz;
    uint32_t    gpr;
    uint32_t    shared;
    uint32_t    cb0_bytes;
    const void *cb0;
    uint64_t    flags;
    uint64_t    reserved;
} fermi_launch_desc_t;

/* Versioned lock-minimal Ring-0 telemetry snapshot (88 bytes) */
typedef struct {
    uint32_t struct_size;
    uint32_t abi_version;
    uint32_t therm_c;
    uint32_t mhz;
    uint32_t power_state;
    uint32_t active_clients;
    uint32_t therm_cap_c;
    uint32_t resets;
    uint32_t thermal_throttles;
    uint32_t boost_refs;
    uint64_t launches;
    uint64_t gpu_busy_ns;
    uint64_t dma_bytes;
    uint64_t vram_used_bytes;
    uint64_t vram_total_bytes;
    uint64_t vblank_count;
} fermi_telem_v1_t;

uint32_t fermi_abi_version(void);
int      fermi_has_cap(const char *csv);
int      fermi_telem_v1(fermi_ctx_t *ctx, fermi_telem_v1_t *out);
int      fermi_set_therm_cap(fermi_ctx_t *ctx, uint32_t max_therm_c);
int      fermi_load_builtin_kernel(fermi_ctx_t *ctx, const char *name, uint32_t *code_off);
int      fermi_launch_async(fermi_ctx_t *ctx, uint32_t code_off,
                            uint32_t gx, uint32_t gy, uint32_t gz,
                            uint32_t bx, uint32_t by, uint32_t bz,
                            uint32_t gpr, uint32_t shared,
                            const void *cb0, size_t cb0_bytes);
int      fermi_launch_batch(fermi_ctx_t *ctx, const fermi_launch_desc_t *ops,
                            uint32_t count, uint64_t *total_gpu_ns_out);

#ifdef __cplusplus
}
#endif
#endif
