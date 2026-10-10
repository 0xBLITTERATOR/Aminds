/*
 * smp_lprof.h -- R0537 (ADR-0076). The line profile's HAL side: the stamp functions the model's E-LPROF sites call, the field
 * merge, the calibration and the console output. Only with AMINDS_LINE_PROFILE (which needs AMINDS_SMP_BARRIER).
 * Includes <stdint.h>, aminds/am_line_profile.h (the model's stamp declarations: no machine type) and the display sink's header.
 */
#ifndef AMINDS_HAL_RPI4_SMP_LPROF_H
#define AMINDS_HAL_RPI4_SMP_LPROF_H

#include <stdint.h>
#include "aminds/am_line_profile.h"
#include "aminds/am_display_sink.h"

/* the span kinds: Paula's is the model header's (the bus stamps it); the other two are the HAL's own */
#define LP_SPAN_PAULA   0u
#define LP_SPAN_PRES    1u       /* the display sink's callbacks (on_line, on_frame), timed by the wrapper */
#define LP_SPAN_DRAIN   2u       /* guest.c's drain(drain_ctx) */
#define LP_NSPAN        3u
_Static_assert(LP_SPAN_PAULA == AM_LPROF_SPAN_PAULA, "the model header's span kind and the HAL's are one number");

/* the schedule classes of smp_bar.c (BAR_CLS_A, B, K1, K3): A and B are the OFF classes the e-histograms pool */
#define LP_NCLS         4u
#define LP_OFF_CLASSES  2u

/* e = Y(N-1) - B(N), 128-cycle bins over [-8192, +16384): 192 bins, an underflow and an overflow bin with count and sum */
#define LP_E_LO         8192     /* the lower edge is -LP_E_LO */
#define LP_E_SH         7
#define LP_E_NB         192u
#define LP_M_SH         11       /* the marginals of B and D: 2048-cycle bins over [0, 131072): 64 bins and an overflow bin */
#define LP_M_NB         64u
#define LP_NG           4u       /* the nested groupings g1 = D, g2 = D+P, g3 = D+P+R, g4 = D+P+R+H */
#define LP_CAL_N        4096u
_Static_assert(((LP_E_NB << LP_E_SH) - LP_E_LO) == 16384u, "e range: [-8192, +16384)");
_Static_assert((LP_M_NB << LP_M_SH) == 131072u, "marginal range: [0, 131072)");

void smp_lprof_calibrate(int bar_on);                      /* smp_bar.c, at the end of smp_bar_part_a: the [LP] boot lines */
void smp_lprof_field(unsigned cls, unsigned counted);      /* smp_bar.c, at every FIELD boundary: merge or void the field's lines */
void smp_lprof_status_field(void);                         /* smp_bar.c, in smp_bar_status_field: " lp: ..." */
void smp_lprof_after_status(uint64_t secs);                /* guest.c, after the status line's newline: the [LP] lines, then the window's reset */
const am_display_sink_t *smp_lprof_wrap_display(const am_display_sink_t *d);   /* guest.c, before the sink is attached */

#endif
