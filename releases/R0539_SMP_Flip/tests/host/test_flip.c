/*
 * test_flip.c - R0539 (specs/smp_flip.md 4.3; ADR-0078 D4, RATIFIED by Francesco 2026-10-10, "A-Q1: sì; C1 a; C8 ramo"): the host unit test of the
 * compact boot line, F-U1 .. F-U6.
 *
 * It does not copy R0535's harness, it USES it: R0535's test_smp_rpi4.c (the fake machine, the fake secondary, the event log, the fake seams,
 * its helpers) is #included with its main renamed, so the file under test is still smp_rpi4.c in its HOST form and every fake is R0535's own.
 * Compiled twice by run_unit_tests.sh:
 *   - WITHOUT SMP_LONG_LINES (a default image): F-U1 .. F-U3, F-U5 (default boots), F-U6;
 *   - WITH -DSMP_LONG_LINES (the research images' form, FLIP_LONG): F-U4 - a nominal release prints R0535's G1 x3, and R0535's own T1 (the
 *     golden event order and the three lines field for field) passes on it - and F-U5 (research boots).
 *
 * Usage: test_flip <R0535-host-dir> <capture-output-dir>
 *   R0535-host-dir holds golden_event_order.txt; the captures feed check_flip_grammar.sh (F-U5).
 */
#define main r0535_main
#include "test_smp_rpi4.c"
#undef main

static const char *g_r35dir;

#ifndef FLIP_LONG
static const char *G6_NOMINAL = "[SMP] cores 1-3 arrived 3/3 hyp=ABC fp=ok join=ok stk=ok core0-fp=ok arr_us=100/200/300\n";
#endif

/* a capture for check_flip_grammar.sh: banner (default or research), marker 4, what the release printed, marker 5, two status lines */
static void flip_cap(const char *name, const char *config_extra, const char *boot_out)
{
    char p[512];
    FILE *f;
    snprintf(p, sizeof p, "%s/%s", g_capdir, name);
    f = fopen(p, "w");
    fprintf(f, "=== Aminds IMAGE: r0539-unit [layout=default kickstart=yes music=on stages=off smp=on%s disk=r0539-none.adf] ===\n", config_extra);
    fprintf(f, "[BOOT] 4 MMU and caches ENABLED - this line came through the new mapping\n%s", boot_out);
    fprintf(f, "[BOOT] 5 C environment live, machine model linked\n");
    cap_status(f, 5);
    cap_status(f, 10);
    fclose(f);
}

static int lines_in_order(const char *out)         /* the output is exactly the lines of core 1, 2, 3 in order (G1/G2/G3) */
{
    const char *p1 = strstr(out, "[SMP] core 1: "), *p2 = strstr(out, "[SMP] core 2: "), *p3 = strstr(out, "[SMP] core 3: ");
    int n = 0;
    const char *q;
    for (q = out; (q = strstr(q, "[SMP] ")) != NULL; q += 6) n++;
    return p1 && p2 && p3 && p1 == out && p1 < p2 && p2 < p3 && n == 3;
}

#ifndef FLIP_LONG
/* the deviations (F-U3): each is a tweak of the fake secondary's record or of the fake machine, applied for ONE release */
enum { D_NEVER2 = 1, D_SPIN1, D_FPOK, D_TTBR, D_STK, D_CANARY, D_EL1, D_FVALID, D_FSTATE, D_DAIF, D_LFVALID, D_TMOUT, D_NDEV = D_TMOUT };
static int g_dev;
static void dev_tweak(unsigned n, smp_rec_t *r)
{
    if (g_dev == D_TMOUT) {                                 /* core 3 never joins (l_state stays 0), yet every verdict field of its record is ok */
        if (n == 3) { void (*keep)(unsigned, smp_rec_t *) = g_tweak; g_tweak = NULL; fill_record(3u); g_tweak = keep; r->l_state = 0; }
        return;
    }
    if (n != 1) return;
    switch (g_dev) {
    case D_FPOK:    r->l_fp_ok = 0; break;
    case D_TTBR:    r->l_ttbr0 = F_TTBR0 + 0x1000u; break;
    case D_STK:     r->l_stk_ok = 0; break;
    case D_CANARY:  memset(g_smp_stack[0], 0xEE, 8); break;
    case D_EL1:     r->e_curel = 1u << 2; break;
    case D_FVALID:  r->e_f_vec = 4; r->e_f_esr = 0x96000005u; r->e_f_elr = 0x1234u; r->e_f_far = 0x5678u; r->e_f_curel = 1; r->e_f_valid = 1; break;
    case D_FSTATE:  r->l_state = SMP_ST_FAULT; break;
    case D_DAIF:    r->e_daif = 0; break;
    case D_LFVALID: r->l_f_vec = 4; r->l_f_esr = 0x96000005u; r->l_f_elr = 0x1234u; r->l_f_far = 0x5678u; r->l_f_curel = 1; r->l_f_valid = 1; break;
    default: break;
    }
}
static const char *const dev_name[] = { "", "core 2 never arrives", "core 1 spin word non-zero (G3)", "l_fp_ok = 0", "l_ttbr0 wrong (join)",
                                        "l_stk_ok = 0", "canary overwritten", "e_curel not EL2", "early fault record valid", "l_state = FAULT",
                                        "DAIF unmasked at EL2 (hyp C)", "late fault record valid", "core 3 times out with every verdict field ok" };

