/*
 * am_cpu.h
 *
 * CPU subsystem boundary. R0002 - Machine Skeleton establishes this as
 * an architectural placeholder ONLY: it owns no real MC68000 state and
 * models no real instruction behavior. Real CPU behavior is introduced
 * by the CPU Architecture milestone (Roadmap Sec 8), in a future Release.
 *
 * Per the Manifest's State Ownership Principle (Sec 15.6), am_cpu_t is
 * the sole owner of whatever CPU-related state exists - nothing outside
 * this module may read or write it directly once real state exists.
 */
#ifndef AMINDS_AM_CPU_H
#define AMINDS_AM_CPU_H

#include "aminds/am_status.h"

/*
 * Placeholder CPU state. The single field exists only so the struct is
 * non-empty and its lifecycle is observable in tests; it carries no
 * historical meaning. Real registers (PC, SR, D0-D7, A0-A7, ...) are
 * introduced by the CPU Architecture milestone.
 */
typedef struct am_cpu {
    int initialized;
} am_cpu_t;

/* Initializes cpu to a deterministic default state. */
am_status_t am_cpu_init(am_cpu_t *cpu);

/* Resets cpu to its defined reset state. Idempotent. */
am_status_t am_cpu_reset(am_cpu_t *cpu);

#endif /* AMINDS_AM_CPU_H */
