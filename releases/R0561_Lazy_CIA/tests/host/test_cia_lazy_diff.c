/*
 * R0561 - T2, THE CIA DIFFERENTIAL HARNESS (ADR-0022 Amendment A1 D8 T2,
 * RATIFIED by Francesco 2026-11-15: "R0561: ratifico; Q1 a; Q2 a; Q3 b;
 * Q4 a"; R0559's Q1 a carried: the harness against the Frozen Reference is
 * mandatory). Written BEFORE am_chipset_tick was touched (D8), from the Gate 0
 * scratch harness (docs/research/r0561_lazy_cia/evidence/tools/cia_diff.c,
 * revision 2, read, not copied verbatim).
 *
 * ONE SOURCE, THREE BUILDS:
 *   - plain, against aminds_machine (A1): the exact CIAs are read through
 *     am_chipset_cia_exact (O8), and invariants 1-5 of D2 are asserted AS
 *     STATED at every observation, each with its own counter;
 *   - with R0561_TREE_REFERENCE, against aminds_reference (the Frozen
 *     Reference, which steps every E tick: the stored CIAs are the model's);
 *   - with R0561_PRE_A1, against the UNCHANGED machine (the tests-first run:
 *     the unchanged header has neither the entries nor the two fields, so the
 *     stored CIAs are read and the invariants are not evaluated).
 * Each build writes a TRACE (every observation's record folded, in order,
 * into a running FNV-1a 64 chain; the chain written every 65,536
 * observations and at every seed's end). run_cia_diff.sh compares the traces
 * byte for byte (cmp).
 *
 * THE RECORD (one per observation): the observation's kind; the EXACT state
 * of both CIAs (whole am_cia_t bytes); INTREQ, INTENA, the IPL; the two /IRQ
 * lines' latch copies (irq_prev_a/b); the clock (cck); the drive's motor,
 * pins and word; the drive's pin read, am_chipset_disk_drive_pins (O4),
 * AT EVERY OBSERVATION (O4 is exact whoever calls it, not only right after
 * the PRB/DDRB write that today's callers follow: M17); and, after a read,
 * the byte read.
 *
 * THE OBSERVATIONS (D8 T2, D7.3): after EVERY colour clock (one at a time,
 * am_bus_elapse(1)), after every CPU-cycle READ and WRITE of every register of
 * both CIAs (am_memory_read8/write8: the timed bus path, am_memory.c's sites
 * O2/O3 included), after every keyboard-seam event (am_cia_serial_input),
 * every FLAG (am_chipset_disk_index), every INTREQ/INTENA write, right after
 * every am_chipset_reset (the RESET instruction's path, no timing rewind),
 * every am_machine_reset (which rewinds the timing) and am_machine_init.
 *
 * THE INVARIANTS (A1 build only), D2 as stated, each counted:
 *   I1 every skipped E tick moves one from left to debt (an E clock with
 *      left > 0 before it); an evaluated E tick (left == 0 before it) leaves
 *      debt 0; a colour clock that is not an E clock, a serial, FLAG,
 *      INTREQ/INTENA event changes neither; a CPU read or write leaves
 *      debt == 0 (the access's own E-synchronised clocks run inside the call,
 *      so "left unchanged" at O2 is not observable from outside it: D8 T2's
 *      stated form); O7 leaves (0, 0); across am_machine_reset the tracker is
 *      based at (0, 0) at the chipset reset and the reset sequence's own E
 *      ticks give the value on return ((3, 252) while the sequence ends at
 *      cck 20: D2 invariant 5's text);
 *   I2 left < H, H DEFINED INDEPENDENTLY of am_cia_horizon: the first tick, by
 *      stepping a copy of the EXACT CIA with the reference am_cia_e_tick, on
 *      which an enabled source underflows or an enabled Timer B, running and
 *      chained to Timer A, is fed (UINT32_MAX when none within 2 x CAP + 2);
 *      [R0561's rebase onto main, 2026-12-07 (ADR-0022 Amendment A2, R0565,
 *      A2.5's dependency sentence): or on which Timer A underflows while an
 *      output-mode transmission is running (sdr_out_left != 0 before the
 *      tick) and SP is enabled - the 16th such underflow raises SP through
 *      icr_raise, which moves /IRQ; releases/R0561_Lazy_CIA/docs/
 *      rebase_record.txt];
 *   I3 debt <= 255 and left <= 255 (the ratified cap, a literal here: a cap
 *      raised in the header must not move the test's bound, M16);
 *   I4 each CIA's stored irq_line equals its exact irq_line;
 *   I5 right after every bare am_chipset_reset and after am_machine_init both
 *      fields are 0 and both CIAs equal am_cia_init's state.
 * Beside them (D3's text, not D2's): after an evaluated E tick, and after a
 * CPU write that left debt 0, left equals min(H - 1, 255) (the arm formula).
 *
 * THE PROGRAMS. Family R: random programs at a per-seed gap family (one
 * event per few clocks to one per 40,000), latches 0-65,535 (small ones
 * dominate), CRA/CRB over run, one-shot, LOAD, PBON, toggle, pulse, the
 * Timer-B chain (INMODE 10, 11), ALARM, SPMODE; ICR masks set and cleared bit
 * by bit; PB6/PB7 reads; TOD and alarm writes; a diskette in the drive.
 * Family D: the same at one event every few clocks. Family L (the long gap,
 * D8 T2): after setup (CIA-A Timer A latch $FFFF running with its interrupt
 * ENABLED, CIA-B Timer A latch 0 running DISABLED, an underflow on every E
 * tick), no CIA write for more than 4 x CAP E ticks, then a short burst of
 * reads, then another gap: the cap is reached and a 255-tick debt full of
 * underflows is paid at once.
 *
 * usage: test_cia_lazy_diff <R|D|L> <seed0> <nseeds> <cck_per_seed> <trace>
 * Exit 0 iff the run completed and (A1) no invariant was violated and the L
 * family reached the cap in every seed.
 *
 * BARE-METAL TARGET VALIDATION is not performed here; it is Francesco's.
 */
