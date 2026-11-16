/*
 * R0559 - T2's MACHINE-LEVEL CASE (ADR-0041 Amendment A1 D8 T2 and D7.5,
 * RATIFIED by Francesco 2026-11-15): the 68000 STOPped, a Copper MOVE that
 * un-quiets an audio channel on the LAST colour clock of a line-closing step,
 * and the barrier hash read at once - the write-then-barrier window that Gate
 * 2's first review found (M3: a DMACON write that does not pay; M4: an AUDx
 * write that does not pay; M13: an AUDx write that pays after clearing the
 * quiet bit).
 *
 * WHY THE WINDOW EXISTS (D7.5): aud_tick runs before cop_tick in a colour
 * clock, so a Copper MOVE lands after that clock's audio evaluation; with the
 * 68000 STOPped every step is one colour clock, and the step whose clock is
 * hpos 0 closes the line (enter_one_cck closes the record before the chipset
 * tick); the barrier follows that step with no aud_tick in between.
 *
 * THE SCENARIO: channel 0 plays by DMA at period 5,000 (its countdown is
 * skipped outside the slot window, so a debt is owed at hpos 0); channels 1-3
 * are quiet (state 000, DMA off, counter = period). A Copper list WAITs and
 * MOVEs; the test searches the WAIT's horizontal position (a fixed, ordered
 * list) for the first one whose MOVE lands in the one-clock step that closes
 * the line, and asserts that one does. Two variants: (D) the MOVE writes
 * DMACON := SET DMAEN|AUD1EN (O3); (A) it writes AUD1VOL := 64 (O2).
 *
 * WHAT IS ASSERTED, at the barrier itself (inside on_barrier):
 *   (1) the case was reached: the line-closing step was one colour clock, its
 *       clock was hpos 0, and the MOVE's write landed in it;
 *   (2) channels 1-3, quiet before that step, read an exact counter equal to
 *       their period register (no audio tick has run for them since);
 *   (3) channel 0's exact counter is its value after the previous step minus
 *       one (one pure-countdown colour clock);
 *   (4) the barrier's hash, and each of its eight group hashes, equal the
 *       UNCHANGED machine's (the golden r0559_copper_barriers.golden, recorded
 *       by the R0559_PRE_A1 build of this file on main 8259b2d8's tree with
 *       --record: D9's claim, the barrier stream byte-identical);
 *   (5) A1 build only: a debt was owed before the step (the case tests a
 *       payment), and after it debt = left = 0 (O2/O3 paid and cleared).
 *
 * usage: test_audio_lazy_copper <golden> [--record]
 * BARE-METAL TARGET VALIDATION is not performed here; it is Francesco's.
 */
#include "aminds/am_machine.h"
#include "aminds/am_chipset.h"
#include "aminds/am_memory.h"
#include "aminds/am_bus.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef R0559_PRE_A1
#define EXACT(m, c) ((m)->chipset.aud_percnt[(c)])
#define R0559_LAZY 0
#else
#define EXACT(m, c) am_chipset_aud_percnt(&(m)->chipset, (c))
#define R0559_LAZY 1
#endif

static int g_failures, g_checks;
#define CHECK(cond, ...) do { g_checks++; if (cond) { printf("  [PASS] "); } else { printf("  [FAIL] "); g_failures++; } printf(__VA_ARGS__); printf("\n"); } while (0)

static am_machine_t g_m;
static am_line_t g_line;

typedef struct {
    int armed;                 /* the line-closing step carried the write */
    unsigned per[4];
    uint16_t c0_expect;
    int seen;
    uint16_t exact[4];
    uint64_t hash, group[8];
#if R0559_LAZY
    uint32_t debt, left;
#endif
} bar_t;
static bar_t g_bar;

static void w16(uint32_t a, uint16_t v) { (void)am_memory_storage_write16(&g_m.memory, a, v); }
static void reg(uint16_t off, uint16_t v) { (void)am_chipset_custom_write_offset(&g_m.chipset, off, v); }

static void on_bar(void *ctx, uint32_t f, uint16_t v, uint64_t li, uint64_t h)
{
    bar_t *b = (bar_t *)ctx;
    unsigned q;
    (void)f; (void)v; (void)li;
    if (!b->armed || b->seen) { return; }
    b->seen = 1;
    for (q = 0u; q < 4u; q++) { b->exact[q] = EXACT(&g_m, q); }
    b->hash = h;
    memcpy(b->group, g_line.group_hash, sizeof b->group);
#if R0559_LAZY
    b->debt = g_m.chipset.aud_lazy_debt;
    b->left = g_m.chipset.aud_lazy_left;
#endif
}

