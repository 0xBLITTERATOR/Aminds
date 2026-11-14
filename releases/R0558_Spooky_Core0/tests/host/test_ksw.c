/*
 * test_ksw.c - R0558 (ADR-0085 Amendment A2, RATIFIED by Francesco 2026-11-14, "R0558: Q1 b, Q2 audio, Q3 a, Q4 a, Q5 sì, Q6 sì, Q7 sì";
 * R0555-KSW): THE K INSTRUMENT'S SWITCH BRACKET COUNTS A CLASS CHANGE ONLY. It reuses R0542's harness by including it (its seams, `interval`,
 * `take`, `fld`; its main renamed) and drives board_cores_k_switch_begin(cur_p, want_p) / _end() on synthetic reads:
 *   K1  all-P: 60 intervals, each with a call that changes nothing (cur = want = P): `sw=0/0`, and the call's ticks stay inside `ticks`;
 *   K2  a call that changes the class (P -> S, S -> P) is counted: `sw=n/ticks`;
 *   K3  a mix, one change in three: `sw` counts the changes only;
 *   K4  S -> S is not a change; the class arguments are truth values (cur = 1, want = 2 are both P: no change);
 *   K5  an end without a begin that armed adds nothing (a stale begin does not leak into the next interval).
 * Its four mutants: mutate_ksw.sh.
 */
#define main r0542_main
#include "../../../R0542_Denise_Core1_Board/tests/host/test_k_instrument.c"
#undef main

/* one interval whose bracket is begin(cur, want) ... end(), 3 ticks for the call, then the field-end read; `call` = 0: no bracket at all */
static void interval_sw(uint64_t lines, uint64_t T, uint64_t k, int cur_p, int want_p, int armed_call)
{
    int i;
    g_cyc += lines * T;
    g_cnt += lines * T / 28u;
    for (i = 0; i < 6; i++) g_ev[i] += (uint64_t)(i + 1) * lines;
    g_serial += lines;
    g_fields = k;
    if (armed_call) board_cores_k_switch_begin(cur_p, want_p);
    g_cnt += 3u;
    board_cores_k_switch_end();
    board_cores_k_field_end(&g_o, k, g_serial);
}

static void settle(void)   /* spend the first read and a status print's taint (32 voided reads), then print and discard */
{
    int i;
    interval_sw(312, 1000, 12, 1, 1, 1);
    board_cores_k_taint();
    for (i = 0; i < 33; i++) interval_sw(312, 1000, 12, 1, 1, 1);
    (void)take();
}

int main(void)
{
    int n, i;
    printf("=== R0558 test_ksw: the K instrument's switch bracket counts a class change only (ADR-0085 A2) ===\n");

    settle();
    /* K1 */
    for (i = 0; i < 60; i++) interval_sw(312, 1000, 12u + (uint64_t)(i % 4), 1, 1, 1);
    board_cores_k_status(&g_o, 5);
    n = take();
    CHECK(n == 3 && strstr(L[0], " sw=0/0 ") != NULL, "K1: 60 all-P intervals with a call that changes nothing: sw=0/0 (%.60s)", strstr(L[0], " sw="));
    CHECK(fld(L[0], "n") >= 60u && fld(L[0], "ticks") == fld(L[0], "n") * (312u * 1000u / 28u + 3u),
          "K1: the call's 3 ticks stay inside the interval's ticks (n %llu, ticks %llu)", (unsigned long long)fld(L[0], "n"), (unsigned long long)fld(L[0], "ticks"));
    /* K2: P -> S and S -> P calls, 3 ticks each */
    for (i = 0; i < 32; i++) interval_sw(312, 1000, 12, 1, 1, 1);          /* the print's taint */
    (void)take();
    for (i = 0; i < 10; i++) interval_sw(312, 1000, 12u + (uint64_t)(i % 4), (i & 1) ? 0 : 1, (i & 1) ? 1 : 0, 1);
    board_cores_k_status(&g_o, 10);
    n = take();
    CHECK(n == 3 && strstr(L[0], " sw=10/30 ") != NULL, "K2: ten class changes, 3 ticks each: sw=10/30 (%.40s)", strstr(L[0], " sw="));
    /* K3: one change in three */
    for (i = 0; i < 32; i++) interval_sw(312, 1000, 12, 1, 1, 1);
    (void)take();
    for (i = 0; i < 30; i++) interval_sw(312, 1000, 12u + (uint64_t)(i % 4), 1, (i % 3 == 0) ? 0 : 1, 1);
    board_cores_k_status(&g_o, 15);
    n = take();
    CHECK(n == 3 && strstr(L[0], " sw=10/30 ") != NULL, "K3: 30 calls, ten of them changes: sw=10/30 (%.40s)", strstr(L[0], " sw="));
    /* K4: S -> S is not a change; truth values */
    for (i = 0; i < 32; i++) interval_sw(312, 1000, 12, 1, 1, 1);
    (void)take();
    for (i = 0; i < 12; i++) interval_sw(312, 1000, 12u + (uint64_t)(i % 4), (i % 2) ? 0 : 0, 0, 1);
    for (i = 0; i < 12; i++) interval_sw(312, 1000, 12u + (uint64_t)(i % 4), 1, 2, 1);
    for (i = 0; i < 6; i++) interval_sw(312, 1000, 12u + (uint64_t)(i % 4), 0, 2, 1);        /* S -> P: a change */
    board_cores_k_status(&g_o, 20);
    n = take();
    CHECK(n == 3 && strstr(L[0], " sw=6/18 ") != NULL, "K4: S->S (12) and 1->2 (12) are no change; S->P (6) is: sw=6/18 (%.40s)", strstr(L[0], " sw="));
    /* K5: an end with no begin that armed */
    for (i = 0; i < 32; i++) interval_sw(312, 1000, 12, 1, 1, 1);
    (void)take();
    for (i = 0; i < 8; i++) interval_sw(312, 1000, 12u + (uint64_t)(i % 4), 1, 0, 0);       /* no begin at all */
    for (i = 0; i < 8; i++) { board_cores_k_switch_begin(1, 1); board_cores_k_switch_end(); board_cores_k_switch_end(); interval_sw(312, 1000, 12, 1, 1, 0); }
    board_cores_k_status(&g_o, 25);
    n = take();
    CHECK(n == 3 && strstr(L[0], " sw=0/0 ") != NULL, "K5: an end that no begin armed, and a double end, add nothing: sw=0/0 (%.40s)", strstr(L[0], " sw="));

    printf("=== R0558 test_ksw: %d passed, %d failed ===\n", g_pass, g_fail);
    return g_fail == 0 ? 0 : 1;
}