#include "aminds/am_machine.h"
#include "aminds/am_bus.h"
#include "aminds/am_cia.h"
#include "aminds/am_chipset.h"
#include "aminds/am_memory.h"
#include "aminds/am_drive.h"
#include "aminds/am_disk_medium.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#if defined(R0561_TREE_REFERENCE) || defined(R0561_PRE_A1)
#define R0561_LAZY 0
#else
#define R0561_LAZY 1
#endif
#define CAP 255u                       /* the ratified cap (A1 D2), a literal */
#define CIAA_REG(r) (0x00BFE001u + ((uint32_t)(r) << 8))
#define CIAB_REG(r) (0x00BFD000u + ((uint32_t)(r) << 8))

static const unsigned char k_rom[10] = {0, 0, 3, 0, 0, 0, 1, 0, 0x5A, 0xA5};
static am_machine_t g_m;
static am_disk_medium_t g_med;
static uint64_t g_rng, g_h, g_nobs_seed;
static FILE *g_out;
static unsigned g_seed;

static uint32_t rnd(void) { g_rng = g_rng * 6364136223846793005ULL + 1442695040888963407ULL; return (uint32_t)(g_rng >> 33); }
static uint64_t fnv(uint64_t h, const void *p, size_t n) { const unsigned char *b = (const unsigned char *)p; while (n--) { h = (h ^ *b++) * 1099511628211ULL; } return h; }

/* counters */
static uint64_t c_obs, c_ticks, c_wr, c_rd, c_rst_m, c_rst_c, c_ser, c_flag, c_intw, c_irq_clocks, c_irq_rise, c_pulse_obs, c_chain_obs, c_oneshot_obs;
static uint8_t g_prev_irq;
#if R0561_LAZY
static uint64_t v_i[5], v_arm, n_i5, n_mr, n_mr_init, n_hrecomp, n_armchk;
static uint64_t c_stale, c_debt_obs, c_cap_obs, c_eval, c_eval_paid, c_acc_paid, c_rd_deferred, c_dis_uf, c_chain_feed, c_os_stop, c_pbon_pulse_rd;
static uint32_t max_debt, max_left, l_debt, l_left, g_hc;
static int have_l, have_hc, have_pe, seed_cap;
static unsigned n_seeds_cap;
static am_cia_t g_pe[2];
#endif

static void exact2(am_cia_t *a, am_cia_t *b)
{
#if R0561_LAZY
    (void)am_chipset_cia_exact(&g_m.chipset, 0u, a);
    (void)am_chipset_cia_exact(&g_m.chipset, 1u, b);
#else
    memcpy(a, &g_m.chipset.cia_a, sizeof *a);
    memcpy(b, &g_m.chipset.cia_b, sizeof *b);
#endif
}

#if R0561_LAZY
static int b_chained(uint8_t crb) { uint8_t m = (uint8_t)(crb & AM_CIA_CRB_INMODE_MASK); return m == AM_CIA_CRB_INMODE_TA || m == AM_CIA_CRB_INMODE_CNT_TA; }

