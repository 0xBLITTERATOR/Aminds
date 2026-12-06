/*
 * test_visible_area.c - R0579 Gate 3 (ADR-0058 Amendment A5, RATIFIED by Francesco 2026-12-04, "a: ratifico (Recommended)"; his D1' "a: zona del
 * manuale, centrata (Recommended)" = W-a; specs/visible_area.txt revision 4, section 3). Model in force: Opus 5.5.
 * The presented rectangle W-a on the host, against the REAL src/hal/rpi4/am_fb_rpi4.c (run_visible_area_tests.sh builds it without and with
 * -DAM_CORES_FLIP -DAM_CORES_FLIP_CUT; R0550's mailbox seam, three substitutions each asserted once, fills the colour table by one init through
 * R0550's fake firmware, as R0550's test did - the table is a static of the driver):
 *   T-GEOM T-WIDE (+ the width-700 and height-520 variants) T-MID T-STD T-TAIL-ORDER T-TAIL-ABSENT T-TAIL-SHORT T-LACE T-FLIP T-LADDER T-BOOT.
 * THE ORACLE (o_arrive) is written from the specification's text (VA-2.1 .. VA-2.4, table 0.2), per column, with the rungs' numbers spelled as the
 * spec's literals - NOT through the driver's helpers - and every case compares the WHOLE region the sink could reach (every buffer, every row up to
 * the canary rows, every byte of the pitch) against it, after framebuffers pre-filled 0xAA so an unwritten byte shows.
 * Fixture (spec 3): colour[u] = ((u * 7 + w * 13 + 1) & 0x0FFF) for u < 908, the stale sentinel 0x0FED in colour[908..911].
 *
 * R0581: A6 replaced this rule (ADR-0058 Amendment A6, RATIFIED by Francesco 2026-12-06, "a: ratifico; Q-1 (b) alleggerisci; Q-2 compila (Recommended)";
 * R0581 specs/full_height.txt section 4). Amended IN PLACE, no new case: the setup's init (init-built) refuses the tall rung a flip build asks first, so
 * the struct is the 512 frame as before; T-BOOT's expected lines (expect_line and the spelled-out ones) carry FH-6.2's grammar: the prefix [R0581], the
 * granted width, HEIGHT and pitch, and - a flip build, no tall cause - the 784 x 572 request in the narrow forms. Every hand-built struct stays a 512 frame.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "am_fb_rpi4.h"
#include "fake_fw.h"

void uart0_puts(const char *s) { (void)s; }

static int fails, checks;
#define CHECK(c, ...) do { checks++; if (c) { printf("  [PASS] "); } else { printf("  [FAIL] "); fails++; } printf(__VA_ARGS__); printf("\n"); } while (0)

#include "va_oracle.h"

/* ---- T-BOOT capture ---- */
static char cap[4096];
static void cap_puts(const char *s) { strncat(cap, s, sizeof cap - strlen(cap) - 1u); }
static void cap_putu(uint32_t v) { char t[16]; snprintf(t, sizeof t, "%u", v); cap_puts(t); }
static const char *boot(const am_fb_rpi4_t *fb) { cap[0] = 0; am_fb_rpi4_geom_print(fb, cap_puts, cap_putu); return cap; }

/* the expected boot line, from the spec's VA-6.2 templates (independent of the driver's gp_* pieces) */
static void cause_txt(char *o, size_t n, uint32_t cause, uint32_t req, uint32_t vh, uint32_t nb)
{
    if (cause == 2u) snprintf(o, n, "the firmware granted virt_h=%u for %u x 512, %u buffers", vh, req, nb);
    else snprintf(o, n, "the %u x 512 request was refused", req);
}
/* R0581: A6 replaced this rule (ADR-0058 Amendment A6, RATIFIED by Francesco 2026-12-06; FH-6.1, FH-6.2, specs/full_height.txt section 4): the prefix is
 * [R0581]; "; granted width=<w>, height=<h>, pitch=<p>" (the struct's) replaces "; granted width=<w>, pitch=<p>" and "; pitch=<p>" in every form; a struct
 * with no tall cause (geom_tall 0, every struct this file builds) names the FIRST 784-wide request in the narrow forms - 784 x 572 in a flip build (the tall
 * rung first, FH-5.2; G3 D-2), 784 x 512 without the flip core. The structs stay hand-built 512 frames; the tall frame's forms are R0581's T-TBOOT.
 * Was: [R0579], the two-number grant, 784 x 512 in every build. */
