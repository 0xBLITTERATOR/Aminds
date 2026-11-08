/*
 * R0553 - the machine's sprite predicate admits an armed channel whose data
 * words are both zero (ADR-0042 Amendment A1, RATIFIED by Francesco
 * 2026-11-08: "R0553 A1: ratifico"; docs/adr_0042_a1.md, A1.5 items 2-4).
 *
 * A SINGLE TRANSLATION UNIT: this file #includes src/machine/am_denise.c with
 * AM_DENISE_SPRQ_SELFTEST defined (the R0443 / R0445 shape), so the static
 * den_* functions and the comparator's switch are reachable. am_denise.c
 * references nothing outside itself but memcpy and memset, so it links
 * standalone. Two instances of the same code are driven with the same
 * records:
 *
 *   G  the gated machine: the shipped code path (switch 0);
 *   U  the comparator: the sprite skip and the quiet run's admission ignore
 *      den_spr_quiet (switch 1), so every clock runs den_tick; the flag is
 *      still computed, from inputs equal in both (D3-A1).
 *
 * WHAT IS COMPARED (D3-A1). At every observed inter-tick instant, the whole
 * am_denise_t field by field, with exactly these exceptions, named:
 *   - spr_sr_left[n] of a channel whose shifters are both 0 (D2-A1);
 *   - the collision keys (cur_key, work_key, last_key, due_key), compared by
 *     ORDER CLASS against every entry key of every record fed so far: two
 *     keys are in the same class iff the same entry keys lie below each.
 *     This is ADR-0066 D2's ratified quiet-run exception (review C1);
 *   - nothing else: the ring, its indices, the cursors and the counters are
 *     compared too, although D3-A1 would allow them to differ.
 * At every line end, the published row (colour, code, sprite presence) by
 * value, and after am_denise_take_merge the merged mask post-filter for every
 * possible reset key (each entry key, and 0), as machine_merge filters it
 * (am_machine.c:346-348).
 *
 * THREE SCHEDULES per scenario: STEP (am_denise_continue one clock at a
 * time: every inter-tick instant), CHUNK (continue to seeded random clocks:
 * multi-clock quiet runs observed mid-line) and WHOLE (am_denise_replay of the
 * closed record, the machine's own path; observed at the line end).
 *
 * THE FLAG'S INVARIANT (A1.5 item 4), on G, from the ADR's text and sharing no
 * code with am_denise.c (pred_a1 below):
 *   SAFETY     flag => D1-A1's predicate, at every observed instant;
 *   LIVENESS   predicate => flag, right after the hpos == 0 tick (in STEP, on
 *              lines with no CPU-phase SPRx entry at hpos 0, which would clear
 *              the flag after the tick by D2's clearing site);
 *   PLACEMENT  the flag goes 0 -> 1 only across a step that ticked hpos 0 or
 *              applied a RESET entry (or a reset-only record).
 *
 * THE COLLISION WALK (A1.3) is checked separately against the 16-step loop it
 * replaced (COLLWALK): G and U share the walk, so the comparator cannot see it.
 *
 * NTSC (A1.5 item 3's last scenario) IS NOT EXERCISED, BECAUSE IT CANNOT BE:
 * the machine refuses the NTSC profile at init (am_machine.c:142, ADR-0066 D1,
 * "The new machine is PAL only ... and refuses the NTSC profile at init"), and
 * the replay runs every record to clock 226. Recorded in
 * docs/gate3_implementation_notes.md.
 *
 * The mutants (A1.5 items 2 and 4) are built by mutate_denise_sprq.sh in this
 * directory; each must fail here, on the case named for it.
 */
/* the comparator's switch: this file's own state, named to am_denise.c through a macro (it declares no object of its own) */
static int g_ungated;
#define AM_DENISE_SPRQ_SELFTEST
#define AM_DENISE_SPRQ_UNGATED (g_ungated != 0)
#include "am_denise.c"

#include <stdio.h>
#include <stdlib.h>

static int g_failures = 0;
static int g_checks = 0;