/* I2's H for one CIA, independent of am_cia_horizon: step a COPY of the exact CIA with the reference tick */
static uint32_t h_indep_one(const am_cia_t *e)
{
    am_cia_t c = *e;
    uint32_t n;
    for (n = 1u; n <= 2u * CAP + 2u; n++) {
        int b_run = (c.crb & AM_CIA_CR_START) != 0u, b_ch = b_chained(c.crb);
        int sp_run = c.sdr_out_left != 0u;   /* R0561's rebase: R0565's output mode (A2.2) */
        (void)am_cia_e_tick(&c);
        if (c.ta.pb_pulse != 0u && sp_run && (c.icr_mask & AM_CIA_ICR_SP) != 0u) { return n; }
        if (c.ta.pb_pulse != 0u && (c.icr_mask & AM_CIA_ICR_TA) != 0u) { return n; }
        if (c.tb.pb_pulse != 0u && (c.icr_mask & AM_CIA_ICR_TB) != 0u) { return n; }
        if (c.ta.pb_pulse != 0u && b_run && b_ch && (c.icr_mask & AM_CIA_ICR_TB) != 0u) { return n; }
    }
    return UINT32_MAX;
}
static uint32_t arm_formula(uint32_t h) { return (h - 1u < CAP) ? h - 1u : CAP; }

/* kinds: 0 colour clock, 1 CPU read, 2 CPU write, 3 bare am_chipset_reset, 4 other event, 5 am_machine_reset, 6 am_machine_init */
static void inv(int kind, const am_cia_t *ea, const am_cia_t *eb)
{
    const am_chipset_t *c = &g_m.chipset;
    uint32_t d = c->cia_lazy_debt, l = c->cia_lazy_left;
    int skipped = 0, same = 0, evald = 0, recompute = 1;

    if (d > max_debt) { max_debt = d; }
    if (l > max_left) { max_left = l; }
    if (d >= CAP) { seed_cap = 1; }
    if (kind == 3 || kind == 6) {
        am_cia_t fresh;
        (void)am_cia_init(&fresh);
        n_i5++;
        if (d != 0u || l != 0u) { v_i[0]++; }                                     /* I1's O7 */
        if (d != 0u || l != 0u || memcmp(&c->cia_a, &fresh, sizeof fresh) != 0 || memcmp(&c->cia_b, &fresh, sizeof fresh) != 0) { v_i[4]++; }
        have_l = 0;
    } else if (kind == 5) {
        /* the tracker based at (0, 0) at the chipset reset: the sequence's first E tick is evaluated and arms CAP (both timers stopped),
         * each further one moves one from left to debt: e E ticks give (e - 1, CAP - (e - 1)) */
        uint32_t e = (uint32_t)(g_m.timing.cck / 5u), xd = e > 0u ? e - 1u : 0u, xl = e > 0u ? CAP - xd : 0u;
        am_cia_t fresh;
        (void)am_cia_init(&fresh);
        n_mr++;
        if (d != xd || l != xl) { v_i[0]++; }
        if (memcmp(ea, &fresh, sizeof fresh) == 0 && memcmp(eb, &fresh, sizeof fresh) == 0) { n_mr_init++; }
        have_l = 0;
    } else if (kind == 4) {
        if (have_l && (d != l_debt || l != l_left)) { v_i[0]++; }
    } else if (kind == 1 || kind == 2) {
        if (d != 0u) { v_i[0]++; }
        if (have_l && l_debt != 0u) { c_acc_paid++; }
    } else if (kind == 0 && have_l) {
        if (g_m.timing.cck % 5u != 0u) {
            same = 1;
            if (d != l_debt || l != l_left) { v_i[0]++; }
        } else if (l_left != 0u) {
            skipped = 1;
            if (d != l_debt + 1u || l + 1u != l_left) { v_i[0]++; }
        } else {
            evald = 1;
            c_eval++;
            if (l_debt != 0u) { c_eval_paid++; }
            if (d != 0u) { v_i[0]++; }
        }
    }
    /* coverage of what a SKIPPED tick did (every skipped tick is one on which no enabled source underflows) */
    if (skipped && have_pe) {
        const am_cia_t *ee[2] = { ea, eb };
        unsigned i;
        for (i = 0u; i < 2u; i++) {
            const am_cia_t *p = &g_pe[i], *e = ee[i];
            c_dis_uf += (uint64_t)(e->ta.pb_pulse != 0u) + (uint64_t)(e->tb.pb_pulse != 0u);
            if (e->ta.pb_pulse != 0u && (p->crb & AM_CIA_CR_START) != 0u && b_chained(p->crb)) { c_chain_feed++; }
            if (((p->cra & AM_CIA_CR_START) != 0u && (e->cra & AM_CIA_CR_START) == 0u)
                    || ((p->crb & AM_CIA_CR_START) != 0u && (e->crb & AM_CIA_CR_START) == 0u)) { c_os_stop++; }
        }
    }
    /* I2, H cached across pure skipped ticks (it falls by one) and clocks that are not E clocks, recomputed at every other observation */
    if (kind == 0 && have_hc && skipped) { if (g_hc != UINT32_MAX) { g_hc--; } recompute = 0; }
    else if (kind == 0 && have_hc && same) { recompute = 0; }
    if (recompute) { uint32_t ha = h_indep_one(ea), hb = h_indep_one(eb); g_hc = ha < hb ? ha : hb; have_hc = 1; n_hrecomp++; }
    if (g_hc != UINT32_MAX && l >= g_hc) { v_i[1]++; }
    /* the arm formula (D3), after an evaluated tick and after a write that left debt 0 */
    if (evald || (kind == 2 && d == 0u)) { n_armchk++; if (l != arm_formula(g_hc)) { v_arm++; } }
    /* I3 */
    if (d > CAP || l > CAP) { v_i[2]++; }
    /* I4 */
    if (c->cia_a.irq_line != ea->irq_line || c->cia_b.irq_line != eb->irq_line) { v_i[3]++; }
    l_debt = d; l_left = l; have_l = 1;
    g_pe[0] = *ea; g_pe[1] = *eb; have_pe = 1;
}
#endif

