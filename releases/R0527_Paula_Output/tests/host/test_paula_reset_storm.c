/*
 * test_paula_reset_storm.c - R0527's T-RPA3 (ADR-0067 Amendment A1.D4; specs/paula_output.md Sec 5): R-PA3's failure mode, the Gate 0 X5
 * harness (docs/gate0_scratch/x5_rpa3_reset_storm.c, x5_rpa3_result.txt) as a test. A pin of EXISTING behaviour - no src/ change.
 *
 *   the formula   AM_MACHINE_RESET_DIGESTS == 2 * 64 (two digests, Denise's and Paula's, per reset-closed record)
 *   n = 63, 64    with a line attached, after a first am_machine_line, n machine resets, then am_machine_line: AM_OK, no digest left
 *                 over, two barriers (R0519's frozen group (c) already pins the first return at n = 64 and n = 65)
 *   n = 65        AM_ERROR_CAPACITY with 128 digests listed and the record left in the closed-record FIFO (count 2)
 *   permanence    three further am_machine_line calls return AM_ERROR_CAPACITY, the FIFO growing 3, 4, 5, `barriers` unchanged -
 *                 a barrier needs a non-reset-only record popped first and the head of the FIFO is the one that does not fit
 *   the machine   am_machine_step itself keeps returning AM_OK (the failure is terminal for the LINE, not the machine)
 *   recovery      am_line_detach + am_line_attach empty the list and the FIFO: AM_OK, n_reset_digests == 0, and am_machine_line then
 *                 runs (AM_OK, barriers == 1)
 *
 * The small setup()/resume() helpers are R0519's test's (a file that defines main cannot be included): no ROM, BRA.S * at $1000.
 * Expected values are Gate 0's X5 results; a difference is the finding, not a test to adjust.
 */
#include "aminds/am_machine.h"
#include "aminds/am_chipset.h"
#include "aminds/am_memory.h"
#include "aminds/am_bus.h"
#include <stdio.h>
#include <string.h>

static int g_fail = 0;
#define CHECK(c, msg) do { if (c) printf("  [PASS] %s\n", msg); else { printf("  [FAIL] %s\n", msg); g_fail++; } } while (0)

_Static_assert(AM_MACHINE_RESET_DIGESTS == 2u * 64u, "R-PA3: the list holds two digests for each of 64 reset-closed records");

static am_machine_t g; static am_line_t l;
static void w16(am_machine_t *m, uint32_t a, uint16_t v) { (void)am_memory_storage_write16(&m->memory, a, v); }
static void reg(am_machine_t *m, uint16_t off, uint16_t v) { (void)am_chipset_custom_write_offset(&m->chipset, off, v); }
static void resume(am_machine_t *m)
{
    (void)am_memory_set_overlay(&m->memory, 0);
    reg(m, 0x080, 0u); reg(m, 0x082, 0x2F00u); reg(m, 0x088, 0u);
    w16(m, 0x1000u, 0x60FEu);
    m->cpu.pc = 0x1000u;
}
static int setup(am_machine_t *m)
{
    memset(m, 0, sizeof *m);
    if (am_machine_init(m) != AM_OK || am_machine_reset(m) != AM_OK) return 0;
    w16(m, 0x2F00u, 0xFFFFu); w16(m, 0x2F02u, 0xFFFEu);
    resume(m);
    return 1;
}
static int prepare(int n)
{
    int j;
    if (!setup(&g)) return 0;
    memset(&l, 0, sizeof l);
    if (am_line_attach(&g, &l) != AM_OK || am_machine_line(&g, &l) != AM_OK) return 0;
    for (j = 0; j < n; j++) if (am_machine_reset(&g) != AM_OK) return 0;
    resume(&g);
    return 1;
}

int main(void)
{
    int n, j;
    am_status_t st;
    printf("R0527 T-RPA3 - the reset storm: 63 and 64 resets between two lines run, the 65th is terminal for the line until re-attach\n");
    for (n = 63; n <= 64; n++) {
        char msg[200];
        CHECK(prepare(n), "set up: a line attached, one line run, the resets taken");
        st = am_machine_line(&g, &l);
        (void)snprintf(msg, sizeof msg, "n = %d resets between two lines: am_machine_line is AM_OK, no digest left over, two barriers", n);
        CHECK(st == AM_OK && g.n_reset_digests == 0u && l.barriers == 2u, msg);
        (void)am_line_detach(&g, &l);
    }
    CHECK(prepare(65), "n = 65: set up (every machine reset admitted: the list is full only when the line pops them)");
    st = am_machine_line(&g, &l);
    CHECK(st == AM_ERROR_CAPACITY && g.n_reset_digests == AM_MACHINE_RESET_DIGESTS && am_bus_den_closed_count(&g.bus) == 2u,
          "*** the 65th reset: am_machine_line returns AM_ERROR_CAPACITY with 128 digests listed and the record left in the FIFO (count 2)");
    for (j = 0; j < 3; j++) {
        char msg[200];
        unsigned want = 3u + (unsigned)j;
        st = am_machine_line(&g, &l);
        (void)snprintf(msg, sizeof msg, "*** permanence: a further am_machine_line is AM_ERROR_CAPACITY again, the FIFO grows to %u, barriers stay 1", want);
        CHECK(st == AM_ERROR_CAPACITY && g.n_reset_digests == AM_MACHINE_RESET_DIGESTS && am_bus_den_closed_count(&g.bus) == want && l.barriers == 1u, msg);
    }
    st = am_machine_step(&g);
    CHECK(st == AM_OK, "the machine itself is not failed: am_machine_step still returns AM_OK");
    (void)am_line_detach(&g, &l);
    st = am_line_attach(&g, &l);
    CHECK(st == AM_OK && g.n_reset_digests == 0u, "*** recovery: am_line_detach then am_line_attach is AM_OK and empties the digest list");
    st = am_machine_line(&g, &l);
    CHECK(st == AM_OK && l.barriers == 1u, "and the line then runs: am_machine_line is AM_OK, barriers == 1");
    (void)am_line_detach(&g, &l);
    printf("%s\n", g_fail ? "T-RPA3: FAILED" : "T-RPA3: every assertion holds");
    return g_fail ? 1 : 0;
}