#define CHECK(cond, ...) \
    do { \
        g_checks++; \
        if (cond) { printf("  [PASS] "); printf(__VA_ARGS__); printf("\n"); } \
        else { printf("  [FAIL] "); printf(__VA_ARGS__); printf("\n"); g_failures++; } \
    } while (0)

/* quiet in the loops: only the first few failures per case print */
static unsigned g_case_fail;
static const char *g_case = "";
#define QCHECK(cond, ...) \
    do { \
        g_checks++; \
        if (!(cond)) { \
            g_failures++; \
            if (g_case_fail++ < 4u) { printf("  [FAIL] %s: ", g_case); printf(__VA_ARGS__); printf("\n"); } \
        } \
    } while (0)

/* ------------------------------------------------------------------ *
 * Registers and records
 * ------------------------------------------------------------------ */
#define SPR(ch, k) ((uint8_t)(AM_CHIPSET_CUSTOM_SPR0POS + 4u * (unsigned)(ch) + (unsigned)(k)))
enum { K_POS = 0, K_CTL = 1, K_DATA = 2, K_DATB = 3 };
#define VPOS0 100u          /* inside the window below: vertical 0x2C .. 0x12C */
#define MAXREC 24
#define MAXKEYS 8192

typedef struct { uint8_t hpos, phase, kind, select; uint16_t value; } ent_t;

typedef struct {
    am_den_record_t rec[MAXREC];
    unsigned n;
    unsigned no_live_check[MAXREC];   /* a CPU-phase SPRx entry at hpos 0 in this record */
} scen_t;

static scen_t g_s;
static uint64_t g_serial;

/* the entries of one line, sorted by (hpos, phase) into append = key order */
static ent_t g_ent[256];
static unsigned g_nent;

static void e_reg(uint8_t h, uint8_t phase, uint8_t sel, uint16_t v)
{
    g_ent[g_nent].hpos = h; g_ent[g_nent].phase = phase; g_ent[g_nent].kind = AM_DEN_KIND_REG;
    g_ent[g_nent].select = sel; g_ent[g_nent].value = v; g_nent++;
}
static void e_cpu(uint8_t h, uint8_t sel, uint16_t v) { e_reg(h, AM_DEN_PHASE_CPU, sel, v); }
static void e_reset(uint8_t h, uint8_t kind)
{
    g_ent[g_nent].hpos = h; g_ent[g_nent].phase = AM_DEN_PHASE_CPU; g_ent[g_nent].kind = kind;
    g_ent[g_nent].select = 0u; g_ent[g_nent].value = 0u; g_nent++;
}
/* a sprite at lores start s on channel ch, written by the CPU at clock h: POS, CTL, then DATB, then DATA (which arms) */
static void e_sprite(uint8_t h, unsigned ch, unsigned s, uint16_t data, uint16_t datb)
{
    e_cpu(h, SPR(ch, K_POS), (uint16_t)(0x2C00u | ((s >> 1) & 0xFFu)));
    e_cpu(h, SPR(ch, K_CTL), (uint16_t)(s & 1u));
    e_cpu(h, SPR(ch, K_DATB), datb);
    e_cpu(h, SPR(ch, K_DATA), data);
}
/* the same CTL value again: disarms, start unchanged (C-DS10) */
static void e_disarm(uint8_t h, unsigned ch, unsigned s) { e_cpu(h, SPR(ch, K_CTL), (uint16_t)(s & 1u)); }

