/*
 * am_engine_profile.c - storage for the per-engine cycle profile research
 * instrument (include/aminds/am_engine_profile.h). Compiled ONLY into the
 * research build (src/hal/rpi4, -DAMINDS_ENGINE_PROFILE=ON); it is in no
 * host link and not in the shipped kernel. Platform-independent: the
 * cycle source it accumulates from is the HAL's (am_engine_prof_now).
 */
#include "aminds/am_engine_profile.h"

#ifdef AM_ENGINE_PROFILE

int am_engine_prof_active = -1;
uint64_t am_engine_prof_cycles[AM_ENGINE_PROF_COUNT][AM_ENGINE_PROF_CLASSES];
uint64_t am_engine_prof_calls[AM_ENGINE_PROF_COUNT][AM_ENGINE_PROF_CLASSES];
uint64_t am_engine_prof_quiet_clocks;   /* R0446 (ADR-0054 D6) */

void am_engine_prof_reset(void)
{
    unsigned i;
    unsigned c;

    /* R0446 (ADR-0054 D6): PER RUN, like everything else here, so the
     * printed figure is directly comparable with total_cck. */
    am_engine_prof_quiet_clocks = 0u;

    for (i = 0u; i < (unsigned)AM_ENGINE_PROF_COUNT; i++) {
        for (c = 0u; c < AM_ENGINE_PROF_CLASSES; c++) {
            am_engine_prof_cycles[i][c] = 0u;
            am_engine_prof_calls[i][c] = 0u;
        }
    }
}

#endif /* AM_ENGINE_PROFILE */
