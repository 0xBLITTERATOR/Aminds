/*
 * R0561 - T2's MACHINE-LEVEL CASE (ADR-0022 Amendment A1 D8 T2 and D7.3,
 * RATIFIED by Francesco 2026-11-15): a CPU write to CRA or ICR that lands on
 * the last colour clocks of a LINE-CLOSING step, the 68000 STOPped right
 * after it, and the barrier hash read at once - the write-then-barrier
 * window of D7.3 (M6: a write that does not pay; M7: a write that pays after
 * it writes; M8: a write that does not re-arm).
 *
 * WHY THE WINDOW EXISTS (D7.3): the 68000's CIA access is an E-synchronised
 * cycle that lands AFTER the clock's tick (ADR-0024, ADR-0061 A1.2 5), so a
 * step that contains the write and closes the line is followed by the
 * barrier with no E tick in between: the exact view is exact there only
 * because O3 paid before the write and re-armed after it.
 *
 * THE SCENARIO: a program in chip RAM starts CIA-A Timer A (latch $0040,
 * continuous, its interrupt DISABLED: an underflow every 65 E ticks, each
 * deferred) and CIA-B Timer A (latch 5, PBON pulse mode, DISABLED), pads with
 * p NOPs, and makes ONE probe write, then STOPs (#$2700). The test searches p
 * (0, 1, 2, ... in order) for the first padding whose probe write - found in
 * the per-cycle bus trace (am_bus_trace_attach: the write record's cck is
 * machine time AT the transfer) - lands in a step that closes a line, with no
 * E clock (cck % 5 == 0) in (transfer, end of the step]. The search reads only
 * the bus trace and den_serial, so the unchanged machine and A1 find the same
 * p. Two variants:
 *   (C) CRA := LOAD|START ($11): the write reloads the counter that the debt
 *       is owed on (M6, M7);
 *   (I) TST.B ICR (clears CIA-A's data), then ICR := SET TA ($81): the write
 *       ENABLES the running source, so the horizon must be re-armed or its
 *       underflow, at most 65 E ticks later, is skipped (M8).
 *
 * WHAT IS ASSERTED:
 *   (1) the case was reached: the line-closing step carries the probe write
 *       and no E clock follows the transfer inside the step (both builds);
 *   (2) at the probe's barrier the EXACT CIA-A is what the write left: (C) its
 *       counter equals its latch, $0040; (I) its mask is TA;
 *   (3) the probe's barrier and the next seven barriers (each hash and its
 *       eight group hashes) equal the UNCHANGED machine's (the golden
 *       r0561_cia_barriers.golden, recorded by the R0561_PRE_A1 build of this
 *       file on R0559's code b329a372 with --record: D9's claim, the barrier
 *       stream byte-identical);
 *       [R0561's rebase onto main, 2026-12-07: RE-RECORDED on the tree R0561
 *       now lands on, main 059ff565, by the same R0561_PRE_A1 build with
 *       --record (releases/R0561_Lazy_CIA/docs/rebase_record.txt). Main's
 *       barrier hash moved since b329a372: on the UNCHANGED machine every
 *       line's hash and four of its eight group hashes (the second to the
 *       fifth in the line) changed; the paddings 49 and 43 and the tails did
 *       not. The old golden's sha256 was 4ee8c7fb....]
 *   (4) A1 build only: a debt was owed AT THE WRITE (the case tests a
 *       payment): the debt at the start of the probe step plus the E clocks
 *       inside the step up to the transfer, all skipped (left at the start
 *       of the step covers them, so no evaluation intervened), is non-zero;
 *       and at the probe's barrier the debt is 0.
 *
 * usage: test_cia_lazy_barrier <golden> [--record]
 * BARE-METAL TARGET VALIDATION is not performed here; it is Francesco's.
 */