static void line_end(int reset_only)
{
    am_den_record_t *r;
    unsigned i, j, live_off = 0u;
    if (g_s.n >= MAXREC) { printf("scenario too long\n"); exit(2); }
    r = &g_s.rec[g_s.n];
    /* stable insertion sort by (hpos, phase) */
    for (i = 1u; i < g_nent; i++) {
        ent_t t = g_ent[i];
        j = i;
        while (j > 0u && ((unsigned)g_ent[j - 1u].hpos * 4u + g_ent[j - 1u].phase) > ((unsigned)t.hpos * 4u + t.phase)) { g_ent[j] = g_ent[j - 1u]; j--; }
        g_ent[j] = t;
    }
    am_den_record_open(r, ++g_serial, 0u, (uint16_t)VPOS0, (uint8_t)(g_s.n == 0u ? 1u : 0u));
    for (i = 0u; i < g_nent; i++) {
        if (am_den_record_append(r, g_ent[i].hpos, g_ent[i].phase, g_ent[i].kind, g_ent[i].select, g_ent[i].value, NULL) != AM_OK) {
            printf("append failed\n"); exit(2);
        }
        if (g_ent[i].hpos == 0u && g_ent[i].phase == AM_DEN_PHASE_CPU && g_ent[i].kind == AM_DEN_KIND_REG
                && g_ent[i].select >= AM_CHIPSET_CUSTOM_SPR0POS && g_ent[i].select <= AM_CHIPSET_CUSTOM_SPR7DATB) live_off = 1u;
    }
    if (reset_only) r->reset_only = 1u;   /* as the bus marks a record that only resets (am_denise_process_reset_only) */
    g_s.no_live_check[g_s.n] = live_off;
    g_s.n++;
    g_nent = 0u;
}
static void line(void) { line_end(0); }

/* the display set-up every scenario starts with: the window, colours, lores, no planes */
static void e_display(void)
{
    unsigned c;
    e_cpu(0u, AM_CHIPSET_CUSTOM_DIWSTRT, 0x2C81u);
    e_cpu(0u, AM_CHIPSET_CUSTOM_DIWSTOP, 0x2CC1u);
    e_cpu(0u, AM_CHIPSET_CUSTOM_BPLCON0, 0x0200u);
    for (c = 0u; c < 32u; c++) e_cpu(0u, (uint8_t)(AM_CHIPSET_CUSTOM_COLOR00 + c), (uint16_t)(0x0111u * (c & 15u) + c));
}

/* ------------------------------------------------------------------ *
 * The predicate, from the ADR's text (D1-A1), and the order class
 * ------------------------------------------------------------------ */
static int pred_a1(const am_denise_t *d)
{
    unsigned n;
    for (n = 0u; n < 8u; n++) {
        int quiet = d->spr_out[n] == 0u && d->spr_sr_a[n] == 0u && d->spr_sr_b[n] == 0u
                    && (d->spr_armed[n] == 0u || (d->spr_data[n] == 0u && d->spr_datb[n] == 0u));
        if (!quiet) return 0;
    }
    return 1;
}

static am_den_key_t g_keys[MAXKEYS];
static unsigned g_nkeys;

static unsigned key_class(am_den_key_t k)
{
    unsigned i, c = 0u;
    for (i = 0u; i < g_nkeys; i++) if (g_keys[i] < k) c++;
    return c;
}

/* ------------------------------------------------------------------ *
 * The comparison (D3-A1)
 * ------------------------------------------------------------------ */
static am_denise_t G, U;
static unsigned long g_ex_counter, g_ex_key, g_gated_instants;

#define FEQ(f) QCHECK(G.f == U.f, "%s: field " #f " differs (%llu vs %llu)", where, (unsigned long long)G.f, (unsigned long long)U.f)
#define AEQ(f) QCHECK(memcmp(G.f, U.f, sizeof G.f) == 0, "%s: array " #f " differs", where)

static void keq(const char *where, const char *name, unsigned idx, am_den_key_t kg, am_den_key_t ku)
{
    if (kg == ku) return;
    QCHECK(key_class(kg) == key_class(ku), "%s: %s[%u] differs outside its order class (%llx vs %llx)", where, name, idx,
           (unsigned long long)kg, (unsigned long long)ku);
    g_ex_key++;
}