static void emit_maybe(void)
{
    if ((++g_nobs_seed & 0xFFFFu) == 0u) {
        fprintf(g_out, "S %u O %llu %016llx\n", g_seed, (unsigned long long)g_nobs_seed, (unsigned long long)g_h);
    }
}

static void observe(int kind)
{
    am_cia_t ea, eb;
    uint8_t lvl = 0u, irq, k8 = (uint8_t)kind;
    const am_drive_t *d = g_m.bus.drive;

    exact2(&ea, &eb);
#if R0561_LAZY
    if (memcmp(&ea, &g_m.chipset.cia_a, sizeof ea) != 0 || memcmp(&eb, &g_m.chipset.cia_b, sizeof eb) != 0) { c_stale++; }
    if (g_m.chipset.cia_lazy_debt != 0u) { c_debt_obs++; }
    if (g_m.chipset.cia_lazy_debt >= CAP) { c_cap_obs++; }
#endif
    irq = (uint8_t)(ea.irq_line | (uint8_t)(eb.irq_line << 1));
    if ((irq & (uint8_t)~g_prev_irq) != 0u) { c_irq_rise++; }
    g_prev_irq = irq;
    if ((ea.ta.pb_pulse | ea.tb.pb_pulse | eb.ta.pb_pulse | eb.tb.pb_pulse) != 0u) { c_pulse_obs++; }
    if (((ea.crb | eb.crb) & 0x41u) == 0x41u || ((ea.crb | eb.crb) & 0x61u) == 0x61u) { c_chain_obs++; }
    if ((ea.cra & 0x09u) == 0x09u || (eb.cra & 0x09u) == 0x09u || (ea.crb & 0x09u) == 0x09u || (eb.crb & 0x09u) == 0x09u) { c_oneshot_obs++; }
    g_h = fnv(g_h, &k8, 1);
    g_h = fnv(g_h, &ea, sizeof ea);
    g_h = fnv(g_h, &eb, sizeof eb);
    g_h = fnv(g_h, &g_m.chipset.intreq, sizeof g_m.chipset.intreq);
    g_h = fnv(g_h, &g_m.chipset.intena, sizeof g_m.chipset.intena);
    (void)am_chipset_ipl(&g_m.chipset, &lvl);
    g_h = fnv(g_h, &lvl, 1);
    g_h = fnv(g_h, &g_m.chipset.irq_prev_a, 1);
    g_h = fnv(g_h, &g_m.chipset.irq_prev_b, 1);
    g_h = fnv(g_h, &g_m.timing.cck, sizeof g_m.timing.cck);
    if (d != NULL) { g_h = fnv(g_h, &d->motor, 1); g_h = fnv(g_h, &d->prev_pins, 1); g_h = fnv(g_h, &d->word, sizeof d->word); }
    {   uint8_t pins = am_chipset_disk_drive_pins(&g_m.chipset);     /* O4 at every observation: a non-mutating reader */
        g_h = fnv(g_h, &pins, 1); }
    c_obs++;
    emit_maybe();
#if R0561_LAZY
    inv(kind, &ea, &eb);
#endif
}

