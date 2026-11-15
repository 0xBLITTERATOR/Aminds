/* R0561 Gate 0 scratch harness, REVISION 2 (Gate 2 attempt 1's B2, C2, C10, C11): invariant 5 has its own counter (vi[4]) and is checked right after every bare
 * am_chipset_reset (the RESET instruction's path) and after am_machine_init; across am_machine_reset invariant 1 is checked against the value the reset sequence's
 * own E ticks give (observation kind 5, the tracker based at (0, 0)); invariant 2's H is defined INDEPENDENTLY of am_cia_horizon (the first tick, found by stepping a
 * copy of the exact CIA with the reference am_cia_e_tick, on which an enabled source underflows or an enabled Timer B is fed); the coverage counts the deferred
 * (skipped) ticks that were underflows of disabled sources, chain feeds and one-shot stops.
 * R0561 Gate 0 scratch harness (NOT repository tooling; the release's T2 is specified in the draft ADR's D8): a machine-level differential test of the CIAs.
 * One source, built twice: against aminds_machine (the candidate, -DR0561_LAZY: the exact CIA state is read through a non-mutating exact view = a copy
 * advanced by the debt) and against aminds_reference (the Frozen Reference, which steps every E tick). A seeded random program of CPU-cycle reads and writes of
 * every CIA register (am_memory_read8/write8: the timed bus path, memory.c's observation sites included), of idle colour clocks one at a time, of the keyboard seam
 * (am_cia_serial_input), of the FLAG event (am_chipset_disk_index), of machine resets (am_machine_reset, which rewinds the timing) and of chipset resets
 * (am_chipset_reset: the RESET instruction's path, no timing rewind). The OBSERVER runs after EVERY colour clock, EVERY write/read/event and EVERY reset: it hashes the exact
 * state of both CIAs (whole struct bytes), INTREQ, the IPL, the two /IRQ lines and the clock into a running digest, per seed. The two digests are compared as text.
 * Invariants (candidate only) are asserted at each observation. usage: cia_diff <seed0> <nseeds> <cck_per_seed> [dense]
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include "aminds/am_machine.h"
#include "aminds/am_bus.h"
#include "aminds/am_cia.h"
#include "aminds/am_chipset.h"
#include "aminds/am_memory.h"
#include "aminds/am_drive.h"
#include "aminds/am_disk_medium.h"

#define CIAA_REG(r)  (0x00BFE001u + ((uint32_t)(r) << 8))
#define CIAB_REG(r)  (0x00BFD000u + ((uint32_t)(r) << 8))
static const unsigned char k_rom[10] = {0, 0, 3, 0, 0, 0, 1, 0, 0x5A, 0xA5};

static am_machine_t m;
static am_disk_medium_t med;
static uint64_t rng;
static uint32_t rnd(void) { rng = rng * 6364136223846793005ULL + 1442695040888963407ULL; return (uint32_t)(rng >> 33); }
static uint64_t fnv(uint64_t h, const void *p, size_t n) { const unsigned char *b = p; while (n--) h = (h ^ *b++) * 1099511628211ULL; return h; }
static uint64_t H;
static uint64_t viol, vi[8], cv_eval_ticks, cv_dis_uf, cv_chain_feed, cv_os_stop, n_i5_checks, n_rm_checks, n_h_recomp, n_obs, n_ticks, n_wr, n_rd, n_rst_m, n_rst_c, n_ev, n_irq_clocks, n_evl, n_pay_nonzero;
static uint32_t max_debt, max_left;
static uint64_t cv_motor, cv_stale, cv_irq_rise, cv_pulse, cv_chain, cv_oneshot, cv_cap, cv_pbon_read, cv_tb_bits, cv_pay_obs; static uint8_t prev_irq;
#ifndef R0561_CAP
#define R0561_CAP 255u
#endif

#ifdef R0561_LAZY
static void exact(const am_chipset_t *c, am_cia_t *a, am_cia_t *b)
{
    memcpy(a, &c->cia_a, sizeof *a); memcpy(b, &c->cia_b, sizeof *b);
#ifndef R0561_MUT14
    am_cia_advance(a, c->cia_lazy_debt); am_cia_advance(b, c->cia_lazy_debt);
#endif
}
#else
static void exact(const am_chipset_t *c, am_cia_t *a, am_cia_t *b) { memcpy(a, &c->cia_a, sizeof *a); memcpy(b, &c->cia_b, sizeof *b); }
#endif

static am_cia_t pea, peb; static int have_pe;      /* the previous observation's exact CIAs (coverage of what a skipped tick did) */
static uint32_t hc; static int have_hc;            /* invariant 2's H, defined independently of am_cia_horizon, cached across pure skipped ticks */
#ifdef R0561_LAZY
/* H of one CIA by stepping a copy with the REFERENCE tick: the 1-based index of the first tick on which an enabled source underflows (the timer's pb_pulse after the tick says so;
 * the mask is unchanged by ticks) or an enabled Timer B, running and chained to Timer A (INMODE 10/11), is fed by Timer A's underflow. UINT32_MAX when there is none within 2 x CAP + 2 ticks. */
