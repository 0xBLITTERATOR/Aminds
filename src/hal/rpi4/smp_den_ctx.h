/*
 * smp_den_ctx.h - R0542 (ADR-0081 D2.4, RATIFIED by Francesco 2026-10-12, "R0542: A-Q1 sì a tutti i gruppi; A-Q2 a; A-Q3 c."): the cores
 * worker's descriptor. Compiled only into images built with AMINDS_SMP_CORES (src/hal/rpi4/CMakeLists.txt).
 *
 * Three 8-byte words - the addresses of machine.cores.P.pub, machine.denise.replayed_serial and machine.cores - that core 0 fills by
 * address-of expressions only, immediately before smp_rpi4_release_all() (main.c), reading no machine state; core 1's assembly loop
 * (smp_den_worker.S) loads them once after its release. g_machine stays static: no offset macro of the machine's layout is pinned in the
 * assembly, only the descriptor's own offsets (CTX_PUB, CTX_REPL, CTX_CORES of smp_layout.h), asserted in smp_den_ctx.c. One fill, before
 * the release (R-CORES-DESC).
 */
#ifndef AMINDS_HAL_RPI4_SMP_DEN_CTX_H
#define AMINDS_HAL_RPI4_SMP_DEN_CTX_H

#include <stdint.h>

typedef struct smp_den_ctx {
    uint64_t pub;     /* CTX_PUB:   &machine.cores.P.pub (the monitored word, ADR-0080 D12) */
    uint64_t repl;    /* CTX_REPL:  &machine.denise.replayed_serial                          */
    uint64_t cores;   /* CTX_CORES: &machine.cores, the wrapper's argument                   */
} smp_den_ctx_t;

extern smp_den_ctx_t g_den_ctx;   /* 128-aligned (smp_den_ctx.c): its own lines, written by core 0 once, read by core 1 */

#endif /* AMINDS_HAL_RPI4_SMP_DEN_CTX_H */