/* one run: returns 1 if the WAIT at (vpos, hpos) put the MOVE in the line-closing step */
static int run(char variant, uint16_t wv, uint16_t wh, uint32_t *debt_before)
{
    uint64_t serial;
    unsigned steps = 0u, q;
    memset(&g_m, 0, sizeof g_m);
    memset(&g_bar, 0, sizeof g_bar);
    *debt_before = 0u;
    if (am_machine_init(&g_m) != AM_OK || am_machine_reset(&g_m) != AM_OK) { return -1; }
    (void)am_memory_set_overlay(&g_m.memory, 0);
    w16(0x0F00u, 0x4E72u); w16(0x0F02u, 0x2700u);                  /* STOP #$2700 */
    for (q = 0u; q < 0x400u; q += 2u) { w16(0x3000u + q, (uint16_t)(0x1234u + q)); }
    /* the Copper list: WAIT (wv, wh); MOVE; end */
    w16(0x2F00u, (uint16_t)(((wv & 0xFFu) << 8) | (wh & 0xFEu) | 1u)); w16(0x2F02u, 0xFFFEu);
    if (variant == 'D') { w16(0x2F04u, 0x0096u); w16(0x2F06u, (uint16_t)(0x8000u | AM_CHIPSET_DMACON_DMAEN | (AM_CHIPSET_DMACON_AUD0 << 1))); }
    else                { w16(0x2F04u, 0x00B8u); w16(0x2F06u, 64u); }  /* AUD1VOL ($0B8) */
    w16(0x2F08u, 0xFFFFu); w16(0x2F0Au, 0xFFFEu);
    /* channel 0 plays at period 5,000; channels 1-3 programmed and left quiet */
    for (q = 0u; q < 4u; q++) {
        reg((uint16_t)(0x0A0u + 0x10u * q), 0u); reg((uint16_t)(0x0A2u + 0x10u * q), 0x3000u);
        reg((uint16_t)(0x0A4u + 0x10u * q), 100u);
        reg((uint16_t)(0x0A6u + 0x10u * q), (uint16_t)(q == 0u ? 5000u : 300u + 100u * q));
        if (q != 1u || variant == 'D') { reg((uint16_t)(0x0A8u + 0x10u * q), 64u); }
    }
    reg(0x080u, 0u); reg(0x082u, 0x2F00u);                          /* COP1LC */
    reg(0x096u, (uint16_t)(0x8000u | AM_CHIPSET_DMACON_DMAEN | AM_CHIPSET_DMACON_COPEN | AM_CHIPSET_DMACON_AUD0));
    reg(0x088u, 0u);                                                /* COPJMP1 */
    g_m.cpu.pc = 0x0F00u;
    memset(&g_line, 0, sizeof g_line);
    g_line.on_barrier = on_bar; g_line.on_barrier_ctx = &g_bar;
    if (am_line_attach(&g_m, &g_line) != AM_OK) { return -1; }
    for (;;) {
        uint16_t dmacon0 = g_m.chipset.dmacon, vol0 = g_m.chipset.aud_vol[1], c0 = EXACT(&g_m, 0u);
        uint64_t cck0 = g_m.timing.cck;
        uint8_t quiet0 = g_m.chipset.aud_quiet;
#if R0559_LAZY
        uint32_t d0 = g_m.chipset.aud_lazy_debt;
#endif
        serial = g_m.bus.den_serial;
        if (am_machine_step(&g_m) != AM_OK) { (void)am_line_detach(&g_m, &g_line); return -1; }
        steps++;
        if (g_m.bus.den_serial != serial) {
            int wrote = (variant == 'D') ? (g_m.chipset.dmacon != dmacon0) : (g_m.chipset.aud_vol[1] != vol0);
            if (wrote && g_m.timing.cck == cck0 + 1u && g_m.timing.hpos == 0u && g_m.cpu.stopped && (quiet0 & 0x0Eu) == 0x0Eu) {
                g_bar.armed = 1;
                for (q = 0u; q < 4u; q++) { g_bar.per[q] = g_m.chipset.aud_per[q]; }
                g_bar.c0_expect = (uint16_t)(c0 - 1u);
#if R0559_LAZY
                *debt_before = d0;
#endif
            }
            if (am_machine_line_barriers(&g_m, &g_line) != AM_OK) { (void)am_line_detach(&g_m, &g_line); return -1; }
            if (g_bar.armed || g_m.timing.vpos > (uint16_t)(wv + 2u)) { break; }
        }
        if (steps > 200000u) { break; }
    }
    (void)am_line_detach(&g_m, &g_line);
    return g_bar.armed && g_bar.seen;
}

