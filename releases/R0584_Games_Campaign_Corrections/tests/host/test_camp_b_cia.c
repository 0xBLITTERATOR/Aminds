/*
 * test_camp_b_cia.c - R0584 B (Overlander): with A23-A21 = 101 the CIA windows repeat across $A00000-$BFFFFF, selected by A13/A12:
 * (1,0) -> CIA-A's window, (0,1) -> CIA-B's; A13 = A12 is NOT folded (convention CC-49, rows R-CIA-CORNER-00/-11) (ADR-0016 Amendment A2,
 * RATIFIED 2026-12-10, his Q2 "a: approvo, con la lettura (Recommended)" and Q3 "a: come oggi, due righe (Recommended)";
 * releases/R0584_Games_Campaign_Corrections/specs/spec.md section B).
 *
 * A real machine (am_machine_init, so a chipset is attached) for T-B1..T-B8 and T-B11; a bench memory without a chipset for T-B9's second
 * half. CIA registers used as storage: DDRA (r = 2) and DDRB (r = 3) read back what was written ($BFE201/$BFE301 for CIA-A, $BFD200/$BFD300 for
 * CIA-B), so reading needs no timing and no side effect. No ROM: a synthetic setting only; never the real ROM.
 *
 * Every address of T-B1..T-B6 and T-B11 is a LITERAL, extracted bit by bit by an independent script at Gate 1 (docs/gate1/citation_check.txt,
 * section 5); none is computed by the code under test. T-B7's canonical address is computed IN THE TEST by the node's formula.
 *
 * The "$00" expected at the corners and outside the block is the machine's UNMAPPED value (CC-49). R-CIA-CORNER-00 (A13 = A12 = 0): both pinned
 * emulators (WinUAE cia.cpp:2412-2418, vAmiga Memory.cpp:2239-2240) serve both chips by byte lane there; R-CIA-CORNER-11 (A13 = A12 = 1): both
 * return bus residue and no chip. The $00 here is the machine's decision "as today" (his Q3 a); a later change of CC-49 is made in this test and
 * in the rows together.
 *
 * T-B1..T-B3, T-B6 (the writes that reach a chip), T-B7, T-B8 FAIL on the base; T-B4, T-B5, T-B9 and the status half of T-B11's
 * negatives are regression guards.
 */
#include "r0584_common.h"

#define CIAA_DDRB 0x00BFE301u
#define CIAA_DDRA 0x00BFE201u
#define CIAB_DDRB 0x00BFD300u
#define CIAB_DDRA 0x00BFD200u

static void t_b1(void)
{
    static const uint32_t alias[4] = { 0xBDE301u, 0xB3E301u, 0xBEE301u, 0xA02301u };   /* (A13,A12) = (1,0), r = 3, odd */
    am_machine_t *m = new_machine();
    unsigned i;

    printf("T-B1: CIA-A through its alias, odd byte\n");
    for (i = 0u; i < 4u; i++) {
        uint8_t v = (uint8_t)(0x5Au ^ (i * 0x11u)), got, via;

        wr8(m, alias[i], v);
        got = rd8(m, CIAA_DDRB);
        via = rd8(m, alias[i]);
        CHECK(got == v && via == v, "*** T-B1: write8 $%02X at $%06X: read8 $BFE301 = $%02X, read8 of the alias = $%02X (want $%02X both)", v, (unsigned)alias[i], got, via, v);
        wr8(m, CIAA_DDRB, 0x00u);   /* clear between rows so a stale value cannot satisfy the next */
    }
    free(m);
}

static void t_b2(void)
{
    static const uint32_t alias[4] = { 0xB9D200u, 0xB1D200u, 0xBED200u, 0xA01200u };   /* (A13,A12) = (0,1), r = 2, even */
    am_machine_t *m = new_machine();
    unsigned i;

    printf("T-B2: CIA-B through its alias, even byte\n");
    for (i = 0u; i < 4u; i++) {
        uint8_t v = (uint8_t)(0x3Cu ^ (i * 0x11u)), got, via;

        wr8(m, alias[i], v);
        got = rd8(m, CIAB_DDRA);
        via = rd8(m, alias[i]);
        CHECK(got == v && via == v, "*** T-B2: write8 $%02X at $%06X: read8 $BFD200 = $%02X, read8 of the alias = $%02X (want $%02X both)", v, (unsigned)alias[i], got, via, v);
        wr8(m, CIAB_DDRA, 0x00u);
    }
    free(m);
}

