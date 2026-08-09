/*
 * am_chipset.h
 *
 * Custom chipset subsystem boundary. R0002 - Machine Skeleton
 * establishes this as an architectural placeholder ONLY: it owns no
 * Agnus/Denise/Paula state and defines no OCS behavior. Real chipset
 * behavior is introduced by the Custom Chipset milestone (Roadmap
 * Sec 8), in a future Release.
 */
#ifndef AMINDS_AM_CHIPSET_H
#define AMINDS_AM_CHIPSET_H

#include "aminds/am_status.h"

typedef struct am_chipset {
    int initialized;
} am_chipset_t;

am_status_t am_chipset_init(am_chipset_t *chipset);
am_status_t am_chipset_reset(am_chipset_t *chipset);

#endif /* AMINDS_AM_CHIPSET_H */
