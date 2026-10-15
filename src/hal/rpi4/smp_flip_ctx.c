/*
 * smp_flip_ctx.c - R0546 (ADR-0084 D1.2, D4.2, RATIFIED by Francesco 2026-10-15, "R0546 A-Q1 sì a tutti i gruppi; A-Q4 b; A-Q5 b; A-Q6 b";
 * specs/flip_core.md 3.2, 4.1): the one definition of the flip worker's descriptor and of the shared block, and their offsets tied to the
 * assembly's (smp_layout.h). Contract: smp_flip_ctx.h.
 */
#include <stddef.h>
#include "smp_flip_ctx.h"
#include "smp_layout.h"

_Static_assert(offsetof(smp_flip_ctx_t, shared) == FCTX_SHARED, "R0546: smp_flip_worker.S loads the shared block's address at FCTX_SHARED");
_Static_assert(offsetof(fc_shared_t, ctl) == FW_CTL_OFF, "R0546: smp_flip_worker.S reaches ctl.start at FW_CTL_OFF from the block");
_Static_assert(offsetof(fc_ctl_t, start) == 0u, "R0546: ctl.start is ctl's first word (the assembly's ldar reads shared + FW_CTL_OFF)");

smp_flip_ctx_t g_flip_ctx __attribute__((aligned(128)));
fc_shared_t g_flip_shared __attribute__((aligned(128)));