static uint32_t h_indep_one(const am_cia_t *e)
{
    am_cia_t c = *e; uint32_t n; const uint32_t lim = 2u * R0561_CAP + 2u;
    for (n = 1u; n <= lim; n++) {
        int b_run = (c.crb & AM_CIA_CR_START) != 0u;
        int b_chain = ((c.crb & AM_CIA_CRB_INMODE_MASK) == AM_CIA_CRB_INMODE_TA || (c.crb & AM_CIA_CRB_INMODE_MASK) == AM_CIA_CRB_INMODE_CNT_TA);
        (void)am_cia_e_tick(&c);
        if (c.ta.pb_pulse && (c.icr_mask & AM_CIA_ICR_TA)) { return n; }
        if (c.tb.pb_pulse && (c.icr_mask & AM_CIA_ICR_TB)) { return n; }
        if (c.ta.pb_pulse && b_run && b_chain && (c.icr_mask & AM_CIA_ICR_TB)) { return n; }
    }
    return UINT32_MAX;
}
#endif
/* invariants: kind 0 after a colour clock, 1 after a CPU read, 2 after a CPU write, 3 after a bare am_chipset_reset (the RESET instruction's path),
 * 4 after any other event, 5 after am_machine_reset (which runs the reset sequence's colour clocks after the chipset reset), 6 right after am_machine_init.
 * I1 at a read and at a write is checked in the form debt == 0 (the access's own E-synchronised colour clocks run inside the call, so "left unchanged" cannot be observed
 * from outside it: the draft's T2 says so). */
