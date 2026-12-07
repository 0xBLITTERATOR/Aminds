/*
 * test_init_fh.c - R0581 Gate 3 (ADR-0058 Amendment A6.D5, RATIFIED by Francesco 2026-12-06, "a: ratifico; Q-1 (b) alleggerisci; Q-2 compila
 * (Recommended)"; his 3 a "resta 256 righe"; specs/full_height.txt revision 3, section 3, T-TINIT I1 .. I11b; FH-1.3, FH-1.5, FH-5.x, FH-6.x).
 * Model in force: Opus 5.5.
 * THE LADDER WITH ITS TALL RUNG, RUN FOR REAL: the REAL am_fb_rpi4_init of src/hal/rpi4/am_fb_rpi4.c (scratch copy, common_fh.sh's substitutions) against
 * R0550's fake firmware (fake_fw.h, included from R0550's directory, not copied). R0550's fake records (physical W, virtual W, virtual H); the spec asks
 * for the PHYSICAL HEIGHT too, so this file renames R0550's am_test_mbox by a macro and wraps it: the wrapper records m[6] (the physical height word of
 * the configure tag, MBOX_PHYS_H_IDX) at every combined request, then forwards to R0550's, unchanged.
 * Built by run_init_fh.sh without -DAM_CORES_FLIP (I10) and with -DAM_CORES_FLIP -DAM_CORES_FLIP_CUT (I1 .. I9, I11, I11b).
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "am_fb_rpi4.h"
#define am_test_mbox am_test_mbox_r0550
#include "fake_fw.h"
#undef am_test_mbox

void uart0_puts(const char *s) { (void)s; }

static int fails, checks;
#define CHECK(c, ...) do { checks++; if (c) { printf("  [PASS] "); } else { printf("  [FAIL] "); fails++; } printf(__VA_ARGS__); printf("\n"); } while (0)

static uint32_t ph[16];   /* the physical height of each recorded request, in fw_reqs' order */
int am_test_mbox(volatile uint32_t *m);
int am_test_mbox(volatile uint32_t *m)
{
    uint32_t j = 2u; int cfg = 0, alloc = 0;
    while (m[j] != 0u && j < 34u) { if (m[j] == 0x00048003u) cfg = 1; if (m[j] == 0x00040001u) alloc = 1; j += 3u + m[j + 1u] / 4u; }
    if (cfg && alloc && fw_nreqs < 16) ph[fw_nreqs] = m[6];
    return am_test_mbox_r0550(m);
}

#include "fh_oracle.h"

static char cap[4096];
static void cap_puts(const char *s) { strncat(cap, s, sizeof cap - strlen(cap) - 1u); }
static void cap_putu(uint32_t v) { char t[16]; snprintf(t, sizeof t, "%u", v); cap_puts(t); }
static const char *boot(const am_fb_rpi4_t *f) { cap[0] = 0; am_fb_rpi4_geom_print(f, cap_puts, cap_putu); return cap; }

static am_fb_rpi4_t fb;
typedef struct { uint32_t pw, ph, vh; } req4_t;   /* physical W, physical H, virtual H (virtual W asserted = physical W) */
static int reqs_are(int n, const req4_t *want)
{
    int i;
    if (fw_nreqs != n) return 0;
    for (i = 0; i < n; i++) if (fw_reqs[i].pw != want[i].pw || fw_reqs[i].vw != want[i].pw || ph[i] != want[i].ph || fw_reqs[i].vh != want[i].vh) return 0;
    return 1;
}
static void reqs_print(void)
{
    int i;
    printf("         requests made:");
    for (i = 0; i < fw_nreqs; i++) printf(" (%u x %u, virt %u x %u)", fw_reqs[i].pw, ph[i], fw_reqs[i].vw, fw_reqs[i].vh);
    printf("\n         line: %s", boot(&fb));
}
#define REQS(n, w) do { if (!reqs_are((n), (w))) reqs_print(); } while (0)