#include "aminds/am_machine.h"
#include "aminds/am_chipset.h"
#include "aminds/am_memory.h"
#include "aminds/am_bus.h"
#include "aminds/am_cia.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef R0561_PRE_A1
#define R0561_LAZY 0
#else
#define R0561_LAZY 1
#endif
#define NBAR 8u

static int g_failures, g_checks;
#define CHECK(cond, ...) do { g_checks++; if (cond) { printf("  [PASS] "); } else { printf("  [FAIL] "); g_failures++; } printf(__VA_ARGS__); printf("\n"); } while (0)

static am_machine_t g_m;
static am_line_t g_line;
static am_bus_trace_record_t g_rec[4096];
static am_bus_trace_t g_tr;

typedef struct {
    int armed;                  /* the probe step closed the line: barriers from now on are captured */
    unsigned n;                 /* barriers captured */
    uint64_t hash[NBAR], group[NBAR][8];
    am_cia_t exact_a;           /* CIA-A, exact, at the probe's barrier */
#if R0561_LAZY
    uint32_t debt;
#endif
} bar_t;
static bar_t g_bar;

static void w16(uint32_t a, uint16_t v) { (void)am_memory_storage_write16(&g_m.memory, a, v); }

static void exact_a(am_cia_t *out)
{
#if R0561_LAZY
    (void)am_chipset_cia_exact(&g_m.chipset, 0u, out);
#else
    memcpy(out, &g_m.chipset.cia_a, sizeof *out);
#endif
}

static void on_bar(void *ctx, uint32_t f, uint16_t v, uint64_t li, uint64_t h)
{
    bar_t *b = (bar_t *)ctx;
    (void)f; (void)v; (void)li;
    if (!b->armed || b->n >= NBAR) { return; }
    if (b->n == 0u) {
        exact_a(&b->exact_a);
#if R0561_LAZY
        b->debt = g_m.chipset.cia_lazy_debt;
#endif
    }
    b->hash[b->n] = h;
    memcpy(b->group[b->n], g_line.group_hash, sizeof b->group[b->n]);
    b->n++;
}

