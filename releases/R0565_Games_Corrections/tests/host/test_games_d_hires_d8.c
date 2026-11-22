/*
 * test_games_d_hires_d8.c - R0565 D (Lionheart): in hires, with the masked-clamped DDFSTOP at the $D8 limit, the unit after
 * the stop is fetched - node0072's formula, 44 words at $30/$D8 and 50 at $18/$D8; node0085's "only one word ... at this
 * limit" is the recorded dissent R-DDF-D8 (ADR-0026 Amendment A3, RATIFIED 2026-11-22, his Q4 a;
 * releases/R0565_Games_Corrections/specs/spec.md section D).
 *
 * A composed machine, the Copper parked, the vertical window open (DIWSTRT $0081 / DIWSTOP $2CC1), modulo 0, the shape of
 * tests/machine/test_bitplane_dma.c's group 5:
 *   - the WORD COUNT is the plane-1 pointer's advance over one line with BPU = 1 (one fetch per unit), divided by 2;
 *   - the LAST CLAIMED CELL is from a BPU = 4 line scanned colour clock by colour clock (am_chipset_bitplane_claims).
 *
 * T-D-SWEEP runs every raw register pair 0..255 x 0..255 in both modes through the machine (one line per pair) and compares
 * with THE BASE'S RULE, transcribed below as old_units() (bpl_ddf_window before R0565, ADR-0026 D3 as amended by A1):
 * exactly 8,800 hires pairs differ, each by +1 word, each with a masked-clamped stop of $D8; every result at a clamped stop
 * of $D8 equals (stop - start)/4 + 2; 0 lores pairs differ.
 *
 * Fail-first: the $D8 rows, T-D-SWEEP and T-D-LINE FAIL on the base; the $D4/$D0 rows and lores are regression guards.
 */
#include "r0565_common.h"

static am_machine_t *g_m;

static void setup(int hires, int bpu)
{
    if (g_m != NULL) {
        free(g_m);
    }
    g_m = new_machine();
    park_copper(g_m);
    chip_write(g_m, (uint8_t)AM_CHIPSET_CUSTOM_DIWSTRT, 0x0081u);
    chip_write(g_m, (uint8_t)AM_CHIPSET_CUSTOM_DIWSTOP, 0x2CC1u);
    chip_write(g_m, (uint8_t)AM_CHIPSET_CUSTOM_BPL1MOD, 0u);
    chip_write(g_m, (uint8_t)AM_CHIPSET_CUSTOM_BPL2MOD, 0u);
    chip_write(g_m, (uint8_t)AM_CHIPSET_CUSTOM_BPLCON0, (uint16_t)((hires ? 0x8000u : 0u) | ((unsigned)bpu << 12)));
    chip_write(g_m, (uint8_t)AM_CHIPSET_CUSTOM_DMACON, (uint16_t)(0x8000u | 0x0200u | 0x0100u));
}

/* The start of a line INSIDE the vertical window (VSTART 0, VSTOP 300) and away from its edges: lines 20..280. (Gate 3
 * test-authoring bug 2: the first draft measured one pair per line wherever the beam was, so every pair that landed on a line
 * of the vertical blank, 300-311, read 0 words.) */
static int to_hpos0(void)
{
    uint32_t guard = 80000u;

    if (am_bus_settle(&g_m->bus, &g_m->memory) != AM_OK) {
        return 0;
    }
    while (g_m->timing.hpos != 0u || g_m->timing.vpos < 20u || g_m->timing.vpos > 280u) {
        if (guard-- == 0u || !elapse(g_m, 1u)) {
            return 0;
        }
    }
    return 1;
}

/* Words fetched on one line for (strt, stop): the plane-1 pointer's advance / 2 (BPU = 1, modulo 0). */
static int line_words(uint16_t strt, uint16_t stop)
{
    uint32_t before;

    if (!to_hpos0()) {
        return -1;
    }
    chip_write(g_m, (uint8_t)AM_CHIPSET_CUSTOM_DDFSTRT, strt);
    chip_write(g_m, (uint8_t)AM_CHIPSET_CUSTOM_DDFSTOP, stop);
    chip_write(g_m, (uint8_t)AM_CHIPSET_CUSTOM_BPL1PTH, 0x0000u);
    chip_write(g_m, (uint8_t)AM_CHIPSET_CUSTOM_BPL1PTL, 0x2000u);
    before = g_m->chipset.bpl_pt[0];
    if (!elapse(g_m, 227u)) {
        return -1;
    }
    return (int)((g_m->chipset.bpl_pt[0] - before) / 2u);
}