static void rd(uint32_t addr)
{
    uint8_t v = 0xEEu;
#if R0561_LAZY
    {   /* coverage: the read register's value, stored against exact, just before the access */
        am_cia_t s, e;
        uint8_t vs = 0u, ve = 0u, r = (uint8_t)((addr >> 8) & 0x0Fu);
        unsigned which = (addr & 1u) ? 0u : 1u;
        memcpy(&s, which == 0u ? &g_m.chipset.cia_a : &g_m.chipset.cia_b, sizeof s);
        (void)am_chipset_cia_exact(&g_m.chipset, which, &e);
        (void)am_cia_read(&s, r, &vs);
        (void)am_cia_read(&e, r, &ve);
        if (vs != ve) { c_rd_deferred++; }
        if (r == AM_CIA_REG_PRB && (((e.cra & (AM_CIA_CR_PBON | AM_CIA_CR_OUTMODE)) == AM_CIA_CR_PBON && e.ta.pb_pulse != 0u)
                                     || ((e.crb & (AM_CIA_CR_PBON | AM_CIA_CR_OUTMODE)) == AM_CIA_CR_PBON && e.tb.pb_pulse != 0u))) {
            c_pbon_pulse_rd++;
        }
    }
#endif
    (void)am_memory_read8(&g_m.memory, addr, &v);
    g_h = fnv(g_h, &v, 1);
    c_rd++;
    observe(1);
}

static void wr(uint32_t addr, uint8_t v)
{
    (void)am_memory_write8(&g_m.memory, addr, v);
    c_wr++;
    observe(2);                                                    /* O4 is read in observe(), right after the write too (ADR-0061 A1 P1/P2) */
}

static void tick1(void)
{
    (void)am_bus_elapse(&g_m.bus, 1u, &g_m.memory);
    c_ticks++;
    if ((g_m.chipset.cia_a.irq_line | g_m.chipset.cia_b.irq_line) != 0u) { c_irq_clocks++; }
    observe(0);
}

static const uint8_t k_cr_pool[] = { 0x00u, 0x01u, 0x09u, 0x11u, 0x19u, 0x03u, 0x07u, 0x0Bu, 0x0Fu, 0x13u, 0x1Bu, 0x17u, 0x1Fu, 0x41u, 0x49u,
                                     0x21u, 0x61u, 0x81u, 0x01u, 0x01u, 0x09u, 0x59u, 0x41u, 0x20u, 0x40u, 0x43u, 0x47u, 0x63u, 0xC1u, 0x05u };

static void rnd_write(void)
{
    int a = (rnd() & 1u) != 0u;
    uint32_t r = rnd() % 16u, k = rnd() % 100u;
    uint8_t v = (uint8_t)rnd();
    if (k < 22u) {               /* latches: small ones dominate, the full 0..65,535 reachable */
        r = 4u + (rnd() & 3u);
        v = (rnd() % 5u == 0u) ? (uint8_t)rnd() : (uint8_t)(rnd() % (((r & 1u) != 0u) ? 1u + (rnd() % 3u) : 40u));
    } else if (k < 50u) {        /* CRA / CRB */
        r = (rnd() & 1u) ? 0xEu : 0xFu;
        v = k_cr_pool[rnd() % (sizeof k_cr_pool)];
    } else if (k < 62u) {        /* ICR mask, set and cleared bit by bit (and now and then all) */
        uint32_t q = rnd() % 4u;
        r = 0xDu;
        v = (q == 0u) ? (uint8_t)((rnd() & 1u) ? 0x9Fu : 0x1Fu) : (uint8_t)(((rnd() & 1u) ? 0x80u : 0x00u) | (1u << (rnd() % 5u)));
    } else if (k < 68u) {        /* PRB / DDRB: the drive-pin events */
        r = 1u + 2u * (rnd() & 1u);
    } else if (k < 72u) {        /* TOD / alarm */
        r = 8u + (rnd() % 3u);
        v = (uint8_t)(rnd() % 4u);
    }
    wr(a ? CIAA_REG(r) : CIAB_REG(r), v);
}

/* R0561's rebase: family S's SDR write (an output-mode transmission starts, or a byte goes pending, when SPMODE = 1; A2.2), now and then
 * a CRA write that keeps or leaves output mode (CC-44) and a mask write that keeps SP enabled with or without TA */
