/*
 * test_games_b_cia_output.c - R0565 B (Double Dragon, Shinobi with keys): the CIA serial port's OUTPUT mode. An SDR write
 * with SPMODE = 1 is shifted out on Timer A; SP is raised after 16 Timer A underflows (eight CNT pulses at half the
 * underflow rate, node0140); CC-43 (a stopped or one-shot Timer A arms all the same), CC-44 (SPMODE 1 -> 0 abandons),
 * CC-45 (only a write made with SPMODE = 1 starts a transmission; the count starts at the first underflow after the write).
 * ADR-0022 Amendment A2, RATIFIED 2026-11-22 (releases/R0565_Games_Corrections/docs/gate0/risposte.md); the specification
 * releases/R0565_Games_Corrections/specs/spec.md section B.
 *
 * Bare am_cia_t driven by am_cia_e_tick for T-B1..T-B6, T-B9, T-B10, T-B12; a composed machine for T-B7's PORTS half and
 * T-B11 (the CPU writing SDR through the bus, ESYNC's anchor). T-B8 is the R0419/R0420 keyboard suites, run unmodified by
 * ctest/verify.
 *
 * Fail-first: T-B1, T-B2, T-B3, T-B4, T-B7, T-B11 and T-B12 FAIL on the base (no SP is ever raised in output mode); T-B5,
 * T-B6, T-B9 and T-B10 are regression guards (they pass on the base).
 */
#include "r0565_common.h"

#define CRA_OUT_CONT   0x57u   /* START | PBON | OUTMODE | LOAD | SPMODE (the games' value) */
#define CRA_OUT_STOP   0x56u   /* PBON | OUTMODE | SPMODE, not START */
#define CRA_OUT_ONE    0x5Fu   /* as $57 plus RUNMODE (one-shot) */
#define CRA_IN_CONT    0x17u   /* START | PBON | OUTMODE | LOAD, SPMODE 0 */

static int g_invariant_bad = 0;

/* T-B10: after every CIA call, a running transmission implies SPMODE = 1 (the invariant that replaced the tick's test). */
static void invariant(const am_cia_t *c)
{
    if (CIA_SDR_LEFT(c) != 0u && (c->cra & AM_CIA_CRA_SPMODE) == 0u) {
        g_invariant_bad++;
    }
}

static void w(am_cia_t *c, uint8_t reg, uint8_t v)
{
    (void)am_cia_write(c, reg, v);
    invariant(c);
}

static uint8_t icr_read(am_cia_t *c)
{
    uint8_t v = 0u;

    (void)am_cia_read(c, AM_CIA_REG_ICR, &v);
    invariant(c);
    return v;
}

static void tick(am_cia_t *c)
{
    (void)am_cia_e_tick(c);
    invariant(c);
}

/* A fresh CIA with Timer A latch L. */
static void fresh(am_cia_t *c, uint16_t latch)
{
    memset(c, 0, sizeof(*c));
    (void)am_cia_init(c);
    w(c, AM_CIA_REG_TALO, (uint8_t)(latch & 0xFFu));
    w(c, AM_CIA_REG_TAHI, (uint8_t)(latch >> 8));
    /* A TAHI write with the timer stopped loads the counter (node0133); stop it again so the test's CRA write starts it. */
    w(c, AM_CIA_REG_CRA, 0x00u);
}

/* Ticks until `n` Timer A underflows have been seen (ICR read after every tick, read-and-clear); records the underflow index at
 * which the first SP was seen (0 = none) and every SP index into sp[]. Returns the ticks spent. */
typedef struct {
    unsigned sp_at[8];
    unsigned sp_count;
    unsigned ticks;
} run_t;

static void run_underflows(am_cia_t *c, unsigned n, unsigned base_index, run_t *r)
{
    unsigned seen = 0u;
    unsigned guard = 200000u;

    while (seen < n && guard-- > 0u) {
        uint8_t icr;

        tick(c);
        r->ticks++;
        icr = icr_read(c);
        if ((icr & AM_CIA_ICR_TA) != 0u) {
            seen++;
        }
        if ((icr & AM_CIA_ICR_SP) != 0u && r->sp_count < 8u) {
            r->sp_at[r->sp_count++] = base_index + seen;
        }
    }
}