/* one run with p NOPs of padding: 1 if the probe write landed in a line-closing step with no E clock after the transfer */
static int run(char variant, unsigned p, uint32_t *debt_before, unsigned *tail, int *covered)
{
    uint32_t a = 0x0F00u, probe = (variant == 'C') ? 0x00BFEE01u : 0x00BFED01u;
    unsigned steps = 0u, i, nth = (variant == 'C') ? 2u : 1u, seen = 0u;   /* (C) the setup also writes CRA: the probe is its SECOND write */
    int found = 0;

    memset(&g_m, 0, sizeof g_m);
    memset(&g_bar, 0, sizeof g_bar);
    *debt_before = 0u; *tail = 0u; *covered = 0;
    if (am_machine_init(&g_m) != AM_OK || am_machine_reset(&g_m) != AM_OK) { return -1; }
    (void)am_memory_set_overlay(&g_m.memory, 0);
#define MOVEB(imm, addr) do { w16(a, 0x13FCu); w16(a + 2u, (uint16_t)(imm)); w16(a + 4u, (uint16_t)((addr) >> 16)); w16(a + 6u, (uint16_t)((addr) & 0xFFFFu)); a += 8u; } while (0)
    MOVEB(0x40u, 0x00BFE401u);          /* CIA-A TALO */
    MOVEB(0x00u, 0x00BFE501u);          /* CIA-A TAHI: stopped, continuous -> counter := latch = $0040 */
    MOVEB(0x01u, 0x00BFEE01u);          /* CIA-A CRA := START (its interrupt disabled: deferred underflows) */
    MOVEB(0x05u, 0x00BFD400u);          /* CIA-B TALO */
    MOVEB(0x00u, 0x00BFD500u);          /* CIA-B TAHI */
    MOVEB(0x03u, 0x00BFDE00u);          /* CIA-B CRA := START|PBON, pulse mode (disabled) */
    for (i = 0u; i < p; i++) { w16(a, 0x4E71u); a += 2u; }        /* NOP */
    if (variant == 'I') { w16(a, 0x4A39u); w16(a + 2u, 0x00BFu); w16(a + 4u, 0xED01u); a += 6u; }   /* TST.B $BFED01: clear CIA-A's data */
    if (variant == 'C') { MOVEB(0x11u, probe); } else { MOVEB(0x81u, probe); }
    w16(a, 0x4E72u); w16(a + 2u, 0x2700u);                          /* STOP #$2700 */
#undef MOVEB
    g_m.cpu.pc = 0x0F00u;
    memset(&g_line, 0, sizeof g_line);
    g_line.on_barrier = on_bar; g_line.on_barrier_ctx = &g_bar;
    if (am_line_attach(&g_m, &g_line) != AM_OK) { return -1; }
    memset(&g_tr, 0, sizeof g_tr);
    if (am_bus_trace_attach(&g_m.bus, &g_tr, g_rec, 4096u) != AM_OK) { (void)am_line_detach(&g_m, &g_line); return -1; }
    for (;;) {
        uint64_t serial = g_m.bus.den_serial;
        uint64_t wcck = 0u;
        int wrote = 0;
        uint64_t start = g_m.timing.cck;
#if R0561_LAZY
        uint32_t d0 = g_m.chipset.cia_lazy_debt, l0 = g_m.chipset.cia_lazy_left;
#endif
        g_tr.count = 0u;
        if (am_machine_step(&g_m) != AM_OK) { break; }
        steps++;
        for (i = 0u; i < g_tr.count; i++) {
            if (g_rec[i].kind == (uint8_t)AM_BUS_TRACE_CYCLE && g_rec[i].is_write && g_rec[i].address == probe && ++seen == nth) { wrote = 1; wcck = g_rec[i].cck; }
        }
        if (wrote && !found) {
            uint64_t c, end = g_m.timing.cck;
            int e_after = 0;
            found = 1;
            for (c = wcck + 1u; c <= end; c++) { if (c % 5u == 0u) { e_after = 1; } }
            *tail = (unsigned)(end - wcck);
            if (g_m.bus.den_serial != serial && !e_after) {
                g_bar.armed = 1;
#if R0561_LAZY
                {   /* the debt owed at the transfer: d0 plus the E clocks in (start, transfer], all skipped if left covers them */
                    uint32_t ne = 0u;
                    for (c = start + 1u; c <= wcck; c++) { if (c % 5u == 0u) { ne++; } }
                    *covered = (l0 >= ne);
                    *debt_before = d0 + ne;
                }
#else
                (void)start;
#endif
            } else {
                break;                  /* the probe landed, but not in the window: try the next padding */
            }
        }
        if (g_m.bus.den_serial != serial) {
            if (am_machine_line_barriers(&g_m, &g_line) != AM_OK) { break; }
        }
        if (g_bar.n >= NBAR || steps > 400000u) { break; }
    }
    (void)am_bus_trace_detach(&g_m.bus);
    (void)am_line_detach(&g_m, &g_line);
    return g_bar.armed && g_bar.n >= NBAR;
}