static void sdr_write(void)
{
    uint32_t base = (rnd() % 4u == 0u) ? CIAB_REG(0) : CIAA_REG(0), k = rnd() % 10u;
    if (k < 7u) { wr(base + ((uint32_t)AM_CIA_REG_SDR << 8), (uint8_t)rnd()); }
    else if (k < 9u) { wr(base + ((uint32_t)AM_CIA_REG_CRA << 8), (rnd() % 3u == 0u) ? 0x11u : 0x51u); }
    else { wr(base + ((uint32_t)AM_CIA_REG_ICR << 8), (rnd() & 1u) ? 0x88u : 0x01u); }
}

static void rnd_read(void)
{
    uint32_t r = rnd() % 16u, k = rnd() % 100u;
    if (k < 50u) { r = 4u + (rnd() & 3u); }
    else if (k < 70u) { r = 0xDu; }
    else if (k < 80u) { r = (rnd() & 1u) ? 0xEu : 0xFu; }
    else if (k < 90u) { r = 1u; }
    rd((rnd() & 1u) ? CIAA_REG(r) : CIAB_REG(r));
}

static void machine_reset(void)
{
    (void)am_machine_reset(&g_m);
    c_rst_m++;
    observe(5);
    (void)am_machine_disk_insert(&g_m, &g_med);
    observe(4);
}

static void chip_reset(void)
{
    (void)am_chipset_reset(&g_m.chipset);
    c_rst_c++;
    observe(3);
}

static void custom_irq_write(void)
{
    uint8_t which = (rnd() & 1u) ? (uint8_t)AM_CHIPSET_CUSTOM_INTREQ : (uint8_t)AM_CHIPSET_CUSTOM_INTENA;
    uint16_t v = (uint16_t)((rnd() & 1u) ? 0x8000u : 0u) | (uint16_t)((rnd() & 1u) ? 0x0008u : 0x2000u) | (uint16_t)((rnd() % 4u == 0u) ? 0x4000u : 0u);
    (void)am_chipset_custom_write(&g_m.chipset, which, v);
    c_intw++;
    observe(4);
}

static int start_seed(void)
{
    memset(&g_m, 0, sizeof g_m);
    if (am_machine_init(&g_m) != AM_OK) { return 0; }
#if R0561_LAZY
    have_l = 0; have_hc = 0; have_pe = 0;
#endif
    observe(6);
    if (am_memory_load_rom(&g_m.memory, k_rom, sizeof k_rom) != AM_OK) { return 0; }
    if (am_machine_reset(&g_m) != AM_OK) { return 0; }
    c_rst_m++;
    observe(5);
    (void)am_machine_disk_insert(&g_m, &g_med);
    observe(4);
    wr(CIAA_REG(AM_CIA_REG_DDRA), 0x03u);          /* dismiss the overlay as a program would */
    (void)am_chipset_custom_write(&g_m.chipset, (uint8_t)AM_CHIPSET_CUSTOM_INTENA, (uint16_t)0xC008u | 0x2000u);   /* INTEN, PORTS, EXTER */
    observe(4);
    return 1;
}

