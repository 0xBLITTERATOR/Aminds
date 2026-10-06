/*
 * test_paula_flag.c - R0527's T-FLAG (ADR-0067 Amendment A1.D1/D2 class A; specs/paula_output.md Sec 5): the SIX reads of Paula's latched
 * ring-overflow flag, each seen by an executed assertion. The flag is set white-box (m.paula.ring_overflow = 1u: no title reaches it,
 * A1 Context 4); every read must turn it into a failure or a stop and do nothing else (R15 (c) pins that textually; this test runs it).
 * A pin of EXISTING behaviour - no src/ change - so it runs against HEAD and must PASS there; each assertion is the one that dies when
 * its read is deleted (the code mutants JP01-JP06, spec Sec 6, tests/host/mutate_paula_code.sh).
 *
 *   S1 enter_one_cck       (am_bus.c:296)   one clock at a time: AM_ERROR_CAPACITY within 227 clocks, den_record_overflow still 0;
 *                                           flag clear (control): 454 clocks, all AM_OK
 *   S2 bus_audio_change    (am_bus.c:910)   am_bus_audio_attach is AM_ERROR_CAPACITY and the sink is NOT installed; flag cleared, the
 *                                           same call is AM_OK and installs it
 *   S3 am_bus_den_wait     (am_bus.c:1317)  deferred schedule, den_n_pending >= 1: with the flag set the wait leaves den_n_pending
 *                                           unchanged; flag cleared, the same call brings it to 0
 *   S4 am_machine_reset    (am_machine.c:259)       AM_ERROR_CAPACITY
 *   S5 am_machine_step     (am_machine.c:329)       mid-line (hpos about 100, so the step crosses no line end and S1 cannot answer):
 *                                           AM_ERROR_CAPACITY, hpos != 0 afterwards; flag clear (control): AM_OK
 *   S6 am_machine_line_advance (am_machine.c:1287)  deferred schedule, ring of 2, a line attached: the first am_machine_line_advance is
 *                                           AM_ERROR_CAPACITY with the flag set, den_record_overflow == 0, den_closed_overflow == 0;
 *                                           the next am_machine_step returns it too (the flag is permanent)
 *
 * The expectations were DERIVED by reading the code (spec Sec 9); a value that differs is a finding returned to Gate 1, not a test to
 * adjust. The setup()/resume() helpers are R0519's test's (a file that defines main cannot be included): no ROM, BRA.S * at $1000.
 */
#include "aminds/am_machine.h"
#include "aminds/am_chipset.h"
#include "aminds/am_memory.h"
#include "aminds/am_bus.h"
#include "aminds/am_paula.h"
#include "aminds/am_audio_sink.h"
#include <stdio.h>
#include <string.h>

static int g_fail = 0;
#define CHECK(c, msg) do { if (c) printf("  [PASS] %s\n", msg); else { printf("  [FAIL] %s\n", msg); g_fail++; } } while (0)

static am_machine_t m;
static am_den_record_t pool[8];
static void w16(am_machine_t *mm, uint32_t a, uint16_t v) { (void)am_memory_storage_write16(&mm->memory, a, v); }
static void reg(am_machine_t *mm, uint16_t off, uint16_t v) { (void)am_chipset_custom_write_offset(&mm->chipset, off, v); }
static void resume(am_machine_t *mm)
{
    (void)am_memory_set_overlay(&mm->memory, 0);
    reg(mm, 0x080, 0u); reg(mm, 0x082, 0x2F00u); reg(mm, 0x088, 0u);
    w16(mm, 0x1000u, 0x60FEu);                      /* BRA.S *  */
    mm->cpu.pc = 0x1000u;
}
static int setup(void)
{
    memset(&m, 0, sizeof m);
    if (am_machine_init(&m) != AM_OK || am_machine_reset(&m) != AM_OK) return 0;
    w16(&m, 0x2F00u, 0xFFFFu); w16(&m, 0x2F02u, 0xFFFEu);
    resume(&m);
    return 1;
}
static void noop_sample(void *ctx, int16_t l, int16_t r) { (void)ctx; (void)l; (void)r; }
static am_status_t clocks(unsigned n)   /* n single clocks: the first non-AM_OK status, else AM_OK */
{
    unsigned i;
    for (i = 0; i < n; i++) {
        am_status_t st = am_bus_elapse(&m.bus, 1u, &m.memory);
        if (st != AM_OK) return st;
    }
    return AM_OK;
}
static unsigned clocks_to_failure(unsigned max, am_status_t *st)
{
    unsigned i;
    for (i = 1; i <= max; i++) {
        *st = am_bus_elapse(&m.bus, 1u, &m.memory);
        if (*st != AM_OK) return i;
    }
    *st = AM_OK;
    return 0;
}

