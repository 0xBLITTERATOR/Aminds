/*
 * R0580 - T-QUIET-EQ (specs/right_edge.txt 7.2, RE-7.1..RE-7.3; ADR-0054 A2, RATIFIED by Francesco 2026-12-04, "a: ratifico (Recommended)").
 *
 * THE CLOSED-FORM QUIET RUN AGAINST THE PER-PERIOD LOOP. den_quiet_run advances Denise's window state (den_hdiw, den_pgate, den_vlast) over
 * a run of cnt colour clocks from h by at most three events in position order and decides any_in from at most four constant segments
 * (ADR-0054 A2, D-A2.2/D-A2.2b). This test's ORACLE is the per-period evaluation of section 0's rule written out here from the specification's
 * text, sharing no code with the trees: for every period of every clock of the run, p = 2 hpos + (q >= 2) (a run never contains hpos 0, so
 * c = p), the clear at the first period whose p equals AM_DEN_PICTURE_END_P, then c == HSTART (flip-flop and gate set), then c == HSTOP
 * (flip-flop cleared), then in = vert && den_hdiw && den_pgate with vert = den_vprev below AM_DEN_PICTURE_END_P and vertical_open from it.
 *
 * COMPARED, every case: the final den_hdiw, den_pgate, den_vlast; den_vprev untouched; the collision effect (the run's one den_collide(0, 0, 1)
 * when some period is in window, nothing otherwise: the collision register equals hits(0, 0) or stays 0); the 4 cnt emitted periods.
 *
 * THE GRID (7.2, revision 3 m-9 included): h in 1..226; cnt in {1, 2, 3, 7, 15, 16, 31, 64, 225 - h} clipped to h + cnt <= 227;
 * den_hdiw, den_vprev, den_pgate, vertical_open in {0, 1}; HSTART in {0, 1, 2, 2h - 1, 2h, 2(h+cnt) - 1, 2(h+cnt), 255} and, added by Gate 3,
 * {B - 1, B, B + 1} (the clear and the match at one position: RM30, RM45); HSTOP in {256, 2h + 255 clipped to 511, 453, 454, 455, 456, 511} and
 * the run-edge values 2h, 2h + 1, 2(h+cnt) - 1, 2(h+cnt) where they are in 256..511. Values outside a register's range are dropped. B is the
 * build's AM_DEN_PICTURE_END_P: the test is built at 15 (the value) and at 30 and 36 (-DAM_DEN_PICTURE_END_P=30u / 36u), in both trees.
 *
 * O(1) in cnt is checked STRUCTURALLY by check_right_edge_text.sh (no loop in den_quiet_run outside den_emit_run), not here (7.2).
 *
 * A SINGLE TRANSLATION UNIT (R0553's test_denise_sprq.c shape for the machine, R0443's test_collision_lut.c for the Reference): this file
 * #includes the tree's Denise source so the static den_quiet_run is reachable. Built twice: plain (the machine, src/machine/am_denise.c) and
 * with R0580_TREE_REFERENCE (reference/src/machine/am_chipset.c, plus tests/machine/single_tu_link_stubs.c and the stubs below, which TRAP:
 * this harness calls no CIA, memory or timing function).
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef R0580_TREE_REFERENCE
#include "am_chipset.c"
typedef am_chipset_t den_t;
#define TREE_NAME "the FROZEN REFERENCE tree"
#define D_DIWSTRT(d) ((d)->diwstrt)
#define D_DIWSTOP(d) ((d)->diwstop)
#define D_CLX(d)     ((d)->clxdat)
#define D_REBUILD(d) den_collide_rebuild(d)
static void trap(const char *what) { fprintf(stderr, "test_right_edge_quiet: %s reached - this single-TU harness calls none\n", what); abort(); }
am_status_t am_cia_init(am_cia_t *cia) { (void)cia; trap("am_cia_init"); return AM_OK; }
am_status_t am_cia_reset(am_cia_t *cia) { (void)cia; trap("am_cia_reset"); return AM_OK; }
am_status_t am_cia_e_tick(am_cia_t *cia) { (void)cia; trap("am_cia_e_tick"); return AM_OK; }
am_status_t am_cia_tod_tick(am_cia_t *cia) { (void)cia; trap("am_cia_tod_tick"); return AM_OK; }
am_status_t am_memory_storage_read16(const am_memory_t *m, uint32_t a, uint16_t *o) { (void)m; (void)a; (void)o; trap("am_memory_storage_read16"); return AM_OK; }
am_status_t am_memory_storage_write16(am_memory_t *m, uint32_t a, uint16_t v) { (void)m; (void)a; (void)v; trap("am_memory_storage_write16"); return AM_OK; }
am_status_t am_timing_field_is_long(const am_timing_t *t, int *o) { (void)t; (void)o; trap("am_timing_field_is_long"); return AM_OK; }
#else
#include "am_denise.c"
typedef am_denise_t den_t;
#define TREE_NAME "the machine tree"
#define D_DIWSTRT(d) ((d)->diwstrt)
#define D_DIWSTOP(d) ((d)->diwstop)
#define D_CLX(d)     ((d)->clx_work)
#define D_REBUILD(d) den_collide_rebuild(d)
#endif

#define B ((unsigned)AM_DEN_PICTURE_END_P)

/* two lines for the vertical half: VSTART 64 (DIWSTRT $40xx), VSTOP 300 (DIWSTOP $2Cxx: V8 = NOT V7 = 1, node0084's rule as
 * am_den_vertical_open spells it); line 100 is open, line 30 is closed (asserted per case through den_window itself) */
