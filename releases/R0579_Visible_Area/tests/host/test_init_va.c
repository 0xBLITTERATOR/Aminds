/*
 * test_init_va.c - R0579 Gate 3 (ADR-0058 Amendment A5.D5, RATIFIED by Francesco 2026-12-04, "a: ratifico (Recommended)"; specs/visible_area.txt 3,
 * T-INIT I1-I13; VA-5.x, VA-6.x): THE THREE-RUNG LADDER, RUN FOR REAL. Model in force: Opus 5.5.
 * The REAL am_fb_rpi4_init of src/hal/rpi4/am_fb_rpi4.c (scratch copy, common.sh's substitutions) against R0550's fake firmware (fake_fw.h, included
 * from R0550's directory): every request it makes is recorded as (physical W, virtual W, virtual H) and answered from a script. Built by
 * run_init_va.sh without -DAM_CORES_FLIP (I12: one request, no ladder) and with it (I1-I11, I13).
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "am_fb_rpi4.h"
#include "fake_fw.h"

void uart0_puts(const char *s) { (void)s; }

static int fails, checks;
#define CHECK(c, ...) do { checks++; if (c) { printf("  [PASS] "); } else { printf("  [FAIL] "); fails++; } printf(__VA_ARGS__); printf("\n"); } while (0)

static char cap[4096];
static void cap_puts(const char *s) { strncat(cap, s, sizeof cap - strlen(cap) - 1u); }
static void cap_putu(uint32_t v) { char t[16]; snprintf(t, sizeof t, "%u", v); cap_puts(t); }
static const char *boot(const am_fb_rpi4_t *fb) { cap[0] = 0; am_fb_rpi4_geom_print(fb, cap_puts, cap_putu); return cap; }

static am_fb_rpi4_t fb;
#define WIDE_HEAD "[R0579] presented area: 784 x 512 (periods 186..969, lines 44..299; the AHRM's unblanked band (node004C), the standard window centred; machine data to period 907, " \
                  "then the next row's periods 0..29, periods 938..969 black: horizontal blanking, AHRM node004C); "
#define MID_HEAD  "[R0579] presented area: 672 x 512 (periods 242..913, lines 44..299; the previous rectangle, ADR-0058 A3): "
#define STD_HEAD  "[R0579] presented area: 640 x 512 (periods 258..897, the standard window only): "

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
    printf("\n         line: %s", boot(&fb));
}
#define REQS(n, w) do { if (!reqs_are((n), (w))) reqs_print(); } while (0)

int main(void)
{
    int rc;
#ifdef AM_CORES_FLIP
    const uint32_t RW = AM_FB_RPI4_WIDE_ROWS, NH = AM_FB_RPI4_FC_NREQ * AM_FB_RPI4_REQ_HEIGHT, H2 = 2u * AM_FB_RPI4_REQ_HEIGHT;
#endif

    printf("=== R0579 test_init_va: the real init against a fake firmware, three rungs (ADR-0058 A5.D5) ===\n");
    if (fw_map() != 0) return 1;

#ifndef AM_CORES_FLIP
    /* ---- I12: the non-flip build: one request (784, 784, 2 * H), the margin from the granted width; a refusal returns 2 ---- */
    {
        fw_step_t st[1] = {{ FW_GRANT, 784u, 512u, 1024u }};
        fw_req_t want[1] = {{ 784u, 784u, 1024u }};
        fw_reset(st, 1);
        rc = am_fb_rpi4_init(&fb);
        CHECK(rc == 0 && reqs_are(1, want) && fb.margin_periods == 72u && fb.width == 784u && fb.pitch == 3136u
              && strcmp(boot(&fb), WIDE_HEAD "granted width=784, pitch=3136\n") == 0, "I12: non-flip, 784 granted: ONE request (784, 784, 1024), WIDE margin, the WIDE line with the grant");
        REQS(1, want);
    }
    {
        fw_step_t st[1] = {{ FW_GRANT, 700u, 512u, 1024u }};
        fw_reset(st, 1);
        rc = am_fb_rpi4_init(&fb);
        CHECK(rc == 0 && fw_nreqs == 1 && fb.margin_periods == 16u && fb.width == 700u, "I12: non-flip, 700 granted: one request, margin 16 from the GRANTED width");
    }
    {
        fw_step_t st[2] = {{ FW_REFUSE, 0u, 0u, 0u }, { FW_GRANT, 672u, 512u, 1024u }};
        fw_reset(st, 2);
        rc = am_fb_rpi4_init(&fb);
        CHECK(rc == 2 && fw_nreqs == 1, "I12: non-flip, the WIDE request refused: init returns 2 after ONE request (no ladder; m-9)");
    }
