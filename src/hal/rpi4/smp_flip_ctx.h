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

/* the configuration core 0 writes into ctl before start.
 *
 * ADR-0084 ANNOTATION A-1 (2026-10-15, from sitting (a); "set by the session by the rules of D11, Q7 (a)"; run sheet (b) puts them before
 * Francesco, who may veto them before booting): outcome O2 (whole frames, X = steps 8-9), no stop; the numbers below are D11's rules applied to
 * capture logs/r0546_a1_cal.log (sha256 f0b195c4...) and the photographs read into docs/gate4_sitting_a_evidence/photos.csv:
 *   phi      O2: phi_1 of the first step of X minus J = -3,000 - 1,907 = -4,907 us (J = (fskew max - fskew min) + frt max = 0 + 1,907 us)
 *   H_guard  the smallest whole millisecond not below 2 x hrt max = 2 x 17 us: 1 ms (12 ms would be S2's limit)
 *   L_late   O2: P / 2 = 10,000 us
 *   n_1      O2: 100 (cost 1 / (12 x 100), one field in 1,200)
 *   mode     O2, printed in the status block (`mode=O2`); F3's fanc bound in O2: printed, not bounded
 *   N_max    5 (am_fb_rpi4.h: step 0 echoed y = 2,560 as 2,048; offsets up to 2,048 honoured)
 * m, the health period, fstall's threshold, the teardown wait and the window are fixed by the ADR (D4.5, D11, D7.1) and never set by the session.
 * A number changed after a capture of sitting (b) exists is a finding, not an edit.
 *
 * ADR-0084 ANNOTATION A-2 (2026-10-31, Gate 3 part C; "set by the session by the rules of D11, Q7 (a)"; run sheet (b2) puts them before Francesco,
 * who may veto them before booting): the calibration REPEATED on the new firmware (2026-10-17, start4.elf sha256 560ead37..., capture
 * logs/r0546_f2_cal.log sha256 8ec4546e..., docs/gate4_restart_evidence/photos.csv): O2 again (X = steps 8-9), no stop; A-1's numbers were
 * suspended for the new firmware (docs/gate4_sd_restart.md section 4). Only phi moves:
 *   phi      O2: -3,000 - J = -3,000 - 3,112 = -6,112 us (J = 0 + frt max 3,112 us; s_max 3,112 us, L_max = ceil(6,224 / 1,000) = 7, reading only)
 *   H_guard  2 x hrt max = 2 x 14 us: 1 ms (unchanged);  L_late, n_1, mode, N_max unchanged */
#define AM_FC_PHASE_US      (-6112)    /* phi, microseconds (signed): A-2 (O2, the new firmware); A-1's was -4,907 */
#define AM_FC_MARGIN_US     1000u      /* m: the hold is t_reply + 2P + m (D4.5; fixed, not A-1's) */
#define AM_FC_HEALTH_MS     1000u      /* the health period (D3.6, D11; fixed) */
#define AM_FC_N1            100u       /* n_1: re-anchors at n_1, 4 n_1, 12 n_1, every 12 n_1 fields (D5.3; A-1, O2) */
#define AM_FC_H_GUARD_US    1000u      /* H_guard: A-1 (2 x hrt max = 34 us, rounded up to the whole millisecond) */
#define AM_FC_L_LATE_US     10000u     /* L_late = P / 2 (A-1, O2) */
#define AM_FC_MODE_TOKEN    "O2"       /* the outcome of sitting (a), printed as the status block's mode= (D7.1; A-1) */
#define AM_FC_WIN_MS        5000u      /* the instrument's window (D7.1) */
#define AM_FC_STALL_FIELDS  50u        /* fstall: publications unconsumed over 50 fields (D11, D15.1) */
#define AM_FC_STOP_MS       100u       /* the teardown's bounded wait for stat.ack (D11, D15.2) */
/* THE CALIBRATION IMAGE KEEPS D9.1'S FIXED VALUES: it is sitting (a)'s instrument, not a product of A-1 (with A-1 applied, B1, the tree built the
 * image sat on 2026-10-15, r0546-bench-c, kernel8.img sha256 87f1d3c4..., byte for byte; Gate 3 part B's B2 then compiled the driver's cut and mix
 * fields into it too, unreachable there - the image sat is rebuilt from 66d4240f) */
#define AM_FC_CAL_H_GUARD_US 12000u    /* H_guard before annotation A-1: the largest value S2 allows (D9.1) */

/* R0546 GATE 4 FINDING B1-HANG, OPTION A (Francesco, 2026-10-16: "1", the first option of docs/gate4_finding_b1_hang.md section 8) - THE DIAGNOSTIC
 * KERNELS, never a product: defined only by -DAMINDS_FLIP_DIAG=D1|D2 (and D4|D5, each D2 with the cut: docs/gate4_diag2_kernels.md) (CMakeLists.txt,
 * refusals (21)), which no shipped or other recipe sets. Each
 * overrides ONE of annotation A-1's numbers above, outside ADR-0084's numbers by design, to tell the candidates of the stop at t = 75 s apart; nothing
 * is judged on these kernels (docs/gate4_diag_kernels.md). The worker is unchanged: core 0 hands both numbers to core 2 through ctl (fc_start). */
#ifdef AM_CORES_FLIP_DIAG_HG12
#undef AM_FC_H_GUARD_US
#define AM_FC_H_GUARD_US    AM_FC_CAL_H_GUARD_US   /* D1, D2: H_guard = 12,000 us, M's value (the image that ran to t = 260 s) */
#endif
#ifdef AM_CORES_FLIP_DIAG_PHI0
#undef AM_FC_PHASE_US
#define AM_FC_PHASE_US      0                      /* D2: phi = 0, M's value */
#endif

#endif /* AMINDS_HAL_RPI4_SMP_FLIP_CTX_H */
