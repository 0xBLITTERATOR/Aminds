/*
 * smp_den_worker_main.c - R0542 (ADR-0081 D3.1, RATIFIED by Francesco 2026-10-12, "R0542: A-Q1 sì a tutti i gruppi; A-Q2 a; A-Q3 c."):
 * THE NEUTRAL WRAPPER, the one C function core 1's assembly loop calls (smp_den_worker.S dw_run), in images C and H. It replays every
 * queued record and returns; the loop sleeps again. W4's include set (the C library's two headers and the machine's), nothing of the HAL;
 * the W9 scan (tests/check_den_worker.sh) checks the linked image's reachable code.
 */
#include <stdint.h>
#include <stddef.h>
#include "aminds/am_cores.h"

void smp_den_worker_main(am_cores_t *c)
{
    (void)am_cores_worker_run(c);
}