#ifdef AM_CORES_FLIP
#define VA_FIRST_RQ_H 572u
#else
#define VA_FIRST_RQ_H 512u
#endif
static void expect_line(char *o, size_t n, const am_fb_rpi4_t *f)
{
    char a[256], b[256], t[256];
    uint32_t m = f->margin_periods >= 72u ? 72u : f->margin_periods >= 16u ? 16u : 0u;
    t[0] = 0;
#ifdef AM_CORES_FLIP
    snprintf(t, sizeof t, "%s; in force: virt_h=%u, %u buffers", f->fc_rerequest ? "; the 640 x 512, 3072-row request was also refused, 1024 rows requested" : "",
             f->fc_virt_h, f->fc_nbuf);
#endif
    if (m == 72u) {
        snprintf(o, n, "[R0581] presented area: 784 x 512 (periods 186..969, lines 44..299; the AHRM's unblanked band (node004C), the standard window centred; "
                       "machine data to period 907, then the next row's periods 0..29, periods 938..969 black: horizontal blanking, AHRM node004C); granted width=%u, height=%u, pitch=%u%s\n",
                 f->width, f->height, f->pitch, t);
    } else if (m == 16u) {
        if (f->geom_fallback != 0u) {
            cause_txt(a, sizeof a, f->geom_fallback, 784u, f->geom_wide_virt_h, f->geom_wide_nbuf);
            snprintf(o, n, "[R0581] presented area: 672 x 512 (periods 242..913, lines 44..299; the previous rectangle, ADR-0058 A3): %s; 672 x 512 requested again; granted width=%u, height=%u, pitch=%u%s\n",
                     a, f->width, f->height, f->pitch, t);
        } else {
            snprintf(o, n, "[R0581] presented area: 672 x 512 (periods 242..913, lines 44..299; the previous rectangle, ADR-0058 A3): the firmware granted width=%u for the 784 x %u request; granted width=%u, height=%u, pitch=%u%s\n",
                     f->width, VA_FIRST_RQ_H, f->width, f->height, f->pitch, t);
        }
    } else {
        if (f->geom_fallback == 0u) {
            snprintf(o, n, "[R0581] presented area: 640 x 512 (periods 258..897, the standard window only): the firmware granted width=%u for the 784 x %u request; granted width=%u, height=%u, pitch=%u%s\n",
                     f->width, VA_FIRST_RQ_H, f->width, f->height, f->pitch, t);
        } else {
            cause_txt(a, sizeof a, f->geom_fallback, 784u, f->geom_wide_virt_h, f->geom_wide_nbuf);
            if (f->geom_second != 0u) {
                cause_txt(b, sizeof b, f->geom_second, 672u, f->geom_mid_virt_h, f->geom_mid_nbuf);
                snprintf(o, n, "[R0581] presented area: 640 x 512 (periods 258..897, the standard window only): %s; %s; 640 x 512 requested again; granted width=%u, height=%u, pitch=%u%s\n",
                         a, b, f->width, f->height, f->pitch, t);
            } else {
                snprintf(o, n, "[R0581] presented area: 640 x 512 (periods 258..897, the standard window only): %s; the firmware granted width=%u for the 672 x 512 request; granted width=%u, height=%u, pitch=%u%s\n",
                         a, f->width, f->width, f->height, f->pitch, t);
            }
        }
    }
}

static const geo_t G_WIDE = { 72u, 784u, 512u, 3136u };
static const geo_t G_MID  = { 16u, 672u, 512u, 2752u };      /* 672 * 4 + 64 canary bytes a row */
static const geo_t G_STD  = {  0u, 640u, 512u, 2624u };      /* 640 * 4 + 64 */

static void full_field(am_fb_rpi4_t *fb, const geo_t *g, size_t boff)
{
    uint32_t w;
    for (w = 0u; w < 312u; w++) arrive(fb, g, boff, w, 908u);
}

