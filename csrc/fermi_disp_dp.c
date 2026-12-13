/* fermi_disp_dp.c - Ring-3 GF108M Physical DP Link Training (TPS1/TPS2) & ActiveSym */
#include "fermi_disp_dp.h"

#include <unistd.h>

static const uint8_t k_dp_lanes[4] = { 2U, 1U, 0U, 3U }; /* GT215/GF108 lane map */

/* ThinkPad T530 VBIOS dpcfg table (0x5f51/0x6028/0x60ff): [vs, pe] -> {dc, pe_drv, tx_pu} */
static const struct { uint8_t vs, pe, dc, pe_drv, pu; } k_dpcfg[10] = {
    {0, 0, 0x16, 0x00, 0x00}, {0, 1, 0x1a, 0x0a, 0x00}, {0, 2, 0x21, 0x16, 0x02}, {0, 3, 0x2c, 0x2e, 0x06},
    {1, 0, 0x21, 0x00, 0x00}, {1, 1, 0x28, 0x0f, 0x02}, {1, 2, 0x30, 0x1f, 0x06},
    {2, 0, 0x2d, 0x00, 0x01}, {2, 1, 0x36, 0x17, 0x06}, {3, 0, 0x43, 0x00, 0x06},
};

static inline uint32_t _rd(fermi_ctx_t *g, uint32_t r) { uint32_t v = 0; fermi_disp_rd32(g, r, &v); return v; }
static inline void _wr(fermi_ctx_t *g, uint32_t r, uint32_t v) { fermi_disp_wr32(g, r, v); }
static inline void _msk(fermi_ctx_t *g, uint32_t r, uint32_t m, uint32_t v) { _wr(g, r, (_rd(g, r) & ~m) | (v & m)); }

static void _set_drive(fermi_ctx_t *g, uint32_t loff, uint8_t ln, uint8_t vs, uint8_t pe) {
    uint8_t dc = 0x16, pd = 0x00, pu = 0x00;
    for (int i = 0; i < 10; i++)
        if (k_dpcfg[i].vs == vs && k_dpcfg[i].pe == pe) { dc = k_dpcfg[i].dc; pd = k_dpcfg[i].pe_drv; pu = k_dpcfg[i].pu; break; }
    uint32_t sh = (uint32_t)k_dp_lanes[ln] * 8U;
    _msk(g, 0x61C118U + loff, 0xFFU << sh, (uint32_t)dc << sh);
    _msk(g, 0x61C120U + loff, 0xFFU << sh, (uint32_t)pd << sh);
    if (ln == 0 || ((_rd(g, 0x61C130U + loff) >> 8) & 0xFFU) < pu)
        _msk(g, 0x61C130U + loff, 0xFF00U, (uint32_t)pu << 8);
}

int fdp_train_link(fermi_ctx_t *gpu, fdp_port_state_t *st, uint32_t pclk_khz) {
    if (!gpu || !st || st->sink_type != FDP_SINK_DP || st->sor_idx < 1U || st->sor_idx > 3U) return -1;
    uint32_t soff = st->sor_idx * 0x800U, loff = soff, ch = st->aux_ch;
    uint8_t max_bw = st->dpcd[1] >= 0x0AU ? 0x0AU : 0x06U;
    uint8_t max_ln = (st->dpcd[2] & 0x1FU) ? (st->dpcd[2] & 0x1FU) : 2U;
    if (max_ln > 4U) max_ln = 4U;
    uint8_t bw = ((uint64_t)pclk_khz * 3U > (uint64_t)max_ln * 162000ULL) ? max_bw : 0x06U;
    uint8_t nr = max_ln, ef = (st->dpcd[2] & 0x80U) ? 1U : 0U;
    uint8_t d0 = 1U, cfg[2] = { bw, (uint8_t)(nr | (ef ? 0x80U : 0U)) }, lset[4] = { 0 };
    fdp_aux_xfer(gpu, ch, 8U, 0x00600U, &d0, 1U, NULL);
    _msk(gpu, 0x00E800U, 0x100U, 0x100U); _msk(gpu, 0x00E820U, 0x100U, 0x100U);
    _msk(gpu, 0x61C10CU + loff, 0x4001U, 0x4001U); _msk(gpu, 0x61C128U + loff, 0x80000000U, 0x80000000U);
    _msk(gpu, 0x614300U + soff, 0x030C0000U, 0x03000000U | (bw > 0x06U ? 0x40000U : 0U));
    _wr(gpu, 0x61C00CU + soff, 0x01000300U); _wr(gpu, 0x61C010U + soff, 0x0020152FU); _wr(gpu, 0x61C014U + soff, 0x00020000U);
    _msk(gpu, 0x61C010U + soff, 0x1E00U, 0x1000U); usleep(100); _msk(gpu, 0x61C010U + soff, 0x1000U, 0);
    _msk(gpu, 0x614300U + soff, 0x00030000U, 0x00010000U); usleep(50);
    uint32_t lmask = 0;
    for (uint8_t i = 0; i < nr; i++) lmask |= 1U << k_dp_lanes[i];
    _msk(gpu, 0x61C130U + loff, 0x004000FFU, 0x00400000U | lmask);
    _msk(gpu, 0x61C034U + soff, 0x80110000U, 0x80000000U); usleep(100);
    _msk(gpu, 0x61C10CU + loff, 0x001F4001U, (((1U << nr) - 1U) << 16) | (ef ? 0x4000U : 0U) | 1U);
    fdp_aux_xfer(gpu, ch, 8U, 0x00100U, cfg, 2U, NULL);
    uint8_t ls[6] = { 0 }, cr_ok = 0, eq_ok = 0;
    for (int phase = 1; phase <= 2; phase++) {
        uint8_t pat = (phase == 1) ? 0x21U : 0x22U;
        _msk(gpu, 0x61C10CU + loff, 0x0F001000U, (uint32_t)phase << 24);
        fdp_aux_xfer(gpu, ch, 8U, 0x00102U, &pat, 1U, NULL);
        for (int tries = 0; tries < 5; tries++) {
            for (uint8_t i = 0; i < nr; i++) {
                uint8_t adj = (tries == 0 && phase == 1) ? 0 : ((ls[4 + (i >> 1)] >> ((i & 1) * 4)) & 0xFU);
                uint8_t vs = adj & 3U, pe = (adj >> 2) & 3U;
                if (vs > 3U - pe) vs = (uint8_t)(3U - pe);
                _set_drive(gpu, loff, i, vs, pe);
                lset[i] = (uint8_t)(vs | (pe << 3) | (vs >= 3U - pe ? 4U : 0U) | (pe >= 3U ? 0x20U : 0U));
            }
            fdp_aux_xfer(gpu, ch, 8U, 0x00103U, lset, nr, NULL);
            usleep(phase == 1 ? 200 : 500);
            if (fdp_aux_xfer(gpu, ch, 9U, 0x00202U, ls, 6U, NULL) != 0) break;
            uint8_t need = (phase == 1) ? 1U : 7U, all = 1U;
            for (uint8_t i = 0; i < nr; i++)
                if ((((ls[i >> 1] >> ((i & 1) * 4)) & 7U) & need) != need) all = 0;
            if (phase == 2 && !(ls[2] & 1U)) all = 0;
            if (all) { if (phase == 1) cr_ok = 1; else eq_ok = 1; break; }
        }
        if (phase == 1 && !cr_ok) break;
    }
    uint8_t p0 = 0x00U;
    _msk(gpu, 0x61C10CU + loff, 0x0F001000U, 0x00001000U);
    fdp_aux_xfer(gpu, ch, 8U, 0x00102U, &p0, 1U, NULL);
    st->trained_lanes = nr; st->trained_bw = bw; st->trained_ok = (cr_ok && eq_ok) ? 1 : 0;
    return st->trained_ok ? 0 : -2;
}