static void compare(const char *where)
{
    unsigned n, b;
    FEQ(initialized);
    FEQ(bplcon0); FEQ(bplcon1); FEQ(bplcon2); FEQ(diwstrt); FEQ(diwstop);
    AEQ(colour); FEQ(clxcon);
    AEQ(spr_pos); AEQ(spr_ctl); AEQ(spr_data); AEQ(spr_datb); AEQ(spr_armed);
    QCHECK(memcmp(&G.den_dl, &U.den_dl, sizeof G.den_dl) == 0, "%s: den_dl differs", where);
    AEQ(clx_cpf_lut); AEQ(clx_sp_lut); AEQ(den_sr);
    FEQ(den_hold); FEQ(den_line_vpos); FEQ(den_units); FEQ(den_done_vpos); FEQ(den_done_units);
    AEQ(den_line); AEQ(den_code); AEQ(den_spr);
    FEQ(den_sr_left); FEQ(den_out); FEQ(den_cur); FEQ(den_pf_quiet); FEQ(den_spr_quiet);
    AEQ(spr_sr_a); AEQ(spr_sr_b); AEQ(spr_out);
    for (n = 0u; n < 8u; n++) {
        if (G.spr_sr_left[n] == U.spr_sr_left[n]) continue;
        /* D2-A1: allowed only on a channel whose shifters are both 0 (equal in both, compared above) */
        QCHECK(G.spr_sr_a[n] == 0u && G.spr_sr_b[n] == 0u, "%s: spr_sr_left[%u] differs (%u vs %u) on a channel with a loaded shifter",
               where, n, G.spr_sr_left[n], U.spr_sr_left[n]);
        g_ex_counter++;
    }
    keq(where, "cur_key", 0u, G.cur_key, U.cur_key);
    FEQ(clx_work); FEQ(clx_due); FEQ(clx_last); FEQ(last_serial);
    for (b = 0u; b < 16u; b++) {
        keq(where, "work_key", b, G.work_key[b], U.work_key[b]);
        keq(where, "due_key", b, G.due_key[b], U.due_key[b]);
        keq(where, "last_key", b, G.last_key[b], U.last_key[b]);
    }
    FEQ(replayed_serial); FEQ(ring_w); FEQ(ring_r); FEQ(rows_produced); FEQ(rows_dropped); FEQ(ring_overflow);
    FEQ(reset_instr_seen); FEQ(cont_serial); FEQ(cont_hpos); FEQ(cont_n);
    /* SAFETY on G */
    QCHECK(G.den_spr_quiet == 0u || pred_a1(&G), "%s: SAFETY - den_spr_quiet is 1 and D1-A1's predicate is false", where);
    if (G.den_spr_quiet != 0u) g_gated_instants++;
}

/* the row and the merge at a line's end */
static void compare_line_end(const char *where, uint64_t serial)
{
    am_display_line_t lg, lu;
    am_den_key_t kg[16], ku[16];
    uint16_t mg, mu;
    unsigned i, b;
    int pg, pu;
    memset(&lg, 0, sizeof lg); memset(&lu, 0, sizeof lu);
    pg = am_denise_ring_peek(&G, &lg);
    pu = am_denise_ring_peek(&U, &lu);
    QCHECK(pg == pu && pg != 0, "%s: a row in both rings (%d, %d)", where, pg, pu);
    /* the row's three arrays point into each instance's own ring: compared by content, over `units` periods */
    QCHECK(lg.units == lu.units && lg.vpos == lu.vpos && lg.frame == lu.frame && lg.serial == lu.serial && lg.flags == lu.flags,
           "%s: the published rows' stamps differ", where);
    if (pg && pu && lg.units == lu.units) {
        QCHECK(memcmp(lg.colour, lu.colour, (size_t)lg.units * sizeof lg.colour[0]) == 0, "%s: the published rows' colours differ", where);
        QCHECK(memcmp(lg.code, lu.code, (size_t)lg.units) == 0, "%s: the published rows' codes differ", where);
        QCHECK(memcmp(lg.sprites, lu.sprites, (size_t)lg.units) == 0, "%s: the published rows' sprite presence differs", where);
    }
    if (pg) am_denise_ring_release(&G);
    if (pu) am_denise_ring_release(&U);
    mg = am_denise_take_merge(&G, serial, kg);
    mu = am_denise_take_merge(&U, serial, ku);
    QCHECK(mg == mu, "%s: the merged pre-filter masks differ (%04x vs %04x)", where, mg, mu);
    for (i = 0u; i <= g_nkeys; i++) {
        am_den_key_t r = (i < g_nkeys) ? g_keys[i] : 0u;
        uint16_t fg = 0u, fu = 0u;
        for (b = 0u; b < 16u; b++) {
            if ((mg & (1u << b)) && kg[b] > r) fg = (uint16_t)(fg | (1u << b));
            if ((mu & (1u << b)) && ku[b] > r) fu = (uint16_t)(fu | (1u << b));
        }
        QCHECK(fg == fu, "%s: the merged mask after the reset filter at key %llx differs (%04x vs %04x)", where, (unsigned long long)r, fg, fu);
    }
    compare(where);
}

