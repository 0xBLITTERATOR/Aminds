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
uint64_t am_engine_prof_cycles[AM_ENGINE_PROF_COUNT];
uint64_t am_engine_prof_calls[AM_ENGINE_PROF_COUNT];

void am_engine_prof_reset(void)
{
    unsigned i;

    for (i = 0u; i < (unsigned)AM_ENGINE_PROF_COUNT; i++) {
        am_engine_prof_cycles[i] = 0u;
        am_engine_prof_calls[i] = 0u;
    }
}

#endif /* AM_ENGINE_PROFILE */
