/*
 * test_init_ladder.c - R0550 Gate 3 (ADR-0058 A3.D5; specs/presented_area.md 2, T-INIT I1-I10; Gate 2 C2, C3, C4): THE INIT LADDER, RUN FOR REAL.
 * Model in force: Sonnet 5.5. The REAL am_fb_rpi4_init of src/hal/rpi4/am_fb_rpi4.c (scratch copy, common.sh's substitutions) against the fake
 * firmware of fake_fw.h: every request it makes is recorded as (physical W, virtual W, virtual H) and answered from a script. Built by
 * run_init_tests.sh without -DAM_CORES_FLIP (I1, I5, I6(i): one request, no ladder) and with it (I1-I10), and with the D4 (b) request of 2,560 rows.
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
#define HEAD_STD "[R0550] presented area: 640 x 512 (periods 258..897, the standard window only): "
#define WIDE_LINE "[R0550] presented area: 672 x 512 (periods 242..913, lines 44..299; AHRM node006F: the standard window and 8 lores pixels each side; machine data to period 907, columns 666..671 black)\n"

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
        fw_step_t st[1] = {{ FW_GRANT, 672u, 512u, RW }};
        fw_req_t want[1] = {{ 672u, 672u, RW }};
        fw_reset(st, 1);
        rc = am_fb_rpi4_init(&fb);
        CHECK(rc == 0 && reqs_are(1, want) && fb.margin_periods == 16u && fb.width == 672u && fb.geom_fallback == 0u && strcmp(boot(&fb), WIDE_LINE) == 0,
              "I1: wide granted whole -> one request (672, 672, %u), margin 16, width 672, geom_fallback 0, the wide line", RW);
        if (!reqs_are(1, want)) reqs_print();
#ifdef AM_CORES_FLIP
        CHECK(fb.fc_nbuf == 5u, "I1: five buffers (N = 5)");
#endif
    }

    /* ---- I5: wide granted with width 660 ---- */
    {
        fw_step_t st[1] = {{ FW_GRANT, 660u, 512u,
#ifdef AM_CORES_FLIP
            2560u
#else
            1024u
#endif
        }};
        fw_reset(st, 1);
        rc = am_fb_rpi4_init(&fb);
        CHECK(rc == 0 && fb.margin_periods == 0u && fb.geom_fallback == 0u && fb.width == 660u
              && strcmp(boot(&fb), HEAD_STD "the firmware granted width=660 for the 672 x 512 request\n") == 0 && fw_nreqs == 1,
              "I5: wide granted with width 660 -> margin 0, geom_fallback 0, width 660, the narrow line (C2.3), one request");
    }

    /* ---- I6 (i): zero width readback after a wide request ---- */
    {
        fw_step_t st[1] = {{ FW_GRANT, 0u, 512u, RW }};
        fw_reset(st, 1);
        rc = am_fb_rpi4_init(&fb);
        CHECK(rc == 0 && fb.width == 672u && fb.margin_periods == 16u, "I6 (i): a zero width readback after a wide request -> width 672, margin 16");
    }