/* ------------------------------------------------------------------ *
 * The runner
 * ------------------------------------------------------------------ */
enum { M_STEP = 0, M_CHUNK = 1, M_WHOLE = 2 };
static const char *k_mode[3] = { "STEP", "CHUNK", "WHOLE" };
static uint32_t g_rng;
static uint32_t rnd(void) { g_rng = g_rng * 1103515245u + 12345u; return (g_rng >> 8) & 0xFFFFu; }

static int rec_has_reset_at(const am_den_record_t *r, unsigned lo, unsigned hi)
{
    unsigned i;
    for (i = 0u; i < r->n; i++)
        if (r->e[i].hpos >= lo && r->e[i].hpos <= hi && (r->e[i].kind == AM_DEN_KIND_RESET_INSTR || r->e[i].kind == AM_DEN_KIND_RESET_MACHINE)) return 1;
    return 0;
}

typedef struct { unsigned long gated, ex_counter, ex_key, live_checked, live_fired; } stats_t;

static void run_mode(const char *name, int mode, stats_t *st)
{
    unsigned l;
    char where[160];
    memset(&G, 0, sizeof G); memset(&U, 0, sizeof U);
    (void)am_denise_init(&G); (void)am_denise_init(&U);
    g_nkeys = 0u; g_rng = 0x553u;
    g_ex_counter = g_ex_key = g_gated_instants = 0u;
    for (l = 0u; l < g_s.n; l++) {
        am_den_record_t r = g_s.rec[l];   /* a private copy: each mode closes its own */
        unsigned i;
        for (i = 0u; i < r.n && g_nkeys < MAXKEYS; i++) g_keys[g_nkeys++] = AM_DEN_KEY(r.serial, r.e[i].hpos, r.e[i].phase);
        if (r.reset_only) {
            uint8_t before = G.den_spr_quiet;
            am_den_record_close(&r);
            g_ungated = 0; (void)am_denise_replay(&G, &r);
            g_ungated = 1; (void)am_denise_replay(&U, &r);
            g_ungated = 0;
            (void)before;
            snprintf(where, sizeof where, "%s/%s line %u (reset-only)", name, k_mode[mode], l);
            compare(where);
            continue;
        }
        if (mode != M_WHOLE) {
            unsigned h = r.first_hpos, upto;
            while (h <= 226u) {
                uint8_t f0 = G.den_spr_quiet;
                upto = (mode == M_STEP) ? h : h + (rnd() % 40u);
                if (upto > 226u) upto = 226u;
                g_ungated = 0; (void)am_denise_continue(&G, &r, upto);
                g_ungated = 1; (void)am_denise_continue(&U, &r, upto);
                g_ungated = 0;
                snprintf(where, sizeof where, "%s/%s line %u clock %u", name, k_mode[mode], l, upto);
                compare(where);
                if (mode == M_STEP) {
                    /* PLACEMENT: a 0 -> 1 transition only across the hpos 0 tick or a RESET */
                    if (f0 == 0u && G.den_spr_quiet != 0u)
                        QCHECK(h == 0u || rec_has_reset_at(&r, h, h), "%s: PLACEMENT - den_spr_quiet set across clock %u", where, h);
                    /* LIVENESS: after the hpos 0 tick */
                    if (h == 0u && !g_s.no_live_check[l]) {
                        st->live_checked++;
                        if (pred_a1(&G)) st->live_fired++;
                        QCHECK(!pred_a1(&G) || G.den_spr_quiet != 0u, "%s: LIVENESS - D1-A1's predicate holds after the hpos 0 tick and the flag is 0", where);
                    }
                }
                h = upto + 1u;
            }
        }
        am_den_record_close(&r);
        g_ungated = 0; (void)am_denise_replay(&G, &r);
        g_ungated = 1; (void)am_denise_replay(&U, &r);
        g_ungated = 0;
        snprintf(where, sizeof where, "%s/%s line %u end", name, k_mode[mode], l);
        compare_line_end(where, r.serial);
    }
    st->gated += g_gated_instants; st->ex_counter += g_ex_counter; st->ex_key += g_ex_key;
}