static void t_b1(void)
{
    am_cia_t c;
    run_t r;

    printf("T-B1: latch 3, CRA $57, SDR $00: SP at the 16th Timer A underflow, not before\n");
    memset(&r, 0, sizeof(r));
    fresh(&c, 3u);
    w(&c, AM_CIA_REG_CRA, CRA_OUT_CONT);
    w(&c, AM_CIA_REG_SDR, 0x00u);
    CHECK(c.sdr == 0x00u, "the write still stores SDR");
    run_underflows(&c, 40u, 0u, &r);
    CHECK(r.sp_count >= 1u && r.sp_at[0] == 16u,
          "*** T-B1: SP is first raised at underflow 16 (seen at %u, %u raises)", r.sp_count ? r.sp_at[0] : 0u, r.sp_count);
    CHECK(r.sp_count == 1u, "*** T-B1: exactly one SP for one byte (no pending byte), %u seen", r.sp_count);
    CHECK(r.ticks == 40u * 4u, "the underflows land where the latch puts them: 40 underflows in %u E ticks (latch 3: every 4th)",
          r.ticks);
    CHECK(CIA_SDR_LEFT(&c) == 0u && CIA_SDR_PENDING(&c) == 0u, "after the byte the transmission is idle");
}

static void t_b2(void)
{
    am_cia_t c;
    run_t r;

    printf("T-B2: a second SDR during the transmission is pending: SP at 16 and 32; a third after 32 gives 48\n");
    memset(&r, 0, sizeof(r));
    fresh(&c, 3u);
    w(&c, AM_CIA_REG_CRA, CRA_OUT_CONT);
    w(&c, AM_CIA_REG_SDR, 0x00u);
    run_underflows(&c, 5u, 0u, &r);
    w(&c, AM_CIA_REG_SDR, 0x11u);
    CHECK(R0565_HAVE_RULES == 0 || CIA_SDR_PENDING(&c) == 1u, "the second byte is marked pending");
    run_underflows(&c, 32u - 5u, 5u, &r);
    CHECK(r.sp_count == 2u && r.sp_at[0] == 16u && r.sp_at[1] == 32u,
          "*** T-B2: SP at underflows 16 and 32 (%u raises: %u, %u)", r.sp_count, r.sp_count > 0u ? r.sp_at[0] : 0u,
          r.sp_count > 1u ? r.sp_at[1] : 0u);
    w(&c, AM_CIA_REG_SDR, 0x22u);
    run_underflows(&c, 20u, 32u, &r);
    CHECK(r.sp_count == 3u && r.sp_at[2] == 48u, "*** T-B2: a third SDR after 32 gives SP at 48 (%u raises, last %u)",
          r.sp_count, r.sp_count > 2u ? r.sp_at[2] : 0u);
}

static void t_b3(void)
{
    am_cia_t c;
    run_t r;
    unsigned i;
    unsigned sp = 0u;

    printf("T-B3 (CC-43): SDR written with Timer A stopped: nothing until it starts, then SP 16 underflows later\n");
    memset(&r, 0, sizeof(r));
    fresh(&c, 3u);
    w(&c, AM_CIA_REG_CRA, CRA_OUT_STOP);
    w(&c, AM_CIA_REG_SDR, 0x00u);
    for (i = 0u; i < 100u; i++) {
        tick(&c);
        if ((icr_read(&c) & AM_CIA_ICR_SP) != 0u) {
            sp++;
        }
    }
    CHECK(sp == 0u, "no SP in 100 E ticks with the timer stopped (%u)", sp);
    CHECK(R0565_HAVE_RULES == 0 || CIA_SDR_LEFT(&c) == 16u, "the transmission is armed and holds its count (16)");
    w(&c, AM_CIA_REG_CRA, CRA_OUT_CONT);
    run_underflows(&c, 20u, 0u, &r);
    CHECK(r.sp_count == 1u && r.sp_at[0] == 16u, "*** T-B3: started, SP comes 16 underflows later (%u raises, at %u)",
          r.sp_count, r.sp_count ? r.sp_at[0] : 0u);
}

static void t_b4(void)
{
    am_cia_t c;
    unsigned restart;
    unsigned sp_at = 0u;

    printf("T-B4 (CC-43): one-shot Timer A advances the count once per restart: SP at the 16th restart\n");
    fresh(&c, 3u);
    w(&c, AM_CIA_REG_CRA, CRA_OUT_ONE);
    w(&c, AM_CIA_REG_SDR, 0x00u);
    for (restart = 1u; restart <= 20u && sp_at == 0u; restart++) {
        unsigned k;
        unsigned under = 0u;

        if (restart > 1u) {
            w(&c, AM_CIA_REG_CRA, CRA_OUT_ONE);   /* re-START (LOAD reloads the counter) */
        }
        for (k = 0u; k < 12u; k++) {
            uint8_t icr;

            tick(&c);
            icr = icr_read(&c);
            under += (icr & AM_CIA_ICR_TA) != 0u;
            if ((icr & AM_CIA_ICR_SP) != 0u) {
                sp_at = restart;
            }
        }
        CHECK(under == 1u && (c.cra & AM_CIA_CR_START) == 0u, "restart %u: one underflow, and the one-shot timer stopped itself",
              restart);
    }
    CHECK(sp_at == 16u, "*** T-B4: SP at the 16th restart (seen at %u)", sp_at);
}