#ifdef AM_CORES_FLIP
    /* ---- I2: wide granted short, then the 640 request granted ---- */
    {
        fw_step_t st[2] = {{ FW_GRANT, 672u, 512u, 2438u }, { FW_GRANT, 640u, 512u, 2560u }};
        fw_req_t want[2] = {{ 672u, 672u, RW }, { 640u, 640u, NH }};
        const char *l;
        uint8_t *z = (uint8_t *)(uintptr_t)FW_BASE;
        memset(z, 0xAA, 16u << 20);
        fw_reset(st, 2);
        rc = am_fb_rpi4_init(&fb);
        l = boot(&fb);
        CHECK(rc == 0 && reqs_are(2, want) && fb.margin_periods == 0u && fb.width == 640u && fb.geom_fallback == 2u
              && fb.geom_wide_virt_h == 2438u && fb.geom_wide_nbuf == 4u && fb.fc_virt_h == 2560u && fb.fc_nbuf == 5u,
              "I2: wide short (2438 -> 4) then 640 granted (2560 -> 5): requests (672,672,%u), (640,640,%u); margin 0, width 640, geom_fallback 2, wide digits saved", RW, NH);
        if (!reqs_are(2, want)) reqs_print();
        CHECK(strcmp(l, HEAD_STD "the firmware granted virt_h=2438 for 672 x 512, 4 buffers; 640 x 512 requested again; in force: virt_h=2560, 5 buffers\n") == 0,
              "I2: the printed line carries 2438 and 4 buffers (the wide grant) and 2560 and 5 (in force), never the other way round (C2.1)");
        {   /* the final zeroed extent: 5 buffers of 512 rows x 2560, and not a byte beyond */
            uint32_t ext = 5u * 512u * 2560u, i, bad = 0u;
            for (i = 0; i < ext; i += 4093u) if (z[i] != 0u) bad = 1u;
            if (z[ext - 1u] != 0u) bad = 1u;
            CHECK(!bad && z[ext + 64u] == 0xAA, "I2: the boot clear covers the final grant's five buffers (zero) and stops there");
        }
    }
    /* ---- I3: wide refused, 640 granted ---- */
    {
        fw_step_t st[2] = {{ FW_REFUSE, 0u, 0u, 0u }, { FW_GRANT, 640u, 512u, 2560u }};
        fw_req_t want[2] = {{ 672u, 672u, RW }, { 640u, 640u, NH }};
        fw_reset(st, 2);
        rc = am_fb_rpi4_init(&fb);
        CHECK(rc == 0 && reqs_are(2, want) && fb.geom_fallback == 1u && fb.margin_periods == 0u && fb.width == 640u
              && strcmp(boot(&fb), HEAD_STD "the 672 x 512 request was refused; 640 x 512 requested again; in force: virt_h=2560, 5 buffers\n") == 0,
              "I3: wide refused, 640 granted: requests as I2, geom_fallback 1, the refusal line");
        if (!reqs_are(2, want)) reqs_print();
    }
    /* ---- I4: wide short, 640 refused, 1,024 re-request granted ---- */
    {
        fw_step_t st[3] = {{ FW_GRANT, 672u, 512u, 2438u }, { FW_REFUSE, 0u, 0u, 0u }, { FW_GRANT, 640u, 512u, 1024u }};
        fw_req_t want[3] = {{ 672u, 672u, RW }, { 640u, 640u, NH }, { 640u, 640u, H2 }};
        fw_reset(st, 3);
        rc = am_fb_rpi4_init(&fb);
        CHECK(rc == 0 && reqs_are(3, want) && fb.geom_fallback == 2u && fb.fc_rerequest == 1u && fb.fc_nbuf == 0u,
              "I4: wide short, the 3,072-row 640 request refused, 1,024 granted: three requests, geom_fallback still 2 (C2.2), fc_rerequest 1");
        if (!reqs_are(3, want)) reqs_print();
        CHECK(strcmp(boot(&fb), HEAD_STD "the firmware granted virt_h=2438 for 672 x 512, 4 buffers; 640 x 512 requested again"
                                "; the 640 x 512, 3072-row request was also refused, 1024 rows requested; in force: virt_h=1024, 0 buffers\n") == 0,
              "I4: the line is the short form and names the refused 3072-row request");
    }
    /* ---- I6 (ii): wide refused, 640 granted with width 0 ---- */
    {
        fw_step_t st[2] = {{ FW_REFUSE, 0u, 0u, 0u }, { FW_GRANT, 0u, 512u, 2560u }};
        am_display_sink_t s;
        static uint16_t colour[912]; static am_display_line_t line;
        fw_reset(st, 2);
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
        fw_step_t st[2] = {{ FW_GRANT, 672u, 512u, 2438u }, { FW_GRANT, 640u, 512u, 2560u }};
        fw_step_t st2[1] = {{ FW_GRANT, 672u, 512u, RW }};
        fw_req_t want[1] = {{ 672u, 672u, RW }};
        fw_reset(st, 2);
        rc = am_fb_rpi4_init(&fb);
        fw_reset(st2, 1);
        rc |= am_fb_rpi4_init(&fb);
        CHECK(rc == 0 && reqs_are(1, want) && fb.margin_periods == 16u && fb.geom_fallback == 0u && fb.geom_wide_virt_h == 0u && fb.geom_wide_nbuf == 0u && fb.geom_wide_w == 0u,
              "I7: init twice in one process, the first ending in I2's state: the second starts with the wide request and every geom_* reset (MA21)");
        if (!reqs_are(1, want)) reqs_print();
    }
    /* ---- I8: wide short, 640 short too ---- */
    {
        fw_step_t st[2] = {{ FW_GRANT, 672u, 512u, 2438u }, { FW_GRANT, 640u, 512u, 2048u }};
        fw_req_t want[2] = {{ 672u, 672u, RW }, { 640u, 640u, NH }};
        fw_reset(st, 2);
        rc = am_fb_rpi4_init(&fb);
        CHECK(rc == 0 && reqs_are(2, want) && fb.fc_nbuf == 0u && fb.geom_fallback == 2u && !fw_overrun,
              "I8: wide short, 640 short too (N = 4): two requests, init returns 0 with fc_nbuf 0 (ADR-0084 D3.8 row 2), geom_fallback 2");
        if (!reqs_are(2, want)) reqs_print();
    }
    /* ---- I9: every request refused ---- */
    {
        fw_step_t st[3] = {{ FW_REFUSE, 0u, 0u, 0u }, { FW_REFUSE, 0u, 0u, 0u }, { FW_REFUSE, 0u, 0u, 0u }};
        fw_req_t want[3] = {{ 672u, 672u, RW }, { 640u, 640u, NH }, { 640u, 640u, H2 }};
        fw_reset(st, 3);
        rc = am_fb_rpi4_init(&fb);
        CHECK(rc == 2 && reqs_are(3, want) && !fw_overrun, "I9: every request refused: exactly three requests (the bound), init returns 2");
        if (!reqs_are(3, want)) reqs_print();
    }
    /* ---- I10: a wide grant with virt_h readback 0 ---- */
    {
        fw_step_t st[2] = {{ FW_GRANT, 672u, 512u, 0u }, { FW_GRANT, 640u, 512u, 2560u }};
        fw_req_t want[2] = {{ 672u, 672u, RW }, { 640u, 640u, NH }};
        fw_reset(st, 2);
        rc = am_fb_rpi4_init(&fb);
        CHECK(rc == 0 && reqs_are(2, want) && fb.geom_fallback == 2u && fb.geom_wide_virt_h == 0u && fb.geom_wide_nbuf == 0u,
              "I10: a wide grant with a virt_h readback of 0 is treated as short: requests as I2, geom_fallback 2, saved digits 0 and 0");
        if (!reqs_are(2, want)) reqs_print();
    }
#endif

    printf("test_init_ladder: %s\n", fails ? "FAILURES" : "every case as declared");
    return fails ? 1 : 0;
}