int main(void)
{
    am_status_t st;
    printf("R0527 T-FLAG - the six reads of Paula's ring_overflow, each seen by an executed assertion\n");

    printf("S1 enter_one_cck (am_bus.c:296)\n");
    {
        unsigned k;
        CHECK(setup(), "set up");
        m.paula.ring_overflow = 1u;
        k = clocks_to_failure(227u, &st);
        CHECK(k != 0u && st == AM_ERROR_CAPACITY && m.chipset.den_record_overflow == 0u,
              "*** with the flag set, the closing clock of the first line returns AM_ERROR_CAPACITY within 227 clocks, den_record_overflow still 0");
        CHECK(setup(), "set up again (the control)");
        CHECK(clocks(454u) == AM_OK, "control: with the flag clear, 454 clocks (two lines) are all AM_OK");
    }

    printf("S2 bus_audio_change (am_bus.c:910)\n");
    {
        static am_audio_sink_t sink;
        sink.on_sample = noop_sample; sink.ctx = NULL;
        CHECK(setup(), "set up");
        m.paula.ring_overflow = 1u;
        st = am_bus_audio_attach(&m.bus, &sink);
        CHECK(st == AM_ERROR_CAPACITY && m.bus.audio == NULL, "*** with the flag set, am_bus_audio_attach is AM_ERROR_CAPACITY and the sink is not installed");
        m.paula.ring_overflow = 0u;
        st = am_bus_audio_attach(&m.bus, &sink);
        CHECK(st == AM_OK && m.bus.audio == &sink, "control: with the flag cleared, the same call is AM_OK and installs the sink");
    }

    printf("S3 am_bus_den_wait (am_bus.c:1317)\n");
    {
        unsigned before;
        CHECK(setup() && am_bus_den_defer(&m.bus, pool, 8u) == AM_OK, "set up on the deferred schedule over a pool of 8");
        CHECK(clocks(2u * 227u + 20u) == AM_OK && m.bus.den_n_pending >= 1u, "two line closes driven: at least one closed record is pending (Paula has not processed it)");
        before = m.bus.den_n_pending;
        m.paula.ring_overflow = 1u;
        am_bus_den_wait(&m.bus, m.bus.den_serial);
        CHECK(m.bus.den_n_pending == before, "*** with the flag set, am_bus_den_wait leaves den_n_pending unchanged (no slot is freed)");
        m.paula.ring_overflow = 0u;
        am_bus_den_wait(&m.bus, m.bus.den_serial);
        CHECK(m.bus.den_n_pending == 0u, "control: with the flag cleared, the same call, from the same state, brings den_n_pending to 0");
    }

    printf("S4 am_machine_reset (am_machine.c:259)\n");
    {
        CHECK(setup(), "set up");
        m.paula.ring_overflow = 1u;
        CHECK(am_machine_reset(&m) == AM_ERROR_CAPACITY, "*** with the flag set, am_machine_reset returns AM_ERROR_CAPACITY");
    }

    printf("S5 am_machine_step (am_machine.c:329)\n");
    {
        CHECK(setup() && clocks(100u) == AM_OK && m.timing.hpos != 0u, "set up, positioned mid-line (the step crosses no line end, so S1 cannot answer)");
        m.paula.ring_overflow = 1u;
        st = am_machine_step(&m);
        CHECK(st == AM_ERROR_CAPACITY && m.timing.hpos != 0u, "*** with the flag set, one am_machine_step returns AM_ERROR_CAPACITY, hpos != 0 afterwards (the end-of-step read, not the closing clock's)");
        CHECK(setup() && clocks(100u) == AM_OK, "set up again, the same position (the control)");
        CHECK(am_machine_step(&m) == AM_OK, "control: with the flag clear the same step is AM_OK");
    }

    printf("S6 am_machine_line_advance (am_machine.c:1287)\n");
    {
        static am_line_t line;
        CHECK(setup() && am_paula_test_shrink_ring(&m.paula, 2u) == AM_OK && am_bus_den_defer(&m.bus, pool, 8u) == AM_OK, "set up on the deferred schedule, the ring shrunk to 2 slots (test only)");
        memset(&line, 0, sizeof line);
        CHECK(am_line_attach(&m, &line) == AM_OK, "a line attached");
        st = am_machine_line_advance(&m, &line);
        CHECK(st == AM_ERROR_CAPACITY && m.paula.ring_overflow == 1u && m.chipset.den_record_overflow == 0u && m.bus.den_closed_overflow == 0u,
              "*** the first am_machine_line_advance is AM_ERROR_CAPACITY from the boundary's own read: ring_overflow == 1, den_record_overflow == 0, den_closed_overflow == 0");
        CHECK(am_machine_step(&m) == AM_ERROR_CAPACITY, "the flag is permanent: the next am_machine_step returns it too");
        (void)am_line_detach(&m, &line);
    }

    printf("%s\n", g_fail ? "T-FLAG: FAILED" : "T-FLAG: every assertion holds");
    return g_fail ? 1 : 0;
}