void fdp_program_activesym(fermi_ctx_t *gpu, uint32_t sor_idx, uint8_t lanes, uint8_t bw,
                           int ef, uint32_t pclk_khz, uint32_t hblank, uint32_t vblank) {
    if (!gpu || !lanes || !bw || !pclk_khz || sor_idx < 1U || sor_idx > 3U) return;
    uint32_t soff = sor_idx * 0x800U, link_kbps = (uint32_t)bw * 27000U;
    uint64_t rate = ((uint64_t)pclk_khz * 3ULL) / lanes, ratio = (rate * 100000ULL) / link_kbps;
    uint32_t btu = 64, bvi = 0, bvf = 0, bva = 0, bdiff = 6400000U;
    for (uint32_t tu = 64; tu >= 32; tu--) {
        uint32_t tv = (uint32_t)(ratio * tu), vi = tv / 100000U, calc = vi * 100000U, diff = tv - calc, vf = 0, va = 0;
        if (diff >= 50000U) {
            vf = 100000U / (100000U - diff);
            if (vf <= 15U) { va = 1; calc += 100000U - (100000U / vf); }
            else { va = 0; vf = 1; calc += 100000U; }
        } else if (diff) {
            vf = 100000U / diff;
            if (vf > 15U) vf = 15U;
            calc += 100000U / vf;
        } else if (vi) {
            va = 0; vf = 1; vi--;
        }
        if (calc >= tv && (calc - tv) < bdiff) { bdiff = calc - tv; btu = tu; bvi = vi; bvf = vf; bva = va; }
    }
    uint32_t wm = (uint32_t)((((100000ULL - ratio) * btu * ratio) / 100000ULL) / 100000ULL) + 6U;
    if (wm < 6U) wm = 6U; else if (wm > 63U) wm = 63U;
    _msk(gpu, 0x61C10CU + soff, 0x000001FCU, btu << 2);
    _msk(gpu, 0x61C128U + soff, 0x010F7F3FU, (bva << 24) | (bvf << 16) | (bvi << 8) | wm);
    uint32_t hsym = (uint32_t)((uint64_t)(hblank > 7U ? hblank - 7U : 1U) * link_kbps / pclk_khz);
    uint32_t vsym = (uint32_t)((uint64_t)(vblank > 25U ? vblank - 25U : 1U) * link_kbps / pclk_khz);
    if (hsym > (uint32_t)(3 * ef + 12 / lanes)) hsym -= (uint32_t)(3 * ef + 12 / lanes);
    if (vsym > (uint32_t)(36 / lanes + 4)) vsym -= (uint32_t)(36 / lanes + 4);
    _msk(gpu, 0x61C1E8U + soff, 0xFFFFU, hsym & 0xFFFFU);
    _msk(gpu, 0x61C1ECU + soff, 0xFFFFFFU, vsym & 0xFFFFFFU);
}
