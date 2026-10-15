/*
 * smp_flip_ctx.h - R0546 (ADR-0084 D1.2, D3.2, RATIFIED by Francesco 2026-10-15, "R0546 A-Q1 sì a tutti i gruppi; A-Q4 b; A-Q5 b; A-Q6 b";
 * specs/flip_core.md 4.1): the flip worker's descriptor and the shared block. Compiled only into images built with AMINDS_FLIP_CORE.
 *
 * g_flip_ctx is ONE 8-byte word, the address of g_flip_shared, filled by core 0 in kernel_main IMMEDIATELY before smp_rpi4_release_all() by an
 * address-of expression only (ADR-0081 D2.4's rule, D1.2): `g_flip_ctx.shared = (uint64_t)(uintptr_t)&g_flip_shared;`. smp_flip_worker.S
 * reloads it on every pass of its wait and never dereferences zero. g_flip_shared is the block of smp_flip_cells.h (pub, back, ctl, stat), each
 * cell on its own 128-byte lines; core 0 writes ctl and back's initial value before the release-store of ctl.start (fc_start, main.c), core 2
 * reaches it only through its argument pointer (rule F10).
 */
#ifndef AMINDS_HAL_RPI4_SMP_FLIP_CTX_H
#define AMINDS_HAL_RPI4_SMP_FLIP_CTX_H

#include <stdint.h>
#include "smp_flip_cells.h"

typedef struct smp_flip_ctx {
    uint64_t shared;   /* FCTX_SHARED: &g_flip_shared */
} smp_flip_ctx_t;

extern smp_flip_ctx_t g_flip_ctx;      /* 128-aligned (smp_flip_ctx.c): its own line, written by core 0 once, before the release */
extern fc_shared_t g_flip_shared;      /* 128-aligned: the cells */

/* the configuration core 0 writes into ctl before start - THE PART A VALUES (ADR-0084 D9.1, D11; SPEC 9.2, 9.5), fixed until annotation A-1
 * sets phi, H_guard, L_late and n_1 from sitting (a); m, the health period, fstall's threshold, the teardown wait and the window are fixed by
 * the ADR (D4.5, D11, D7.1) and never set by the session */
#define AM_FC_PHASE_US      0          /* phi, microseconds (signed): 0, the placeholder of the measurement image M (D9.1) */
#define AM_FC_MARGIN_US     1000u      /* m: the hold is t_reply + 2P + m (D4.5) */
#define AM_FC_HEALTH_MS     1000u      /* the health period (D3.6, D11) */
#define AM_FC_N1            100u       /* n_1: re-anchors at n_1, 4 n_1, 12 n_1, every 12 n_1 fields (D5.3; the O2 value) */
#define AM_FC_H_GUARD_US    12000u     /* H_guard: the largest value S2 allows (D9.1) */
#define AM_FC_L_LATE_US     10000u     /* L_late = P / 2 (D9.1, D11) */
#define AM_FC_WIN_MS        5000u      /* the instrument's window (D7.1) */
#define AM_FC_STALL_FIELDS  50u        /* fstall: publications unconsumed over 50 fields (D11, D15.1) */
#define AM_FC_STOP_MS       100u       /* the teardown's bounded wait for stat.ack (D11, D15.2) */

#endif /* AMINDS_HAL_RPI4_SMP_FLIP_CTX_H */