#else
    /* ---- I1: C_W granted whole ---- */
    {
        fw_step_t st[1] = {{ FW_GRANT, 784u, 512u, RW }};
        fw_req_t want[1] = {{ 784u, 784u, RW }};
        uint8_t *z = (uint8_t *)(uintptr_t)FW_BASE;
        memset(z, 0xAA, 16u << 20);
        fw_reset(st, 1);
        rc = am_fb_rpi4_init(&fb);
        CHECK(rc == 0 && reqs_are(1, want) && fb.margin_periods == 72u && fb.width == 784u && fb.pitch == 3136u && fb.fc_nbuf == 5u && fb.geom_fallback == 0u && fb.geom_second == 0u
              && strcmp(boot(&fb), WIDE_HEAD "granted width=784, pitch=3136; in force: virt_h=3072, 5 buffers\n") == 0,
              "I1: 784 x 512 x 3,072 granted: one request, WIDE margin, n 5, the WIDE line with granted width=784, pitch=3136");
        REQS(1, want);
        {
            uint32_t ext = 5u * 512u * 3136u, i, bad = 0u, b, r;
            for (b = 0; b < 5u; b++) for (r = 0; r < 512u; r += 37u) for (i = 0; i < 3136u; i++) if (z[(size_t)(b * 512u + r) * 3136u + i] != 0u) bad = 1u;
            for (i = 0; i < ext; i += 4093u) if (z[i] != 0u) bad = 1u;
            if (z[ext - 1u] != 0u) bad = 1u;
            CHECK(!bad && z[ext + 64u] == 0xAA, "I1: the boot clear zeroed every granted buffer's every column, the pad's 32 included (VA-2.3b, VA-5.5), and stops at five buffers");
        }
    }
    /* ---- I2: C_W refused, 672 granted ---- */
    {
        fw_step_t st[2] = {{ FW_REFUSE, 0u, 0u, 0u }, { FW_GRANT, 672u, 512u, RW }};
        fw_req_t want[2] = {{ 784u, 784u, RW }, { 672u, 672u, RW }};
        fw_reset(st, 2);
        rc = am_fb_rpi4_init(&fb);
        CHECK(rc == 0 && reqs_are(2, want) && fb.margin_periods == 16u && fb.geom_fallback == 1u && fb.geom_second == 0u && fb.fc_nbuf == 5u
              && strcmp(boot(&fb), MID_HEAD "the 784 x 512 request was refused; 672 x 512 requested again; granted width=672, pitch=2688; in force: virt_h=3072, 5 buffers\n") == 0,
              "I2: 784 refused, 672 granted: requests (784,784,%u), (672,672,%u); margin 16, geom_fallback 1, the MID refusal line", RW, RW);
        REQS(2, want);
    }
    /* ---- I3: C_W short (2438, n 4), 672 whole ---- */
    {
        fw_step_t st[2] = {{ FW_GRANT, 784u, 512u, 2438u }, { FW_GRANT, 672u, 512u, RW }};
        fw_req_t want[2] = {{ 784u, 784u, RW }, { 672u, 672u, RW }};
        fw_reset(st, 2);
        rc = am_fb_rpi4_init(&fb);
        CHECK(rc == 0 && reqs_are(2, want) && fb.margin_periods == 16u && fb.geom_fallback == 2u && fb.geom_wide_virt_h == 2438u && fb.geom_wide_nbuf == 4u
              && fb.fc_virt_h == 3072u && fb.fc_nbuf == 5u
              && strcmp(boot(&fb), MID_HEAD "the firmware granted virt_h=2438 for 784 x 512, 4 buffers; 672 x 512 requested again; granted width=672, pitch=2688; in force: virt_h=3072, 5 buffers\n") == 0,
              "I3: 784 short (2438 -> 4), 672 whole: the WIDE grant's digits (2438, 4) in the line, the in-force digits (3072, 5) never swapped");
        REQS(2, want);
    }
    /* ---- I4: C_W short, 672 short, 640 granted ---- */
    {
        fw_step_t st[3] = {{ FW_GRANT, 784u, 512u, 2438u }, { FW_GRANT, 672u, 512u, 2049u }, { FW_GRANT, 640u, 512u, RW }};
        fw_req_t want[3] = {{ 784u, 784u, RW }, { 672u, 672u, RW }, { 640u, 640u, NH }};
        fw_reset(st, 3);
        rc = am_fb_rpi4_init(&fb);
        CHECK(rc == 0 && reqs_are(3, want) && fb.margin_periods == 0u && fb.geom_fallback == 2u && fb.geom_second == 2u && fb.geom_wide_virt_h == 2438u && fb.geom_wide_nbuf == 4u
              && fb.geom_mid_virt_h == 2049u && fb.geom_mid_nbuf == 4u && fb.fc_nbuf == 5u
              && strcmp(boot(&fb), STD_HEAD "the firmware granted virt_h=2438 for 784 x 512, 4 buffers; the firmware granted virt_h=2049 for 672 x 512, 4 buffers; 640 x 512 requested again; "
                                   "granted width=640, pitch=2560; in force: virt_h=3072, 5 buffers\n") == 0,
              "I4: 784 short, 672 short, 640 granted: three requests, both causes with their OWN digits (2438/4, 2049/4)");
        REQS(3, want);
    }
    /* ---- I5: C_W refused, 672 refused, 640 granted ---- */
    {
        fw_step_t st[3] = {{ FW_REFUSE, 0u, 0u, 0u }, { FW_REFUSE, 0u, 0u, 0u }, { FW_GRANT, 640u, 512u, RW }};
        fw_req_t want[3] = {{ 784u, 784u, RW }, { 672u, 672u, RW }, { 640u, 640u, NH }};
        fw_reset(st, 3);
        rc = am_fb_rpi4_init(&fb);
        CHECK(rc == 0 && reqs_are(3, want) && fb.geom_fallback == 1u && fb.geom_second == 1u && fb.margin_periods == 0u
              && strcmp(boot(&fb), STD_HEAD "the 784 x 512 request was refused; the 672 x 512 request was refused; 640 x 512 requested again; granted width=640, pitch=2560; in force: virt_h=3072, 5 buffers\n") == 0,
              "I5: 784 refused, 672 refused, 640 granted: three requests, geom_fallback 1 and geom_second 1 (the first cause kept)");
        REQS(3, want);
    }
    /* ---- I6: C_W granted 700 wide, five buffers ---- */
    {
        fw_step_t st[1] = {{ FW_GRANT, 700u, 512u, RW }};
        fw_reset(st, 1);
        rc = am_fb_rpi4_init(&fb);
        CHECK(rc == 0 && fw_nreqs == 1 && fb.margin_periods == 16u && fb.geom_fallback == 0u && fb.width == 700u
              && strcmp(boot(&fb), MID_HEAD "the firmware granted width=700 for the 784 x 512 request; pitch=2800; in force: virt_h=3072, 5 buffers\n") == 0,
              "I6: 784 granted 700 wide with five buffers: ONE request, margin 16, the narrow line with granted width=700");
    }
    /* ---- I7: C_W granted 660 wide ---- */
    {
        fw_step_t st[1] = {{ FW_GRANT, 660u, 512u, RW }};
        fw_reset(st, 1);
        rc = am_fb_rpi4_init(&fb);
        CHECK(rc == 0 && fw_nreqs == 1 && fb.margin_periods == 0u && fb.width == 660u
              && strcmp(boot(&fb), STD_HEAD "the firmware granted width=660 for the 784 x 512 request; pitch=2640; in force: virt_h=3072, 5 buffers\n") == 0,
              "I7: 784 granted 660 wide: ONE request, margin 0 (from the GRANTED width, never the request)");
    }
    /* ---- I8: a zero width readback after a fall-back request takes 672 ---- */
    {
        fw_step_t st[2] = {{ FW_REFUSE, 0u, 0u, 0u }, { FW_GRANT, 0u, 512u, RW }};
        fw_reset(st, 2);
        rc = am_fb_rpi4_init(&fb);
        CHECK(rc == 0 && fw_nreqs == 2 && fb.width == 672u && fb.margin_periods == 16u, "I8: 784 refused, 672 granted with a zero width readback -> width 672 (the request JUST made, never 784), margin 16");
    }
    /* ---- I9: everything refused down to the 1,024-row request ---- */
    {
        fw_step_t st[4] = {{ FW_REFUSE, 0u, 0u, 0u }, { FW_REFUSE, 0u, 0u, 0u }, { FW_REFUSE, 0u, 0u, 0u }, { FW_REFUSE, 0u, 0u, 0u }};
        fw_req_t want[4] = {{ 784u, 784u, RW }, { 672u, 672u, RW }, { 640u, 640u, NH }, { 640u, 640u, H2 }};
        fw_reset(st, 4);
        rc = am_fb_rpi4_init(&fb);
        CHECK(rc == 2 && reqs_are(4, want) && !fw_overrun, "I9: every request refused: exactly FOUR requests (784, 672, 640 x 3,072, 640 x 1,024), init returns 2 (no line: main.c prints it only on 0)");
        REQS(4, want);
    }
    {   /* the 672 short and the 640 short too: ADR-0084 D3.8 row 2 one rung down */
        fw_step_t st[3] = {{ FW_GRANT, 784u, 512u, 2438u }, { FW_GRANT, 672u, 512u, 2049u }, { FW_GRANT, 640u, 512u, 2048u }};
        fw_req_t want[3] = {{ 784u, 784u, RW }, { 672u, 672u, RW }, { 640u, 640u, NH }};
        fw_reset(st, 3);
        rc = am_fb_rpi4_init(&fb);
        CHECK(rc == 0 && reqs_are(3, want) && fb.fc_nbuf == 0u && fb.geom_fallback == 2u && fb.geom_second == 2u && !fw_overrun
              && strstr(boot(&fb), "; in force: virt_h=2048, 0 buffers\n") != NULL,
              "I9b: 784 short, 672 short, 640 short (n 4): three requests, fc_nbuf 0 (the flip core not started, D3.8 row 2), the line says 0 buffers");
        REQS(3, want);
    }
    {   /* 784 short, 672 refused, 640 x 3,072 refused, 640 x 1,024 granted: four requests, both causes, the re-request in the tail */
        fw_step_t st[4] = {{ FW_GRANT, 784u, 512u, 2438u }, { FW_REFUSE, 0u, 0u, 0u }, { FW_REFUSE, 0u, 0u, 0u }, { FW_GRANT, 640u, 512u, 1024u }};
        fw_req_t want[4] = {{ 784u, 784u, RW }, { 672u, 672u, RW }, { 640u, 640u, NH }, { 640u, 640u, H2 }};
        fw_reset(st, 4);
        rc = am_fb_rpi4_init(&fb);
        CHECK(rc == 0 && reqs_are(4, want) && fb.geom_fallback == 2u && fb.geom_second == 1u && fb.fc_rerequest == 1u
              && strcmp(boot(&fb), STD_HEAD "the firmware granted virt_h=2438 for 784 x 512, 4 buffers; the 672 x 512 request was refused; 640 x 512 requested again; granted width=640, pitch=2560"
                                   "; the 640 x 512, 3072-row request was also refused, 1024 rows requested; in force: virt_h=1024, 0 buffers\n") == 0,
              "I9c: 784 short, 672 refused, 640 x 3,072 refused, 640 x 1,024 granted: FOUR requests, the two causes kept, fc_rerequest 1");
        REQS(4, want);
    }
    /* ---- I10: two inits in one boot ---- */
    {
        fw_step_t st[3] = {{ FW_GRANT, 784u, 512u, 2438u }, { FW_GRANT, 672u, 512u, 2049u }, { FW_GRANT, 640u, 512u, RW }};
        fw_step_t st2[1] = {{ FW_GRANT, 784u, 512u, RW }};
        fw_req_t want[1] = {{ 784u, 784u, RW }};
        fw_reset(st, 3);
        rc = am_fb_rpi4_init(&fb);
        fw_reset(st2, 1);
        rc |= am_fb_rpi4_init(&fb);
        CHECK(rc == 0 && reqs_are(1, want) && fb.margin_periods == 72u && fb.geom_fallback == 0u && fb.geom_second == 0u && fb.geom_wide_virt_h == 0u && fb.geom_wide_nbuf == 0u
              && fb.geom_mid_virt_h == 0u && fb.geom_mid_nbuf == 0u && fb.fc_rerequest == 0u,
              "I10: init twice in one process, the first ending on rung 0: the second starts at rung 2 with every geom_* reset (MA21)");
        REQS(1, want);
    }
    /* ---- I11: C_W refused, 672 granted, 640 never asked ---- */
    {
        fw_step_t st[3] = {{ FW_REFUSE, 0u, 0u, 0u }, { FW_GRANT, 672u, 512u, RW }, { FW_GRANT, 640u, 512u, RW }};
        fw_req_t want[2] = {{ 784u, 784u, RW }, { 672u, 672u, RW }};
        fw_reset(st, 3);
        rc = am_fb_rpi4_init(&fb);
        CHECK(rc == 0 && reqs_are(2, want) && fw_pos == 2, "I11: 784 refused, 672 granted whole: exactly two requests, 640 never asked");
        REQS(2, want);
    }
    /* ---- I13 (M3): C_W requested, C_W + 12 granted with five buffers ---- */
    {
        fw_step_t st[1] = {{ FW_GRANT, 796u, 512u, RW }};
        am_display_sink_t s;
        static uint16_t colour[912]; static am_display_line_t line;
        uint32_t w, r, c, bad = 0u;
        fw_reset(st, 1);
        rc = am_fb_rpi4_init(&fb);
        CHECK(rc == 0 && fw_nreqs == 1 && fb.margin_periods == 72u && fb.width == 796u && fb.pitch == 3184u
              && strcmp(boot(&fb), WIDE_HEAD "granted width=796, pitch=3184; in force: virt_h=3072, 5 buffers\n") == 0,
              "I13: 784 requested, 796 granted (pitch 3184): WIDE margin, the line carries granted width=796, pitch=3184");
        am_fb_rpi4_fc_start(&fb, 0u);
        memset((void *)fb.base, 0xAA, (size_t)5u * 512u * fb.pitch);
        s = am_fb_rpi4_sink(&fb);
        for (w = 0; w < 312u; w++) {
            for (c = 0; c < 912u; c++) colour[c] = (uint16_t)((c * 7u + w * 13u + 1u) & 0x0FFFu);
            memset(&line, 0, sizeof line); line.colour = colour; line.vpos = (uint16_t)w; line.units = 908u;
            s.on_line(s.ctx, &line);
        }
        for (r = 0; r < 512u; r++) for (c = 752u * 4u; c < 796u * 4u; c++) if (((volatile uint8_t *)fb.base)[(size_t)(fb.fc.d * 512u + r) * fb.pitch + c] != 0xAA) bad++;
        CHECK(bad == 0u, "I13: a whole field drawn: columns 752..795 (the pad 752..783 and the grant's extra 784..795) never written");
    }
#endif

    printf("test_init_va: %s (%d checks)\n", fails ? "FAILURES" : "every case as declared", checks);
    return fails ? 1 : 0;
}