static void t_b5(void)
{
    am_cia_t c;
    run_t r;

    printf("T-B5 (CC-44): SPMODE 1 -> 0 at underflow 8 abandons the transmission and its pending byte\n");
    memset(&r, 0, sizeof(r));
    fresh(&c, 3u);
    w(&c, AM_CIA_REG_CRA, CRA_OUT_CONT);
    w(&c, AM_CIA_REG_SDR, 0x00u);
    run_underflows(&c, 4u, 0u, &r);
    w(&c, AM_CIA_REG_SDR, 0x33u);   /* a pending byte, abandoned with the transmission */
    run_underflows(&c, 4u, 4u, &r);
    w(&c, AM_CIA_REG_CRA, CRA_IN_CONT);
    CHECK(CIA_SDR_LEFT(&c) == 0u && CIA_SDR_PENDING(&c) == 0u, "*** T-B5: both fields are 0 after SPMODE 1 -> 0");
    run_underflows(&c, 100u, 8u, &r);
    CHECK(r.sp_count == 0u, "*** T-B5: no SP through 100 more underflows (%u)", r.sp_count);
}

static void t_b6(void)
{
    am_cia_t c;
    run_t r;

    printf("T-B6 (CC-45): SDR written with SPMODE 0, then SPMODE set: no SP\n");
    memset(&r, 0, sizeof(r));
    fresh(&c, 3u);
    w(&c, AM_CIA_REG_CRA, CRA_IN_CONT);
    w(&c, AM_CIA_REG_SDR, 0x00u);
    w(&c, AM_CIA_REG_CRA, CRA_OUT_CONT);
    run_underflows(&c, 100u, 0u, &r);
    CHECK(r.sp_count == 0u && CIA_SDR_LEFT(&c) == 0u, "*** T-B6: no SP through 100 underflows (%u)", r.sp_count);
}

static void t_b7_unit(void)
{
    am_cia_t c;
    unsigned under = 0u;
    unsigned guard = 1000u;
    int irq_before_16 = 0;

    printf("T-B7 (unit): ICR mask SP set ($88): at the 16th underflow IR is set and the /IRQ line asserted\n");
    fresh(&c, 3u);
    w(&c, AM_CIA_REG_ICR, 0x88u);
    w(&c, AM_CIA_REG_CRA, CRA_OUT_CONT);
    w(&c, AM_CIA_REG_SDR, 0x00u);
    /* Count underflows by watching the counter reload, so that ICR is not read (a read would clear IR). */
    while (under < 16u && guard-- > 0u) {
        uint16_t before = c.ta.counter;

        tick(&c);
        if (before == 0u) {
            under++;
        }
        if (under < 16u && c.irq_line != 0u) {
            irq_before_16 = 1;
        }
    }
    CHECK(!irq_before_16, "no /IRQ before the 16th underflow");
    /* IR is not a stored bit of icr_data: the model holds the sources there and composes IR (bit 7) on the ICR read from
     * irq_line (Gate 3 test-authoring bug 1: the first draft tested icr_data bit 7). */
    CHECK((c.icr_data & AM_CIA_ICR_SP) != 0u && c.irq_line == 1u,
          "*** T-B7: at the 16th underflow SP is set and the /IRQ line (IR) asserted (icr_data $%02X, irq %u)", c.icr_data,
          c.irq_line);
    {
        uint8_t icr = icr_read(&c);

        CHECK((icr & (AM_CIA_ICR_IR | AM_CIA_ICR_SP)) == (AM_CIA_ICR_IR | AM_CIA_ICR_SP),
              "*** T-B7: the ICR read shows IR and SP ($%02X)", icr);
    }
}

static void t_b9(void)
{
    am_cia_t c;
    run_t r;

    printf("T-B9: am_cia_reset mid-transmission zeroes both fields\n");
    memset(&r, 0, sizeof(r));
    fresh(&c, 3u);
    w(&c, AM_CIA_REG_CRA, CRA_OUT_CONT);
    w(&c, AM_CIA_REG_SDR, 0x00u);
    run_underflows(&c, 3u, 0u, &r);
    w(&c, AM_CIA_REG_SDR, 0x01u);
    (void)am_cia_reset(&c);
    CHECK(CIA_SDR_LEFT(&c) == 0u && CIA_SDR_PENDING(&c) == 0u, "T-B9: both fields 0 after the reset");
}