static void t_b3(void)
{
    am_machine_t *m = new_machine();

    printf("T-B3: the canonical windows still work and the alias is the SAME register\n");
    wr8(m, 0xBFE301u, 0x11u);
    CHECK(rd8(m, 0xBDE301u) == 0x11u, "*** T-B3: write8 $11 at $BFE301, read8 $BDE301 = $%02X (want $11)", rd8(m, 0xBDE301u));
    wr8(m, 0xBFD200u, 0x22u);
    CHECK(rd8(m, 0xB9D200u) == 0x22u, "*** T-B3: write8 $22 at $BFD200, read8 $B9D200 = $%02X (want $22)", rd8(m, 0xB9D200u));
    CHECK(rd8(m, 0xBFE301u) == 0x11u && rd8(m, 0xBFD200u) == 0x22u, "T-B3: the canonical reads are still right ($BFE301 = $%02X, $BFD200 = $%02X)", rd8(m, 0xBFE301u), rd8(m, 0xBFD200u));
    free(m);
}

static void t_b4(void)
{
    /* the corners (CC-49, R-CIA-CORNER-00 / R-CIA-CORNER-11); (A13,A12) = (0,0) and (1,1), literal rows */
    static const uint32_t c00_odd[3] = { 0xB90301u, 0xA00301u, 0xBF0301u };
    static const uint32_t c00_even[2] = { 0xB90200u, 0xA00200u };
    static const uint32_t c11_odd[3] = { 0xBFF301u, 0xBDF301u, 0xA03301u };
    static const uint32_t c11_even[2] = { 0xBFF200u, 0xBDF200u };
    const uint32_t *rows[4] = { c00_odd, c00_even, c11_odd, c11_even };
    const unsigned n[4] = { 3u, 2u, 3u, 2u };
    am_machine_t *m = new_machine();
    unsigned g, i, ok = 0u, all = 0u;

    printf("T-B4: the corners are UNMAPPED, as today (R-CIA-CORNER-00, R-CIA-CORNER-11)\n");
    for (g = 0u; g < 4u; g++) {
        for (i = 0u; i < n[g]; i++) {
            am_status_t st = am_memory_write8(&m->memory, rows[g][i], 0x77u);
            uint8_t back = rd8(m, rows[g][i]);

            all++;
            if (st == AM_OK && back == 0x00u) {
                ok++;
            } else {
                printf("    corner $%06X: write status %d, read $%02X\n", (unsigned)rows[g][i], (int)st, back);
            }
        }
    }
    CHECK(ok == all, "*** T-B4: every corner write is AM_OK and every corner read is $00 (the UNMAPPED value, CC-49): %u of %u", ok, all);
    CHECK(rd8(m, CIAA_DDRB) == 0x00u && rd8(m, CIAB_DDRA) == 0x00u, "*** T-B4: CIA-A DDRB ($%02X) and CIA-B DDRA ($%02X) still $00, read at the CANONICAL windows", rd8(m, CIAA_DDRB), rd8(m, CIAB_DDRA));
    free(m);
}

static void t_b5(void)
{
    static const uint32_t out[4] = { 0x9FE301u, 0xDFE301u, 0xE3E301u, 0x5DE301u };   /* A23-A21 = 100, 110, 111, 010; (A13,A12) = (1,0) */
    am_machine_t *m = new_machine();
    unsigned i, bad = 0u;

    printf("T-B5: outside the block (A23-A21 != 101) nothing aliases\n");
    for (i = 0u; i < 4u; i++) {
        wr8(m, out[i], 0x77u);
        if (rd8(m, out[i]) != 0x00u) {
            bad++;
        }
    }
    CHECK(bad == 0u, "*** T-B5: write8 $77 at $9FE301 $DFE301 $E3E301 $5DE301: each read8 = $00 (the UNMAPPED / placeholder value, CC-49; %u bad)", bad);
    CHECK(rd8(m, CIAA_DDRB) == 0x00u, "*** T-B5: CIA-A DDRB still $00 ($%02X)", rd8(m, CIAA_DDRB));
    free(m);
}