#endif

#ifndef FLIP_LONG
static void flip_compact(void)
{
    char want[256];
    int d, i;

    /* F-U1: a nominal release prints G6, byte for byte, and nothing else */
    reset();
    smp_rpi4_release_all();
    CHECK(strcmp(g_out, G6_NOMINAL) == 0, "F-U1: the nominal output is exactly G6\n    got  %s    want %s", g_out, G6_NOMINAL);
    CHECK(strstr(g_out, "[SMP] core ") == NULL, "F-U1: no per-core line on a nominal release");
    flip_cap("f1_g6.log", "", g_out);
    /* F-U1: the arrival times are the quantity G1 prints (arr_us = 100 n us in this fake), not three copies of one */
    reset();
    g_cnt_step = 2700u;
    smp_rpi4_release_all();
    CHECK(strcmp(g_out, G6_NOMINAL) == 0, "F-U1: arr_us does not depend on the poll's counter step: %s", g_out);

    /* F-U2: the event log of that run is R0535's golden order, unedited (printing waits for the third core; no seam call moved) */
    {
        char p[512], *gold, *line;
        int ok = 1, k = 0;
        reset();
        smp_rpi4_release_all();
        snprintf(p, sizeof p, "%s/golden_event_order.txt", g_r35dir);
        gold = read_file(p);
        CHECK(gold != NULL, "F-U2: %s missing", p);
        if (gold) {
            line = strtok(gold, "\n");
            for (i = 0; i < g_nev && line; i++, line = strtok(NULL, "\n")) {
                if (strcmp(line, g_ev[i]) != 0) { ok = 0; printf("    event %d: got '%s', golden '%s'\n", i, g_ev[i], line); break; }
                k++;
            }
            if (ok && (i != g_nev || line != NULL)) { ok = 0; printf("    %d events, golden has %s\n", g_nev, line ? "more" : "fewer"); }
            CHECK(ok, "F-U2: the compact release's event sequence differs from R0535's golden_event_order.txt (%d matched)", k);
            free(gold);
        }
    }

    /* F-U3: smp_nominal itself, one failing term at a time (the release's canary fetch makes the result term implied by stk_ok in a whole release, so
     * the contract of every one of the nine terms is held here, on the function) */
    {
        smp_rel_t o;
        uint64_t keep;
        reset();
        g_smp.ttbr0 = F_TTBR0;
        fill_record(1u);
        memset(&o, 0, sizeof o);
        smp_snapshot(1u, &o.rec);
        o.result = SMP_R_ARRIVED;
        CHECK(smp_nominal(1u, &o, SMP_CANARY) == 1, "F-U3: the fake core's record is nominal (the control of the nine cases below)");
        o.result = SMP_R_TIMEOUT;       CHECK(smp_nominal(1u, &o, SMP_CANARY) == 0, "F-U3: term 1: a timeout with every verdict field ok is not nominal");
        o.result = SMP_R_SPIN_NONZERO;  CHECK(smp_nominal(1u, &o, SMP_CANARY) == 0, "F-U3: term 1: a spin word that was not zero is not nominal");
        o.result = SMP_R_ARRIVED;
        keep = o.rec.l_fp_ok;     o.rec.l_fp_ok = 0;                CHECK(smp_nominal(1u, &o, SMP_CANARY) == 0, "F-U3: term 2: fp"); o.rec.l_fp_ok = keep;
        keep = o.rec.l_ttbr0;     o.rec.l_ttbr0 += 0x1000u;         CHECK(smp_nominal(1u, &o, SMP_CANARY) == 0, "F-U3: term 3: join"); o.rec.l_ttbr0 = keep;
        CHECK(smp_nominal(1u, &o, 0u) == 0, "F-U3: term 4: stk (the canary)");
        keep = o.rec.e_curel;     o.rec.e_curel = 1u << 2;          CHECK(smp_nominal(1u, &o, SMP_CANARY) == 0, "F-U3: term 5: hyp B (EL2)"); o.rec.e_curel = keep;
        keep = o.rec.e_daif;      o.rec.e_daif = 0;                 CHECK(smp_nominal(1u, &o, SMP_CANARY) == 0, "F-U3: term 6: hyp C (DAIF masked)"); o.rec.e_daif = keep;
        keep = o.rec.e_f_valid;   o.rec.e_f_valid = 1;              CHECK(smp_nominal(1u, &o, SMP_CANARY) == 0, "F-U3: term 7: no early fault record"); o.rec.e_f_valid = keep;
        keep = o.rec.l_f_valid;   o.rec.l_f_valid = 1;              CHECK(smp_nominal(1u, &o, SMP_CANARY) == 0, "F-U3: term 8: no late fault record"); o.rec.l_f_valid = keep;
        keep = o.rec.l_state;     o.rec.l_state = SMP_ST_FAULT;     CHECK(smp_nominal(1u, &o, SMP_CANARY) == 0, "F-U3: term 9: l_state is not FAULT"); o.rec.l_state = keep;
        CHECK(smp_nominal(1u, &o, SMP_CANARY) == 1, "F-U3: and the record is nominal again once every field is restored");
    }

    /* F-U3: each deviation prints the detailed lines of all three cores, in order, and no G6 */
    for (d = D_NEVER2; d <= D_NDEV; d++) {
        char nm[32];
        reset();
        g_dev = d;
        g_tweak = dev_tweak;
        if (d == D_NEVER2) { g_mode[2] = M_NEVER; g_cnt_step = 1000u; }
        if (d == D_TMOUT) { g_mode[3] = M_NEVER; g_cnt_step = 1000u; }
        if (d == D_SPIN1) { g_low[(SMP_SPIN_BASE + 8u) / 8u] = 0xDEADu; }
        smp_rpi4_release_all();
        CHECK(strstr(g_out, "cores 1-3 arrived") == NULL, "F-U3: deviation '%s' prints a G6 line", dev_name[d]);
        CHECK(lines_in_order(g_out), "F-U3: deviation '%s': the output is not exactly the lines of core 1, 2, 3 in order:\n%s", dev_name[d], g_out);
        snprintf(nm, sizeof nm, "f3_dev%d.log", d);
        flip_cap(nm, "", g_out);
    }
    g_dev = 0;
    /* F-U3: the deviating core's line says what deviates (the detailed lines are R0535's, field for field) */
    reset(); g_dev = D_FPOK; g_tweak = dev_tweak; smp_rpi4_release_all();
    CHECK(strstr(core_line(1), " fp=BAD ") != NULL && strstr(core_line(2), " fp=ok ") != NULL, "F-U3: l_fp_ok = 0 shows as fp=BAD on core 1 only");
    reset(); g_mode[2] = M_NEVER; g_cnt_step = 1000u; smp_rpi4_release_all();
    CHECK(strstr(core_line(2), ": no arrival timeout_ms=10 ") != NULL && strstr(core_line(1), ": arrived ") && strstr(core_line(3), ": arrived "),
          "F-U3: a core that never arrives is G2, the others G1");
    g_tweak = NULL;

    /* F-U5: the default boots' captures pass check_flip_grammar.sh (run_unit_tests.sh runs it on f1_g6.log and f3_dev*.log) */
    /* F-U6: the refusals are unchanged (R0535's T5/T6: '[SMP] refused: ...' text and 'no seam call beyond the sysreg read') */
    t5_t6();
    (void)want;
}
#else
static void flip_long(void)
{
    /* F-U4: with SMP_LONG_LINES a nominal release prints R0535's three G1 lines, and R0535's T1 (the golden order, field for field) passes */
    reset();
    smp_rpi4_release_all();
    CHECK(strstr(g_out, "cores 1-3 arrived") == NULL, "F-U4: a G6 line in the long form");
    CHECK(lines_in_order(g_out), "F-U4: the long form prints the lines of core 1, 2, 3 in order:\n%s", g_out);
    {
        static char keep[1 << 16];
        snprintf(keep, sizeof keep, "%s", g_out);          /* t1() resets the log and writes its own capture */
        t1(g_r35dir);
        flip_cap("f4_long.log", " smp-bar=on", keep);      /* a research image's banner */
    }
    /* a deviation prints the same three lines in the long form too */
    reset(); g_mode[2] = M_NEVER; g_cnt_step = 1000u; smp_rpi4_release_all();
    CHECK(lines_in_order(g_out) && strstr(core_line(2), ": no arrival "), "F-U4: a deviation in the long form: G1 G2 G1");
    t5_t6();
}
#endif

int main(int argc, char **argv)
{
    if (argc < 3) { fprintf(stderr, "usage: %s <R0535-host-dir> <capture-dir>\n", argv[0]); return 2; }
    g_r35dir = argv[1];
    g_capdir = argv[2];
#ifndef FLIP_LONG
    flip_compact();
#else
    flip_long();
#endif
    clear_log();
    printf("  %d checks, %d failed\n", g_checks, g_fail);
    return g_fail ? 1 : 0;
}