/* run a scenario on the three schedules; returns its stats */
static stats_t run_scenario(const char *name)
{
    stats_t st;
    unsigned before = (unsigned)g_failures;
    int m;
    memset(&st, 0, sizeof st);
    g_case = name; g_case_fail = 0u;
    for (m = 0; m < 3; m++) run_mode(name, m, &st);
    printf("  [%s] %s: %u lines x 3 schedules; gated instants %lu, counter exceptions %lu, key-class exceptions %lu, liveness checks %lu (predicate true %lu)\n",
           ((unsigned)g_failures == before) ? "PASS" : "FAIL", name, g_s.n, st.gated, st.ex_counter, st.ex_key, st.live_checked, st.live_fired);
    g_checks++;
    if ((unsigned)g_failures != before) g_failures++;
    return st;
}

static void scen_begin(void) { memset(&g_s, 0, sizeof g_s); g_nent = 0u; g_serial = 0x1000u; }

/* ------------------------------------------------------------------ *
 * The scenarios (A1.5 items 2 and 3)
 * ------------------------------------------------------------------ */

/* ARMEDZERO: all eight channels armed with both data words 0 (Spooky Town's slow stretches, gate0 §1.3), starts at the edges
 * J2 never reaches ({0, 1} and [441, 453]) and in the middle; then non-zero DATA written before the start in a later line, so a
 * frozen counter meets a reload. The A1 flag must set (else the scenario proves nothing) and the counter exception must occur. */
static void s_armedzero(void)
{
    static const unsigned starts[8] = { 0u, 1u, 441u, 453u, 100u, 233u, 445u, 300u };
    unsigned ch, k;
    stats_t st;
    scen_begin();
    e_display();
    for (ch = 0u; ch < 8u; ch++) e_sprite(2u, ch, starts[ch], 0u, 0u);
    line();
    for (k = 0u; k < 4u; k++) line();
    /* non-zero data before the start, in a later line: channel 0 (start 0) at clock 200 (match at the next line's p = 0),
     * channel 2 (start 441) at clock 30, channel 6 (start 445) DATB only at clock 30 */
    e_cpu(200u, SPR(0, K_DATA), 0xF00Fu);
    e_cpu(30u, SPR(2, K_DATA), 0x8001u);
    e_cpu(30u, SPR(6, K_DATB), 0x4002u);
    line();
    line(); line();
    /* back to zero data, so the flag can set again */
    e_cpu(10u, SPR(0, K_DATA), 0u); e_cpu(10u, SPR(2, K_DATA), 0u); e_cpu(10u, SPR(6, K_DATB), 0u);
    line();
    for (k = 0u; k < 3u; k++) line();
    st = run_scenario("ARMEDZERO");
    CHECK(st.gated > 0u, "ARMEDZERO: the A1 flag sets with eight channels armed at zero data (gated instants %lu)", st.gated);
    CHECK(st.ex_counter > 0u, "ARMEDZERO: the D2-A1 counter exception is exercised (%lu instants)", st.ex_counter);
    CHECK(st.live_fired > 0u, "ARMEDZERO: LIVENESS is exercised with the predicate true (%lu)", st.live_fired);
}

/* STATICDATA (kills the data terms dropped): a non-zero sprite line held across hpos 0 with no SPRx entry, its start reached in
 * the following lines (node00BE: the line most recently fetched keeps displaying) */
static void s_staticdata(void)
{
    unsigned k;
    scen_begin();
    e_display();
    e_sprite(5u, 0u, 160u, 0x8001u, 0u);
    line();
    for (k = 0u; k < 4u; k++) line();
    (void)run_scenario("STATICDATA");
}

/* STATICDATB (kills the single-word mutant): the same, with DATA = 0 and DATB non-zero */
static void s_staticdatb(void)
{
    unsigned k;
    scen_begin();
    e_display();
    e_sprite(5u, 3u, 160u, 0u, 0x8001u);
    line();
    for (k = 0u; k < 4u; k++) line();
    (void)run_scenario("STATICDATB");
}