/* The last colour clock of one line that the bitplane engine claims (BPU = 4), and the line's length. */
static int last_claim(uint16_t strt, uint16_t stop, uint16_t *out_len, int *first_claim)
{
    uint16_t len = 0u;
    uint16_t i;
    int last = -1;

    *first_claim = -1;
    if (!to_hpos0()) {
        return -2;
    }
    chip_write(g_m, (uint8_t)AM_CHIPSET_CUSTOM_DDFSTRT, strt);
    chip_write(g_m, (uint8_t)AM_CHIPSET_CUSTOM_DDFSTOP, stop);
    (void)am_timing_line_length(&g_m->timing, &len);
    *out_len = len;
    if (am_chipset_bitplane_claims(&g_m->chipset)) {
        last = 0;
        *first_claim = 0;
    }
    for (i = 1u; i < len; i++) {
        if (!elapse(g_m, 1u)) {
            return -2;
        }
        if (am_chipset_bitplane_claims(&g_m->chipset)) {
            if (*first_claim < 0) {
                *first_claim = (int)g_m->timing.hpos;
            }
            last = (int)g_m->timing.hpos;
        }
    }
    return last;
}

/* THE BASE'S RULE (bpl_ddf_window before R0565), the oracle T-D-SWEEP compares against. */
static int old_units(int hires, unsigned strt, unsigned stop, unsigned *out_clamped)
{
    unsigned mask = hires ? 0xFCu : 0xF8u;
    unsigned unit = hires ? 4u : 8u;
    unsigned s = strt & mask;
    unsigned e = stop & mask;
    unsigned rounded;
    unsigned n;

    if (s < 0x18u) s = 0x18u;
    if (e > 0xD8u) e = 0xD8u;
    *out_clamped = e;
    if (e < s) return 0;
    rounded = s + (((e - s) + 7u) & 0xFFF8u);
    if (rounded <= 0xD8u) e = rounded;
    n = (e - s) / unit + 1u;
    if (hires && e + unit <= 0xD8u) n++;
    return (int)n;
}

static void t_d_table(void)
{
    static const struct { uint16_t strt, stop; int words; int last; const char *what; } k[] = {
        { 0x30u, 0xD8u, 44, 0xDF, "*** T-D: $30/$D8 = 44, last cell $DF (Lionheart; base 43, $DB)" },
        { 0x18u, 0xD8u, 50, 0xDF, "*** T-D: $18/$D8 = 50, last cell $DF (base 49)" },
        { 0x1Cu, 0xD8u, 49, 0xDF, "*** T-D: $1C/$D8 = 49, last cell $DF (base 48)" },
        { 0x3Cu, 0xD8u, 41, 0xDF, "*** T-D: $3C/$D8 = 41, last cell $DF (base 40)" },
        { 0x30u, 0xFFu, 44, 0xDF, "*** T-D: $30/$FF = 44 (the clamp), last cell $DF" },
        { 0x38u, 0xD4u, 41, 0xDB, "*** T-D: $38/$D4 = 41, last $DB (guard; Gate 0's patch gives 42)" },
        { 0x30u, 0xD4u, 43, 0xDB, "*** T-D: $30/$D4 = 43, last $DB (guard; Gate 0's patch gives 44)" },
        { 0x18u, 0xD4u, 49, 0xDB, "*** T-D: $18/$D4 = 49, last $DB (guard; Gate 0's patch gives 50)" },
        /* The spec's table reads "last cell $D7" for these two rows; the 40th hires unit from $3C starts at $3C + 39 x 4 = $D8
         * and claims $D8-$DB, in the base as in A3 (measured on the base: $DB). An arithmetic slip in a guard row's expected
         * cell, recorded as a Gate 3 deviation; the rule and the word counts are the spec's. */
        { 0x3Cu, 0xD4u, 40, 0xDB, "*** T-D: $3C/$D4 = 40, last $DB (guard)" },
        { 0x3Cu, 0xD0u, 40, 0xDB, "*** T-D: $3C/$D0 = 40, last $DB (guard; A1)" },
    };
    unsigned i;

    printf("T-D (table): hires word counts and the last claimed cell\n");
    for (i = 0u; i < sizeof(k) / sizeof(k[0]); i++) {
        uint16_t len = 0u;
        int first = -1;
        int words;
        int last;

        setup(1, 1);
        words = line_words(k[i].strt, k[i].stop);
        setup(1, 4);
        last = last_claim(k[i].strt, k[i].stop, &len, &first);
        CHECK(words == k[i].words && last == k[i].last, "%s - measured %d words, last $%02X", k[i].what, words, last);
    }
    setup(0, 1);
    CHECK(line_words(0x18u, 0xD8u) == 25, "*** T-D: lores $18/$D8 = 25 (guard)");
    setup(0, 1);
    CHECK(line_words(0x38u, 0xD0u) == 20, "*** T-D: lores $38/$D0 = 20 (guard)");
}