static void t_b12(void)
{
    am_cia_t c;
    unsigned under = 0u;
    unsigned guard = 1000u;
    uint8_t icr;

    printf("T-B12: SP raised and not yet read survives CC-44's clear (kills B-M4)\n");
    fresh(&c, 3u);
    w(&c, AM_CIA_REG_CRA, CRA_OUT_CONT);
    w(&c, AM_CIA_REG_SDR, 0x00u);
    while (under < 16u && guard-- > 0u) {
        uint16_t before = c.ta.counter;

        tick(&c);
        if (before == 0u) {
            under++;
        }
    }
    w(&c, AM_CIA_REG_CRA, CRA_IN_CONT);
    icr = icr_read(&c);
    CHECK((icr & AM_CIA_ICR_SP) != 0u, "*** T-B12: ICR bit 3 (SP) reads set after SPMODE 1 -> 0 (read $%02X)", icr);
}

/* ---------------------------------------------------------------- machine level: T-B7's PORTS half and T-B11 */
#define CIAA_SDR 0x00BFEC01u
#define CIAA_CRA 0x00BFEE01u
#define CIAA_ICR 0x00BFED01u

/*
 * [R0561's rebase onto main, 2026-12-07 (ADR-0022 Amendment A1 D8 T1, RATIFIED 2026-11-15, "R0561: ratifico; Q1 a; Q2 a; Q3 b;
 * Q4 a"; releases/R0561_Lazy_CIA/docs/rebase_record.txt). Under A1 a chipset's CIAs AS STORED are exact only when the deferred
 * E ticks are paid, and the horizon is armed only at the chipset's own entries. So in the machine tree this suite's machine half
 * writes CIA-A through am_chipset_cia_write (pay, write, re-arm: O3) and reads its Timer A counter and ICR data through the exact
 * view, am_chipset_cia_exact (O8); before, it wrote m->chipset.cia_a with am_cia_write and read its fields directly, which read a
 * stale counter (T-B7, "at 0") and a stale ICR (T-B11, "the clock reads 0") on R0561's tree. The Frozen Reference tree and the
 * fail-first build (R0565_BASE, the unchanged machine) have no deferred state and keep the direct form. The assertions, the
 * programmed values and the stepping are unchanged. Amended where it lives (R0561's T1 practice for test_machine_cia.c and the
 * other direct readers).]
 */
#if defined(R0565_TREE_REFERENCE) || defined(R0565_BASE)
#define R0561_CIAA_WRITE(m, reg, v) ((void)am_cia_write(&(m)->chipset.cia_a, (reg), (v)))
#define R0561_EXACT_A(m)            ((m)->chipset.cia_a)
#else
#define R0561_CIAA_WRITE(m, reg, v) ((void)am_chipset_cia_write(&(m)->chipset, 0u, (reg), (v)))
#define R0561_EXACT_A(m)            r0561_exact_a(m)
static am_cia_t r0561_exact_a(const am_machine_t *m)
{
    am_cia_t e;

    memset(&e, 0, sizeof e);
    (void)am_chipset_cia_exact(&m->chipset, 0u, &e);
    return e;
}
#endif

static void t_b7_machine(void)
{
    am_machine_t *m = new_machine();
    unsigned i;
    unsigned ports_at = 0u;
    unsigned under = 0u;

    printf("T-B7 (machine): CIA-A's /IRQ from SP raises PORTS in INTREQ (ADR-0023 A1)\n");
    park_copper(m);
    R0561_CIAA_WRITE(m, AM_CIA_REG_TALO, 3u);
    R0561_CIAA_WRITE(m, AM_CIA_REG_TAHI, 0u);
    R0561_CIAA_WRITE(m, AM_CIA_REG_CRA, 0x00u);
    R0561_CIAA_WRITE(m, AM_CIA_REG_ICR, 0x88u);
    R0561_CIAA_WRITE(m, AM_CIA_REG_CRA, CRA_OUT_CONT);
    R0561_CIAA_WRITE(m, AM_CIA_REG_SDR, 0x00u);
    for (i = 0u; i < 5u * 4u * 20u && ports_at == 0u; i++) {
        uint16_t before = R0561_EXACT_A(m).ta.counter;
        int e_tick;

        e_tick = (m->timing.cck % AM_TIMING_E_PERIOD_CCK) == AM_TIMING_E_PERIOD_CCK - 1u;
        (void)e_tick;
        if (!elapse(m, 1u)) {
            break;
        }
        if (R0561_EXACT_A(m).ta.counter != before && before == 0u) {
            under++;
        }
        if ((m->chipset.intreq & AM_CHIPSET_INT_PORTS) != 0u) {
            ports_at = under;
        }
    }
    CHECK(ports_at == 16u, "*** T-B7: PORTS is raised in INTREQ at the 16th underflow (at %u)", ports_at);
    free(m);
}

