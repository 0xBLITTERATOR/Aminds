/*
 * smp_den_ctx.c - R0542 (ADR-0081 D2.4, RATIFIED by Francesco 2026-10-12, "R0542: A-Q1 sì a tutti i gruppi; A-Q2 a; A-Q3 c."): the one
 * definition of the cores worker's descriptor, and its offsets tied to the assembly's (smp_layout.h). Contract: smp_den_ctx.h.
 */
#include <stddef.h>
#include "smp_den_ctx.h"
#include "smp_layout.h"

_Static_assert(offsetof(smp_den_ctx_t, pub) == CTX_PUB, "R0542: smp_den_worker.S loads pub at CTX_PUB");
_Static_assert(offsetof(smp_den_ctx_t, repl) == CTX_REPL, "R0542: smp_den_worker.S loads replayed_serial's address at CTX_REPL");
_Static_assert(offsetof(smp_den_ctx_t, cores) == CTX_CORES, "R0542: smp_den_worker.S loads the cores pointer at CTX_CORES");

smp_den_ctx_t g_den_ctx __attribute__((aligned(128)));