/* DISARMWRAP (kills the shifter terms dropped): a mid-word CTL disarm (C-DS10) whose word crosses the line end (C-DS7). Start
 * 445: emissions 0-8 at p = 445..453, 9 and 10 at p = 0, 1 of the next line, 11-15 at p = 2..6. 0x8001: emission 10 (bit 5) is
 * 0, so the pair at p = 1 of the hpos 0 tick is 00 with the shifters still holding bit 0 (emission 15, at p = 6). */
static void s_disarmwrap(void)
{
    scen_begin();
    e_display();
    e_sprite(10u, 1u, 445u, 0x8001u, 0x8001u);
    e_disarm(224u, 1u, 445u);
    line();
    line(); line(); line();
    (void)run_scenario("DISARMWRAP");
}

/* OUTWITNESS (kills spr_out dropped, by the state and SAFETY only): start 440, 0x0001 - emission 15 (bit 0) is the pair at p = 1
 * of the next line's hpos 0 tick, so at the end of that tick spr_out != 0, both shifters 0, the counter 0, the channel disarmed */
static void s_outwitness(void)
{
    scen_begin();
    e_display();
    e_sprite(10u, 2u, 440u, 0x0001u, 0u);
    e_disarm(222u, 2u, 440u);
    line();
    line(); line(); line();
    (void)run_scenario("OUTWITNESS");
}

/* TOPWITNESS (kills the re-derivation at the top of the tick): start 440, 0x0004 - emission 13 (bit 2) at p = 453, the last
 * clock of the line; bits 1 and 0 are 0. At the top of the next hpos 0 tick spr_out != 0 (and the shifters are already 0); at
 * its end spr_out == 0: the predicate holds at the end and not at the top (ADR-0042 D2's B-2 reason) */
static void s_topwitness(void)
{
    scen_begin();
    e_display();
    e_sprite(10u, 4u, 440u, 0x0004u, 0u);
    e_disarm(222u, 4u, 440u);
    line();
    line(); line(); line();
    (void)run_scenario("TOPWITNESS");
}

/* MIDLINE (kills the re-derivation at every clock): a word that finishes mid-line, then a disarm; the predicate holds from the
 * disarm on, mid-line, and the flag may set only at the next hpos 0 */
static void s_midline(void)
{
    scen_begin();
    e_display();
    e_sprite(5u, 5u, 100u, 0x8000u, 0u);
    e_disarm(70u, 5u, 100u);
    line();
    line(); line();
    (void)run_scenario("MIDLINE");
}

/* RESETS: a gated stretch with frozen counters (armed zero-data channels at starts 445 and 0), then RESET_INSTR, RESET_MACHINE
 * and a reset-only record inside it */
static void s_resets(void)
{
    unsigned k;
    stats_t st;
    scen_begin();
    e_display();
    e_sprite(2u, 0u, 445u, 0u, 0u);
    e_sprite(2u, 1u, 0u, 0u, 0u);
    e_sprite(2u, 2u, 1u, 0u, 0u);
    line();
    for (k = 0u; k < 3u; k++) line();
    e_reset(50u, AM_DEN_KIND_RESET_INSTR);
    line();
    e_display();
    e_sprite(2u, 0u, 445u, 0u, 0u);
    e_sprite(2u, 3u, 452u, 0u, 0u);
    line();
    line(); line();
    e_reset(120u, AM_DEN_KIND_RESET_MACHINE);
    line();
    e_display();
    e_sprite(2u, 0u, 445u, 0u, 0u);
    line();
    line(); line();
    line_end(1);            /* a reset-only record */
    e_display();
    e_sprite(2u, 0u, 441u, 0u, 0u);
    line();
    line(); line();
    st = run_scenario("RESETS");
    CHECK(st.gated > 0u && st.ex_counter > 0u, "RESETS: gated stretches with frozen counters precede the resets (gated %lu, counter exceptions %lu)",
          st.gated, st.ex_counter);
}