int main(int argc, char **argv)
{
    static const uint16_t hs[] = { 0xE2u, 0xE0u, 0xDEu, 0xDCu, 0xDAu, 0xD8u, 0x00u, 0x02u, 0x04u };
    static const char variants[2] = { 'D', 'A' };
    FILE *gf;
    int record, vi;
    char gline[2][512];

    if (argc < 2) { fprintf(stderr, "usage: %s <golden> [--record]\n", argv[0]); return 2; }
    record = (argc > 2 && strcmp(argv[2], "--record") == 0);
    memset(gline, 0, sizeof gline);
    if (!record) {
        gf = fopen(argv[1], "r");
        if (gf == NULL) { printf("  [FAIL] the golden %s cannot be read\n", argv[1]); return 1; }
        for (vi = 0; vi < 2; vi++) { if (fgets(gline[vi], sizeof gline[vi], gf) == NULL) { gline[vi][0] = 0; } }
        fclose(gf);
    }
    gf = record ? fopen(argv[1], "w") : NULL;
    printf("R0559 T2 machine-level case: a Copper MOVE on the last colour clock of a line-closing step, the barrier read at once (%s)\n",
#ifdef R0559_PRE_A1
           "the unchanged machine, pre-A1"
#else
           "the machine, A1"
#endif
    );
    for (vi = 0; vi < 2; vi++) {
        char v = variants[vi], got[512];
        unsigned i, q, hit = 0u;
        uint32_t debt_before = 0u;
        uint16_t wh = 0u, wv = 0x40u;
        for (i = 0u; i < sizeof hs / sizeof hs[0]; i++) {
            uint16_t vv = (hs[i] < 0x10u) ? (uint16_t)(wv + 1u) : wv;
            int r = run(v, vv, hs[i], &debt_before);
            if (r < 0) { printf("  [FAIL] the machine refused a step\n"); return 1; }
            if (r == 1) { hit = 1u; wh = hs[i]; wv = vv; break; }
        }
        CHECK(hit, "(%c 1) %s: a WAIT position puts the MOVE in the one-clock step that closes the line, at hpos 0, the 68000 stopped (WAIT $%02X,$%02X)",
              v, v == 'D' ? "DMACON := SET DMAEN|AUD1EN" : "AUD1VOL := 64", (unsigned)wv, (unsigned)wh);
        if (!hit) { continue; }
        for (q = 1u; q < 4u; q++) {
            CHECK(g_bar.exact[q] == g_bar.per[q], "(%c 2) at the barrier channel %u (quiet before the step) reads exact counter %u = its period %u",
                  v, q, (unsigned)g_bar.exact[q], g_bar.per[q]);
        }
        CHECK(g_bar.exact[0] == g_bar.c0_expect, "(%c 3) at the barrier channel 0 reads exact counter %u = its value one colour clock earlier minus one (%u)",
              v, (unsigned)g_bar.exact[0], (unsigned)g_bar.c0_expect);
        snprintf(got, sizeof got, "%c %016llx %016llx %016llx %016llx %016llx %016llx %016llx %016llx %016llx\n", v,
                 (unsigned long long)g_bar.hash, (unsigned long long)g_bar.group[0], (unsigned long long)g_bar.group[1],
                 (unsigned long long)g_bar.group[2], (unsigned long long)g_bar.group[3], (unsigned long long)g_bar.group[4],
                 (unsigned long long)g_bar.group[5], (unsigned long long)g_bar.group[6], (unsigned long long)g_bar.group[7]);
        if (record) { fputs(got, gf); printf("  [RECORD] %s", got); }
        else {
            CHECK(strcmp(got, gline[vi]) == 0, "(%c 4) the barrier's hash and its eight group hashes equal the unchanged machine's (golden): %.17s...", v, got + 2);
            if (strcmp(got, gline[vi]) != 0) { printf("         got    %s         golden %s", got, gline[vi]); }
        }
#if R0559_LAZY
        CHECK(debt_before > 0u, "(%c 5) a debt of %u colour clocks was owed before the step (the case exercises the payment)", v, (unsigned)debt_before);
        CHECK(g_bar.debt == 0u && g_bar.left == 0u, "(%c 5) after the step debt = %u and left = %u (the write paid and cleared the horizon)",
              v, (unsigned)g_bar.debt, (unsigned)g_bar.left);
#endif
    }
    if (gf != NULL) { fclose(gf); }
    printf("R0559 T2 machine-level case: %d checks, %d failures\n", g_checks, g_failures);
    return g_failures == 0 ? 0 : 1;
}
