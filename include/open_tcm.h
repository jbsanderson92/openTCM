/*
 * open_tcm.h — Clean-room Saab 9-3 (9440) C99 protocol reference header (openTCM)
 * Mapped out at 3 AM so these cars stay on the road. Every donation helps! 😂
 * Tip jar: https://www.paypal.com/donate/?business=KK8LANY5RT7ZC&no_recurring=0&item_name=to+support+more+3AM+projects&currency_code=USD
 * SPDX-License-Identifier: MIT
 */

#ifndef OPEN_TCM_H
#define OPEN_TCM_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#ifdef __cplusplus
extern "C" {
#endif

#define TCM_PBUS_DIAG_RX_PRI_ID   0x7E1u
#define TCM_PBUS_DIAG_TX_PRI_ID   0x7E9u
#define TCM_PBUS_UUDT_TX_PRI_ID   0x5E9u

#define TCM_PBUS_DIAG_RX_ALT_ID   0x7E2u
#define TCM_PBUS_DIAG_TX_ALT_ID   0x7EAu
#define TCM_PBUS_UUDT_TX_ALT_ID   0x5EAu

#define TCM_PBUS_TRQ_RED_ID       0x128u
#define TCM_PBUS_FAST_STAT_ID     0x150u
#define TCM_PBUS_SENTRONIC_RX_ID  0x2F0u
#define TCM_PBUS_GEAR_DISP_ID     0x320u
#define TCM_PBUS_SLOW_TELEM_ID    0x518u

#define TCM_BOOT_FLASH_BASE       0x000000u
#define TCM_OS_FLASH_BASE         0x010000u
#define TCM_OS_FLASH_SIZE         0x060000u
#define TCM_CAL_FLASH_BASE        0x070000u
#define TCM_CAL_FLASH_SIZE        0x010000u
#define TCM_CAL_GBF_HDR_WIRE_ADDR 0x06FFECu
#define TCM_CAL_MAGIC_BE          0x12345678u
#define TCM_SEC_ALGO_ID           0x032Fu

/* Verified 55560820 AA offsets relative to 0x070000 */
#define TCM_OFF_GEAR_RATIOS       0x15ACu
#define TCM_OFF_FINAL_DRIVE       0x15C0u
#define TCM_OFF_TORQUE_CAPS       0x1ACAu
#define TCM_OFF_TCC_PRIMARY       0x6534u
#define TCM_OFF_SHIFT_NORM_A      0x94C4u
#define TCM_OFF_SHIFT_NORM_B      0x9DC4u
#define TCM_OFF_SHIFT_SPORT_0     0xA004u
#define TCM_OFF_SHIFT_SPORT_1     0xA244u
#define TCM_OFF_SHIFT_SPORT_2     0xA484u
#define TCM_OFF_SHIFT_SPORT_3     0xA6C4u
#define TCM_OFF_SENTRONIC_FLR_A   0xC606u
#define TCM_OFF_SENTRONIC_FLR_B   0xC60Eu
#define TCM_OFF_CSUM_TABLE        0xFFE0u
#define TCM_OFF_CSUM0_WORD        0xFFF4u

#define TCM_CURVE_BYTES           0x0048u
#define TCM_CURVE_MAX_PTS         17u
#define TCM_SENTINEL_MIN_NOUT     5200u
#define TCM_ACTIVE_CAP_NOUT       5150u
#define TCM_MIN_GEAR_SEP_NOUT     62u
#define TCM_MIN_SHIFT_HYST_NOUT   62u
#define TCM_MIN_TCC_HYST_NOUT     42u
#define TCM_HARD_RPM_CEILING      6500u

static inline uint16_t tcm_get_be16(const uint8_t *p) {
    return (uint16_t)(((uint16_t)p[0] << 8) | p[1]);
}

static inline uint32_t tcm_get_be32(const uint8_t *p) {
    return ((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16) |
           ((uint32_t)p[2] << 8)  | (uint32_t)p[3];
}

static inline void tcm_put_be32(uint8_t *p, uint32_t v) {
    p[0] = (uint8_t)(v >> 24);
    p[1] = (uint8_t)(v >> 16);
    p[2] = (uint8_t)(v >> 8);
    p[3] = (uint8_t)(v & 0xFFu);
}

static inline uint32_t tcm_recalc_cal64k_csum0_delta(const uint8_t base_cal[65536],
                                                     uint8_t work_cal[65536]) {
    uint32_t acc = tcm_get_be32(&base_cal[TCM_OFF_CSUM0_WORD]);
    for (size_t off = 0u; off < TCM_OFF_CSUM_TABLE; off += 4u) {
        acc += (tcm_get_be32(&base_cal[off]) - tcm_get_be32(&work_cal[off]));
    }
    acc += (tcm_get_be32(&base_cal[0xFFFCu]) - tcm_get_be32(&work_cal[0xFFFCu]));
    tcm_put_be32(&work_cal[TCM_OFF_CSUM0_WORD], acc);
    return acc;
}

static inline void tcm_build_rmba23_req(uint8_t can_sf[8], uint32_t addr24, uint8_t size_max_252) {
    if (size_max_252 > 252u) size_max_252 = 252u;
    can_sf[0] = 0x06u;
    can_sf[1] = 0x23u;
    can_sf[2] = (uint8_t)((addr24 >> 16) & 0xFFu);
    can_sf[3] = (uint8_t)((addr24 >> 8) & 0xFFu);
    can_sf[4] = (uint8_t)(addr24 & 0xFFu);
    can_sf[5] = 0x00u;
    can_sf[6] = size_max_252;
    can_sf[7] = 0x00u;
}

/* Requires active $27 (0x032F) security unlock; zeroes 486 B of learned AW55 shift adaptations */
static inline void tcm_build_reset_adaptations_ae(uint8_t can_sf[8]) {
    memset(can_sf, 0, 8u);
    can_sf[0] = 0x03u;
    can_sf[1] = 0xAEu;
    can_sf[2] = 0x08u;
    can_sf[3] = 0x33u;
}

#ifdef __cplusplus
}
#endif

#endif /* OPEN_TCM_H */
