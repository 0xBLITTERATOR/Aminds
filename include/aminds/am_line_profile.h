/*
 * am_line_profile.h - Research instrument (Roadmap Sec 6), R0537 (ADR-0076): the per-line profile's two stamp sites.
 *
 * WHY IT EXISTS. R0538's go/no-go needs, per line, what the bus process's line costs beside what Denise's replay and Paula's
 * output process cost (the critical path T_N = B_N + X_N + C + max(0, Y_{N-1} + x_d - (B_N + C)); R-BAR-JOINT). Both processes
 * are called by the bus INSIDE am_machine_step (bus_den_process, bus_pa_through in am_bus.c), so no statement outside the model
 * runs between two lines of a step. These macros are the two places where a stamp can be taken: around Denise's replay of a closed
 * record and around Paula's process of a record. The named, expiring exception is E-LPROF (ADR-0076 D2); its shape is E-PROF's.
 *
 * OFF BY DEFAULT, BYTE-IDENTICAL WHEN OFF. Unless AM_LINE_PROFILE is defined every macro below expands to nothing and no symbol
 * declared here is referenced: am_bus.c compiles to exactly the object it compiled to before this header existed (the proof is
 * ADR-0076 D2.4 and tests/check_line_profile.sh). Only the research image (-DAMINDS_LINE_PROFILE=ON, which needs R0536's
 * AMINDS_SMP_BARRIER) defines it. It is NOT a release mechanism and introduces no machine behaviour.
 *
 * WHAT A STAMP MAY DO. The functions below are provided by the platform (src/hal/rpi4/smp_lprof.c), which reads the core's cycle
 * counter and writes memory the HAL owns. They READ four members of the CLOSED record by value (reset_only, n, n_words, serial) and
 * write nothing the model reads; their results never reach the machine, a hash or a control decision. The model never reads a
 * hardware counter itself (am_engine_profile.h; ADR-0066 A1.D8; Manifest Sec 14.4, 15.7): "model declares, platform provides".
 *
 * No trailing semicolon at the use site (E-PROF's convention): the macros expand to whitespace when the instrument is off.
 */
#ifndef AMINDS_AM_LINE_PROFILE_H
#define AMINDS_AM_LINE_PROFILE_H

#include <stdint.h>

#ifdef AM_LINE_PROFILE

/* the span kind of Paula's output process; the HAL's own kinds (presentation, drain) follow it in smp_lprof.h and are tied to this one there */
#define AM_LPROF_SPAN_PAULA 0u

void am_lprof_den_begin(void);
void am_lprof_den_end(unsigned reset_only, unsigned n, unsigned n_words, uint64_t serial);
void am_lprof_span_begin(unsigned kind);
void am_lprof_span_end(unsigned kind);

#define AM_LPROF_DEN_BEGIN()       am_lprof_den_begin();
#define AM_LPROF_DEN_END(rec)      am_lprof_den_end((unsigned)(rec)->reset_only, (unsigned)(rec)->n, (unsigned)(rec)->n_words, (uint64_t)(rec)->serial);
#define AM_LPROF_PAULA_BEGIN()     am_lprof_span_begin(AM_LPROF_SPAN_PAULA);
#define AM_LPROF_PAULA_END()       am_lprof_span_end(AM_LPROF_SPAN_PAULA);

#else

#define AM_LPROF_DEN_BEGIN()
#define AM_LPROF_DEN_END(rec)
#define AM_LPROF_PAULA_BEGIN()
#define AM_LPROF_PAULA_END()

#endif /* AM_LINE_PROFILE */

#endif /* AMINDS_AM_LINE_PROFILE_H */
