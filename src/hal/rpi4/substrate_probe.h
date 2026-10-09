/*
 * substrate_probe.h - R0534 (SMP Substrate), the read-only probe of the
 * firmware's state on core 0.
 *
 * Compiled into the board image ONLY when AMINDS_SUBSTRATE_PROBE is ON (the
 * option is OFF by default and then nothing of this exists in the image).
 * Called from boot.S on the primary core's path, at the exception level the
 * firmware left, before boot.S's first write. specs/substrate_probe.md 2.
 * Includes <stdint.h> only (invariant I3).
 */
#ifndef AMINDS_HAL_RPI4_SUBSTRATE_PROBE_H
#define AMINDS_HAL_RPI4_SUBSTRATE_PROBE_H

#include <stdint.h>

void substrate_probe(uint64_t entry_el);

#endif