/* QUIETCOLL: a quiet run newly enabled by A1 (eight armed zero-data channels) covering in-window clocks, CLXCON 0 - every plane
 * a don't-care, so code 0 matches both playfields and PF1-PF2 (bit 0) is produced every in-window period - then the merge and the
 * reset filter at every entry key; a RESET entry in one line gives the filter a key to bite on. The key-class exception must occur. */
static void s_quietcoll(void)
{
    unsigned ch, k;
    stats_t st;
    scen_begin();
    e_display();
    e_cpu(1u, AM_CHIPSET_CUSTOM_CLXCON, 0x0000u);
    for (ch = 0u; ch < 8u; ch++) e_sprite(3u, ch, 20u + 50u * ch, 0u, 0u);
    line();
    for (k = 0u; k < 3u; k++) line();
    e_cpu(90u, AM_CHIPSET_CUSTOM_COLOR00, 0x0F00u);   /* an entry inside the window: two runs in one line */
    line();
    e_reset(160u, AM_DEN_KIND_RESET_INSTR);
    line();
    e_display();
    e_cpu(1u, AM_CHIPSET_CUSTOM_CLXCON, 0x0000u);
    for (ch = 0u; ch < 8u; ch++) e_sprite(3u, ch, 21u + 50u * ch, 0u, 0u);
    line();
    for (k = 0u; k < 3u; k++) line();
    st = run_scenario("QUIETCOLL");
    CHECK(st.gated > 0u && st.ex_key > 0u, "QUIETCOLL: A1's quiet runs produce in-window collision keys compared by order class (gated %lu, key-class exceptions %lu)",
          st.gated, st.ex_key);
}

/* ------------------------------------------------------------------ *
 * COLLWALK (A1.3): den_collide's key walk against the 16-step loop it replaced, on every code x presence, eleven CLXCON values
 * ------------------------------------------------------------------ */
static void collwalk(void)
{
    static const uint16_t clx[11] = { 0x0000u, 0x0FFFu, 0xF000u, 0x1041u, 0x2082u, 0x30C3u, 0x0FC0u, 0x003Fu, 0xA5A5u, 0x5A5Au, 0xFFFFu };
    static am_denise_t d;
    unsigned c, code, present, b, bad = 0u, cases = 0u;
    for (c = 0u; c < 11u; c++) {
        memset(&d, 0, sizeof d);
        (void)am_denise_init(&d);
        d.clxcon = clx[c];
        den_collide_rebuild(&d);
        for (code = 0u; code < 64u; code++) {
            for (present = 0u; present < 256u; present++) {
                am_den_key_t want[16];
                uint16_t hits = g_clx_hits_lut[((unsigned)d.clx_cpf_lut[code] << 4) | (unsigned)d.clx_sp_lut[present]];
                uint16_t work_before;
                for (b = 0u; b < 16u; b++) { d.work_key[b] = 0x1111000000000000ull + b; want[b] = d.work_key[b]; }
                d.clx_work = 0x0101u; work_before = d.clx_work;
                d.cur_key = AM_DEN_KEY(0x55u, code, present & 3u) + present;
                for (b = 0u; b < 16u; b++) if (hits & (1u << b)) want[b] = d.cur_key;   /* the loop A1.3 replaced */
                den_collide(&d, (uint8_t)code, (uint8_t)present, 1);
                cases++;
                if (memcmp(d.work_key, want, sizeof want) != 0 || d.clx_work != (uint16_t)(work_before | hits)) bad++;
            }
        }
    }
    CHECK(bad == 0u, "COLLWALK: den_collide's set-bit walk stores cur_key at exactly the set bits of hits and ORs clx_work, as the 16-step loop did, on %u cases (bad %u)",
          cases, bad);
}

int main(void)
{
    printf("R0553 test_denise_sprq - ADR-0042 Amendment A1 in the machine's Denise (src/machine/am_denise.c)\n");
    s_armedzero();
    s_staticdata();
    s_staticdatb();
    s_disarmwrap();
    s_outwitness();
    s_topwitness();
    s_midline();
    s_resets();
    s_quietcoll();
    collwalk();
    printf("\n%d checks, %d failures\n", g_checks, g_failures);
    return g_failures ? 1 : 0;
}
