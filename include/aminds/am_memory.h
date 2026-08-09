/*
 * am_memory.h
 *
 * Memory subsystem boundary. R0002 - Machine Skeleton establishes this
 * as an architectural placeholder ONLY: it owns no real address space
 * and models no historical memory map. Real memory behavior is
 * introduced by the Memory System milestone (Roadmap Sec 8), in a
 * future Release.
 */
#ifndef AMINDS_AM_MEMORY_H
#define AMINDS_AM_MEMORY_H

#include "aminds/am_status.h"

typedef struct am_memory {
    int initialized;
} am_memory_t;

am_status_t am_memory_init(am_memory_t *memory);
am_status_t am_memory_reset(am_memory_t *memory);

#endif /* AMINDS_AM_MEMORY_H */