static void t_d_line(void)
{
    uint16_t len = 0u;
    int first = -1;
    int last;
    uint32_t pt[4];
    unsigned p;
    int ok = 1;

    printf("T-D-LINE: one line at $30/$D8 hires, four planes\n");
    setup(1, 4);
    if (!to_hpos0()) {
        CHECK(0, "line start");
        return;
    }
    chip_write(g_m, (uint8_t)AM_CHIPSET_CUSTOM_DDFSTRT, 0x30u);
    chip_write(g_m, (uint8_t)AM_CHIPSET_CUSTOM_DDFSTOP, 0xD8u);
    for (p = 0u; p < 4u; p++) {
        chip_write(g_m, (uint8_t)(AM_CHIPSET_CUSTOM_BPL1PTH + 2u * p), 0x0000u);
        chip_write(g_m, (uint8_t)(AM_CHIPSET_CUSTOM_BPL1PTL + 2u * p), (uint16_t)(0x2000u + 0x1000u * p));
        pt[p] = g_m->chipset.bpl_pt[p];
    }
    (void)elapse(g_m, 227u);
    for (p = 0u; p < 4u; p++) {
        if (g_m->chipset.bpl_pt[p] - pt[p] != 88u) {
            ok = 0;
        }
    }
    CHECK(ok, "*** T-D-LINE: exactly 44 words per plane are fetched (pointer advance 88 bytes on each of the four planes)");
    last = last_claim(0x30u, 0xD8u, &len, &first);
    CHECK(last == 0xDF, "*** T-D-LINE: the CPU is denied through $DF (last bitplane claim $%02X)", last);
    CHECK(first >= 0x18, "T-D-LINE: and not at $00-$17 (first claim $%02X)", first);
    {
        /* every cell $DC-$DF is claimed: re-scan and test each */
        uint16_t i;
        int all = 1;

        if (!to_hpos0()) {
            all = 0;
        }
        for (i = 1u; i < len && all; i++) {
            (void)elapse(g_m, 1u);
            if (g_m->timing.hpos >= 0xDCu && g_m->timing.hpos <= 0xDFu && !am_chipset_bitplane_claims(&g_m->chipset)) {
                all = 0;
            }
        }
        CHECK(all, "*** T-D-LINE: $DC, $DD, $DE and $DF are all bitplane cells (the fifth hires unit's four planes)");
    }
    CHECK(len == 227u, "T-D-LINE: the line still ends at $E2 (227 CCK)");
}

static void t_d_sweep(void)
{
    unsigned mode;
    unsigned diff[2] = { 0u, 0u };
    unsigned bad_delta = 0u;
    unsigned bad_stop = 0u;
    unsigned bad_formula = 0u;
    unsigned at_d8 = 0u;
    unsigned measured_fail = 0u;

    printf("T-D-SWEEP: all 65,536 raw pairs in each mode, the machine against the base's rule\n");
    for (mode = 0u; mode < 2u; mode++) {
        unsigned strt;

        setup((int)mode, 1);
        for (strt = 0u; strt < 256u; strt++) {
            unsigned stop;

            for (stop = 0u; stop < 256u; stop++) {
                unsigned clamped = 0u;
                int old = old_units((int)mode, strt, stop, &clamped);
                int now = line_words((uint16_t)strt, (uint16_t)stop);

                if (now < 0) {
                    measured_fail++;
                    continue;
                }
                if (now != old) {
                    diff[mode]++;
                    if (now != old + 1) bad_delta++;
                    if (clamped != 0xD8u) bad_stop++;
                }
                if (mode == 1u && clamped == 0xD8u) {
                    unsigned s = strt & 0xFCu;

                    if (s < 0x18u) s = 0x18u;
                    if (s <= 0xD8u) {
                        at_d8++;
                        if (now != (int)((0xD8u - s) / 4u + 2u)) bad_formula++;
                    }
                }
            }
        }
    }
    CHECK(measured_fail == 0u, "every pair measured");
    CHECK(diff[1] == 8800u, "*** T-D-SWEEP: exactly 8,800 hires pairs differ from the base's rule (%u)", diff[1]);
    CHECK(bad_delta == 0u && bad_stop == 0u, "*** T-D-SWEEP: each by +1 word (%u not), each at a masked-clamped stop of $D8 (%u not)",
          bad_delta, bad_stop);
    CHECK(at_d8 > 0u && bad_formula == 0u,
          "*** T-D-SWEEP: every hires result at a clamped stop of $D8 equals (stop - start)/4 + 2 (%u pairs, %u not)", at_d8,
          bad_formula);
    CHECK(diff[0] == 0u, "*** T-D-SWEEP: 0 lores pairs differ (%u)", diff[0]);
}

int main(int argc, char **argv)
{
    printf("R0565 D - the hires unit at a clamped DDFSTOP of $D8 (ADR-0026 A3), %s\n", TREE_NAME);
    t_d_table();
    t_d_line();
    if (argc < 2 || strcmp(argv[1], "nosweep") != 0) {
        t_d_sweep();
    }
    free(g_m);
    return r0565_finish("test_games_d_hires_d8");
}