int main(int argc, char **argv)
{
    static const char variants[2] = { 'C', 'I' };
    FILE *gf = NULL;
    int record, vi;
    char gold[2][NBAR + 1u][256];

    if (argc < 2) { fprintf(stderr, "usage: %s <golden> [--record]\n", argv[0]); return 2; }
    record = (argc > 2 && strcmp(argv[2], "--record") == 0);
    memset(gold, 0, sizeof gold);
    if (!record) {
        gf = fopen(argv[1], "r");
        if (gf == NULL) { printf("  [FAIL] the golden %s cannot be read\n", argv[1]); return 1; }
        for (vi = 0; vi < 2; vi++) {
            unsigned k;
            for (k = 0u; k <= NBAR; k++) { if (fgets(gold[vi][k], sizeof gold[vi][k], gf) == NULL) { gold[vi][k][0] = 0; } }
        }
        fclose(gf);
        gf = NULL;
    } else {
        gf = fopen(argv[1], "w");
        if (gf == NULL) { return 2; }
    }
    printf("R0561 T2 machine-level case: a CPU write to CRA / ICR on the last colour clocks of a line-closing step, the 68000 then STOPped, the barrier read at once (%s)\n",
#ifdef R0561_PRE_A1
           "the unchanged machine, pre-A1"
#else
           "the machine, A1"
#endif
    );
    for (vi = 0; vi < 2; vi++) {
        char v = variants[vi], line[256];
        unsigned p, k, hit = 0u, tail = 0u, wp = 0u;
        uint32_t debt_before = 0u;
        int covered = 0;
        for (p = 0u; p < 400u; p++) {
            int r = run(v, p, &debt_before, &tail, &covered);
            if (r < 0) { printf("  [FAIL] the machine refused init, reset or attach\n"); return 1; }
            if (r == 1) { hit = 1u; wp = p; break; }
        }
        CHECK(hit, "(%c 1) %s: padding %u puts the probe write in a step that closes the line, %u colour clocks before the step's end, no E clock after it",
              v, v == 'C' ? "CRA := LOAD|START" : "TST.B ICR, then ICR := SET TA", wp, tail);
        if (!hit) { continue; }
        if (v == 'C') {
            CHECK(g_bar.exact_a.ta.counter == 0x0040u, "(C 2) at the probe's barrier CIA-A's exact counter is its latch, $%04X", (unsigned)g_bar.exact_a.ta.counter);
        } else {
            CHECK(g_bar.exact_a.icr_mask == AM_CIA_ICR_TA, "(I 2) at the probe's barrier CIA-A's exact mask is TA ($%02X)", (unsigned)g_bar.exact_a.icr_mask);
        }
        snprintf(line, sizeof line, "%c padding %u tail %u\n", v, wp, tail);
        if (record) { fputs(line, gf); printf("  [RECORD] %s", line); }
        else { CHECK(strcmp(line, gold[vi][0]) == 0, "(%c 3) the padding and the tail equal the unchanged machine's (%.*s)", v, (int)strcspn(gold[vi][0], "\n"), gold[vi][0]); }
        for (k = 0u; k < NBAR; k++) {
            snprintf(line, sizeof line, "%c %u %016llx %016llx %016llx %016llx %016llx %016llx %016llx %016llx %016llx\n", v, k,
                     (unsigned long long)g_bar.hash[k], (unsigned long long)g_bar.group[k][0], (unsigned long long)g_bar.group[k][1],
                     (unsigned long long)g_bar.group[k][2], (unsigned long long)g_bar.group[k][3], (unsigned long long)g_bar.group[k][4],
                     (unsigned long long)g_bar.group[k][5], (unsigned long long)g_bar.group[k][6], (unsigned long long)g_bar.group[k][7]);
            if (record) { fputs(line, gf); printf("  [RECORD] %s", line); }
            else {
                CHECK(strcmp(line, gold[vi][k + 1u]) == 0, "(%c 3) barrier %u after the probe: the hash and its eight group hashes equal the unchanged machine's", v, k);
                if (strcmp(line, gold[vi][k + 1u]) != 0) { printf("         got    %s         golden %s", line, gold[vi][k + 1u]); }
            }
        }
#if R0561_LAZY
        CHECK(covered && debt_before > 0u, "(%c 4) a debt of %u E ticks was owed at the write, none of them evaluated in between (the case exercises the payment)", v, (unsigned)debt_before);
        CHECK(g_bar.debt == 0u, "(%c 4) at the probe's barrier the debt is %u (the write paid, and no E tick followed it)", v, (unsigned)g_bar.debt);
#else
        (void)debt_before; (void)covered;
#endif
    }
    if (gf != NULL) { fclose(gf); }
    printf("R0561 T2 machine-level case: %d checks, %d failures\n", g_checks, g_failures);
    return g_failures == 0 ? 0 : 1;
}