#define TALL_W "[R0581] presented area: 784 x 572 (periods 186..969, lines 29..312 and 2 black lines; machine data to period 907, then the next row's periods 0..29, periods 938..969 " \
               "black: horizontal blanking, AHRM node004C; line 312 has no tail: no row follows it in its field; vertical blanking above line 29, AHRM node0085)"
#define W512   "[R0581] presented area: 784 x 512 (periods 186..969, lines 44..299; the AHRM's unblanked band (node004C), the standard window centred; machine data to period 907, " \
               "then the next row's periods 0..29, periods 938..969 black: horizontal blanking, AHRM node004C)"
#define MID512 "[R0581] presented area: 672 x 512 (periods 242..913, lines 44..299; the previous rectangle, ADR-0058 A3): "
#define MIDT   "[R0581] presented area: 672 x 572 (periods 242..913, lines 29..312 and 2 black lines; the previous rectangle, ADR-0058 A3): "
#define STD512 "[R0581] presented area: 640 x 512 (periods 258..897, the standard window only): "

int main(void)
{
    int rc;
    printf("=== R0581 test_init_fh: the real init against a fake firmware, the tall rung first (ADR-0058 A6.D5) ===\n");
    if (fw_map() != 0) return 1;

#ifndef AM_CORES_FLIP
    /* ---- I10: the non-flip build: ONE request 784 x 512 / 1,024; tall = 0 ---- */
    {
        fw_step_t st[1] = {{ FW_GRANT, 784u, 512u, 1024u }};
        req4_t want[1] = {{ 784u, 512u, 1024u }};
        fw_reset(st, 1);
        rc = am_fb_rpi4_init(&fb);
        CHECK(rc == 0 && reqs_are(1, want) && fb.tall == 0u && fb.height == 512u && fb.geom_tall == 0u && fb.margin_periods == 72u
              && strcmp(boot(&fb), W512 "; granted width=784, height=512, pitch=3136\n") == 0,
              "I10: non-flip: ONE request 784 x 512 / 1,024 (no tall rung), tall = 0, the 512 WIDE line with the grant's height");
        REQS(1, want);
    }
    {
        fw_step_t st[2] = {{ FW_REFUSE, 0u, 0u, 0u }, { FW_GRANT, 784u, 572u, 3432u }};
        fw_reset(st, 2);
        rc = am_fb_rpi4_init(&fb);
        CHECK(rc == 2 && fw_nreqs == 1 && ph[0] == 512u, "I10: non-flip, the one request refused: init returns 2 after ONE request of height 512 (no ladder)");
    }
#else
    const uint32_t TR = AM_FB_RPI4_TALL_ROWS, RW = AM_FB_RPI4_WIDE_ROWS, NH = AM_FB_RPI4_FC_NREQ * AM_FB_RPI4_REQ_HEIGHT, H2 = 2u * AM_FB_RPI4_REQ_HEIGHT;
    /* ---- I1: tall whole ---- */
    {
        fw_step_t st[1] = {{ FW_GRANT, 784u, 572u, 3000u }};
        req4_t want[1] = {{ 784u, 572u, TR }};
        uint8_t *z = (uint8_t *)(uintptr_t)FW_BASE;
        memset(z, 0xAA, 16u << 20);
        fw_reset(st, 1);
        rc = am_fb_rpi4_init(&fb);
        CHECK(rc == 0 && reqs_are(1, want) && fb.tall == 1u && fb.height == 572u && fb.margin_periods == 72u && fb.width == 784u && fb.pitch == 3136u
              && fb.fc_virt_h == 3000u && fb.fc_nbuf == 5u && fb.geom_tall == 0u && fb.geom_fallback == 0u
              && strcmp(boot(&fb), TALL_W "; granted width=784, height=572, pitch=3136; in force: virt_h=3000, 5 buffers\n") == 0,
              "I1: 784 x 572 / 3,000 granted: ONE request 784 x 572 / 3,432, tall, WIDE, N = floor(3000 / 572) = 5, the TALL line");
        REQS(1, want);
        {
            uint32_t ext = 5u * 572u * 3136u, i, bad = 0u, b, r;
            for (b = 0; b < 5u; b++) for (r = 0; r < 572u; r += 19u) for (i = 0; i < 3136u; i++) if (z[(size_t)(b * 572u + r) * 3136u + i] != 0u) bad = 1u;
            for (b = 0; b < 5u; b++) for (r = 564u; r < 572u; r++) for (i = 0; i < 3136u; i++) if (z[(size_t)(b * 572u + r) * 3136u + i] != 0u) bad = 1u;
            for (i = 0; i < ext; i += 4093u) if (z[i] != 0u) bad = 1u;
            if (z[ext - 1u] != 0u) bad = 1u;
            CHECK(!bad && z[ext + 64u] == 0xAA, "I1: the boot clear zeroed every granted buffer's every column and row at the TALL height (the rows 568..571, the pad, line 312's tail rest on it; FH-5.5) and stops at five buffers of 572 rows");
        }
    }
    /* ---- I2: tall short (four buffers), then 784 x 512 whole at 2,560 ---- */
    {
        fw_step_t st[2] = {{ FW_GRANT, 784u, 572u, 2560u }, { FW_GRANT, 784u, 512u, 2560u }};
        req4_t want[2] = {{ 784u, 572u, TR }, { 784u, 512u, RW }};
        fw_reset(st, 2);
        rc = am_fb_rpi4_init(&fb);
        CHECK(rc == 0 && reqs_are(2, want) && fb.tall == 0u && fb.height == 512u && fb.geom_tall == 2u && fb.geom_tall_virt_h == 2560u && fb.geom_tall_nbuf == 4u
              && fb.geom_tall_h == 572u && fb.fc_nbuf == 5u && fb.fc_virt_h == 2560u && fb.margin_periods == 72u
              && strcmp(boot(&fb), W512 ": the 784 x 572 request was granted virt_h=2560, 4 buffers; 784 x 512 requested again; granted width=784, height=512, pitch=3136; in force: virt_h=2560, 5 buffers\n") == 0,
              "I2: tall short (2,560 -> 4), 784 x 512 whole at 2,560: TWO requests, tall = 0, geom_tall 2 with 2,560 / 4 / 572, the flip core ON (5), the fell-back line");
        REQS(2, want);
    }
    {   /* I2b: the second grant 3,000 */
        fw_step_t st[2] = {{ FW_GRANT, 784u, 572u, 2560u }, { FW_GRANT, 784u, 512u, 3000u }};
        req4_t want[2] = {{ 784u, 572u, TR }, { 784u, 512u, RW }};
        fw_reset(st, 2);
        rc = am_fb_rpi4_init(&fb);
        CHECK(rc == 0 && reqs_are(2, want) && fb.tall == 0u && fb.geom_tall == 2u && fb.geom_tall_virt_h == 2560u && fb.fc_virt_h == 3000u && fb.fc_nbuf == 5u
              && strstr(boot(&fb), "was granted virt_h=2560, 4 buffers; 784 x 512 requested again; granted width=784, height=512, pitch=3136; in force: virt_h=3000, 5 buffers\n") != NULL,
              "I2b: the same with the second grant 3,000: the tall digits (2,560, 4) and the in-force digits (3,000, 5) never swapped");
        REQS(2, want);
    }
    /* ---- I3: tall refused in both shapes, 784 x 512 whole ---- */
    {
        fw_step_t st[2] = {{ FW_REFUSE, 0u, 0u, 0u }, { FW_GRANT, 784u, 512u, RW }};
        req4_t want[2] = {{ 784u, 572u, TR }, { 784u, 512u, RW }};
        fw_reset(st, 2);
        rc = am_fb_rpi4_init(&fb);
        CHECK(rc == 0 && reqs_are(2, want) && fb.tall == 0u && fb.geom_tall == 1u && fb.geom_fallback == 0u && fb.fc_nbuf == 5u
              && strcmp(boot(&fb), W512 ": the 784 x 572 request was refused; 784 x 512 requested again; granted width=784, height=512, pitch=3136; in force: virt_h=3072, 5 buffers\n") == 0,
              "I3: tall refused (both shapes), 784 x 512 whole: two requests, geom_tall 1, the refusal line");
        REQS(2, want);
    }
    /* ---- I4: tall short, 512 short, 672 whole ---- */
    {
        fw_step_t st[3] = {{ FW_GRANT, 784u, 572u, 2560u }, { FW_GRANT, 784u, 512u, 2438u }, { FW_GRANT, 672u, 512u, RW }};
        req4_t want[3] = {{ 784u, 572u, TR }, { 784u, 512u, RW }, { 672u, 512u, RW }};
        fw_reset(st, 3);
        rc = am_fb_rpi4_init(&fb);
        CHECK(rc == 0 && reqs_are(3, want) && fb.tall == 0u && fb.margin_periods == 16u && fb.geom_tall == 2u && fb.geom_tall_virt_h == 2560u && fb.geom_tall_nbuf == 4u
              && fb.geom_fallback == 2u && fb.geom_wide_virt_h == 2438u && fb.geom_wide_nbuf == 4u && fb.fc_nbuf == 5u
              && strcmp(boot(&fb), MID512 "the 784 x 572 request was granted virt_h=2560, 4 buffers; the firmware granted virt_h=2438 for 784 x 512, 4 buffers; 672 x 512 requested again; "
                                   "granted width=672, height=512, pitch=2688; in force: virt_h=3072, 5 buffers\n") == 0,
              "I4: tall short, 784 short, 672 whole: THREE requests, both causes with their OWN digits (2,560/4 and 2,438/4)");
        REQS(3, want);
    }
    {   /* I4b (Gate 3, for MT24): tall REFUSED, 784 short, 672 whole: the tall cause stays 1 when the 784 x 512 rung records its own */
        fw_step_t st[3] = {{ FW_REFUSE, 0u, 0u, 0u }, { FW_GRANT, 784u, 512u, 2438u }, { FW_GRANT, 672u, 512u, RW }};
        req4_t want[3] = {{ 784u, 572u, TR }, { 784u, 512u, RW }, { 672u, 512u, RW }};
        fw_reset(st, 3);
        rc = am_fb_rpi4_init(&fb);
        CHECK(rc == 0 && reqs_are(3, want) && fb.geom_tall == 1u && fb.geom_fallback == 2u && fb.geom_wide_virt_h == 2438u
              && strcmp(boot(&fb), MID512 "the 784 x 572 request was refused; the firmware granted virt_h=2438 for 784 x 512, 4 buffers; 672 x 512 requested again; "
                                   "granted width=672, height=512, pitch=2688; in force: virt_h=3072, 5 buffers\n") == 0,
              "I4b: tall refused, 784 short, 672 whole: geom_tall stays 1 (the first cause is never overwritten by the second), geom_fallback 2");
        REQS(3, want);
    }
    /* ---- I5: everything short / refused ---- */
    {
        fw_step_t st[4] = {{ FW_GRANT, 784u, 572u, 2560u }, { FW_GRANT, 784u, 512u, 2438u }, { FW_GRANT, 672u, 512u, 2049u }, { FW_GRANT, 640u, 512u, 2048u }};
        req4_t want[4] = {{ 784u, 572u, TR }, { 784u, 512u, RW }, { 672u, 512u, RW }, { 640u, 512u, NH }};
        fw_reset(st, 4);
        rc = am_fb_rpi4_init(&fb);
        CHECK(rc == 0 && reqs_are(4, want) && fb.fc_nbuf == 0u && fb.geom_tall == 2u && fb.geom_fallback == 2u && fb.geom_second == 2u && !fw_overrun
              && strstr(boot(&fb), "; in force: virt_h=2048, 0 buffers\n") != NULL,
              "I5: every grant short down to 640 x 512 (3,072) short: FOUR requests; the flip core off ONLY as ADR-0084 D3.8 row 2 (fc_nbuf 0)");
        REQS(4, want);
    }
    {
        fw_step_t st[5] = {{ FW_REFUSE, 0u, 0u, 0u }, { FW_REFUSE, 0u, 0u, 0u }, { FW_REFUSE, 0u, 0u, 0u }, { FW_REFUSE, 0u, 0u, 0u }, { FW_GRANT, 640u, 512u, 1024u }};
        req4_t want[5] = {{ 784u, 572u, TR }, { 784u, 512u, RW }, { 672u, 512u, RW }, { 640u, 512u, NH }, { 640u, 512u, H2 }};
        fw_reset(st, 5);
        rc = am_fb_rpi4_init(&fb);
        CHECK(rc == 0 && reqs_are(5, want) && fb.geom_tall == 1u && fb.geom_fallback == 1u && fb.geom_second == 1u && fb.fc_rerequest == 1u && !fw_overrun
              && strcmp(boot(&fb), STD512 "the 784 x 572 request was refused; the 784 x 512 request was refused; the 672 x 512 request was refused; 640 x 512 requested again; "
                                   "granted width=640, height=512, pitch=2560; the 640 x 512, 3072-row request was also refused, 1024 rows requested; in force: virt_h=1024, 0 buffers\n") == 0,
              "I5: every request refused down to 640 x 1,024 granted: FIVE requests, the three causes kept, fc_rerequest 1");
        REQS(5, want);
    }
    {
        fw_step_t st[5] = {{ FW_REFUSE, 0u, 0u, 0u }, { FW_REFUSE, 0u, 0u, 0u }, { FW_REFUSE, 0u, 0u, 0u }, { FW_REFUSE, 0u, 0u, 0u }, { FW_REFUSE, 0u, 0u, 0u }};
        req4_t want[5] = {{ 784u, 572u, TR }, { 784u, 512u, RW }, { 672u, 512u, RW }, { 640u, 512u, NH }, { 640u, 512u, H2 }};
        fw_reset(st, 5);
        rc = am_fb_rpi4_init(&fb);
        CHECK(rc == 2 && reqs_are(5, want) && !fw_overrun, "I5: every request refused: exactly FIVE requests (the most the ladder makes), init returns 2 (no line)");
        REQS(5, want);
    }
    /* ---- I6: tall granted 784 x 580 ---- */
    {
        fw_step_t st[1] = {{ FW_GRANT, 784u, 580u, 3000u }};
        req4_t want[1] = {{ 784u, 572u, TR }};
        fw_reset(st, 1);
        rc = am_fb_rpi4_init(&fb);
        CHECK(rc == 0 && reqs_are(1, want) && fb.tall == 1u && fb.height == 580u && fb.fc_nbuf == 5u && fb.geom_tall == 0u
              && strcmp(boot(&fb), TALL_W "; granted width=784, height=580, pitch=3136; in force: virt_h=3000, 5 buffers\n") == 0,
              "I6: 784 x 580 granted (taller), N = floor(3000 / 580) = 5: tall, the line carries height=580");
        REQS(1, want);
        {
            const geo_t g = { 72u, 784u, 580u, 3136u, 1u };
            am_fb_rpi4_t f; uint32_t w;
            mkfb(&f, &g, 0u, 0u, 584u);
            f.tall = fb.tall; f.height = fb.height;
            for (w = 0u; w < 313u; w++) arrive(&f, &g, 0, w, 908u);
            CHECK(cmp_all("580") && rows_aa(3136u, 0, 568u, 584u), "I6: on the 580-row grant the field fills rows 0..567 as the 572 frame does; rows 568..579 never written");
        }
    }
    {   /* I6b (Gate 3, for MT10; UNFORESEEN by the spec, recorded as a finding): the 784 x 512 request granted 580 rows after the tall rung fell - the vertical
         * mode comes from the GRANTED height (FH-1.3), so the frame is tall although the request was 512 */
        fw_step_t st[2] = {{ FW_GRANT, 784u, 572u, 2560u }, { FW_GRANT, 784u, 580u, 3000u }};
        req4_t want[2] = {{ 784u, 572u, TR }, { 784u, 512u, RW }};
        fw_reset(st, 2);
        rc = am_fb_rpi4_init(&fb);
        CHECK(rc == 0 && reqs_are(2, want) && fb.tall == 1u && fb.height == 580u && fb.geom_tall == 2u && fb.fc_nbuf == 5u
              && strcmp(boot(&fb), TALL_W ": the 784 x 572 request was granted virt_h=2560, 4 buffers; 784 x 512 requested again; granted width=784, height=580, pitch=3136; "
                                   "in force: virt_h=3000, 5 buffers\n") == 0,
              "I6b: tall short, then 784 x 512 granted 580 rows (N = 5): tall from the GRANTED height, never from the request");
        REQS(2, want);
    }
    /* ---- I7: tall granted 700 wide ---- */
    {
        fw_step_t st[1] = {{ FW_GRANT, 700u, 572u, 3000u }};
        fw_reset(st, 1);
        rc = am_fb_rpi4_init(&fb);
        CHECK(rc == 0 && fw_nreqs == 1 && fb.tall == 1u && fb.margin_periods == 16u && fb.width == 700u && fb.fc_nbuf == 5u
              && strcmp(boot(&fb), MIDT "the firmware granted width=700 for the 784 x 572 request; granted width=700, height=572, pitch=2800; in force: virt_h=3000, 5 buffers\n") == 0,
              "I7: 784 x 572 granted 700 wide, five buffers: ONE request, tall (the vertical mode never depends on the margin), margin 16, the narrow form");
    }
    /* ---- I8: a zero height readback after a fall-back request takes 512 ---- */
    {
        fw_step_t st[2] = {{ FW_REFUSE, 0u, 0u, 0u }, { FW_GRANT, 784u, 0u, RW }};
        fw_reset(st, 2);
        rc = am_fb_rpi4_init(&fb);
        CHECK(rc == 0 && fw_nreqs == 2 && ph[1] == 512u && fb.height == 512u && fb.tall == 0u && fb.fc_nbuf == 5u,
              "I8: tall refused, 784 x 512 granted with a zero height readback -> height 512 (the request JUST made, never 572), tall = 0");
    }
    /* ---- I9: two inits in one boot ---- */
    {
        fw_step_t st[3] = {{ FW_REFUSE, 0u, 0u, 0u }, { FW_REFUSE, 0u, 0u, 0u }, { FW_GRANT, 672u, 512u, RW }};
        fw_step_t st2[1] = {{ FW_GRANT, 784u, 572u, 3000u }};
        req4_t want[1] = {{ 784u, 572u, TR }};
        fw_reset(st, 3);
        rc = am_fb_rpi4_init(&fb);
        CHECK(rc == 0 && fw_nreqs == 3 && fb.margin_periods == 16u, "I9: the first init ends at the 672 rung (three requests)");
        fw_reset(st2, 1);
        rc = am_fb_rpi4_init(&fb);
        CHECK(rc == 0 && reqs_are(1, want) && fb.tall == 1u && fb.geom_tall == 0u && fb.geom_fallback == 0u && fb.margin_periods == 72u,
              "I9: the second init in the same boot starts at rung 3 (784 x 572 / 3,432) and resets every cause");
        REQS(1, want);
    }
    /* ---- I11: tall granted 784 x 540 with five buffers: SHORTH ---- */
    {
        fw_step_t st[2] = {{ FW_GRANT, 784u, 540u, 3000u }, { FW_GRANT, 784u, 512u, 3000u }};
        req4_t want[2] = {{ 784u, 572u, TR }, { 784u, 512u, RW }};
        fw_reset(st, 2);
        rc = am_fb_rpi4_init(&fb);
        CHECK(rc == 0 && reqs_are(2, want) && fb.tall == 0u && fb.height == 512u && fb.geom_tall == 3u && fb.geom_tall_h == 540u && fb.geom_tall_virt_h == 3000u
              && fb.geom_tall_nbuf == 5u && fb.fc_nbuf == 5u
              && strcmp(boot(&fb), W512 ": the 784 x 572 request was granted height=540, a frame shorter than 572 rows (virt_h=3000, 5 buffers); 784 x 512 requested again; "
                                   "granted width=784, height=512, pitch=3136; in force: virt_h=3000, 5 buffers\n") == 0,
              "I11: 784 x 540 / 3,000 (N 5): geom_tall 3 with 540 / 3,000 / 5, a second request 784 x 512, tall = 0, the flip core ON, the fell-back line 'granted height=540'");
        REQS(2, want);
    }
    {   /* I11b: the same at a zero height readback: not SHORTH */
        fw_step_t st[1] = {{ FW_GRANT, 784u, 0u, 3000u }};
        req4_t want[1] = {{ 784u, 572u, TR }};
        fw_reset(st, 1);
        rc = am_fb_rpi4_init(&fb);
        CHECK(rc == 0 && reqs_are(1, want) && fb.tall == 1u && fb.height == 572u && fb.geom_tall == 0u && fb.fc_nbuf == 5u,
              "I11b: the tall grant with a zero height readback takes 572 (the request just made): tall, NOT SHORTH, one request");
        REQS(1, want);
    }
    /* ---- I-N4-SHORT-H (m-R2-2): 784 x 540 with 2,560 rows is N = 4: UNDERGRANT, and the height is part of the cause ---- */
    {
        fw_step_t st[2] = {{ FW_GRANT, 784u, 540u, 2560u }, { FW_GRANT, 784u, 512u, 2560u }};
        req4_t want[2] = {{ 784u, 572u, TR }, { 784u, 512u, RW }};
        fw_reset(st, 2);
        rc = am_fb_rpi4_init(&fb);
        CHECK(rc == 0 && reqs_are(2, want) && fb.geom_tall == 2u && fb.geom_tall_h == 540u && fb.geom_tall_nbuf == 4u
              && strcmp(boot(&fb), W512 ": the 784 x 572 request was granted virt_h=2560, 4 buffers, height=540; 784 x 512 requested again; "
                                   "granted width=784, height=512, pitch=3136; in force: virt_h=2560, 5 buffers\n") == 0,
              "I-N4-SHORT-H (m-R2-2): 784 x 540 / 2,560 is N = 4 (UNDERGRANT, not SHORTH): geom_tall 2, the line appends height=540 (FH-6.2 rev 3)");
        REQS(2, want);
    }
    /* ---- the tall rung's three events each lead to 784 x 512: the flip core is never left off by the height rung ---- */
    {
        fw_step_t st[2] = {{ FW_GRANT, 784u, 572u, 0u }, { FW_GRANT, 784u, 512u, RW }};
        fw_reset(st, 2);
        rc = am_fb_rpi4_init(&fb);
        CHECK(rc == 0 && fw_nreqs == 2 && fb.geom_tall == 2u && fb.geom_tall_virt_h == 0u && fb.geom_tall_nbuf == 0u && fb.fc_nbuf == 5u,
              "a tall grant whose virt_h readback is 0 (his 3 a: the old-config case) is UNDERGRANT: 784 x 512 requested, the flip core ON");
    }
#endif
    printf("test_init_fh: %s (%d checks)\n", fails ? "FAILURES" : "every case as declared", checks);
    return fails ? 1 : 0;
}