static uint32_t l_debt, l_left; static int have_l;
static void inv(int kind)
{
#ifdef R0561_LAZY
    const am_chipset_t *c = &m.chipset; uint32_t d = c->cia_lazy_debt, l = c->cia_lazy_left; am_cia_t ea, eb; int skipped = 0, same = 0, recompute = 1;
    exact(c, &ea, &eb);
    if (d > max_debt) max_debt = d; if (l > max_left) max_left = l;
    /* I1 as stated */
    if (kind == 3 || kind == 6) {
        am_cia_t fresh; (void)am_cia_init(&fresh);
        if (d != 0u || l != 0u) { viol++; vi[0]++; }                                       /* O7: both fields 0 */
        /* I5 (restated): after am_chipset_reset and am_chipset_init both fields are 0 and both CIAs equal am_cia_init's state */
        n_i5_checks++;
        if (d != 0u || l != 0u || memcmp(&c->cia_a, &fresh, sizeof fresh) != 0 || memcmp(&c->cia_b, &fresh, sizeof fresh) != 0) { viol++; vi[4]++; }
        have_l = 0;
    }
    else if (kind == 5) {
        /* across am_machine_reset: I1 from (0, 0) at the chipset reset. Both CIAs are stopped, so the first E tick of the sequence is evaluated and armed (left = CAP) and each of the
         * remaining e - 1 E ticks moves one from left to debt; e = the E ticks the reset sequence ran = timing.cck / 5 (the sequence ends at cck 20: e = 4). */
        uint32_t e = (uint32_t)(m.timing.cck / 5u); uint32_t xd = e > 0u ? e - 1u : 0u; uint32_t xl = e > 0u ? R0561_CAP - xd : 0u;
        n_rm_checks++;
        if (d != xd || l != xl) { viol++; vi[0]++; }
        have_l = 0;
    }
    else if (kind == 4) { if (have_l && (d != l_debt || l != l_left)) { viol++; vi[0]++; } }
    else if (kind == 1) { if (d != 0u) { viol++; vi[0]++; } }          /* a read pays; the bus cycle's own E ticks ran before it, so left is not compared */
    else if (kind == 2) { if (d != 0u) { viol++; vi[0]++; } }                                       /* a write pays and re-arms */
    else if (kind == 0) {
        if (have_l) {
            skipped = (d == l_debt + 1u && l + 1u == l_left);
            same = (d == l_debt && l == l_left);          /* not an E clock */
            int evald = (d == 0u);                              /* an evaluated E tick: debt paid, horizon re-armed */
            if (!(skipped || same || evald)) { viol++; vi[0]++; }
            if (!skipped && !same && evald) cv_eval_ticks++;
        }
    }
    /* coverage of the new path: what a SKIPPED tick did (every skipped tick is a tick no enabled source underflows on) */
    if (kind == 0 && skipped && have_pe) {
        const am_cia_t *pe[2] = {&pea, &peb}; const am_cia_t *ee[2] = {&ea, &eb}; int i;
        for (i = 0; i < 2; i++) {
            const am_cia_t *p = pe[i], *e = ee[i];
            cv_dis_uf += (uint64_t)(e->ta.pb_pulse != 0u) + (uint64_t)(e->tb.pb_pulse != 0u);
            if (e->ta.pb_pulse && (p->crb & AM_CIA_CR_START) && ((p->crb & AM_CIA_CRB_INMODE_MASK) == AM_CIA_CRB_INMODE_TA || (p->crb & AM_CIA_CRB_INMODE_MASK) == AM_CIA_CRB_INMODE_CNT_TA)) cv_chain_feed++;
            if (((p->cra & AM_CIA_CR_START) && !(e->cra & AM_CIA_CR_START)) || ((p->crb & AM_CIA_CR_START) && !(e->crb & AM_CIA_CR_START))) cv_os_stop++;
        }
    }
    /* I2: the horizon never overruns: left < H, H defined independently (h_indep_one: stepping a copy of the exact CIA with the reference tick). H is cached across pure skipped
     * ticks (it falls by one per skipped tick, and not at a clock that is not an E clock) and recomputed at every other observation. */
    if (kind == 0 && have_hc && skipped) { if (hc != UINT32_MAX) hc--; recompute = 0; }
    else if (kind == 0 && have_hc && same) { recompute = 0; }
    if (recompute) { uint32_t ha = h_indep_one(&ea), hb = h_indep_one(&eb); hc = ha < hb ? ha : hb; have_hc = 1; n_h_recomp++; }
    if (hc != UINT32_MAX && l >= hc) { viol++; vi[1]++; }
    /* I3 bounds */
    if (d > R0561_CAP || l > R0561_CAP) { viol++; vi[2]++; }
    /* I4: /IRQ is never deferred */
    if (c->cia_a.irq_line != ea.irq_line || c->cia_b.irq_line != eb.irq_line) { viol++; vi[3]++; }
    l_debt = d; l_left = l; have_l = 1; pea = ea; peb = eb; have_pe = 1;
#else
    (void)kind;
#endif
}
static void observe(int kind)
{
    am_cia_t ea, eb; uint16_t ipl = 0; uint8_t lvl = 0;
    exact(&m.chipset, &ea, &eb);
#ifdef R0561_LAZY
    if (memcmp(&ea, &m.chipset.cia_a, sizeof ea) != 0 || memcmp(&eb, &m.chipset.cia_b, sizeof eb) != 0) cv_stale++;
    if (m.chipset.cia_lazy_debt >= R0561_CAP) cv_cap++;
    if (m.chipset.cia_lazy_debt != 0u) cv_pay_obs++;
#endif
    { uint8_t irq = (uint8_t)(ea.irq_line | (eb.irq_line << 1)); if ((irq & ~prev_irq) != 0u) cv_irq_rise++; prev_irq = irq; }
    if (ea.ta.pb_pulse | ea.tb.pb_pulse | eb.ta.pb_pulse | eb.tb.pb_pulse) cv_pulse++;
    if (((ea.crb | eb.crb) & 0x41u) == 0x41u || ((ea.crb | eb.crb) & 0x61u) == 0x61u) cv_chain++;
    if (((ea.cra & 0x09u) == 0x09u) || ((eb.cra & 0x09u) == 0x09u) || ((ea.crb & 0x09u) == 0x09u) || ((eb.crb & 0x09u) == 0x09u)) cv_oneshot++;
    H = fnv(H, &ea, sizeof ea); H = fnv(H, &eb, sizeof eb);
    H = fnv(H, &m.chipset.intreq, sizeof m.chipset.intreq); H = fnv(H, &m.chipset.intena, sizeof m.chipset.intena);
    (void)am_chipset_ipl(&m.chipset, &lvl); ipl = lvl; H = fnv(H, &ipl, sizeof ipl);
    H = fnv(H, &m.timing.cck, sizeof m.timing.cck);
    H = fnv(H, &m.chipset.irq_prev_a, 1); H = fnv(H, &m.chipset.irq_prev_b, 1);
    if (m.bus.drive != NULL) { const am_drive_t *d = m.bus.drive; H = fnv(H, &d->motor, 1); H = fnv(H, &d->prev_pins, 1); H = fnv(H, &d->word, sizeof d->word); if (d->motor) cv_motor++; }
    n_obs++; inv(kind);
}
static void rd(uint32_t addr)
{
    uint8_t v = 0xEE; (void)am_memory_read8(&m.memory, addr, &v); H = fnv(H, &v, 1); n_rd++; observe(1);
}
static void wr(uint32_t addr, uint8_t v)
{
    (void)am_memory_write8(&m.memory, addr, v); n_wr++;
    if (addr == CIAB_REG(AM_CIA_REG_PRB) || addr == CIAB_REG(AM_CIA_REG_DDRB)) { uint8_t pins = am_chipset_disk_drive_pins(&m.chipset); H = fnv(H, &pins, 1); }   /* the drive's event pins (ADR-0061 A1 P1/P2): read right after the write */
    observe(2);
}
static const uint8_t cr_pool[] = {0x00,0x01,0x09,0x11,0x19,0x03,0x07,0x0B,0x0F,0x13,0x1B,0x17,0x1F,0x41,0x49,0x21,0x61,0x81,0x01,0x01,0x09,0x59,0x41,0x20,0x40};
static void rnd_write(void)
{
    uint32_t base = (rnd() & 1u) ? 0xBFE001u : 0xBFD000u; uint32_t r = rnd() % 16u; uint8_t v = (uint8_t)rnd();
    uint32_t k = rnd() % 100u; uint32_t addr;
    if (k < 22u) { r = 4u + (rnd() & 3u); v = (rnd() % 5u == 0u) ? (uint8_t)rnd() : (uint8_t)(rnd() % ((r & 1u) ? 1u + (rnd() % 3u) : 40u)); }      /* latches: small */
    else if (k < 50u) { r = (rnd() & 1u) ? 0xEu : 0xFu; v = cr_pool[rnd() % (sizeof cr_pool)]; }
    else if (k < 62u) { r = 0xDu; v = (uint8_t)(rnd() % 3u == 0u ? 0x7Fu : (rnd() & 1u ? 0x80u | (rnd() & 0x1Fu) : (rnd() & 0x1Fu))); }   /* ICR mask: set / clear */
    else if (k < 68u) { r = 1u + 2u * (rnd() & 1u); v = (uint8_t)rnd(); }                                                                    /* PRB / DDRB: the drive-pin events */
    else if (k < 72u) { r = 8u + (rnd() % 3u); v = (uint8_t)(rnd() % 4u); }                                                                   /* TOD / alarm */
    addr = (base == 0xBFE001u) ? CIAA_REG(r) : CIAB_REG(r);
    wr(addr, v);
}
static void rnd_read(void)
{
    uint32_t r = rnd() % 16u; uint32_t k = rnd() % 100u;
    if (k < 50u) { r = 4u + (rnd() & 3u); } else if (k < 70u) { r = 0xDu; } else if (k < 80u) { r = (rnd() & 1u) ? 0xEu : 0xFu; } else if (k < 90u) { r = 1u; }
    rd((rnd() & 1u) ? CIAA_REG(r) : CIAB_REG(r));
}
static void tick1(void)
{
    (void)am_bus_elapse(&m.bus, 1u, &m.memory); n_ticks++;
    if (m.chipset.cia_a.irq_line | m.chipset.cia_b.irq_line) { n_irq_clocks++; }
    observe(0);
}
static void machine_reset(void) { (void)am_machine_reset(&m); (void)am_machine_disk_insert(&m, &med); n_rst_m++; observe(5); }   /* am_machine_reset runs the reset sequence's colour clocks after the chipset reset: I1 is checked against the sequence's own E ticks (kind 5), I5 not (draft D2 invariant 5) */