static void t_b6(void)
{
    am_machine_t *m = new_machine();

    printf("T-B6: the lanes (ADR-0022 D3) through the alias\n");
    wr8(m, 0xBDE300u, 0xA5u);      /* even byte at a CIA-A alias: no chip */
    wr8(m, 0xB9D201u, 0xA5u);      /* odd byte at a CIA-B alias: no chip */
    CHECK(rd8(m, CIAA_DDRB) == 0x00u && rd8(m, CIAB_DDRA) == 0x00u && rd8(m, 0xBDE300u) == 0x00u && rd8(m, 0xB9D201u) == 0x00u,
          "*** T-B6: a byte at the WRONG parity ($BDE300, $B9D201) selects no chip: DDRB $%02X, DDRA $%02X, reads $%02X $%02X (want all $00)",
          rd8(m, CIAA_DDRB), rd8(m, CIAB_DDRA), rd8(m, 0xBDE300u), rd8(m, 0xB9D201u));
    (void)am_memory_write16(&m->memory, 0xBDE300u, 0xA55Au);
    CHECK(rd8(m, CIAA_DDRB) == 0x5Au, "*** T-B6: write16 $A55A at $BDE300: the odd byte reaches CIA-A DDRB = $%02X (want $5A); the even byte nothing (CC-1)", rd8(m, CIAA_DDRB));
    (void)am_memory_write16(&m->memory, 0xB9D200u, 0xA55Au);
    CHECK(rd8(m, CIAB_DDRA) == 0xA5u, "*** T-B6: write16 $A55A at $B9D200: the even byte reaches CIA-B DDRA = $%02X (want $A5); the odd byte nothing", rd8(m, CIAB_DDRA));
    wr8(m, CIAA_DDRB, 0x00u);
    (void)am_memory_write32(&m->memory, 0xBDE300u, 0x11223344u);
    CHECK(rd8(m, CIAA_DDRB) == 0x44u, "*** T-B6: write32 $11223344 at $BDE300: four byte cycles, the odd ones ($22, $44) reach CIA-A DDRB in order: DDRB = $%02X (want $44)", rd8(m, CIAA_DDRB));
    free(m);
}

static uint32_t g_x;
static uint32_t xs32(void)
{
    g_x ^= g_x << 13;
    g_x ^= g_x >> 17;
    g_x ^= g_x << 5;
    return g_x;
}

static void t_b7(void)
{
    am_machine_t *m1 = new_machine();
    am_machine_t *m2 = new_machine();
    unsigned i, shown = 0u;

    printf("T-B7: differential - 4,096 byte writes at an alias against the canonical address, two machines\n");
    g_x = 0x5A17B0C0u;
    for (i = 0u; i < 4096u; i++) {
        uint32_t r = xs32();
        uint32_t a = 0x00A00000u | (r & 0x001FFFFFu);      /* A23-A21 = 101, the other bits free */
        uint32_t canon;
        uint8_t v = (uint8_t)(xs32() >> 7);

        a &= ~0x00003000u;
        a |= ((i & 1u) == 0u) ? 0x00002000u : 0x00001000u;  /* (A13,A12) = (1,0) or (0,1) alternately */
        canon = (((a & 0x00003000u) == 0x00002000u) ? 0x00BFE000u : 0x00BFD000u) | (a & 0x00000FFFu);
        if (shown < 8u) {
            printf("    pair %u: alias $%06X -> canonical $%06X value $%02X\n", shown, (unsigned)a, (unsigned)canon, v);
            shown++;
        }
        wr8(m1, a, v);
        wr8(m2, canon, v);
        (void)elapse(m1, 4u);
        (void)elapse(m2, 4u);
    }
#ifndef R0584_TREE_REFERENCE
    /* am_chipset_state_equal is the machine's instrument (R0541); the Reference has none, so there the two am_cia_t pairs below are the comparison */
    CHECK(am_chipset_state_equal(&m1->chipset, &m2->chipset) != 0, "*** T-B7: after 4,096 writes (seed $5A17B0C0) the two chipsets are state-equal");
#endif
    CHECK(memcmp(&m1->chipset.cia_a, &m2->chipset.cia_a, sizeof m1->chipset.cia_a) == 0 && memcmp(&m1->chipset.cia_b, &m2->chipset.cia_b, sizeof m1->chipset.cia_b) == 0,
          "*** T-B7: the two am_cia_t pairs are memcmp-equal");
    free(m1);
    free(m2);
}

