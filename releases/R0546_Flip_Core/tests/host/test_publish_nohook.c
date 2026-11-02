/*
 * test_publish_nohook.c - R0546 Gate 3 part C (finding B1-HANG; Francesco, 2026-10-31, verbatim: "R0546: correzione D9; poi release per il
 * livello 2"; ADR-0056 D7 and ADR-0084 annotated 2026-10-31): THE PUBLICATION'S CLEAN, BY BEHAVIOUR, on the host. The real
 * src/hal/rpi4/am_fb_rpi4.c is compiled twice by run_publish_nohook_test.sh, with AM_CORES_FLIP and AM_CORES_FLIP_CUT (the F image's view) and with
 * AM_CORES_FLIP alone (G's and M's); a counting wait hook is installed and one buffer of 512 rows x 2,560 bytes is cut and published.
 *   CUT     with the cut: the publication calls the wait hook 0 times, and still publishes (head 1, the closing list empty)
 *   NOCUT   without the cut: the publication calls it 1,310,720 / 64 / 1,024 = 20 times (fb_clean_lines' rate at the default 64-byte stride,
 *           am_fb_rpi4_init not having run), and publishes the same
 * The expected count is passed by the runner (-DEXPECT_HOOK_CALLS=0 or 20). No mailbox call is made.
 */
#include <stdio.h>
#include <string.h>
#include "am_fb_rpi4.h"

#ifndef EXPECT_HOOK_CALLS
#error "the runner passes -DEXPECT_HOOK_CALLS"
#endif

void uart0_puts(const char *s) { (void)s; }      /* the driver's WARNING line (never reached here) */

static unsigned g_calls;
static void count_hook(void *ctx) { (void)ctx; g_calls++; }

int main(void)
{
    static am_fb_rpi4_t fb;
    static fc_pub_t P;
    static fc_back_t B;
    static uint8_t mem[5][512 * 2560] __attribute__((aligned(64)));
    int fails = 0;

    memset(&fb, 0, sizeof fb);
    /* R0550 (ADR-0058 A3): R0550: margin_periods = 0 (memset above) is the standard window - this is the fallback geometry, unchanged in meaning. */
    fb.height = 512u; fb.pitch = 2560u; fb.width = 640u; fb.fc_nbuf = 5u;
    fb.base = (volatile uint32_t *)(void *)mem; fb.ready = 1;
    am_fb_rpi4_set_wait_hook(count_hook, NULL);
    am_fb_rpi4_fc_start(&fb, 0u);
    atomic_store(&B.back, fc_pack(0u, 1u << 0));
    if (fc0_cut(&fb.fc, &P, &B) != 1 || fb.fc.nclosing != 1u) { printf("  [FAIL] the cut did not close a buffer\n"); return 1; }
    g_calls = 0u;
    am_fb_rpi4_fc_publish_closing(&fb, &P);
    if (g_calls == (unsigned)EXPECT_HOOK_CALLS) printf("  [PASS] "); else { printf("  [FAIL] "); fails++; }
    printf("%s: the publication of one 512 x 2,560-byte buffer called the wait hook %u time(s) (expected %u)\n",
           EXPECT_HOOK_CALLS == 0 ? "CUT" : "NOCUT", g_calls, (unsigned)EXPECT_HOOK_CALLS);
    if (atomic_load(&P.head) == 1u && fb.fc.nclosing == 0u && P.slot_idx[0] == 1u) printf("  [PASS] "); else { printf("  [FAIL] "); fails++; }
    printf("%s: buffer 1 published (head 1, slot 0 = 1, the closing list empty)\n", EXPECT_HOOK_CALLS == 0 ? "CUT" : "NOCUT");
    return fails ? 1 : 0;
}
