/*
 * board_cores.c - R0542 (ADR-0081 D7, D17, RATIFIED by Francesco 2026-10-12, "R0542: A-Q1 sì a tutti i gruppi; A-Q2 a; A-Q3 c."): the
 * cores stage's HAL printers and its clock hook. The contract is in board_cores.h. Compiled only with AMINDS_SMP_CORES.
 *
 * It names no am_machine_t, no g_machine and no m->: the stage copies what it prints. Every literal it prints is in the token table of
 * tests/check_cores_log_grammar.sh (the grammar of SPEC 5.1 and 5.3). Direct prints (uart0_puts): the cores: block is part of the status
 * line, which is itself a direct print; the FATAL line precedes a halt.
 */
#include <stdint.h>
#include <stddef.h>
#include "aminds/am_cores.h"
#include "board_cores.h"
#include "uart0.h"
#include "smp_rpi4.h"

/* ADR-0080 D10.2-D10.3: the deadline hook's clock, CNTPCT_EL0 (54 MHz); the isb keeps the read after the spin that precedes it */
static uint64_t bc_cntpct(void *ctx)
{
    uint64_t v;

    (void)ctx;
    __asm__ volatile("isb\n\tmrs %0, cntpct_el0" : "=r"(v) :: "memory");
    return v;
}

am_cores_clock_t board_cores_clock(void)
{
    am_cores_clock_t k;

    k.now = bc_cntpct;
    k.ctx = NULL;
    k.delta = BOARD_CORES_DELTA;
    k.delta_lock = BOARD_CORES_DELTA_LOCK;
    return k;
}

static void bc_dec(uint64_t v)
{
    char b[21];
    int i = 20;

    b[i] = '\0';
    do {
        b[--i] = (char)('0' + (int)(v % 10u));
        v /= 10u;
    } while (v != 0u);
    uart0_puts(&b[i]);
}

void board_cores_fatal_line(const am_cores_stall_t *sr, unsigned site)
{
    uart0_puts("FATAL cores-stall wait=");
    uart0_puts(am_cores_wait_name(sr->name));
    uart0_puts(" awaited=");
    bc_dec(sr->awaited);
    uart0_puts(" replayed=");
    bc_dec(sr->replayed);
    uart0_puts(" pub=");
    bc_dec(sr->pub);
    uart0_puts(" bus=");
    bc_dec(sr->bus_serial);
    uart0_puts(" paula=");
    bc_dec(sr->paula_serial);
    uart0_puts(" pending=");
    bc_dec((uint64_t)sr->pending);
    uart0_puts(" elapsed=");
    bc_dec(sr->elapsed);
    uart0_puts(" site=");
    uart0_puts(site == BOARD_CORES_SITE_STATUS ? "status" : (site == BOARD_CORES_SITE_SWITCH ? "switch" : "step"));
    if (sr->name == AM_CORES_W_LOCK) {
        uart0_puts(" lock=");
        bc_dec((uint64_t)sr->lock);
        uart0_puts(" holder=");
        bc_dec((uint64_t)sr->holder);
    }
    uart0_puts("\n");
}

#if defined(AM_CORES_FRAME_HASH) || defined(AM_CORES_SWITCH)
/* ADR-0081 D2.5, A-Q1 (lii): core 1 painted its own stack slice above the canary with SMP_STK_PATTERN in the worker's first act
 * (smp_den_worker.S); the lowest word no longer holding the pattern bounds what it has used. A diagnostic read, by core 0, of memory core 1
 * may be writing: volatile, and never acted on. */
static uint64_t bc_stack_high_water(void)
{
    const volatile uint64_t *w = (const volatile uint64_t *)(uintptr_t)&g_smp_stack[0][8];
    const volatile uint64_t *top = (const volatile uint64_t *)(uintptr_t)&g_smp_stack[0][SMP_STACK_SIZE];

    while (w < top && *w == SMP_STK_PATTERN) {
        w++;
    }
    return (uint64_t)((uintptr_t)top - (uintptr_t)w);
}

void board_cores_status_print(const board_cores_obs_t *o)
{
#if defined(AM_CORES_SWITCH)
    uart0_puts(" cores: kind=k");
#elif defined(AM_CORES_FORCE_WAIT)
    uart0_puts(" cores: kind=w");
#else
    uart0_puts(" cores: kind=h");
#endif
    uart0_puts(" fqw=");
    bc_dec(o->fqw);
    uart0_puts(" ww=");
    bc_dec(o->ww);
    uart0_puts(" wws=");
    bc_dec(o->wws);
    uart0_puts(" mw=");
    bc_dec(o->mw);
    uart0_puts(" fqt=");
    bc_dec(o->fqt);
    uart0_puts(" wwt=");
    bc_dec(o->wwt);
    uart0_puts(" mwt=");
    bc_dec(o->mwt);
    uart0_puts(" pend=");
    bc_dec(o->pub > o->repl ? o->pub - o->repl : 0u);   /* ADR-0081 D7.2 (C5): never the unsigned wrap of a stale pub */
    uart0_puts(" stkhw=");
    bc_dec(bc_stack_high_water());
}
#endif
