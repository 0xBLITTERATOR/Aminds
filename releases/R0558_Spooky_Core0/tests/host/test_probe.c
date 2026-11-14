/*
 * test_probe.c - R0558 (ADR-0085 Amendment A3 S1, RATIFIED by Francesco 2026-11-14, "R0558: L1 c0, L2 5, A3 a"): THE S1 ADDITIONS TO THE K INSTRUMENT, core 0's half.
 * It reuses R0542's harness by including it (its seams, `take`, `fld`; its main renamed) and R0558's test_ksw.c conventions, compiled as the S1 image (AM_CORES,
 * AM_CORES_SWITCH, AM_CORES_K_ALLP, AM_CORES_K_PROBE). On synthetic reads:
 *   P1  the pace bracket joins the interval that the next field-end read ends: ` pw=N/T/I` (calls, CNTPCT ticks, iterations), and accumulates over intervals;
 *   P2  an end no begin armed adds nothing; a double end adds once;
 *   P3  ` tmaxf=F` is the watch_fields of the read that ended the window's largest-T interval, the FIRST of a tie, not the last and not F +- 1;
 *   P4  ` nb=N@E`: the counted intervals whose T is above E = 96,450 (a T of exactly E is not above), E printed; uncounted (tainted) intervals enter neither tmaxf nor nb;
 *   P5  the token order: ` tmax=.. tmaxf=.. nb=..@.. ev=` and ` sw=.. pw=../../.. lag=` (the check word of every line is recomputed by take()).
 * Its mutants: mutate_probe.sh.
 */
#define main r0542_main
#include "../../../R0542_Denise_Core1_Board/tests/host/test_k_instrument.c"
#undef main

#define EDGE 96450u
/* one interval of `lines` lines at T cycles a line ending at the field-end read with watch.fields = k; `pace` = 1: a pace bracket of `pt` ticks and `pi` iterations inside it */
static void interval_pw(uint64_t lines, uint64_t T, uint64_t k, int pace, uint64_t pt, uint32_t pi)
{
    int i;
    g_cyc += lines * T;
    g_cnt += lines * T / 28u;
    for (i = 0; i < 6; i++) g_ev[i] += (uint64_t)(i + 1) * lines;
    g_serial += lines;
    g_fields = k;
    if (pace) { board_cores_k_pace_begin(); g_cnt += pt; board_cores_k_pace_end(pi); }
    board_cores_k_field_end(&g_o, k, g_serial);
}
static void settle_p(void)
{
    int i;
    interval_pw(312, 1000, 12, 0, 0, 0);
    board_cores_k_taint();
    for (i = 0; i < 33; i++) interval_pw(312, 1000, 12, 0, 0, 0);
    (void)take();
}
static void spend_taint(void) { int i; for (i = 0; i < 32; i++) interval_pw(312, 1000, 12, 0, 0, 0); (void)take(); }

