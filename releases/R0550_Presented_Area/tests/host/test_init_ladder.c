/*
 * test_init_ladder.c - R0550 Gate 3 (ADR-0058 A3.D5; specs/presented_area.md 2, T-INIT I1-I10; Gate 2 C2, C3, C4): THE INIT LADDER, RUN FOR REAL.
 * Model in force: Sonnet 5.5. The REAL am_fb_rpi4_init of src/hal/rpi4/am_fb_rpi4.c (scratch copy, common.sh's substitutions) against the fake
 * firmware of fake_fw.h: every request it makes is recorded as (physical W, virtual W, virtual H) and answered from a script. Built by
 * run_init_tests.sh without -DAM_CORES_FLIP (I1, I5, I6(i): one request, no ladder) and with it (I1-I10), and with the D4 (b) request of 2,560 rows.
 *
 * R0579: A5 replaced this rule (ADR-0058 Amendment A5, RATIFIED by Francesco 2026-12-04, "a: ratifico (Recommended)"; R0579 specs/visible_area.txt 4, VA-5.1 ..
 * VA-5.4). An older release's assertions amended IN PLACE because a ratified rule changed; no new case. The ladder is one rung longer: the FIRST request is
 * the WIDE 784 x 512 (rung 2), then A3's 672 x 512 (rung 1, now MID) with the same rows, then the standard window with NREQ * H and the 1,024-row re-request:
 * at most FOUR requests (A3's bound was three). Each case below keeps its meaning with the extra rung inserted: "wide" in A3's sense (672) is reached by a
 * grant of width 672 for the 784 request (I1, I7) or after the WIDE request fails (I2-I4, I6 (ii), I8-I10, whose WIDE step fails the same way as the 672
 * step did, so the first cause and the second are both recorded, geom_fallback and geom_second); a zero readback takes the width of the request just made,
 * now 784 (I6 (i)). The boot line's prefix is [R0579] and its forms are VA-6.2's (the granted width and pitch in every form).
 *
 * R0581: A6 replaced this rule (ADR-0058 Amendment A6, RATIFIED by Francesco 2026-12-06, "a: ratifico; Q-1 (b) alleggerisci; Q-2 compila (Recommended)";
 * R0581 specs/full_height.txt section 4, FH-5.1 .. FH-5.5, FH-6.1, FH-6.2). Amended IN PLACE, no new case: a flip build asks the TALL rung (784 x 572,
 * 3,432 rows: TALL_RQ below) FIRST; in every flip case here the fake firmware REFUSES it (one step in front of each script: TALL_NO), so each case keeps
 * its meaning one request deeper - the bound is FIVE requests (I9) - and the boot line carries the tall cause in front ("the 784 x 572 request was
 * refused; ", FH-6.2). The prefix is [R0581] and every form carries the granted width, HEIGHT and pitch. The build without the flip core has no tall rung
 * (FB_FIRST_RUNG 2): its requests are unchanged, only its strings.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "am_fb_rpi4.h"
#include "fake_fw.h"

void uart0_puts(const char *s) { (void)s; }

static int fails;
#define CHECK(c, ...) do { if (c) { printf("  [PASS] "); } else { printf("  [FAIL] "); fails++; } printf(__VA_ARGS__); printf("\n"); } while (0)

static char cap[2048];
static void cap_puts(const char *s) { strncat(cap, s, sizeof cap - strlen(cap) - 1u); }
static void cap_putu(uint32_t v) { char t[16]; snprintf(t, sizeof t, "%u", v); cap_puts(t); }
static const char *boot(const am_fb_rpi4_t *fb) { cap[0] = 0; am_fb_rpi4_geom_print(fb, cap_puts, cap_putu); return cap; }

static am_fb_rpi4_t fb;
/* R0579: A5 replaced this rule - the prefix is [R0579]; A3's wide line (672) is now the MID form, printed for a grant of width 672 for the 784 request (VA-6.2). */
/* R0581: A6 replaced this rule - the prefix is [R0581] (FH-6.1); TALL_RQ is the tall request as the fake records it, TALL_NO the cause it prints (FH-6.2) */
#define HEAD_STD "[R0581] presented area: 640 x 512 (periods 258..897, the standard window only): "
#define MID_HEAD "[R0581] presented area: 672 x 512 (periods 242..913, lines 44..299; the previous rectangle, ADR-0058 A3): "
#define TALL_RQ  { 784u, 784u, AM_FB_RPI4_TALL_ROWS }
#define TALL_NO  "the 784 x 572 request was refused; "
#define REFUSE   { FW_REFUSE, 0u, 0u, 0u }

