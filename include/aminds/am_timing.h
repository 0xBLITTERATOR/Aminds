/*
 * am_timing.h
 *
 * Timing subsystem boundary. R0002 - Machine Skeleton establishes this
 * as an architectural placeholder ONLY: it owns no CCK-based clock and
 * defines no historical timing behavior. Real timing is introduced by
 * the Machine Timing milestone (Roadmap Sec 8), in a future Release.
 */
#ifndef AMINDS_AM_TIMING_H
#define AMINDS_AM_TIMING_H

#include "aminds/am_status.h"

typedef struct am_timing {
    int initialized;
} am_timing_t;

am_status_t am_timing_init(am_timing_t *timing);
am_status_t am_timing_reset(am_timing_t *timing);

#endif /* AMINDS_AM_TIMING_H */