int main(void)
{
    int n, i;
    printf("=== R0558 test_probe: the S1 additions to the K instrument (ADR-0085 A3 S1) ===\n");
    settle_p();
    /* P1 */
    for (i = 0; i < 10; i++) interval_pw(312, 1000, 12u + (uint64_t)(i % 4), 1, 40, 3);
    board_cores_k_status(&g_o, 5);
    n = take();
    CHECK(n == 3 && strstr(L[0], " pw=10/400/30 ") != NULL, "P1: ten pace brackets of 40 ticks and 3 iterations: pw=10/400/30 (%.40s)", strstr(L[0], " pw="));
    CHECK(strstr(L[1], " pw=0/0/0 ") != NULL, "P1: the S line carries pw=0/0/0 (the token is always printed in an S1 image)");
    /* P2 */
    spend_taint();
    for (i = 0; i < 6; i++) interval_pw(312, 1000, 12, 0, 0, 0);                       /* no begin at all: the end below */
    board_cores_k_pace_end(9);                                                          /* an end that no begin armed */
    for (i = 0; i < 4; i++) { board_cores_k_pace_begin(); g_cnt += 10; board_cores_k_pace_end(2); board_cores_k_pace_end(2); interval_pw(312, 1000, 12, 0, 0, 0); }
    board_cores_k_status(&g_o, 10);
    n = take();
    CHECK(n == 3 && strstr(L[0], " pw=4/40/8 ") != NULL, "P2: an end no begin armed adds nothing; a double end adds once: pw=4/40/8 (%.40s)", strstr(L[0], " pw="));
    /* P3: the largest T at read k = 77; a later equal T at k = 78 must not replace it */
    spend_taint();
    interval_pw(312, 90000, 70, 0, 0, 0);
    interval_pw(312, 99000, 77, 0, 0, 0);
    interval_pw(312, 99000, 78, 0, 0, 0);
    interval_pw(312, 95000, 79, 0, 0, 0);
    board_cores_k_status(&g_o, 15);
    n = take();
    CHECK(n == 3 && fld(L[0], "tmax") == 99000u && fld(L[0], "tmaxf") == 77u, "P3: tmax 99000 at the first read that reached it: tmaxf=77, not 78 and not 76 (%llu)", (unsigned long long)fld(L[0], "tmaxf"));
    /* P4: nb */
    spend_taint();
    interval_pw(312, EDGE, 20, 0, 0, 0);          /* exactly E: not above */
    interval_pw(312, EDGE + 1u, 21, 0, 0, 0);     /* above */
    interval_pw(312, EDGE + 500u, 22, 0, 0, 0);   /* above */
    interval_pw(312, EDGE - 1u, 23, 0, 0, 0);
    board_cores_k_status(&g_o, 20);
    n = take();
    CHECK(n == 3 && strstr(L[0], " nb=2@96450 ") != NULL, "P4: of T = E, E+1, E+500, E-1 only two are above E: nb=2@96450 (%.30s)", strstr(L[0], " nb="));
    /* P4: a tainted (uncounted) interval enters neither tmaxf nor nb */
    spend_taint();
    interval_pw(312, 1000, 12, 0, 0, 0);
    board_cores_k_taint();                                                          /* the next 32 reads are voided */
    interval_pw(312, 200000, 55, 0, 0, 0);                                          /* the print's own interval: uncounted */
    interval_pw(312, 99000, 56, 0, 0, 0);                                           /* uncounted */
    for (i = 0; i < 30; i++) interval_pw(312, 1000, 12, 0, 0, 0);
    interval_pw(312, 1000, 12, 0, 0, 0);
    interval_pw(312, 97000, 60, 0, 0, 0);                                           /* the first counted one */
    board_cores_k_status(&g_o, 25);
    n = take();
    CHECK(n == 3 && fld(L[0], "tmaxf") != 55u && fld(L[0], "tmaxf") != 56u && fld(L[0], "tmax") < 200000u,
          "P4: the voided intervals (T = 200000 at k = 55, 99000 at k = 56) enter neither tmax, tmaxf nor nb (tmaxf=%llu nb=%llu)", (unsigned long long)fld(L[0], "tmaxf"), (unsigned long long)fld(L[0], "nb"));
    /* P5: the token order */
    CHECK(strstr(L[0], " tmax=") != NULL && strstr(L[0], " tmaxf=") > strstr(L[0], " tmax=") && strstr(L[0], " nb=") > strstr(L[0], " tmaxf=") && strstr(L[0], " ev=") > strstr(L[0], " nb=")
          && strstr(L[0], " pw=") > strstr(L[0], " sw=") && strstr(L[0], " lag=") > strstr(L[0], " pw="),
          "P5: ` tmax= tmaxf= nb=@ ev=` and ` sw= pw= lag=` in that order (%.60s)", strstr(L[0], " tmax="));
    printf("=== R0558 test_probe: %d passed, %d failed ===\n", g_pass, g_fail);
    return g_fail == 0 ? 0 : 1;
}