static void t_b11(void)
{
    am_machine_t *m = new_machine();
    am_bus_trace_record_t rec[64];
    am_bus_trace_t tr;
    uint64_t anchor = 0u;
    uint64_t sp_cck = 0u;
    uint32_t i;
    int found = 0;

    printf("T-B11 (machine): the CPU writes SDR (latch 0, Timer A underflows at every E tick): the anchor's own underflow is\n"
           "not counted; SP 16 underflows after it\n");
    park_copper(m);
    /* program: MOVE.B D0,$00BFEC01.L ($13C0 $00BF $EC01), then NOPs */
    seed16(m, R0565_X + 0u, 0x13C0u);
    seed16(m, R0565_X + 2u, 0x00BFu);
    seed16(m, R0565_X + 4u, 0xEC01u);
    for (i = 0u; i < 64u; i++) {
        seed16(m, R0565_X + 6u + 2u * i, 0x4E71u);
    }
    if (reset_to(m, R0565_SSP, R0565_X) != AM_OK) {
        CHECK(0, "reset");
        free(m);
        return;
    }
    park_copper(m);
    R0561_CIAA_WRITE(m, AM_CIA_REG_TALO, 0u);
    R0561_CIAA_WRITE(m, AM_CIA_REG_TAHI, 0u);
    R0561_CIAA_WRITE(m, AM_CIA_REG_CRA, CRA_OUT_CONT);
    memset(&tr, 0, sizeof(tr));
    (void)am_bus_trace_attach(&m->bus, &tr, rec, 64u);
    CHECK(am_machine_step(m) == AM_OK && m->cpu.pc == R0565_X + 6u, "the MOVE.B to SDR executes");
    (void)am_bus_trace_detach(&m->bus);
    for (i = 0u; i < tr.count; i++) {
        if (rec[i].kind == (uint8_t)AM_BUS_TRACE_CYCLE && rec[i].is_write && (rec[i].address & 0x00FFFFFFu) == CIAA_SDR) {
            anchor = rec[i].cck;
            found = 1;
        }
    }
    CHECK(found && (anchor % AM_TIMING_E_PERIOD_CCK) == 0u,
          "the write's transfer is at an E anchor (cck %llu, an E tick: cck mod %u == 0)", (unsigned long long)anchor,
          (unsigned)AM_TIMING_E_PERIOD_CCK);
    for (i = 0u; i < 400u && sp_cck == 0u; i++) {
        if (!elapse(m, 1u)) {
            break;
        }
        if ((R0561_EXACT_A(m).icr_data & AM_CIA_ICR_SP) != 0u) {
            sp_cck = m->timing.cck;
        }
    }
    /* enter_one_cck advances the clock first and then ticks the chipset, whose E tick runs at every CCK with cck % 5 == 0,
     * before that CCK's CPU transfer (Ref am_chipset.c:10455-10469; am_bus.c's enter_one_cck). So the anchor's own E tick
     * preceded the write, and the 16 counted underflows are the E ticks at anchor + 5, ..., anchor + 80: after the CCK whose
     * tick is anchor + 80 the clock reads anchor + 80. B-M1 (15) would read anchor + 75; counting the anchor's own underflow
     * would read anchor + 75 too. */
    CHECK(sp_cck == anchor + 16u * AM_TIMING_E_PERIOD_CCK,
          "*** T-B11: SP is raised by the E tick at anchor + 16 x 5 (the clock reads %llu, expected %llu)",
          (unsigned long long)sp_cck, (unsigned long long)(anchor + 16u * AM_TIMING_E_PERIOD_CCK));
    free(m);
}

int main(void)
{
    printf("R0565 B - the CIA serial port's output mode (ADR-0022 A2), %s\n", TREE_NAME);
    t_b1();
    t_b2();
    t_b3();
    t_b4();
    t_b5();
    t_b6();
    t_b7_unit();
    t_b9();
    t_b12();
    t_b7_machine();
    t_b11();
    printf("T-B10: the invariant after every CIA call\n");
    CHECK(g_invariant_bad == 0, "T-B10: sdr_out_left != 0 implies CRA SPMODE, after every call (%d violations)", g_invariant_bad);
    return r0565_finish("test_games_b_cia_output");
}
