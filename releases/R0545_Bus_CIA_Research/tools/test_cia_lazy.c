/* r0545 scratch: differential test. REFERENCE = the CIA stepped by am_cia_e_tick at every fifth colour clock (the shipped
 * behaviour). CANDIDATE = the same CIA driven lazily (cck bound, am_cia_sync, deadline compare). Random programs of register
 * accesses at random colour clocks; compared (a) irq_line at EVERY colour clock without any sync (the chipset reads it that
 * way), (b) the whole observable state, and every read value, at every access, (c) pins PB6/PB7. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "aminds/am_cia.h"
#include "aminds/am_timing.h"
static uint64_t rng = 88172645463325252ULL;
static uint32_t rnd(void) { rng ^= rng << 13; rng ^= rng >> 7; rng ^= rng << 17; return (uint32_t)(rng >> 11); }
static uint64_t clock_now;
static int cmp(const am_cia_t *a, const am_cia_t *b)
{
    return a->ta.counter == b->ta.counter && a->tb.counter == b->tb.counter && a->ta.latch == b->ta.latch && a->tb.latch == b->tb.latch
        && a->ta.pb_toggle == b->ta.pb_toggle && a->tb.pb_toggle == b->tb.pb_toggle && a->ta.pb_pulse == b->ta.pb_pulse && a->tb.pb_pulse == b->tb.pb_pulse
        && a->cra == b->cra && a->crb == b->crb && a->icr_data == b->icr_data && a->icr_mask == b->icr_mask && a->irq_line == b->irq_line
        && a->pra == b->pra && a->prb == b->prb && a->ddra == b->ddra && a->ddrb == b->ddrb && a->sdr == b->sdr && a->tod == b->tod;
}
int main(int argc, char **argv)
{
    long seeds = argc > 1 ? atol(argv[1]) : 200, M = argc > 2 ? atol(argv[2]) : 400000, seed;
    unsigned long long ops = 0, ups = 0, irqs = 0;
    for (seed = 1; seed <= seeds; seed++) {
        am_cia_t ref, lz; uint64_t cck, dl = UINT64_MAX; static const unsigned dens[] = {1, 3, 20, 170, 320, 470, 620, 920}; unsigned density = dens[seed % 8], lat_max = (seed % 3 == 0) ? 6 : (seed % 3 == 1 ? 60 : 3000);
        rng = 88172645463325252ULL ^ ((uint64_t)seed * 0x9E3779B97F4A7C15ULL);
        memset(&ref, 0, sizeof ref); memset(&lz, 0, sizeof lz);
        am_cia_init(&ref); lz.cck = &clock_now; am_cia_init(&lz);
        clock_now = 1 + rnd() % 17;               /* reset need not happen at a multiple of anything */
        for (cck = clock_now; cck <= (uint64_t)M; cck++) {
            clock_now = cck;
            if (cck % AM_TIMING_E_PERIOD_CCK == 0u) { (void)am_cia_e_tick(&ref); }
            if (cck == dl) { am_cia_sync(&lz); dl = lz.next_ev == UINT64_MAX ? UINT64_MAX : lz.next_ev * AM_TIMING_E_PERIOD_CCK; ups++; }
            if (ref.irq_line != lz.irq_line) { printf("FAIL seed %ld cck %llu: irq_line ref %u lazy %u (no sync)\n", seed, (unsigned long long)cck, ref.irq_line, lz.irq_line); return 1; }
            irqs += ref.irq_line;
            if (rnd() % 10000 < density) {
                unsigned op = rnd() % 12; uint8_t reg, v = 0, r1 = 0, r2 = 0; ops++;
                if (op < 5) {           /* write */
                    unsigned w = rnd() % 8; v = (uint8_t)rnd();
                    switch (w) {
                    case 0: reg = AM_CIA_REG_TALO; v = (uint8_t)(rnd() % lat_max); break;
                    case 1: reg = AM_CIA_REG_TAHI; v = (uint8_t)((rnd() % lat_max) >> 8); break;
                    case 2: reg = AM_CIA_REG_TBLO; v = (uint8_t)(rnd() % lat_max); break;
                    case 3: reg = AM_CIA_REG_TBHI; v = (uint8_t)((rnd() % lat_max) >> 8); break;
                    case 4: reg = AM_CIA_REG_CRA; { static const uint8_t c[] = {0x00,0x01,0x09,0x11,0x19,0x21,0x03,0x0F,0x41,0x10}; v = c[rnd() % sizeof c]; } break;
                    case 5: reg = AM_CIA_REG_CRB; { static const uint8_t c[] = {0x00,0x01,0x09,0x11,0x41,0x49,0x61,0x21,0x03,0x51,0x81}; v = c[rnd() % sizeof c]; } break;
                    case 6: reg = AM_CIA_REG_ICR; v = (uint8_t)((rnd() & 1) ? (0x80 | (rnd() & 0x1F)) : (rnd() & 0x1F)); break;
                    default: reg = (uint8_t)(rnd() % 4); break;       /* PRA PRB DDRA DDRB */
                    }
                    (void)am_cia_write(&ref, reg, v); (void)am_cia_write(&lz, reg, v);
                    dl = lz.next_ev == UINT64_MAX ? UINT64_MAX : lz.next_ev * AM_TIMING_E_PERIOD_CCK;
                } else if (op < 10) {   /* read */
                    static const uint8_t regs[] = {AM_CIA_REG_TALO, AM_CIA_REG_TAHI, AM_CIA_REG_TBLO, AM_CIA_REG_TBHI, AM_CIA_REG_ICR, AM_CIA_REG_CRA, AM_CIA_REG_CRB, AM_CIA_REG_PRB, AM_CIA_REG_TALO, AM_CIA_REG_TBLO};
                    reg = regs[rnd() % sizeof regs];
                    (void)am_cia_read(&ref, reg, &r1); (void)am_cia_read(&lz, reg, &r2);
                    if (r1 != r2) { printf("FAIL seed %ld cck %llu: read reg %u ref %02x lazy %02x\n", seed, (unsigned long long)cck, reg, r1, r2); return 1; }
                } else if (op == 10) {  /* pins */
                    unsigned b = 6 + rnd() % 2;
                    if (am_cia_port_b_pin(&ref, (uint8_t)b) != am_cia_port_b_pin(&lz, (uint8_t)b)) { printf("FAIL seed %ld cck %llu: pin PB%u\n", seed, (unsigned long long)cck, b); return 1; }
                } else if (rnd() % 20 == 0) {   /* a reset of the CIA at an arbitrary colour clock (RESET instruction) */
                    (void)am_cia_reset(&ref); (void)am_cia_reset(&lz); dl = UINT64_MAX;
                }
                { am_cia_t snap = lz; am_cia_sync(&snap); (void)snap; }   /* the compare below syncs the real one */
                am_cia_sync(&lz);
                dl = lz.next_ev == UINT64_MAX ? UINT64_MAX : lz.next_ev * AM_TIMING_E_PERIOD_CCK;
                if (!cmp(&ref, &lz)) { printf("FAIL seed %ld cck %llu: state differs after op\n", seed, (unsigned long long)cck); return 1; }
            }
        }
        am_cia_sync(&lz);
        if (!cmp(&ref, &lz)) { printf("FAIL seed %ld end: state differs\n", seed); return 1; }
    }
    printf("PASS %ld seeds x %ld colour clocks; %llu accesses, %llu lazy wake-ups, irq_line equal at every colour clock (%llu CCK with irq asserted)\n", seeds, M, ops, ups, irqs);
    return 0;
}