#define V_OPEN   100u
#define V_CLOSED 30u

static den_t g_d;
static uint16_t g_hits00;
static unsigned long g_cases, g_bad, g_vbad, g_any[2];

/* the oracle: section 0's rule, period by period */
typedef struct { unsigned hdiw, pgate, any; } orc_t;
static orc_t oracle(unsigned h, unsigned cnt, unsigned hdiw, unsigned pgate, unsigned vprev, unsigned vo, unsigned hstart, unsigned hstop)
{
    orc_t r;
    unsigned hp, q;
    r.any = 0u;
    for (hp = h; hp < h + cnt; hp++) {
        for (q = 0u; q < 4u; q++) {
            unsigned p = 2u * hp + ((q >= 2u) ? 1u : 0u);
            unsigned vert;
            if (p == B && (q & 1u) == 0u) pgate = 0u;
            if (p == hstart) { hdiw = 1u; pgate = 1u; }
            if (p == hstop) hdiw = 0u;
            vert = (p < B) ? vprev : vo;
            if (vert && hdiw && pgate) r.any = 1u;
        }
    }
    r.hdiw = hdiw; r.pgate = pgate;
    return r;
}

static void one(unsigned h, unsigned cnt, unsigned hdiw, unsigned pgate, unsigned vprev, unsigned vo, unsigned hstart, unsigned hstop)
{
    orc_t o = oracle(h, cnt, hdiw, pgate, vprev, vo, hstart, hstop);
    unsigned v = vo ? V_OPEN : V_CLOSED;
    uint16_t hs, he;
    int vopen;
    g_d.den_hdiw = (uint8_t)hdiw; g_d.den_pgate = (uint8_t)pgate; g_d.den_vprev = (uint8_t)vprev; g_d.den_vlast = (uint8_t)(1u - vo);
    D_DIWSTRT(&g_d) = (uint16_t)(0x4000u | hstart);
    D_DIWSTOP(&g_d) = (uint16_t)(0x2C00u | (hstop - 256u));
    D_CLX(&g_d) = 0u;
    g_d.den_units = 0u;
    den_window(&g_d, v, &hs, &he, &vopen);
    if (hs != hstart || he != hstop || (vopen ? 1u : 0u) != vo) { if (g_vbad++ < 5u) printf("  *** T-QUIET-EQ harness: den_window gives %u %u %d for %u %u %u\n", hs, he, vopen, hstart, hstop, vo); return; }
    den_quiet_run(&g_d, h, cnt, v);
    g_cases++;
    g_any[o.any]++;
    if (g_d.den_hdiw != o.hdiw || g_d.den_pgate != o.pgate || g_d.den_vlast != vo || g_d.den_vprev != vprev
        || D_CLX(&g_d) != (o.any ? g_hits00 : 0u) || g_d.den_units != 4u * cnt) {
        if (g_bad++ < 10u)
            printf("  *** T-QUIET-EQ h %u cnt %u in (hdiw %u pgate %u vprev %u vo %u) HSTART %u HSTOP %u B %u: run (hdiw %u pgate %u vlast %u vprev %u clx %04x units %u), "
                   "loop (hdiw %u pgate %u vlast %u any %u -> clx %04x units %u)\n",
                   h, cnt, hdiw, pgate, vprev, vo, hstart, hstop, B, g_d.den_hdiw, g_d.den_pgate, g_d.den_vlast, g_d.den_vprev, D_CLX(&g_d), g_d.den_units,
                   o.hdiw, o.pgate, vo, o.any, o.any ? g_hits00 : 0u, 4u * cnt);
    }
}