int main(int argc, char **argv)
{
    char fam;
    unsigned seed0, nseeds, s;
    uint64_t ncck, grand = 1469598103934665603ULL;
    int bad = 0;
    size_t q;

    if (argc < 6) { fprintf(stderr, "usage: %s <R|D|L|S> <seed0> <nseeds> <cck_per_seed> <trace>\n", argv[0]); return 2; }
    fam = argv[1][0];
    seed0 = (unsigned)strtoul(argv[2], NULL, 10);
    nseeds = (unsigned)strtoul(argv[3], NULL, 10);
    ncck = strtoull(argv[4], NULL, 10);
    if (fam != 'R' && fam != 'D' && fam != 'L' && fam != 'S') { return 2; }
    g_out = fopen(argv[5], "w");
    if (g_out == NULL) { return 2; }
    for (q = 0u; q < sizeof g_med.bytes; q++) { g_med.bytes[q] = (unsigned char)((q * 2654435761u) >> 13); }
    for (s = 0u; s < nseeds; s++) {
        uint64_t t0 = 0u;
        uint32_t gap_mode;
        g_seed = seed0 + s;
        g_rng = (uint64_t)(g_seed + (fam == 'R' ? 0u : fam == 'D' ? 1000000u : fam == 'L' ? 2000000u : 3000000u)) * 0x9E3779B97F4A7C15ULL + 12345u;
        g_h = 1469598103934665603ULL;
        g_nobs_seed = 0u;
#if R0561_LAZY
        seed_cap = 0;
#endif
        if (!start_seed()) { fprintf(stderr, "seed %u: the machine refused init or reset\n", g_seed); return 3; }
        gap_mode = rnd() % 4u;
        if (fam == 'L') {
            /* CIA-A Timer A: latch $FFFF, running, ENABLED; CIA-B Timer A: latch 0, running, DISABLED (an underflow every E tick) */
            wr(CIAA_REG(AM_CIA_REG_TALO), 0xFFu); wr(CIAA_REG(AM_CIA_REG_TAHI), 0xFFu); wr(CIAA_REG(AM_CIA_REG_ICR), 0x81u); wr(CIAA_REG(AM_CIA_REG_CRA), 0x11u);
            wr(CIAB_REG(AM_CIA_REG_TALO), 0x00u); wr(CIAB_REG(AM_CIA_REG_TAHI), 0x00u); wr(CIAB_REG(AM_CIA_REG_ICR), 0x1Fu); wr(CIAB_REG(AM_CIA_REG_CRA), 0x11u);
            if ((rnd() & 1u) != 0u) {   /* and half the seeds also run CIA-B Timer B chained to it, disabled: chain feeds on every tick */
                wr(CIAB_REG(AM_CIA_REG_TBLO), (uint8_t)(rnd() % 7u)); wr(CIAB_REG(AM_CIA_REG_TBHI), 0x00u); wr(CIAB_REG(AM_CIA_REG_CRB), 0x51u);
            }
        }
        if (fam == 'S') {
            /* R0561's rebase (ADR-0022 A2, R0565): BOTH CIAs in serial OUTPUT mode on Timer A (START, SPMODE; continuous or one-shot), a
             * small latch, SP ENABLED and Timer A DISABLED in the mask - the state in which a Timer A underflow the horizon skipped
             * could complete a transmission and move /IRQ. The R family's writes still run (they move CRA, the mask and the latches). */
            unsigned i;
            for (i = 0u; i < 2u; i++) {
                uint32_t base = i ? CIAB_REG(0) : CIAA_REG(0);
                wr(base + ((uint32_t)AM_CIA_REG_TALO << 8), (uint8_t)(1u + rnd() % 40u)); wr(base + ((uint32_t)AM_CIA_REG_TAHI << 8), 0x00u);
                wr(base + ((uint32_t)AM_CIA_REG_ICR << 8), 0x7Fu); wr(base + ((uint32_t)AM_CIA_REG_ICR << 8), 0x88u);
                wr(base + ((uint32_t)AM_CIA_REG_CRA << 8), (rnd() % 4u == 0u) ? 0x59u : 0x51u);
            }
        }
        while (t0 < ncck) {
            uint32_t op = rnd() % 1000u, gap, g;
            if (fam == 'L') {
                /* a gap of more than 4 x CAP E ticks (5,100 colour clocks) with no CIA write, then a burst of reads */
                gap = 6000u + rnd() % 60000u;
                for (g = 0u; g < gap && t0 < ncck; g++, t0++) { tick1(); }
                for (g = rnd() % 6u; g > 0u && t0 < ncck; g--, t0++) {
                    uint32_t r = (rnd() & 1u) ? (4u + (rnd() & 3u)) : ((rnd() & 1u) ? 1u : 0xEu);
                    rd((rnd() & 1u) ? CIAA_REG(r) : CIAB_REG(r));
                    tick1();
                }
                continue;
            }
            switch (fam == 'D' ? 0u : gap_mode) {
            case 0:  gap = rnd() % 12u; break;
            case 1:  gap = rnd() % 200u; break;
            case 2:  gap = rnd() % 3000u; break;
            default: gap = (rnd() % 8u == 0u) ? rnd() % 40000u : rnd() % 50u; break;
            }
            if (fam == 'S' && op < 250u) { sdr_write(); }
            else if (op < 550u) { rnd_write(); }
            else if (op < 790u) { rnd_read(); }
            else if (op < 840u) { uint32_t kk = rnd(); (void)am_cia_serial_input(&g_m.chipset.cia_a, (int)(kk & 1u), (int)((kk >> 1) & 1u)); c_ser++; observe(4); }
            else if (op < 870u) { (void)am_chipset_disk_index(&g_m.chipset); c_flag++; observe(4); }
            else if (op < 880u) { custom_irq_write(); }
            else if (op < 884u) { chip_reset(); }
            else if (op < 887u) { machine_reset(); wr(CIAA_REG(AM_CIA_REG_DDRA), 0x03u); }
            for (g = 0u; g < gap && t0 < ncck; g++, t0++) { tick1(); }
            t0++;
        }
        fprintf(g_out, "SEED %u END %016llx\n", g_seed, (unsigned long long)g_h);
        grand = fnv(grand, &g_h, sizeof g_h);
#if R0561_LAZY
        if (seed_cap) { n_seeds_cap++; }
        if (fam == 'L' && !seed_cap) { printf("  [FAIL] L seed %u: the cap (a debt of 255) was never reached\n", g_seed); bad = 1; }
#endif
    }
    fprintf(g_out, "GRAND %016llx\n", (unsigned long long)grand);
    fclose(g_out);
    printf("tree: %s; family %c, seeds %u..%u, %llu colour clocks each\n",
#if defined(R0561_TREE_REFERENCE)
           "the Frozen Reference",
#elif defined(R0561_PRE_A1)
           "the unchanged machine (pre-A1)",
#else
           "the machine (A1)",
#endif
           fam, seed0, seed0 + nseeds - 1u, (unsigned long long)ncck);
    printf("grand %016llx\n", (unsigned long long)grand);
    printf("coverage: observations %llu; colour clocks %llu; CPU writes %llu; CPU reads %llu; am_machine_reset %llu; am_chipset_reset %llu; serial %llu; FLAG %llu; "
           "INTREQ/INTENA writes %llu; clocks with an /IRQ high %llu; /IRQ rises %llu; pulse-high observations %llu; chain-mode observations %llu; "
           "one-shot-running observations %llu\n",
           (unsigned long long)c_obs, (unsigned long long)c_ticks, (unsigned long long)c_wr, (unsigned long long)c_rd, (unsigned long long)c_rst_m,
           (unsigned long long)c_rst_c, (unsigned long long)c_ser, (unsigned long long)c_flag, (unsigned long long)c_intw, (unsigned long long)c_irq_clocks,
           (unsigned long long)c_irq_rise, (unsigned long long)c_pulse_obs, (unsigned long long)c_chain_obs, (unsigned long long)c_oneshot_obs);
#if R0561_LAZY
    printf("lazy: observations with stored != exact %llu; with a debt %llu; at the cap %llu; max debt %u; max left %u; seeds that reached the cap %u of %u\n",
           (unsigned long long)c_stale, (unsigned long long)c_debt_obs, (unsigned long long)c_cap_obs, max_debt, max_left, n_seeds_cap, nseeds);
    printf("lazy: evaluated E ticks %llu (paying a debt %llu); CPU accesses that paid a debt %llu; reads of a register whose stored and exact values differed %llu; "
           "PBON pulse-mode PRB reads with the pulse high %llu; skipped ticks that were a disabled source's underflow %llu; chain feeds inside a skipped tick %llu; "
           "one-shot stops inside a skipped tick %llu\n",
           (unsigned long long)c_eval, (unsigned long long)c_eval_paid, (unsigned long long)c_acc_paid, (unsigned long long)c_rd_deferred,
           (unsigned long long)c_pbon_pulse_rd, (unsigned long long)c_dis_uf, (unsigned long long)c_chain_feed, (unsigned long long)c_os_stop);
    printf("checks: I5 %llu (after bare chipset resets and am_machine_init); I1 across am_machine_reset %llu (the exact CIAs equal am_cia_init's state at %llu); "
           "H recomputed %llu; arm formula %llu\n",
           (unsigned long long)n_i5, (unsigned long long)n_mr, (unsigned long long)n_mr_init, (unsigned long long)n_hrecomp, (unsigned long long)n_armchk);
    printf("invariant violations: I1 %llu, I2 %llu, I3 %llu, I4 %llu, I5 %llu; D3 arm formula %llu\n",
           (unsigned long long)v_i[0], (unsigned long long)v_i[1], (unsigned long long)v_i[2], (unsigned long long)v_i[3], (unsigned long long)v_i[4],
           (unsigned long long)v_arm);
    if (v_i[0] | v_i[1] | v_i[2] | v_i[3] | v_i[4] | v_arm) { bad = 1; }
    if (n_mr_init != n_mr) { printf("  [FAIL] after am_machine_reset the exact CIAs differ from am_cia_init's state %llu times\n", (unsigned long long)(n_mr - n_mr_init)); bad = 1; }
    printf("%s\n", bad ? "R0561 T2 CANDIDATE: FAIL" : "R0561 T2 CANDIDATE: invariants hold");
#endif
    return bad ? 1 : 0;
}