static int reqs_are(int n, const fw_req_t *want)
{
    int i;
    if (fw_nreqs != n) return 0;
    for (i = 0; i < n; i++) if (fw_reqs[i].pw != want[i].pw || fw_reqs[i].vw != want[i].vw || fw_reqs[i].vh != want[i].vh) return 0;
    return 1;
}
static void reqs_print(void)
{
    int i;
    printf("         requests made:");
    for (i = 0; i < fw_nreqs; i++) printf(" (%u,%u,%u)", fw_reqs[i].pw, fw_reqs[i].vw, fw_reqs[i].vh);
    printf("\n");
}

int main(void)
{
    int rc;
#ifdef AM_CORES_FLIP
    const uint32_t RW = AM_FB_RPI4_WIDE_ROWS, NH = AM_FB_RPI4_FC_NREQ * AM_FB_RPI4_REQ_HEIGHT, H2 = 2u * AM_FB_RPI4_REQ_HEIGHT;
#else
    const uint32_t RW = 2u * AM_FB_RPI4_REQ_HEIGHT;    /* a non-flip image requests the wide width and 2 * H rows, once */
#endif

    printf("=== R0550 test_init_ladder: the real init against a fake firmware (ADR-0058 A3.D5) ===\n");
    if (fw_map() != 0) return 1;

    /* ---- I1: the wide request granted whole ---- */
    {
        /* R0579: A5 replaced this rule - the one request is the WIDE 784 x 512; a grant of width 672 gives A3's rectangle (MID, margin 16) with no second request */
        /* R0581: A6 replaced this rule - a flip build's tall request comes first and is refused (TALL_NO): two requests there */
        char wl[512];
#ifdef AM_CORES_FLIP
        fw_step_t st[2] = { REFUSE, { FW_GRANT, 672u, 512u, RW }};
        fw_req_t want[2] = { TALL_RQ, { 784u, 784u, RW }};
        const int NQ = 2;
        snprintf(wl, sizeof wl, MID_HEAD TALL_NO "the firmware granted width=672 for the 784 x 512 request; granted width=672, height=512, pitch=2688; in force: virt_h=%u, 5 buffers\n", RW);
#else
        fw_step_t st[1] = {{ FW_GRANT, 672u, 512u, RW }};
        fw_req_t want[1] = {{ 784u, 784u, RW }};
        const int NQ = 1;
        snprintf(wl, sizeof wl, MID_HEAD "the firmware granted width=672 for the 784 x 512 request; granted width=672, height=512, pitch=2688\n");
#endif
        fw_reset(st, NQ);
        rc = am_fb_rpi4_init(&fb);
        CHECK(rc == 0 && reqs_are(NQ, want) && fb.margin_periods == 16u && fb.width == 672u && fb.geom_fallback == 0u && strcmp(boot(&fb), wl) == 0,
              "I1: 672 granted for the WIDE request -> one request (784, 784, %u) after the refused tall one in a flip build, margin 16, width 672, geom_fallback 0, the MID line (R0579: A5 replaced this rule; R0581: A6 replaced this rule)", RW);
        if (!reqs_are(NQ, want)) reqs_print();
#ifdef AM_CORES_FLIP
        CHECK(fb.fc_nbuf == 5u, "I1: five buffers (N = 5)");
#endif
    }

    /* ---- I5: wide granted with width 660 ---- */
    {
        /* R0581: A6 replaced this rule - a flip build refuses the tall request first (two requests there, the tall cause in front); the granted triple */
#ifdef AM_CORES_FLIP
        fw_step_t st[2] = { REFUSE, { FW_GRANT, 660u, 512u, 2560u }};
        fw_reset(st, 2);
#else
        fw_step_t st[1] = {{ FW_GRANT, 660u, 512u, 1024u }};
        fw_reset(st, 1);
#endif
        rc = am_fb_rpi4_init(&fb);
        /* R0579: A5 replaced this rule - the request is 784 x 512; the narrow form carries the granted width and pitch (VA-6.2) */
        CHECK(rc == 0 && fb.margin_periods == 0u && fb.geom_fallback == 0u && fb.width == 660u
#ifdef AM_CORES_FLIP
              && strcmp(boot(&fb), HEAD_STD TALL_NO "the firmware granted width=660 for the 784 x 512 request; granted width=660, height=512, pitch=2640; in force: virt_h=2560, 5 buffers\n") == 0 && fw_nreqs == 2,
#else
              && strcmp(boot(&fb), HEAD_STD "the firmware granted width=660 for the 784 x 512 request; granted width=660, height=512, pitch=2640\n") == 0 && fw_nreqs == 1,
#endif
              "I5: wide granted with width 660 -> margin 0, geom_fallback 0, width 660, the narrow line (C2.3), one request (after the refused tall one in a flip build; R0581: A6 replaced this rule)");
    }

    /* ---- I6 (i): zero width readback after a wide request ---- */
    {
        /* R0581: A6 replaced this rule - a flip build refuses the tall request first; the zero readback then follows the 784 x 512 request as before */
#ifdef AM_CORES_FLIP
        fw_step_t st[2] = { REFUSE, { FW_GRANT, 0u, 512u, RW }};
        fw_reset(st, 2);
#else
        fw_step_t st[1] = {{ FW_GRANT, 0u, 512u, RW }};
        fw_reset(st, 1);
#endif
        rc = am_fb_rpi4_init(&fb);
        /* R0579: A5 replaced this rule - the request just made is the WIDE 784 x 512, so the zero readback takes 784 and the WIDE margin 72 */
        CHECK(rc == 0 && fb.width == 784u && fb.margin_periods == 72u, "I6 (i): a zero width readback after the WIDE request -> width 784, margin 72 (R0579: A5 replaced this rule)");
    }

#ifdef AM_CORES_FLIP
    /* ---- I2: wide granted short, then the 640 request granted ---- */
    {
        /* R0579: A5 replaced this rule - the WIDE request short (2438 -> 4), the MID request short (2049 -> 4), then 640 granted: three requests, both causes kept */
        /* R0581: A6 replaced this rule - the tall request refused first: four requests; the line carries the tall cause in front and the granted triple */
        fw_step_t st[4] = { REFUSE, { FW_GRANT, 784u, 512u, 2438u }, { FW_GRANT, 672u, 512u, 2049u }, { FW_GRANT, 640u, 512u, 2560u }};
        fw_req_t want[4] = { TALL_RQ, { 784u, 784u, RW }, { 672u, 672u, RW }, { 640u, 640u, NH }};
        const char *l;
        uint8_t *z = (uint8_t *)(uintptr_t)FW_BASE;
        memset(z, 0xAA, 16u << 20);
        fw_reset(st, 4);
        rc = am_fb_rpi4_init(&fb);
        l = boot(&fb);
        CHECK(rc == 0 && reqs_are(4, want) && fb.margin_periods == 0u && fb.width == 640u && fb.geom_fallback == 2u
              && fb.geom_wide_virt_h == 2438u && fb.geom_wide_nbuf == 4u && fb.geom_second == 2u && fb.geom_mid_virt_h == 2049u && fb.geom_mid_nbuf == 4u
              && fb.fc_virt_h == 2560u && fb.fc_nbuf == 5u,
              "I2: tall refused, WIDE short (2438 -> 4), MID short (2049 -> 4), then 640 granted (2560 -> 5): requests (784,784,3432), (784,784,%u), (672,672,%u), (640,640,%u); margin 0, width 640, both causes 2, digits saved (R0579: A5 replaced this rule; R0581: A6 replaced this rule)", RW, RW, NH);
        if (!reqs_are(4, want)) reqs_print();
        CHECK(strcmp(l, HEAD_STD TALL_NO "the firmware granted virt_h=2438 for 784 x 512, 4 buffers; the firmware granted virt_h=2049 for 672 x 512, 4 buffers; 640 x 512 requested again; "
                             "granted width=640, height=512, pitch=2560; in force: virt_h=2560, 5 buffers\n") == 0,
              "I2: the printed line carries 2438 / 4 (the WIDE grant), 2049 / 4 (the MID grant) and 2560 and 5 (in force), never the other way round (C2.1)");
        {   /* the final zeroed extent: 5 buffers of 512 rows x 2560, and not a byte beyond */
            uint32_t ext = 5u * 512u * 2560u, i, bad = 0u;
            for (i = 0; i < ext; i += 4093u) if (z[i] != 0u) bad = 1u;
            if (z[ext - 1u] != 0u) bad = 1u;
            CHECK(!bad && z[ext + 64u] == 0xAA, "I2: the boot clear covers the final grant's five buffers (zero) and stops there");
        }
    }
    /* ---- I3: wide refused, 640 granted ---- */
    {
        /* R0579: A5 replaced this rule - the WIDE and the MID requests refused, 640 granted */
        /* R0581: A6 replaced this rule - the tall request refused first: four requests, the tall cause in front, the granted triple */
        fw_step_t st[4] = { REFUSE, { FW_REFUSE, 0u, 0u, 0u }, { FW_REFUSE, 0u, 0u, 0u }, { FW_GRANT, 640u, 512u, 2560u }};
        fw_req_t want[4] = { TALL_RQ, { 784u, 784u, RW }, { 672u, 672u, RW }, { 640u, 640u, NH }};
        fw_reset(st, 4);
        rc = am_fb_rpi4_init(&fb);
        CHECK(rc == 0 && reqs_are(4, want) && fb.geom_fallback == 1u && fb.geom_second == 1u && fb.margin_periods == 0u && fb.width == 640u
              && strcmp(boot(&fb), HEAD_STD TALL_NO "the 784 x 512 request was refused; the 672 x 512 request was refused; 640 x 512 requested again; granted width=640, height=512, pitch=2560; "
                                   "in force: virt_h=2560, 5 buffers\n") == 0,
              "I3: tall, WIDE and MID refused, 640 granted: requests as I2, geom_fallback 1, geom_second 1, the refusal line (R0579: A5 replaced this rule; R0581: A6 replaced this rule)");
        if (!reqs_are(4, want)) reqs_print();
    }
    /* ---- I4: wide short, 640 refused, 1,024 re-request granted ---- */
    {
        /* R0579: A5 replaced this rule - WIDE short, MID short, the 3,072-row 640 request refused, 1,024 granted: FOUR requests (the new bound) */
        /* R0581: A6 replaced this rule - the tall request refused first: FIVE requests (the new bound), the tall cause in front, the granted triple */
        fw_step_t st[5] = { REFUSE, { FW_GRANT, 784u, 512u, 2438u }, { FW_GRANT, 672u, 512u, 2049u }, { FW_REFUSE, 0u, 0u, 0u }, { FW_GRANT, 640u, 512u, 1024u }};
        fw_req_t want[5] = { TALL_RQ, { 784u, 784u, RW }, { 672u, 672u, RW }, { 640u, 640u, NH }, { 640u, 640u, H2 }};
        fw_reset(st, 5);
        rc = am_fb_rpi4_init(&fb);
        CHECK(rc == 0 && reqs_are(5, want) && fb.geom_fallback == 2u && fb.geom_second == 2u && fb.fc_rerequest == 1u && fb.fc_nbuf == 0u,
              "I4: tall refused, WIDE short, MID short, the 3,072-row 640 request refused, 1,024 granted: five requests, geom_fallback and geom_second still 2 (C2.2), fc_rerequest 1 (R0579: A5 replaced this rule; R0581: A6 replaced this rule)");
        if (!reqs_are(5, want)) reqs_print();
        CHECK(strcmp(boot(&fb), HEAD_STD TALL_NO "the firmware granted virt_h=2438 for 784 x 512, 4 buffers; the firmware granted virt_h=2049 for 672 x 512, 4 buffers; 640 x 512 requested again"
                                "; granted width=640, height=512, pitch=2560; the 640 x 512, 3072-row request was also refused, 1024 rows requested; in force: virt_h=1024, 0 buffers\n") == 0,
              "I4: the line is the short form and names the refused 3072-row request");
    }
    /* ---- I6 (ii): wide refused, 640 granted with width 0 ---- */
    {
        /* R0579: A5 replaced this rule - the WIDE and the MID requests refused, then the 640 request's zero readback */
        /* R0581: A6 replaced this rule - the tall request refused first (one more REFUSE step in front) */
        fw_step_t st[4] = { REFUSE, { FW_REFUSE, 0u, 0u, 0u }, { FW_REFUSE, 0u, 0u, 0u }, { FW_GRANT, 0u, 512u, 2560u }};
        am_display_sink_t s;
        static uint16_t colour[912]; static am_display_line_t line;
        fw_reset(st, 4);
        rc = am_fb_rpi4_init(&fb);
        CHECK(rc == 0 && fb.width == 640u && fb.margin_periods == 0u, "I6 (ii): wide refused, 640 granted with a zero width readback -> width 640, margin 0 (C3)");
        memset((void *)(uintptr_t)FW_BASE, 0xAA, 3u * 512u * fb.pitch);
        memset(&line, 0, sizeof line); line.colour = colour; line.vpos = 44u; line.units = 908u;
        fb.lace = 1u; fb.field_parity = 0u; fb.back_parity = 0u; fb.fc_on = 0;
        s = am_fb_rpi4_sink(&fb); s.on_line(s.ctx, &line);
        {
            uint32_t c, spill = 0u;
            for (c = 0; c < fb.pitch; c++) if (((volatile uint8_t *)fb.base)[(size_t)fb.pitch + c] != 0xAA) spill = 1u;
            CHECK(!spill, "I6 (ii): the sink writes no column beyond 639 of the row (the next row is untouched)");
        }
    }
    /* ---- I7: init twice ---- */
    {
        /* R0579: A5 replaced this rule - I2's state is now three requests deep (both causes recorded); the second init must start at the WIDE request
         * (784) and reset every geom_* field, A5's three included */
        /* R0581: A6 replaced this rule - both inits refuse the tall request first; the second still starts at the tall request (TALL_RQ) and R0579's
         * geom_* fields are reset (the tall cause is set again by its own refusal) */
        fw_step_t st[4] = { REFUSE, { FW_GRANT, 784u, 512u, 2438u }, { FW_GRANT, 672u, 512u, 2049u }, { FW_GRANT, 640u, 512u, 2560u }};
        fw_step_t st2[2] = { REFUSE, { FW_GRANT, 672u, 512u, RW }};
        fw_req_t want[2] = { TALL_RQ, { 784u, 784u, RW }};
        fw_reset(st, 4);
        rc = am_fb_rpi4_init(&fb);
        fw_reset(st2, 2);
        rc |= am_fb_rpi4_init(&fb);
        CHECK(rc == 0 && reqs_are(2, want) && fb.margin_periods == 16u && fb.geom_fallback == 0u && fb.geom_wide_virt_h == 0u && fb.geom_wide_nbuf == 0u && fb.geom_wide_w == 0u
              && fb.geom_second == 0u && fb.geom_mid_virt_h == 0u && fb.geom_mid_nbuf == 0u,
              "I7: init twice in one process, the first ending in I2's state: the second starts with the tall request, then the WIDE one, and every geom_* reset (MA21; R0579: A5 replaced this rule; R0581: A6 replaced this rule)");
        if (!reqs_are(2, want)) reqs_print();
    }
    /* ---- I8: wide short, 640 short too ---- */
    {
        /* R0579: A5 replaced this rule - WIDE short, MID short, 640 short too: three requests */
        /* R0581: A6 replaced this rule - the tall request refused first: four requests */
        fw_step_t st[4] = { REFUSE, { FW_GRANT, 784u, 512u, 2438u }, { FW_GRANT, 672u, 512u, 2049u }, { FW_GRANT, 640u, 512u, 2048u }};
        fw_req_t want[4] = { TALL_RQ, { 784u, 784u, RW }, { 672u, 672u, RW }, { 640u, 640u, NH }};
        fw_reset(st, 4);
        rc = am_fb_rpi4_init(&fb);
        CHECK(rc == 0 && reqs_are(4, want) && fb.fc_nbuf == 0u && fb.geom_fallback == 2u && fb.geom_second == 2u && !fw_overrun,
              "I8: tall refused, WIDE short, MID short, 640 short too (N = 4): four requests, init returns 0 with fc_nbuf 0 (ADR-0084 D3.8 row 2), geom_fallback 2 (R0579: A5 replaced this rule; R0581: A6 replaced this rule)");
        if (!reqs_are(4, want)) reqs_print();
    }
    /* ---- I9: every request refused ---- */
    {
        /* R0579: A5 replaced this rule - the bound is FOUR requests (VA-5.1) */
        /* R0581: A6 replaced this rule - the bound is FIVE requests (FH-5.5: the tall rung in front) */
        fw_step_t st[5] = { REFUSE, { FW_REFUSE, 0u, 0u, 0u }, { FW_REFUSE, 0u, 0u, 0u }, { FW_REFUSE, 0u, 0u, 0u }, { FW_REFUSE, 0u, 0u, 0u }};
        fw_req_t want[5] = { TALL_RQ, { 784u, 784u, RW }, { 672u, 672u, RW }, { 640u, 640u, NH }, { 640u, 640u, H2 }};
        fw_reset(st, 5);
        rc = am_fb_rpi4_init(&fb);
        CHECK(rc == 2 && reqs_are(5, want) && !fw_overrun, "I9: every request refused: exactly five requests (the bound; R0579: A5 replaced this rule; R0581: A6 replaced this rule), init returns 2");
        if (!reqs_are(5, want)) reqs_print();
    }
    /* ---- I10: a wide grant with virt_h readback 0 ---- */
    {
        /* R0579: A5 replaced this rule - the WIDE and the MID grants both read back virt_h 0 */
        /* R0581: A6 replaced this rule - the tall request refused first: four requests */
        fw_step_t st[4] = { REFUSE, { FW_GRANT, 784u, 512u, 0u }, { FW_GRANT, 672u, 512u, 0u }, { FW_GRANT, 640u, 512u, 2560u }};
        fw_req_t want[4] = { TALL_RQ, { 784u, 784u, RW }, { 672u, 672u, RW }, { 640u, 640u, NH }};
        fw_reset(st, 4);
        rc = am_fb_rpi4_init(&fb);
        CHECK(rc == 0 && reqs_are(4, want) && fb.geom_fallback == 2u && fb.geom_wide_virt_h == 0u && fb.geom_wide_nbuf == 0u
              && fb.geom_second == 2u && fb.geom_mid_virt_h == 0u && fb.geom_mid_nbuf == 0u,
              "I10: grants with a virt_h readback of 0 are treated as short: requests as I2, both causes 2, saved digits 0 and 0 (R0579: A5 replaced this rule; R0581: A6 replaced this rule)");
        if (!reqs_are(4, want)) reqs_print();
    }
#endif

    printf("test_init_ladder: %s\n", fails ? "FAILURES" : "every case as declared");
    return fails ? 1 : 0;
}
