/*
 * am_pmu_rpi4.h - the Cortex-A72 PMU cycle counter as the cycle source of
 * the per-engine profile research instrument (aminds/am_engine_profile.h).
 *
 * Core-specific (ARMv8 PMUv3 system registers on the BCM2711's A72),
 * confined to src/hal/rpi4/ per ADR-0008; the model sees only the
 * board-agnostic am_engine_prof_now(). Compiled only into the research
 * build (-DAMINDS_ENGINE_PROFILE=ON), never the shipped kernel.
 */
#ifndef AMINDS_HAL_RPI4_AM_PMU_RPI4_H
#define AMINDS_HAL_RPI4_AM_PMU_RPI4_H

#include <stdint.h>

/*
 * Enable the 64-bit cycle counter at EL1 and reset it. Returns 1 when a
 * probe shows it advancing, 0 when it reads constant (the counter is not
 * counting - the profile is then not available and must not be reported).
 */
int am_pmu_rpi4_enable(void);

/* Current PMCCNTR_EL0. The model's am_engine_prof_now() is the same read. */
uint64_t am_pmu_rpi4_cycles(void);

#endif /* AMINDS_HAL_RPI4_AM_PMU_RPI4_H */