static void t_b8(void)
{
    unsigned k, differ_from_first = 0u, mismatch = 0u;
    uint64_t first = 0u;

    printf("T-B8: the class - a timed byte read at the alias costs the canonical cycle's colour clocks (ESYNC, the E clock), at each phase\n");
    for (k = 0u; k < 10u; k++) {
        am_machine_t *ma = new_machine();
        am_machine_t *mc = new_machine();
        uint64_t b0, b1, da, dc;

        (void)elapse(ma, 40u + k);
        (void)elapse(mc, 40u + k);
        b0 = ma->timing.cck;
        (void)rd8(ma, 0xBDE301u);
        da = ma->timing.cck - b0;
        b1 = mc->timing.cck;
        (void)rd8(mc, 0xBFE301u);
        dc = mc->timing.cck - b1;
        if (da != dc) {
            mismatch++;
            printf("    phase %u: alias %llu CCK, canonical %llu CCK\n", k, (unsigned long long)da, (unsigned long long)dc);
        }
        if (k == 0u) {
            first = dc;
        } else if (dc != first) {
            differ_from_first++;
        }
        free(ma);
        free(mc);
    }
    CHECK(mismatch == 0u, "*** T-B8: alias and canonical read cost the same CCK at every one of 10 phases (%u mismatches)", mismatch);
    CHECK(differ_from_first > 0u, "T-B8 (instrument): the canonical cost varies with the phase (%u of 9 differ from phase 0): the E clock is seen", differ_from_first);
}

static void t_b9(void)
{
    am_machine_t *m = new_machine();
    am_memory_t bench;
    am_status_t sa, sc, ra, rc;
    uint16_t w = 0u;
    uint8_t b = 0xEEu;

    printf("T-B9: the storage helpers and the bench posture\n");
    sa = am_memory_storage_write16(&m->memory, 0xBDE300u, 0x1234u);
    sc = am_memory_storage_write16(&m->memory, 0xBFE300u, 0x1234u);
    ra = am_memory_storage_read16(&m->memory, 0xBDE300u, &w);
    rc = am_memory_storage_read16(&m->memory, 0xBFE300u, &w);
    CHECK(sa == sc && ra == rc, "*** T-B9: storage write16 status alias %d / canonical %d, read16 status alias %d / canonical %d (want equal: the device window's refusal, U6)", (int)sa, (int)sc, (int)ra, (int)rc);
    free(m);
    CHECK(am_memory_init(&bench) == AM_OK, "T-B9: a bare am_memory_init (no chipset)");
    CHECK(am_memory_write8(&bench, 0xBDE301u, 0x5Au) == AM_OK && am_memory_read8(&bench, 0xBDE301u, &b) == AM_OK && b == 0x00u,
          "*** T-B9: no chipset: write8 at $BDE301 is AM_OK and read8 is $%02X (want $00, the window's placeholder)", b);
}

static void t_b11(void)
{
    am_machine_t *m = new_machine();

    printf("T-B11: the node's PRINTED patterns, instantiated at r = 2 with the x bits not all zero (the dissent A2.3, executable)\n");
    wr8(m, 0xB592AAu, 0x6Bu);   /* printed 'CIAA' pattern: (A13,A12) = (0,1), A0 = 0: the machine follows the prose, so it is CIA-B's alias, even byte */
    CHECK(rd8(m, 0xBFD200u) == 0x6Bu && rd8(m, 0xBFE201u) == 0x00u,
          "*** T-B11: $B592AA (printed CIAA pattern) reaches CIA-B's DDRA ($BFD200 = $%02X, want $6B), not CIA-A's ($BFE201 = $%02X, want $00)", rd8(m, 0xBFD200u), rd8(m, 0xBFE201u));
    wr8(m, 0xB5A2ABu, 0x9Cu);   /* printed 'CIAB' pattern: (A13,A12) = (1,0), A0 = 1: CIA-A's alias, odd byte */
    CHECK(rd8(m, 0xBFE201u) == 0x9Cu && rd8(m, 0xBFD200u) == 0x6Bu,
          "*** T-B11: $B5A2AB (printed CIAB pattern) reaches CIA-A's DDRA ($BFE201 = $%02X, want $9C), not CIA-B's ($BFD200 = $%02X, want $6B, unchanged)", rd8(m, 0xBFE201u), rd8(m, 0xBFD200u));
    free(m);
}

int main(void)
{
    t_b1();
    t_b2();
    t_b3();
    t_b4();
    t_b5();
    t_b6();
    t_b7();
    t_b8();
    t_b9();
    t_b11();
    return r0584_finish("test_camp_b_cia");
}