static unsigned add(unsigned *a, unsigned n, long x, long lo, long hi)
{
    unsigned i;
    if (x < lo || x > hi) return n;
    for (i = 0u; i < n; i++) if (a[i] == (unsigned)x) return n;
    a[n] = (unsigned)x;
    return n + 1u;
}

int main(void)
{
    static const unsigned cnts[9] = { 1u, 2u, 3u, 7u, 15u, 16u, 31u, 64u, 0u };
    unsigned h, ci, bits, a, b;
    unsigned straddle = 0u, coincide = 0u;

    printf("R0580 T-QUIET-EQ %s, B = %u: the closed-form quiet run against the per-period loop\n", TREE_NAME, B);
    memset(&g_d, 0, sizeof(g_d));
    D_REBUILD(&g_d);                        /* CLXCON = 0: hits(0, 0) is the playfield-to-playfield bit */
    den_collide(&g_d, 0u, 0u, 1);
    g_hits00 = D_CLX(&g_d);
    printf("  hits(0, 0) with CLXCON 0 = $%04x\n", g_hits00);

    for (h = 1u; h <= 226u; h++) {
        for (ci = 0u; ci < 9u; ci++) {
            long want = (ci == 8u) ? 225L - (long)h : (long)cnts[ci];
            unsigned cnt, hsv[16], hev[16], nhs = 0u, nhe = 0u;
            if (want < 1L) continue;                                   /* 225 - h for h >= 225 */
            cnt = (h + (unsigned)want > 227u) ? 227u - h : (unsigned)want; /* clipped to h + cnt <= 227 */
            nhs = add(hsv, nhs, 0, 0, 255); nhs = add(hsv, nhs, 1, 0, 255); nhs = add(hsv, nhs, 2, 0, 255);
            nhs = add(hsv, nhs, (long)(2u * h) - 1, 0, 255); nhs = add(hsv, nhs, 2u * h, 0, 255);
            nhs = add(hsv, nhs, (long)(2u * (h + cnt)) - 1, 0, 255); nhs = add(hsv, nhs, 2u * (h + cnt), 0, 255); nhs = add(hsv, nhs, 255, 0, 255);
            nhs = add(hsv, nhs, (long)B - 1, 0, 255); nhs = add(hsv, nhs, B, 0, 255); nhs = add(hsv, nhs, B + 1u, 0, 255);
            nhe = add(hev, nhe, 256, 256, 511); nhe = add(hev, nhe, (2u * h + 255u > 511u) ? 511u : 2u * h + 255u, 256, 511);
            nhe = add(hev, nhe, 453, 256, 511); nhe = add(hev, nhe, 454, 256, 511); nhe = add(hev, nhe, 455, 256, 511);
            nhe = add(hev, nhe, 456, 256, 511); nhe = add(hev, nhe, 511, 256, 511);
            nhe = add(hev, nhe, 2u * h, 256, 511); nhe = add(hev, nhe, 2u * h + 1u, 256, 511);
            nhe = add(hev, nhe, (long)(2u * (h + cnt)) - 1, 256, 511); nhe = add(hev, nhe, 2u * (h + cnt), 256, 511);
            if (2u * h < B && B <= 2u * (h + cnt) - 1u) straddle++;
            for (bits = 0u; bits < 16u; bits++)
                for (a = 0u; a < nhs; a++) {
                    if (hsv[a] == B && 2u * h <= B && B < 2u * (h + cnt)) coincide++;
                    for (b = 0u; b < nhe; b++)
                        one(h, cnt, bits & 1u, (bits >> 1) & 1u, (bits >> 2) & 1u, (bits >> 3) & 1u, hsv[a], hev[b]);
                }
        }
    }
    printf("  %lu cases (%lu with a period in window, %lu without); runs straddling B: %u; cases with HSTART = B inside the run: %u\n",
           g_cases, g_any[1], g_any[0], straddle, coincide);
    {
        int ok = (g_bad == 0u && g_vbad == 0u && g_cases > 0u && g_any[0] > 0u && g_any[1] > 0u && straddle > 0u && coincide > 0u && g_hits00 != 0u);
        printf("  [%s] *** T-QUIET-EQ every case equal to the per-period loop (final den_hdiw, den_pgate, den_vlast, den_vprev, the collision effect, "
               "the emitted periods): %lu of %lu differ; harness %lu\n", ok ? "PASS" : "FAIL", g_bad, g_cases, g_vbad);
        printf("R0580 T-QUIET-EQ %s B = %u: 1 check, %d failed\n", TREE_NAME, B, ok ? 0 : 1);
        return ok ? 0 : 1;
    }
}
