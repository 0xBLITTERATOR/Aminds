/* R0539 Gate 1 prototype (non-normative): drives the compact release through R0535's host harness. Compile WITHOUT -DSMP_LONG_LINES:
 *   cc -std=gnu17 -Wall -Wextra -Werror -O1 -DSMP_HOST_SEAM -I<src/hal/rpi4> -I<R0535 tests/host> test_flip_adhoc.c   (this file includes the harness) */
#define main r0535_main
#include "test_smp_rpi4.c"
#undef main
static void tw_fp(unsigned n, smp_rec_t *r) { if (n == 3) { r->l_fp_ok = 0; } }
static void tw_fault(unsigned n, smp_rec_t *r) { if (n == 2) { r->e_f_valid = 1; r->e_f_esr = 0x96000004u; } }
static void show(const char *label)
{
    int nl = 0; const char *p; for (p = g_out; *p; p++) if (*p == '\n') nl++;
    printf("--- %s: %d line(s), %d bytes\n%s", label, nl, (int)strlen(g_out), g_out);
}
int main(void)
{
    reset(); smp_rpi4_release_all(); show("nominal");
    CHECK(strstr(g_out, "[SMP] cores 1-3 arrived 3/3 hyp=ABC fp=ok join=ok stk=ok core0-fp=ok arr_us=100/200/300\n") == g_out, "compact");
    CHECK(strchr(g_out, '\n') == g_out + strlen(g_out) - 1, "one line");
    reset(); g_mode[2] = M_NEVER; smp_rpi4_release_all(); show("core 2 never arrives");
    CHECK(strstr(g_out, "[SMP] core 1: arrived") == g_out && strstr(g_out, "[SMP] core 2: no arrival") && strstr(g_out, "[SMP] core 3: arrived"), "three detail lines");
    reset(); g_tweak = tw_fp; smp_rpi4_release_all(); show("core 3 fp=BAD");
    CHECK(strstr(g_out, "fp=BAD") && !strstr(g_out, "cores 1-3"), "fp bad -> detail");
    reset(); g_tweak = tw_fault; smp_rpi4_release_all(); show("core 2 early fault");
    CHECK(!strstr(g_out, "cores 1-3"), "fault -> detail");
    reset(); g_sctlr_val = 0; smp_rpi4_release_all(); show("mmu off (refused)");
    printf("%d checks, %d failed\n", g_checks, g_fail);
    return g_fail != 0;
}