int main(void)
{
    am_fb_rpi4_t fb;
    int rc;
    uint32_t w;

    printf("=== R0579 test_visible_area: the presented rectangle W-a on the host (ADR-0058 A5) ===\n");
    if (fw_map() != 0) return 1;
    {   /* one init through the fake firmware, to fill the driver's colour table */
        /* R0581: A6 replaced this rule (FH-5.2): a flip build asks the tall rung first; the fake refuses it, the 784 x 512 request comes second (init-built;
         * the structs below stay hand-built 512 frames). Was: the one GRANT step alone. */
#ifdef AM_CORES_FLIP
        fw_step_t st[2] = {{ FW_REFUSE, 0u, 0u, 0u }, { FW_GRANT, 784u, 512u, AM_FB_RPI4_WIDE_ROWS }};
        fw_reset(st, 2);
#else
        fw_step_t st[1] = {{ FW_GRANT, 784u, 512u, 1024u }};
        fw_reset(st, 1);
#endif
        rc = am_fb_rpi4_init(&fb);
        CHECK(rc == 0, "setup: am_fb_rpi4_init through the fake firmware returns 0 (the colour table is filled)");
    }

    /* ================= T-GEOM (VA-1.1 .. VA-1.4) ================= */
    printf("--- T-GEOM\n");
    CHECK(AM_FB_RPI4_HB_SCREEN_CCK == 0x48u && AM_FB_RPI4_HB_END_CCK == 0x36u && AM_FB_RPI4_HB_START_CCK == 0x0Fu, "node004C's three numbers: $48, $36, $0F");
    CHECK(AM_FB_RPI4_BLANK_END_PERIOD == 186u && AM_FB_RPI4_BLANK_START_PERIOD == 938u && AM_FB_RPI4_LINE_PERIODS == 908u, "BLANK_END 186, BLANK_START 938, LINE_PERIODS 908");
    CHECK(AM_FB_RPI4_PRES_FIRST_PERIOD == 186u && AM_FB_RPI4_PRES_PERIODS == 784u && AM_FB_RPI4_PRES_MARGIN_PERIODS == 72u, "W-a: first 186, 784 columns, left margin 72");
    CHECK(AM_FB_RPI4_PRES_FIRST_PERIOD + AM_FB_RPI4_PRES_PERIODS / 2u == 578u && AM_FB_RPI4_MID_FIRST_PERIOD + AM_FB_RPI4_MID_PERIODS / 2u == 578u, "both rectangles centred on 578");
    CHECK(AM_FB_RPI4_MID_BORDER_LORES == 8u && AM_FB_RPI4_MID_MARGIN_PERIODS == 16u && AM_FB_RPI4_MID_FIRST_PERIOD == 242u && AM_FB_RPI4_MID_PERIODS == 672u, "MID: 8 lores, 16, 242, 672");
    CHECK(AM_FB_RPI4_REQ_WIDTH == 784u && AM_FB_RPI4_REQ_WIDTH_MID == 672u && AM_FB_RPI4_REQ_WIDTH_STD == 640u && AM_FB_RPI4_REQ_HEIGHT == 512u, "requests 784 / 672 / 640 x 512");
    CHECK(784u * 512u * 4u == 1605632u && (784u * 512u * 4u) / 64u == 25088u && (784u * 512u * 4u) % 64u == 0u, "a WIDE buffer: 1,605,632 B, 25,088 cache lines");
    {
        static const rung_t *rr[3] = { &R_WIDE, &R_MID, &R_STD };
        unsigned i;
        for (i = 0; i < 3u; i++) {
            const rung_t *r = rr[i];
            am_fb_rpi4_t f; memset(&f, 0, sizeof f); f.margin_periods = r->margin;
            CHECK(am_fb_rpi4_margin(&f) == r->margin && am_fb_rpi4_pres_first(&f) == r->first && am_fb_rpi4_pres_cols(&f) == r->cols
                  && am_fb_rpi4_write_end(&f) == r->write_end && am_fb_rpi4_head_cols(&f) == r->head && am_fb_rpi4_tail_cols(&f) == r->tail
                  && am_fb_rpi4_pad_cols(&f) == r->pad,
                  "margin %u: first %u, cols %u, write_end %u, head %u, tail %u, pad %u (table 0.2)", r->margin, r->first, r->cols, r->write_end, r->head, r->tail, r->pad);
            CHECK(am_fb_rpi4_copy_first(&f) == (r->tail ? 0u : r->first) && am_fb_rpi4_copy_periods(&f) == (r->tail ? 908u : r->cols)
                  && am_fb_rpi4_copy_lines(&f) == (r->tail ? 257u : 256u),
                  "margin %u: copy range (%u, %u, %u lines)", r->margin, r->tail ? 0u : r->first, r->tail ? 908u : r->cols, r->tail ? 257u : 256u);
        }
    }
    {
        static const uint32_t wv[10] = { 0u, 639u, 640u, 671u, 672u, 700u, 783u, 784u, 796u, 4096u };
        static const uint32_t mv[10] = { 0u, 0u, 0u, 0u, 16u, 16u, 16u, 72u, 72u, 72u };
        unsigned i, ok = 1;
        for (i = 0; i < 10u; i++) if (am_fb_rpi4_margin_for_width(wv[i]) != mv[i]) { ok = 0; printf("         margin_for_width(%u) = %u, want %u\n", wv[i], am_fb_rpi4_margin_for_width(wv[i]), mv[i]); }
        CHECK(ok, "margin_for_width over {0, 639, 640, 671, 672, 700, 783, 784, 796, 4096} = {0, 0, 0, 0, 16, 16, 16, 72, 72, 72}");
    }
    {
        static const uint32_t in[9] = { 0u, 15u, 16u, 17u, 71u, 72u, 73u, 99u, 0xFFFFFFFFu };
        static const uint32_t out[9] = { 0u, 0u, 16u, 16u, 16u, 72u, 72u, 72u, 72u };
        unsigned i, ok = 1;
        for (i = 0; i < 9u; i++) { am_fb_rpi4_t f; memset(&f, 0, sizeof f); f.margin_periods = in[i]; if (am_fb_rpi4_margin(&f) != out[i]) ok = 0; }
        CHECK(ok, "margin snapping DOWN (VA-1.3): 99 -> 72, 71 -> 16, 15 -> 0, 17 -> 16, 73 -> 72, 0xFFFFFFFF -> 72");
    }
    CHECK(am_fb_rpi4_req_width(2u) == 784u && am_fb_rpi4_req_width(1u) == 672u && am_fb_rpi4_req_width(0u) == 640u, "req_width(2, 1, 0) = 784, 672, 640");

    /* ================= T-WIDE (VA-2.1 .. VA-2.4, VA-2.3b) ================= */
    printf("--- T-WIDE\n");
    mkfb(&fb, &G_WIDE, 0, 0, 520u);
    arrive(&fb, &G_WIDE, 0, 44u, 908u);
    CHECK(cmp_all("row 44 alone") && cols_aa(3136u, 0, 0, 722u, 784u) && cols_aa(3136u, 0, 1, 722u, 784u),
          "row 44 alone: line 44's head (columns 0..721 = periods 186..907) in rows 0 and 1; its tail and pad columns 722..783 still 0xAA");
    for (w = 45u; w <= 300u; w++) arrive(&fb, &G_WIDE, 0, w, 908u);
    CHECK(cmp_all("rows 44..300"), "rows 44..300 in order: the whole buffer (520 rows x pitch 3136) equals the oracle");
    {
        uint32_t v, x, ok = 1;
        for (v = 44u; v <= 299u && ok; v++) {
            uint32_t r = 2u * (v - 44u);
            for (x = 0; x < 722u; x++) if (px(3136u, 0, r, x) != lut(col_of(v, 186u + x)) || px(3136u, 0, r + 1u, x) != lut(col_of(v, 186u + x))) ok = 0;
            for (x = 0; x < 30u; x++) if (px(3136u, 0, r, 722u + x) != lut(col_of(v + 1u, x)) || px(3136u, 0, r + 1u, 722u + x) != lut(col_of(v + 1u, x))) ok = 0;
            if (!cols_aa(3136u, 0, r, 752u, 784u) || !cols_aa(3136u, 0, r + 1u, 752u, 784u)) ok = 0;
        }
        CHECK(ok, "every line v in 44..299: columns 0..721 = row v's periods 186..907; 722..751 = row v+1's periods 0..29; the pad 752..783 never written (0xAA)");
    }
    CHECK(rows_aa(3136u, 0, 512u, 520u), "no row index beyond 511 written (rows 512..519 of the region are 0xAA)");
    for (w = 301u; w < 312u; w++) arrive(&fb, &G_WIDE, 0, w, 908u);
    for (w = 0u; w < 44u; w++) arrive(&fb, &G_WIDE, 0, w, 908u);
    CHECK(cmp_all("rows 0..43, 301..311"), "rows 0..43 and 301..311 write nothing");
    /* variant: width 700 with the WIDE margin hand-built (MV13's killer): canary column 700.. */
    {
        const geo_t g = { 72u, 700u, 512u, 2864u };
        mkfb(&fb, &g, 0, 0, 514u);
        for (w = 44u; w <= 300u; w++) arrive(&fb, &g, 0, w, 908u);
        CHECK(cmp_all("width 700") && cols_aa(2864u, 0, 0, 700u, 716u) && cols_aa(2864u, 0, 511u, 700u, 716u),
              "width 700 at the WIDE margin: the head capped at 700 columns, no tail (head 722 >= 700), canary columns 700..715 untouched");
    }
    {
        const geo_t g = { 72u, 740u, 512u, 3024u };
        mkfb(&fb, &g, 0, 0, 514u);
        for (w = 44u; w <= 300u; w++) arrive(&fb, &g, 0, w, 908u);
        CHECK(cmp_all("width 740") && cols_aa(3024u, 0, 0, 740u, 756u), "width 740 at the WIDE margin: the tail capped at 18 columns (722..739), canary 740..755 untouched");
    }
    /* variant: HEIGHT 520, rows 512..519 inside the grant as canaries (m-8: MV32's killer) */
    {
        const geo_t g = { 72u, 784u, 520u, 3136u };
        mkfb(&fb, &g, 0, 0, 528u);
        for (w = 0u; w < 312u; w++) arrive(&fb, &g, 0, w, 908u);
        CHECK(cmp_all("height 520") && rows_aa(3136u, 0, 512u, 528u), "height 520: rows 512..519 (inside the grant) and 520..527 untouched: the vertical rectangle is lines 44..299 only");
    }

    /* ================= T-MID ================= */
    printf("--- T-MID\n");
    mkfb(&fb, &G_MID, 0, 0, 514u);
    full_field(&fb, &G_MID, 0);
    CHECK(cmp_all("MID"), "margin 16, 672 wide: head 666, tail 6, pad 0: the whole buffer equals the oracle");
    {
        uint32_t x, ok = 1;
        for (x = 0; x < 6u; x++) if (px(2752u, 0, 0, 666u + x) != lut(col_of(45u, x)) || px(2752u, 0, 1, 666u + x) != lut(col_of(45u, x))) ok = 0;
        CHECK(ok && cols_aa(2752u, 0, 0, 672u, 688u), "line 44's columns 666..671 are row 45's periods 0..5 (A3's six black columns are the next row's), canary 672.. untouched");
    }

    /* ================= T-STD ================= */
    printf("--- T-STD\n");
    g_poison_std = 1;
    mkfb(&fb, &G_STD, 0, 0, 514u);
    for (w = 0u; w < 300u; w++) arrive(&fb, &G_STD, 0, w, 908u);
    CHECK(cmp_all("STD"), "margin 0, 640 wide: exactly today's output (periods 258..897 at columns 0..639); poison in colour[0..257] and [898..] never read");
    memcpy(g_exp, mem(), g_span);
    arrive(&fb, &G_STD, 0, 300u, 908u);
    CHECK(cmp_all("STD w=300") && memcmp(mem(), g_exp, g_span) == 0, "margin 0: the arrival w = 300 writes NOTHING");
    g_poison_std = 0;

    /* ================= T-TAIL-ORDER (VA-2.2, 2.3, 3.1) ================= */
    printf("--- T-TAIL-ORDER\n");
    mkfb(&fb, &G_WIDE, 0, 0, 514u);
    for (w = 44u; w <= 100u; w++) arrive(&fb, &G_WIDE, 0, w, 908u);
    CHECK(cols_aa(3136u, 0, 112u, 722u, 752u) && cols_aa(3136u, 0, 113u, 722u, 752u), "after row 100, before row 101: line 100's tail columns 722..751 hold their previous content (0xAA) in both rows");
    arrive(&fb, &G_WIDE, 0, 101u, 908u);
    {
        uint32_t x, ok = 1;
        for (x = 0; x < 30u; x++) if (px(3136u, 0, 112u, 722u + x) != lut(col_of(101u, x)) || px(3136u, 0, 113u, 722u + x) != lut(col_of(101u, x))) ok = 0;
        CHECK(ok && cmp_all("after 101"), "after row 101: line 100's tail = row 101's periods 0..29, in both rows");
    }
    {
        static uint8_t snap[2u * 3136u];
        memcpy(snap, mem() + 112u * 3136u, sizeof snap);
        arrive(&fb, &G_WIDE, 0, 102u, 908u);
        CHECK(memcmp(snap, mem() + 112u * 3136u, sizeof snap) == 0 && cmp_all("after 102"), "row 102 changes nothing of line 100");
    }

    /* ================= T-TAIL-ABSENT (VA-2.5) ================= */
    printf("--- T-TAIL-ABSENT\n");
    mkfb(&fb, &G_WIDE, 0, 0, 514u);
    for (w = 44u; w <= 300u; w++) if (w != 150u) arrive(&fb, &G_WIDE, 0, w, 908u);
    CHECK(cmp_all("150 absent"), "row 150 never delivered: the whole buffer equals the oracle");
    CHECK(cols_aa(3136u, 0, 210u, 722u, 784u) && cols_aa(3136u, 0, 211u, 722u, 784u), "line 149's tail stays 0xAA (the previous content; no eager black, no stale state)");
    CHECK(cols_aa(3136u, 0, 212u, 0u, 722u) && cols_aa(3136u, 0, 213u, 0u, 722u), "line 150's head stays 0xAA (the pre-existing staleness of an absent row)");
    {
        uint32_t x, ok = 1;
        for (x = 0; x < 30u; x++) if (px(3136u, 0, 212u, 722u + x) != lut(col_of(151u, x))) ok = 0;
        CHECK(ok, "line 150's tail is written by row 151 (the rule is keyed on the arriving row's own vpos)");
    }

    /* ================= T-TAIL-SHORT (VA-2.1, 2.6) ================= */
    printf("--- T-TAIL-SHORT\n");
    {
        unsigned lace;
        for (lace = 0; lace < 2u; lace++) {
            static const uint32_t sv[6] = { 908u, 700u, 10u, 912u, 150u, 908u };
            unsigned k, every = 1;
            mkfb(&fb, &G_WIDE, lace, 0, 514u);
            for (k = 0; k < 6u; k++) { arrive(&fb, &G_WIDE, 0, 99u + k, sv[k]); if (!cmp_all("short, after each arrival")) every = 0; }
            CHECK(every, "lace %u: units 908, 700, 10, 912, 150, 908 (rows 99..104): the whole buffer equals the oracle after EVERY arrival (a U = 912 row's columns 722.. "
                         "are 0xAA until the next row's tail: periods 908..911 never read, MV11)", lace);
            {
                uint32_t r100 = 2u * 56u, r101 = 2u * 57u, r102 = 2u * 58u, r103 = 2u * 59u, x, ok = 1;
                for (x = 514u; x < 722u; x++) if (px(3136u, 0, r100, x) != 0u) ok = 0;
                CHECK(ok, "lace %u: U(100) = 700: line 100's columns 514..721 black (C-PC1)", lace);
                ok = 1;
                for (x = 0; x < 30u; x++) if (px(3136u, 0, r100, 722u + x) != (x < 10u ? lut(col_of(101u, x)) : 0u)) ok = 0;
                CHECK(ok, "lace %u: U(101) = 10: line 100's tail columns 0..9 coloured, 10..29 black", lace);
                ok = 1;
                for (x = 0; x < 784u; x++) if (px(3136u, 0, r102, x) == lut(0x0FEDu)) ok = 0;
                CHECK(ok && px(3136u, 0, r102, 721u) == lut(col_of(102u, 907u)), "lace %u: U(102) = 912: periods 908..911 never read; the head stops at 907", lace);
                ok = 1;
                for (x = 0; x < 722u; x++) if (px(3136u, 0, r103, x) != 0u) ok = 0;
                CHECK(ok, "lace %u: U(103) = 150 < first: line 103's whole head black", lace);
                (void)r101;
            }
        }
    }

    /* ================= T-LACE (VA-2.3, A2.D1) ================= */
    printf("--- T-LACE\n");
    {
        unsigned par;
        for (par = 0; par < 2u; par++) {
            uint32_t v, ok = 1;
            mkfb(&fb, &G_WIDE, 1u, par, 514u);
            full_field(&fb, &G_WIDE, 0);
            CHECK(cmp_all("lace"), "LACE set, parity %u: head and tail to the ONE row 2*(v-44)+%u; the whole buffer equals the oracle", par, par);
            for (v = 44u; v <= 299u; v++) if (!rows_aa(3136u, 0, 2u * (v - 44u) + (1u - par), 2u * (v - 44u) + (1u - par) + 1u)) ok = 0;
            CHECK(ok, "LACE set, parity %u: every row of the other parity untouched (0xAA)", par);
        }
        {
            const geo_t g = { 72u, 784u, 511u, 3136u };
            mkfb(&fb, &g, 1u, 1u, 514u);
            arrive(&fb, &g, 0, 298u, 908u);
            arrive(&fb, &g, 0, 299u, 908u);
            arrive(&fb, &g, 0, 300u, 908u);
            CHECK(cmp_all("h511") && rows_aa(3136u, 0, 511u, 514u), "height 511, parity 1: line 299's row 511 is refused for its head AND for its tail (the target-row guard); line 298's tail (row 509) written");
        }
        {
            const geo_t g = { 72u, 784u, 511u, 3136u };
            mkfb(&fb, &g, 0u, 0u, 514u);
            arrive(&fb, &g, 0, 299u, 908u);
            arrive(&fb, &g, 0, 300u, 908u);
            CHECK(cmp_all("h511 doubled") && rows_aa(3136u, 0, 510u, 514u), "height 511, LACE clear: line 299 (rows 510, 511) refused for head and tail");
        }
    }

#ifdef AM_CORES_FLIP
    /* ================= T-LADDER (VA-5.1) ================= */
    printf("--- T-LADDER\n");
    {
        unsigned g; uint32_t r;
        const uint32_t RW = AM_FB_RPI4_WIDE_ROWS, NH = AM_FB_RPI4_FC_NREQ * AM_FB_RPI4_REQ_HEIGHT, H2 = 2u * AM_FB_RPI4_REQ_HEIGHT;
        CHECK(RW == 3072u && NH == 3072u && H2 == 1024u, "WIDE_ROWS 3,072 = NREQ * H; 2 * H = 1,024");
        CHECK(am_fb_rpi4_request_next(2u, RW, AM_FB_EV_REFUSED, &g, &r) == 1 && g == 1u && r == RW, "(2, WIDE_ROWS) + REFUSED -> (1, WIDE_ROWS)");
        CHECK(am_fb_rpi4_request_next(2u, RW, AM_FB_EV_UNDERGRANT, &g, &r) == 1 && g == 1u && r == RW, "(2, WIDE_ROWS) + UNDERGRANT -> (1, WIDE_ROWS)");
        CHECK(am_fb_rpi4_request_next(1u, RW, AM_FB_EV_REFUSED, &g, &r) == 1 && g == 0u && r == NH, "(1, WIDE_ROWS) + REFUSED -> (0, NREQ*H)");
        CHECK(am_fb_rpi4_request_next(1u, RW, AM_FB_EV_UNDERGRANT, &g, &r) == 1 && g == 0u && r == NH, "(1, WIDE_ROWS) + UNDERGRANT -> (0, NREQ*H)");
        CHECK(am_fb_rpi4_request_next(0u, NH, AM_FB_EV_REFUSED, &g, &r) == 1 && g == 0u && r == H2, "(0, NREQ*H) + REFUSED -> (0, 2*H) [ADR-0084 D3.8 row 1]");
        CHECK(am_fb_rpi4_request_next(0u, NH, AM_FB_EV_UNDERGRANT, &g, &r) == 0, "(0, NREQ*H) + UNDERGRANT -> none [row 2]");
        CHECK(am_fb_rpi4_request_next(0u, H2, AM_FB_EV_REFUSED, &g, &r) == 0 && am_fb_rpi4_request_next(0u, H2, AM_FB_EV_UNDERGRANT, &g, &r) == 0, "(0, 2*H) + anything -> none");
        CHECK(am_fb_rpi4_request_next(2u, H2, AM_FB_EV_REFUSED, &g, &r) == 0 && am_fb_rpi4_request_next(1u, H2, AM_FB_EV_UNDERGRANT, &g, &r) == 0
              && am_fb_rpi4_request_next(3u, RW, AM_FB_EV_REFUSED, &g, &r) == 0 && am_fb_rpi4_request_next(2u, RW, 0, &g, &r) == 0 && am_fb_rpi4_request_next(2u, RW, 3, &g, &r) == 0,
              "any other cell -> none (rung 2 or 1 with 1,024 rows; rung 3; an unknown event)");
        {
            uint32_t seq, maxreq = 0u; int ok = 1;
            for (seq = 0; seq < 256u; seq++) {
                unsigned cg = 2u; uint32_t cr = RW, nreq = 1u, k;
                for (k = 0; k < 8u; k++) {
                    int ev = ((seq >> k) & 1u) ? AM_FB_EV_REFUSED : AM_FB_EV_UNDERGRANT;
                    unsigned ng; uint32_t nr;
                    if (!am_fb_rpi4_request_next(cg, cr, ev, &ng, &nr)) break;
                    cg = ng; cr = nr; nreq++;
                    if (nreq > 8u) { ok = 0; break; }
                }
                if (nreq > maxreq) maxreq = nreq;
            }
            CHECK(ok && maxreq == 4u, "termination: from (2, %u rows) every event sequence gives at most FOUR requests (max seen %u)", RW, maxreq);
        }
    }

    /* ================= T-FLIP (VA-3.2, 3.2b, 3.3, 3.4, 2.7) ================= */
    printf("--- T-FLIP\n");
    {
        static fc_pub_t P; static fc_back_t B;
        static const uint32_t pitches[2] = { 3136u, 3200u };
        unsigned pi;
        for (pi = 0; pi < 2u; pi++) {
            const geo_t g = { 72u, 784u, 512u, pitches[pi] };
            const size_t bsz = (size_t)512u * pitches[pi];
            uint32_t b;
            am_display_sink_t s;
            mkfb(&fb, &g, 0, 0, 5u * 512u);
            fb.fc_nbuf = 5u; fb.fc_virt_h = 2560u; fb.flip_resp = 0x80000000u; fb.virt_height = 2560u;
            for (b = 0; b < 5u; b++) { fb.flip_yoff = b * 512u; if (am_fb_rpi4_fc_shown(&fb) != b) break; }
            CHECK(b == 5u, "pitch %u: fc_shown accepts y = k * 512 for k < 5 (offsets k * 512 rows)", pitches[pi]);
            fb.flip_yoff = 5u * 512u;
            CHECK(am_fb_rpi4_fc_shown(&fb) == 0u, "pitch %u: am_fb_rpi4_fc_shown(5 * 512) = 0", pitches[pi]);
            am_fb_rpi4_fc_start(&fb, 0u);
            CHECK(fb.fc_on == 1 && fb.fc.d == 1u && fb.fc.nbuf == 5u, "pitch %u: start with shown 0 -> D = 1, nbuf 5", pitches[pi]);
            s = am_fb_rpi4_sink(&fb);
            for (w = 0u; w < 312u; w++) { arrive(&fb, &g, bsz * 1u, w, 908u); }
            CHECK(cmp_all("field 1 into D"), "pitch %u: field 1 (rows 0..311) lands in D = buffer 1 only, head and tails; buffers 0, 2, 3, 4 untouched", pitches[pi]);
            CHECK(fb.fc_rows_after_marker[1] == 257u, "pitch %u: fc_rows_after_marker[D] = 257 (vpos 44..299 and 300: one per arrival that writes; VA-2.7)", pitches[pi]);
            s.on_frame(s.ctx);   /* the marker */
            CHECK(fb.fc_rows_after_marker[1] == 0u, "pitch %u: the marker zeroes D's count", pitches[pi]);
            memset(&P, 0, sizeof P);
            atomic_store(&B.back, fc_pack(0u, 1u << 0));
            CHECK(fc0_cut(&fb.fc, &P, &B) == 1 && fb.fc.closing[0] == 1u && fb.fc.d == 2u, "pitch %u: the cut after the marker closes buffer 1 (with every tail of field 1 in it); D = 2", pitches[pi]);
            for (w = 0u; w < 46u; w++) arrive(&fb, &g, bsz * 2u, w, 908u);
            CHECK(cmp_all("field 2 first rows"), "pitch %u: field 2's rows 0..45 write nothing into the closed buffer 1, only into D = 2 (line 44's tail from row 45 in D = 2)", pitches[pi]);
            CHECK(fb.fc_rows_after_marker[2] == 2u, "pitch %u: field 2 counted 2 arrivals (44, 45) in D = 2", pitches[pi]);
        }
        /* forced cuts after rows 44, 100, 299, 300 (VA-3.3): the next arrival writes into the NEW D only, the old D keeps what it had */
        {
            static const uint32_t cuts[4] = { 44u, 100u, 299u, 300u };
            unsigned ci;
            const geo_t g = { 72u, 784u, 512u, 3136u };
            const size_t bsz = (size_t)512u * 3136u;
            for (ci = 0; ci < 4u; ci++) {
                mkfb(&fb, &g, 0, 0, 5u * 512u);
                fb.fc_nbuf = 5u; fb.fc_virt_h = 2560u; fb.virt_height = 2560u;
                am_fb_rpi4_fc_start(&fb, 0u);
                for (w = 0u; w <= cuts[ci]; w++) arrive(&fb, &g, bsz * 1u, w, 908u);
                memset(&P, 0, sizeof P);
                atomic_store(&B.back, fc_pack(0u, 1u << 0));
                (void)fc0_cut(&fb.fc, &P, &B);
                for (; w < 312u; w++) arrive(&fb, &g, bsz * 2u, w, 908u);
                CHECK(fb.fc.d == 2u && cmp_all("forced cut"), "a cut forced after row %u: rows after it write only into the new D (2) - a tail whose head is in the old D lands in the new D (recorded, VA-3.3); no store outside the arriving row's buffer or the grant", cuts[ci]);
            }
        }
        /* NOT STARTED (VA-3.2b, m-3): back_parity toggled between rows w-1 and w; and with LACE set and a set_field parity change at the seam */
        {
            const geo_t g = { 72u, 784u, 512u, 3136u };
            const size_t bsz = (size_t)512u * 3136u;
            unsigned variant;
            for (variant = 0; variant < 2u; variant++) {
                const uint32_t seam = 120u;
                mkfb(&fb, &g, variant, 0u, 2u * 512u);
                fb.fc_nbuf = 0u; fb.fc_on = 0; fb.back_parity = 0u;
                for (w = 0u; w < seam; w++) arrive(&fb, &g, 0, w, 908u);
                fb.back_parity = 1u;
                if (variant) am_fb_rpi4_set_field(&fb, 1u, 0u);   /* LOF 0: parity 1 */
                for (w = seam; w < 312u; w++) arrive(&fb, &g, bsz, w, 908u);
                CHECK(cmp_all("not started seam"), "not started, %s: line %u's head in buffer 0, its tail in buffer 1 (with the new parity's rule); every other store as the oracle",
                      variant ? "LACE set and set_field parity 0 -> 1 at the seam" : "LACE clear", seam - 1u);
                {
                    uint32_t r = 2u * (seam - 1u - 44u);
                    CHECK(cols_aa(3136u, 0, r, 722u, 784u), "not started: the shown buffer 0 keeps line %u's previous tail (stale, one line per T2 seam: VA-3.2b, stated not handled)", seam - 1u);
                }
            }
        }
    }
#endif

    /* ================= T-BOOT (VA-6.2, VA-6.3) ================= */
    printf("--- T-BOOT\n");
    {
        static const uint32_t wide_w[2] = { 784u, 796u }, mid_w[3] = { 672u, 700u, 783u }, std_w[3] = { 640u, 660u, 600u };
        unsigned n = 0u, bad = 0u, rung, wi, f1, f2, tl;
        char want[2048];
        for (rung = 0; rung < 3u; rung++) {
            unsigned nw = rung == 2u ? 2u : 3u;
            for (wi = 0; wi < nw; wi++) for (f1 = 0; f1 < 3u; f1++) for (f2 = 0; f2 < 3u; f2++) for (tl = 0; tl < 4u; tl++) {
                am_fb_rpi4_t f; memset(&f, 0, sizeof f);
                f.margin_periods = rung == 2u ? 72u : rung == 1u ? 16u : 0u;
                f.width = rung == 2u ? wide_w[wi] : rung == 1u ? mid_w[wi] : std_w[wi];
                f.pitch = 4u * f.width + 64u * (wi + 1u);           /* a pitch no constant names: printed from the struct (MV35) */
                f.geom_fallback = f1; f.geom_wide_virt_h = 2438u + f1; f.geom_wide_nbuf = 4u; f.geom_wide_w = 784u;
                f.geom_second = f2; f.geom_mid_virt_h = 2049u + f2; f.geom_mid_nbuf = 3u + (f2 & 1u);
#ifdef AM_CORES_FLIP
                f.fc_rerequest = tl & 1u; f.fc_virt_h = (tl & 2u) ? 1024u : 2560u; f.fc_nbuf = (tl & 2u) ? 0u : 5u;
#else
                if (tl != 0u) continue;
#endif
                expect_line(want, sizeof want, &f);
                n++;
                if (strcmp(boot(&f), want) != 0) { if (bad < 3u) printf("         got : %s         want: %s", cap, want); bad++; }
            }
        }
        CHECK(bad == 0u && n > 0u, "every form of VA-6.2 over the product rung x first cause x second cause x tail parts x granted width (equal / wider / narrower): %u lines byte for byte (%u differ)", n, bad);
    }
    {
        am_fb_rpi4_t f; memset(&f, 0, sizeof f);
        /* R0581: A6 replaced this rule (FH-6.1, FH-6.2): the prefix [R0581] and the granted height (512 here, a hand-built 512 frame); M3's struct prints its
         * own height too; the [R0579] prefix is retired with the [R0550] one. Was: [R0579], "granted width=784, pitch=3136", "granted width=777, pitch=3333". */
        f.margin_periods = 72u; f.width = 784u; f.height = 512u; f.pitch = 3136u;
#ifdef AM_CORES_FLIP
        f.fc_virt_h = 3072u; f.fc_nbuf = 5u;
        CHECK(strcmp(boot(&f), "[R0581] presented area: 784 x 512 (periods 186..969, lines 44..299; the AHRM's unblanked band (node004C), the standard window centred; machine data to period 907, "
                               "then the next row's periods 0..29, periods 938..969 black: horizontal blanking, AHRM node004C); granted width=784, height=512, pitch=3136; in force: virt_h=3072, 5 buffers\n") == 0,
              "the WIDE line the sitting expects, spelled out once in full (R0581: A6 replaced this rule)");
#else
        CHECK(strcmp(boot(&f), "[R0581] presented area: 784 x 512 (periods 186..969, lines 44..299; the AHRM's unblanked band (node004C), the standard window centred; machine data to period 907, "
                               "then the next row's periods 0..29, periods 938..969 black: horizontal blanking, AHRM node004C); granted width=784, height=512, pitch=3136\n") == 0,
              "the WIDE line of a non-flip image, spelled out once in full (R0581: A6 replaced this rule)");
#endif
        f.width = 777u; f.height = 515u; f.pitch = 3333u; f.margin_periods = 72u;
        CHECK(strstr(boot(&f), "granted width=777, height=515, pitch=3333") != NULL, "a struct whose width, height and pitch differ from the constants prints the struct's (M3; R0581: A6 replaced this rule)");
        CHECK(strncmp(boot(&f), "[R0581] presented area: ", 24) == 0 && strstr(boot(&f), "[R0550]") == NULL && strstr(boot(&f), "[R0579]") == NULL,
              "the prefix is [R0581]; the [R0550] and [R0579] lines are retired (R0581: A6 replaced this rule)");
    }

    printf("test_visible_area: %s (%d checks)\n", fails ? "FAILURES" : "every case as declared", checks);
    return fails ? 1 : 0;
}