int main(int argc, char **argv)
{
    uint64_t seed0, nseeds, ncck, s; int dense;
    if (argc < 4) return 2;
    seed0 = strtoull(argv[1], 0, 10); nseeds = strtoull(argv[2], 0, 10); ncck = strtoull(argv[3], 0, 10); dense = argc > 4 ? atoi(argv[4]) : 0;
    for (s = 0; s < nseeds; s++) {
        uint64_t t0; uint32_t gap_mode;
        rng = (seed0 + s) * 0x9E3779B97F4A7C15ULL + 12345u;
        memset(&m, 0, sizeof m);
        if (am_machine_init(&m) != AM_OK) return 3;
        have_l = 0; have_pe = 0; have_hc = 0; observe(6);
        if (am_memory_load_rom(&m.memory, k_rom, sizeof k_rom) != AM_OK) return 3;
        if (am_machine_reset(&m) != AM_OK) return 3;
        { size_t q; for (q = 0; q < sizeof med.bytes; q++) med.bytes[q] = (unsigned char)(q * 2654435761u >> 13); }
        (void)am_machine_disk_insert(&m, &med);
        H = 1469598103934665603ULL; have_l = 0; have_hc = 0; have_pe = 0; t0 = 0; gap_mode = rnd() % 4u;
        /* dismiss the overlay as a program would */
        wr(CIAA_REG(AM_CIA_REG_DDRA), 0x03u);
        while (t0 < ncck) {
            uint32_t op = rnd() % 1000u; uint32_t gap;
            /* the density of events: 'dense' = one event per few clocks; else a gap family chosen per seed */
            switch (dense ? 0u : gap_mode) { case 0: gap = rnd() % 12u; break; case 1: gap = rnd() % 200u; break; case 2: gap = rnd() % 3000u; break; default: gap = (rnd() % 8u == 0u) ? rnd() % 40000u : rnd() % 50u; break; }
            if (op < 560u) { rnd_write(); }
            else if (op < 800u) { rnd_read(); }
            else if (op < 850u) { uint32_t kk = rnd(); (void)am_cia_serial_input(&m.chipset.cia_a, (int)(kk & 1u), (int)((kk >> 1) & 1u)); n_ev++; observe(4); }
            else if (op < 880u) { (void)am_chipset_disk_index(&m.chipset); n_evl++; observe(4); }
            else if (op < 884u) { (void)am_chipset_reset(&m.chipset); n_rst_c++; observe(3); }
            else if (op < 887u) { machine_reset(); wr(CIAA_REG(AM_CIA_REG_DDRA), 0x03u); }
            { uint32_t g; for (g = 0; g < gap && t0 < ncck; g++, t0++) { tick1(); } }
            t0++;
        }
        printf("seed %llu digest %016llx\n", (unsigned long long)(seed0 + s), (unsigned long long)H);
    }
    fprintf(stderr, "coverage: drive_motor_on_obs %llu stale_repr_obs %llu debt_nonzero_obs %llu cap_reached_obs %llu irq_rises %llu pulse_high_obs %llu chain_mode_obs %llu oneshot_running_obs %llu\n", (unsigned long long)cv_motor, (unsigned long long)cv_stale, (unsigned long long)cv_pay_obs, (unsigned long long)cv_cap, (unsigned long long)cv_irq_rise, (unsigned long long)cv_pulse, (unsigned long long)cv_chain, (unsigned long long)cv_oneshot);
    fprintf(stderr, "obs %llu ticks %llu wr %llu rd %llu resets m %llu c %llu serial %llu flag %llu irq_clocks %llu viol %llu [I1 %llu I2 %llu I3 %llu I4 %llu I5 %llu] max_debt %u max_left %u\n",
            (unsigned long long)n_obs, (unsigned long long)n_ticks, (unsigned long long)n_wr, (unsigned long long)n_rd, (unsigned long long)n_rst_m, (unsigned long long)n_rst_c,
            (unsigned long long)n_ev, (unsigned long long)n_evl, (unsigned long long)n_irq_clocks, (unsigned long long)viol, (unsigned long long)vi[0], (unsigned long long)vi[1], (unsigned long long)vi[2], (unsigned long long)vi[3], (unsigned long long)vi[4], max_debt, max_left);
    fprintf(stderr, "checks: I5 %llu (after bare chipset resets and inits), machine-reset I1 %llu, H recomputed %llu; coverage of the deferred path: evaluated E ticks %llu, skipped ticks that were an underflow of a disabled source %llu, chain feeds %llu, one-shot stops %llu\n", (unsigned long long)n_i5_checks, (unsigned long long)n_rm_checks, (unsigned long long)n_h_recomp, (unsigned long long)cv_eval_ticks, (unsigned long long)cv_dis_uf, (unsigned long long)cv_chain_feed, (unsigned long long)cv_os_stop);
    return 0;
}
