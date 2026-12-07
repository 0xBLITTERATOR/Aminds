/*
 * test_full_height.c - R0581 Gate 3 (ADR-0058 Amendment A6, RATIFIED by Francesco 2026-12-06, "a: ratifico; Q-1 (b) alleggerisci; Q-2 compila
 * (Recommended)"; his 0 a "a: 284, tutto quello che manda (Recommended)", 1 a "a: centrate, come in larghezza (Recommended)"; specs/full_height.txt
 * revision 3, section 3). Model in force: Opus 5.5.
 * The tall frame on the host, against the REAL src/hal/rpi4/am_fb_rpi4.c (run_full_height_tests.sh builds it without and with -DAM_CORES_FLIP
 * -DAM_CORES_FLIP_CUT; R0550's mailbox seam; one init through R0550's fake firmware fills the driver's colour table):
 *   T-TGEOM T-TALL T-TALL-EDGE T-TALL-ORDER T-TLACE T-SHORT T-S512 T-TFLIP T-TLADDER T-TBOOT.
 * THE ORACLE (fh_oracle.h, o_arrive) is written from the specification's text with its numbers spelled as literals - NOT through the driver's helpers -
 * and every case compares the WHOLE region the sink could reach (every buffer in use, canary rows below the grant, every byte of the pitch) against it,
 * after framebuffers pre-filled 0xAA so an unwritten byte shows.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "am_fb_rpi4.h"
#include "fake_fw.h"

void uart0_puts(const char *s) { (void)s; }

static int fails, checks;
#define CHECK(c, ...) do { checks++; if (c) { printf("  [PASS] "); } else { printf("  [FAIL] "); fails++; } printf(__VA_ARGS__); printf("\n"); } while (0)

#include "fh_oracle.h"

/* ---- T-TBOOT capture ---- */
static char cap[4096];
static void cap_puts(const char *s) { strncat(cap, s, sizeof cap - strlen(cap) - 1u); }
static void cap_putu(uint32_t v) { char t[16]; snprintf(t, sizeof t, "%u", v); cap_puts(t); }
static const char *boot(const am_fb_rpi4_t *fb) { cap[0] = 0; am_fb_rpi4_geom_print(fb, cap_puts, cap_putu); return cap; }

/* THE EXPECTED BOOT LINE, from the spec's FH-6.2 templates and R0579's VA-6.2 (independent of the driver's gp_* pieces) */
#define W_RECT512 "784 x 512 (periods 186..969, lines 44..299; the AHRM's unblanked band (node004C), the standard window centred; machine data to period 907, " \
                  "then the next row's periods 0..29, periods 938..969 black: horizontal blanking, AHRM node004C)"
#define W_RECTTALL "784 x 572 (periods 186..969, lines 29..312 and 2 black lines; machine data to period 907, then the next row's periods 0..29, periods 938..969 " \
                   "black: horizontal blanking, AHRM node004C; line 312 has no tail: no row follows it in its field; vertical blanking above line 29, AHRM node0085)"
static void cause_txt(char *o, size_t n, uint32_t cause, uint32_t req, uint32_t vh, uint32_t nb)
{
    if (cause == 2u) snprintf(o, n, "the firmware granted virt_h=%u for %u x 512, %u buffers", vh, req, nb);
    else snprintf(o, n, "the %u x 512 request was refused", req);
}
static void tall_txt(char *o, size_t n, const am_fb_rpi4_t *f)
{
    if (f->geom_tall == 0u) { o[0] = 0; return; }
    if (f->geom_tall == 3u) snprintf(o, n, "the 784 x 572 request was granted height=%u, a frame shorter than 572 rows (virt_h=%u, %u buffers); ", f->geom_tall_h, f->geom_tall_virt_h, f->geom_tall_nbuf);
    else if (f->geom_tall == 2u && f->geom_tall_h != 572u) snprintf(o, n, "the 784 x 572 request was granted virt_h=%u, %u buffers, height=%u; ", f->geom_tall_virt_h, f->geom_tall_nbuf, f->geom_tall_h);
    else if (f->geom_tall == 2u) snprintf(o, n, "the 784 x 572 request was granted virt_h=%u, %u buffers; ", f->geom_tall_virt_h, f->geom_tall_nbuf);
    else snprintf(o, n, "the 784 x 572 request was refused; ");
}
static void expect_line(char *o, size_t n, const am_fb_rpi4_t *f, int flip)
{
    char a[256], b[256], t[256], tc[512], g[160], lines[64];
    uint32_t m = f->margin_periods >= 72u ? 72u : f->margin_periods >= 16u ? 16u : 0u;
    int tall = f->tall == 1u;
    uint32_t fh = tall ? 572u : 512u, rq = (flip && f->geom_tall == 0u) ? 572u : 512u;
    t[0] = 0;
#ifdef AM_CORES_FLIP
    if (flip) snprintf(t, sizeof t, "%s; in force: virt_h=%u, %u buffers", f->fc_rerequest ? "; the 640 x 512, 3072-row request was also refused, 1024 rows requested" : "",
                       f->fc_virt_h, f->fc_nbuf);
#endif
    tall_txt(tc, sizeof tc, f);
    snprintf(g, sizeof g, "granted width=%u, height=%u, pitch=%u", f->width, f->height, f->pitch);
    snprintf(lines, sizeof lines, "%s", tall ? ", lines 29..312 and 2 black lines" : ", lines 44..299");
    if (m == 72u) {
        if (f->geom_tall != 0u) {
            tc[strlen(tc) - 2u] = 0;   /* drop the "; " the MID/STD forms use */
            snprintf(o, n, "[R0581] presented area: %s: %s; 784 x 512 requested again; %s%s\n", tall ? W_RECTTALL : W_RECT512, tc, g, t);
        } else {
            snprintf(o, n, "[R0581] presented area: %s; %s%s\n", tall ? W_RECTTALL : W_RECT512, g, t);
        }
    } else if (m == 16u) {
        if (f->geom_fallback != 0u) {
            cause_txt(a, sizeof a, f->geom_fallback, 784u, f->geom_wide_virt_h, f->geom_wide_nbuf);
            snprintf(o, n, "[R0581] presented area: 672 x %u (periods 242..913%s; the previous rectangle, ADR-0058 A3): %s%s; 672 x 512 requested again; %s%s\n",
                     fh, lines, tc, a, g, t);
        } else {
            snprintf(o, n, "[R0581] presented area: 672 x %u (periods 242..913%s; the previous rectangle, ADR-0058 A3): %sthe firmware granted width=%u for the 784 x %u request; %s%s\n",
                     fh, lines, tc, f->width, rq, g, t);
        }
    } else {
        char rect[160];
        if (tall) snprintf(rect, sizeof rect, "640 x 572 (periods 258..897, lines 29..312 and 2 black lines; the standard window's columns only)");
        else snprintf(rect, sizeof rect, "640 x 512 (periods 258..897, the standard window only)");
        if (f->geom_fallback == 0u) {
            snprintf(o, n, "[R0581] presented area: %s: %sthe firmware granted width=%u for the 784 x %u request; %s%s\n", rect, tc, f->width, rq, g, t);
        } else {
            cause_txt(a, sizeof a, f->geom_fallback, 784u, f->geom_wide_virt_h, f->geom_wide_nbuf);
            if (f->geom_second != 0u) {
                cause_txt(b, sizeof b, f->geom_second, 672u, f->geom_mid_virt_h, f->geom_mid_nbuf);
                snprintf(o, n, "[R0581] presented area: %s: %s%s; %s; 640 x 512 requested again; %s%s\n", rect, tc, a, b, g, t);
            } else {
                snprintf(o, n, "[R0581] presented area: %s: %s%s; the firmware granted width=%u for the 672 x 512 request; %s%s\n", rect, tc, a, f->width, g, t);
            }
        }
    }
}

static const geo_t G_TALL   = { 72u, 784u, 572u, 3136u, 1u };
static const geo_t G_TALLP  = { 72u, 784u, 572u, 3200u, 1u };   /* 64 canary bytes a row: a column past 783 shows */
static const geo_t G_TALL16 = { 16u, 672u, 572u, 2752u, 1u };
static const geo_t G_TALL0  = {  0u, 640u, 572u, 2624u, 1u };
static const geo_t G_W512   = { 72u, 784u, 512u, 3136u, 0u };
static const geo_t G_M512   = { 16u, 672u, 512u, 2752u, 0u };
static const geo_t G_S512   = {  0u, 640u, 512u, 2624u, 0u };

static void field(am_fb_rpi4_t *fb, const geo_t *g, size_t boff, uint32_t nrows)
{
    uint32_t w;
    for (w = 0u; w < nrows; w++) arrive(fb, g, boff, w, 908u);
}

int main(void)
{
    am_fb_rpi4_t fb;
    int rc;
    uint32_t w;
#ifdef AM_CORES_FLIP
    const int flip = 1;
#else
    const int flip = 0;
#endif

    printf("=== R0581 test_full_height: the tall frame on the host (ADR-0058 A6) ===\n");
    if (fw_map() != 0) return 1;
    {   /* one init through the fake firmware, to fill the driver's colour table */
        fw_step_t st[1] = {{ FW_GRANT, 784u, 572u,
#ifdef AM_CORES_FLIP
            3000u
#else
            1024u
#endif
        }};
        fw_reset(st, 1);
        rc = am_fb_rpi4_init(&fb);
        CHECK(rc == 0, "setup: am_fb_rpi4_init through the fake firmware returns 0 (the colour table is filled)");
    }

    /* ================= T-TGEOM (FH-1.1 .. FH-1.4) ================= */
    printf("--- T-TGEOM\n");
    CHECK(AM_FB_RPI4_VB_STOP_LINE == 0x1Du && AM_FB_RPI4_FIELD_LINES_LONG == 313u, "node0085's $1D = 29; node004D's long field, 313 lines");
    CHECK(AM_FB_RPI4_TALL_FIRST_LINE == 29u && AM_FB_RPI4_TALL_LINES == 284u && AM_FB_RPI4_TALL_HEIGHT == 572u && AM_FB_RPI4_TALL_BLACK_LINES == 2u,
          "the pins: first line 29, 284 lines, 572 rows, 2 black lines (his 0 a, 1 a)");
    CHECK(AM_FB_RPI4_TALL_FIRST_LINE + AM_FB_RPI4_TALL_LINES == 313u && 2u * (44u - 29u) == 30u && 2u * (29u + 284u + 2u - 44u - 256u) == 30u,
          "the last line is the field's last (312); the standard window centred: 30 rows above, 30 below");
    CHECK(AM_FB_RPI4_REQ_HEIGHT == 512u && AM_FB_PANEL_TOP == 120u && AM_FB_PANEL_TOP_TALL == 150u, "REQ_HEIGHT stays 512; the panel top 120 (512) and 150 (tall)");
    CHECK(572u * 784u * 4u == 1793792u && (572u * 784u * 4u) % 64u == 0u && (572u * 784u * 4u) / 64u == 28028u, "a tall buffer: 1,793,792 B, 28,028 cache lines");
#ifdef AM_CORES_FLIP
    CHECK(AM_FB_RPI4_TALL_ROWS == 3432u && AM_FB_RPI4_WIDE_ROWS == 3072u, "the tall request 3,432 rows (6 x 572); WIDE_ROWS stays 3,072");
#endif
    {
        static const uint32_t hv[7] = { 0u, 511u, 512u, 571u, 572u, 573u, 600u };
        static const unsigned tv[7] = { 0u, 0u, 0u, 0u, 1u, 1u, 1u };
        unsigned i, ok = 1;
        for (i = 0; i < 7u; i++) if (am_fb_rpi4_tall_for_height(hv[i]) != tv[i]) { ok = 0; printf("         tall_for_height(%u) = %u, want %u\n", hv[i], am_fb_rpi4_tall_for_height(hv[i]), tv[i]); }
        CHECK(ok, "tall_for_height over {0, 511, 512, 571, 572, 573, 600} = {0, 0, 0, 0, 1, 1, 1}");
    }
    CHECK(am_fb_rpi4_req_height(3u) == 572u && am_fb_rpi4_req_height(2u) == 512u && am_fb_rpi4_req_height(1u) == 512u && am_fb_rpi4_req_height(0u) == 512u
          && am_fb_rpi4_req_width(3u) == 784u && am_fb_rpi4_req_width(2u) == 784u, "req_height(3, 2, 1, 0) = 572, 512, 512, 512; req_width(3) = 784");
    {
        static const uint32_t tv[4] = { 0u, 1u, 2u, 0xFFFFFFFFu };
        unsigned i;
        for (i = 0; i < 4u; i++) {
            am_fb_rpi4_t f; memset(&f, 0, sizeof f); f.tall = tv[i]; f.margin_periods = 72u; f.height = 600u;
            int t = (tv[i] == 1u);
            CHECK(am_fb_rpi4_tall(&f) == (uint32_t)t && am_fb_rpi4_first_line(&f) == (t ? 29u : 44u) && am_fb_rpi4_lines(&f) == (t ? 284u : 256u)
                  && am_fb_rpi4_copy_first_line(&f) == (t ? 29u : 44u) && am_fb_rpi4_copy_lines(&f) == (t ? 284u : 257u)
                  && am_fb_rpi4_panel_top(&f) == (t ? 150u : 120u) && am_fb_rpi4_clean_rows(&f) == (t ? 568u : 600u),
                  "tall = %u: tall %d, first line %u, lines %u, copy (%u, %u lines), panel top %u, clean rows %u (snap: only 1 is tall)", tv[i], t,
                  t ? 29u : 44u, t ? 284u : 256u, t ? 29u : 44u, t ? 284u : 257u, t ? 150u : 120u, t ? 568u : 600u);
        }
    }
    {
        static const uint32_t mv[3] = { 72u, 16u, 0u };
        static const uint32_t cf[3] = { 0u, 0u, 258u }, cp[3] = { 908u, 908u, 640u }, cl512[3] = { 257u, 257u, 256u };
        unsigned i;
        for (i = 0; i < 3u; i++) {
            am_fb_rpi4_t f; memset(&f, 0, sizeof f); f.margin_periods = mv[i]; f.tall = 1u;
            CHECK(am_fb_rpi4_copy_first_line(&f) == 29u && am_fb_rpi4_copy_lines(&f) == 284u && am_fb_rpi4_copy_first(&f) == cf[i] && am_fb_rpi4_copy_periods(&f) == cp[i],
                  "tall, margin %u: copy range (29, 284, %u, %u)", mv[i], cf[i], cp[i]);
            f.tall = 0u;
            CHECK(am_fb_rpi4_copy_first_line(&f) == 44u && am_fb_rpi4_copy_lines(&f) == cl512[i] && am_fb_rpi4_copy_first(&f) == cf[i] && am_fb_rpi4_copy_periods(&f) == cp[i],
                  "512, margin %u: copy range (44, %u, %u, %u) (R0579's)", mv[i], cl512[i], cf[i], cp[i]);
        }
    }

    /* ================= T-TALL (FH-2.1 .. FH-2.4) ================= */
    printf("--- T-TALL\n");
    {
        static const geo_t *gs[2] = { &G_TALL, &G_TALLP };
        unsigned gi;
        for (gi = 0; gi < 2u; gi++) {
            const geo_t *g = gs[gi];
            const uint32_t P = g->pitch;
            mkfb(&fb, g, 0u, 0u, 580u);   /* eight canary rows below the grant */
            for (w = 0u; w < 29u; w++) arrive(&fb, g, 0, w, 908u);
            CHECK(rows_aa(P, 0, 0u, 580u), "pitch %u: rows with vpos 0..28 write nothing (vertical blanking above line 29, node0085)", P);
            for (; w < 313u; w++) arrive(&fb, g, 0, w, 908u);
            CHECK(cmp_all("tall field"), "pitch %u: the long field (rows 0..312) against the oracle: every line v of 29..312 at rows 2(v-29), +1; heads from row v; tails from row v+1", P);
            {
                uint32_t v, okh = 1, okt = 1;
                for (v = 29u; v <= 312u && okh; v++) {
                    uint32_t r = 2u * (v - 29u), x;
                    for (x = 0u; x < 722u; x += 37u) if (px(P, 0, r, x) != lut(col_of(v, 186u + x)) || px(P, 0, r + 1u, x) != lut(col_of(v, 186u + x))) okh = 0;
                    if (px(P, 0, r, 721u) != lut(col_of(v, 907u))) okh = 0;
                }
                for (v = 29u; v <= 311u && okt; v++) {
                    uint32_t r = 2u * (v - 29u), x;
                    for (x = 0u; x < 30u; x++) if (px(P, 0, r, 722u + x) != lut(col_of(v + 1u, x)) || px(P, 0, r + 1u, 722u + x) != lut(col_of(v + 1u, x))) okt = 0;
                }
                CHECK(okh, "pitch %u: line v's columns 0..721 = LUT(row v colour[186 + x]) for v in 29..312 (column 721 = period 907)", P);
                CHECK(okt, "pitch %u: line v's columns 722..751 = LUT(row v+1 colour[x]) for v in 29..311", P);
            }
            CHECK(cols_aa(P, 0, 566u, 722u, 784u) && cols_aa(P, 0, 567u, 722u, 784u), "pitch %u: LINE 312's columns 722..783 in rows 566 and 567 never written (no row follows it in its field)", P);
            {
                uint32_t r, ok = 1;
                for (r = 0u; r < 568u; r++) if (!cols_aa(P, 0, r, 752u, 784u)) ok = 0;
                CHECK(ok, "pitch %u: columns 752..783 (the pad) of every line never written", P);
            }
            CHECK(rows_aa(P, 0, 568u, 572u), "pitch %u: rows 568..571 (the lines 313 and 314) never written", P);
            CHECK(rows_aa(P, 0, 572u, 580u), "pitch %u: nothing beyond row 571 (canary rows)", P);
            if (P == 3200u) {
                uint32_t r, ok = 1;
                for (r = 0u; r < 572u; r++) if (!cols_aa(P, 0, r, 784u, 800u)) ok = 0;
                CHECK(ok, "pitch 3200: nothing past column 783 in any row (canary bytes)");
            }
        }
        /* the MID and STD margins on the tall frame (I7's frame: unforeseen, presented by the same rule) */
        {
            static const geo_t *gs2[2] = { &G_TALL16, &G_TALL0 };
            for (gi = 0; gi < 2u; gi++) {
                mkfb(&fb, gs2[gi], 0u, 0u, 580u);
                field(&fb, gs2[gi], 0, 313u);
                CHECK(cmp_all("tall narrow"), "tall frame at margin %u: the long field against the oracle (head %u, tail %u)", gs2[gi]->margin, rung_of(gs2[gi]->margin)->head, rung_of(gs2[gi]->margin)->tail);
            }
        }
    }

    /* ================= T-TALL-EDGE (FH-2.1, FH-2.3) ================= */
    printf("--- T-TALL-EDGE\n");
    {
        mkfb(&fb, &G_TALL, 0u, 0u, 580u);
        field(&fb, &G_TALL, 0, 313u);
        mkline(313u, 908u); draw(&fb);
        CHECK(cmp_all("vpos 313"), "a hand-built row vpos 313 after row 312 writes nothing (no row 313 exists in the model)");
        mkline(0u, 908u); draw(&fb);
        CHECK(cmp_all("next field row 0"), "the next field's row 0 after row 312 writes nothing (line 312's tail is not taken from it)");
        mkline(400u, 908u); draw(&fb);
        CHECK(cmp_all("vpos 400"), "a hand-built vpos 400 writes nothing");
        mkfb(&fb, &G_W512, 0u, 0u, 520u);
        field(&fb, &G_W512, 0, 300u);
        arrive(&fb, &G_W512, 0, 300u, 908u);
        CHECK(cmp_all("512 row 300") && !cols_aa(3136u, 0, 510u, 722u, 752u), "on the 512 frame row 300 still writes line 299's tail (R0579)");
        mkline(301u, 908u); draw(&fb);
        CHECK(cmp_all("512 row 301"), "on the 512 frame row 301 writes nothing");
    }

    /* ================= T-TALL-ORDER (FH-2.2; MT34) ================= */
    printf("--- T-TALL-ORDER\n");
    {
        uint32_t v, ok = 1;
        mkfb(&fb, &G_TALL, 0u, 0u, 580u);
        for (w = 0u; w < 313u; w++) {
            arrive(&fb, &G_TALL, 0, w, 908u);
            if (w >= 29u && w <= 310u) {   /* after row w, before row w+1: line w's tail holds its previous content */
                uint32_t r = 2u * (w - 29u);
                if (!cols_aa(3136u, 0, r, 722u, 752u) || !cols_aa(3136u, 0, r + 1u, 722u, 752u)) { if (ok) printf("         line %u's tail written before row %u\n", w, w + 1u); ok = 0; }
            }
            if (w == 311u) {
                CHECK(cols_zero(3136u, 0, 564u, 722u, 752u) && cols_zero(3136u, 0, 565u, 722u, 752u), "between rows 311 and 312 line 311's tail is BLACK (FH-2.3b; the eager black is the specified behaviour)");
            }
        }
        CHECK(ok, "after row v and before row v+1 line v's tail holds the buffer's previous content (v in 29..310)");
        CHECK(cmp_all("in order"), "after every row the buffer equals the oracle");
        /* row 312's arrival changes line 311's tail and line 312's head only */
        {
            static uint8_t before[580u * 3136u];
            size_t i; uint32_t bad = 0;
            mkfb(&fb, &G_TALL, 0u, 0u, 580u);
            field(&fb, &G_TALL, 0, 312u);
            memcpy(before, mem(), sizeof before);
            arrive(&fb, &G_TALL, 0, 312u, 908u);
            for (i = 0; i < sizeof before; i++) if (before[i] != mem()[i]) {
                uint32_t r = (uint32_t)(i / 3136u), c = (uint32_t)((i % 3136u) / 4u);
                int in_tail = (r == 564u || r == 565u) && c >= 722u && c < 752u;
                int in_head = (r == 566u || r == 567u) && c < 722u;
                if (!in_tail && !in_head) bad++;
            }
            CHECK(bad == 0u && cmp_all("row 312"), "row 312's arrival changes line 311's tail (rows 564, 565, columns 722..751) and line 312's head (rows 566, 567, columns 0..721) only");
        }
        /* MT34: the sink keeps no state between rows - rows delivered with gaps, and twice, still compose by the stateless rule */
        {
            mkfb(&fb, &G_TALL, 0u, 0u, 580u);
            for (v = 0u; v < 313u; v += 3u) arrive(&fb, &G_TALL, 0, v, 908u);
            for (v = 1u; v < 313u; v += 3u) arrive(&fb, &G_TALL, 0, v, 908u);
            arrive(&fb, &G_TALL, 0, 200u, 908u); arrive(&fb, &G_TALL, 0, 200u, 908u);
            CHECK(cmp_all("gaps"), "rows out of order, with gaps and repeated: every store as the stateless oracle (no 'previous vpos' word)");
        }
    }

    /* ================= T-TLACE (FH-2.4, FH-2.3b, A2.D1) ================= */
    printf("--- T-TLACE\n");
    {
        unsigned par;
        for (par = 0u; par < 2u; par++) {
            const uint32_t nrows = par ? 312u : 313u;   /* parity 0 = the long field (lines to 312), parity 1 = the short (to 311) */
            mkfb(&fb, &G_TALL, 1u, par, 580u);
            field(&fb, &G_TALL, 0, nrows);
            CHECK(cmp_all("woven"), "LACE set, parity %u, %s field: every line on the ONE row 2(v-29)+%u; tails to the parity row only", par, par ? "short" : "long", par);
            CHECK(rows_aa(3136u, 0, 568u, 580u), "parity %u: rows 568..571 never written", par);
            {
                uint32_t r, ok = 1;
                for (r = 1u - par; r < 568u; r += 2u) if (!rows_aa(3136u, 0, r, r + 1u)) ok = 0;
                CHECK(ok, "parity %u: the other parity's rows never written", par);
            }
        }
        mkfb(&fb, &G_TALL, 1u, 0u, 580u); field(&fb, &G_TALL, 0, 313u);
        CHECK(px(3136u, 0, 566u, 0u) == lut(col_of(312u, 186u)) && rows_aa(3136u, 0, 567u, 568u), "parity 0: line 312 -> row 566; row 567 never written");
        mkfb(&fb, &G_TALL, 1u, 1u, 580u); field(&fb, &G_TALL, 0, 312u);
        CHECK(px(3136u, 0, 565u, 0u) == lut(col_of(311u, 186u)) && cols_zero(3136u, 0, 565u, 722u, 752u) && cols_zero(3136u, 0, 567u, 0u, 722u) && cols_aa(3136u, 0, 567u, 722u, 784u),
              "parity 1, short field: line 311 -> row 565 (its tail black), row 567 black in columns 0..721 (FH-2.3b: written at vpos 311 in every field), 722..783 never written");
        mkfb(&fb, &G_TALL, 1u, 1u, 580u); field(&fb, &G_TALL, 0, 313u);
        CHECK(cmp_all("parity 1 long") && px(3136u, 0, 567u, 0u) == lut(col_of(312u, 186u)), "parity 1 that turns long: line 312 on row 567 (FH-2.4)");
        {   /* the guard (m-5): a hand-built tall = 1 struct with height 567 refuses the progressive pair of rows 566/567 */
            const geo_t g567 = { 72u, 784u, 567u, 3136u, 1u };
            mkfb(&fb, &g567, 0u, 0u, 580u);
            field(&fb, &g567, 0, 313u);
            CHECK(cmp_all("h567") && rows_aa(3136u, 0, 566u, 580u), "height 567, LACE clear: line 312's pair (rows 566, 567) refused for head and black; nothing at or past row 566");
        }
    }

    /* ================= T-SHORT (FH-2.3b; MA-3, MA-R2-1) ================= */
    printf("--- T-SHORT\n");
    {
        size_t i;
        uint32_t nzero;
        /* (a) a long field, then a short field (rows 0..311) into the same buffer: line 311's tail and line 312's head BLACK, not the previous content */
        mkfb(&fb, &G_TALL, 0u, 0u, 580u);
        g_salt = 1u; field(&fb, &G_TALL, 0, 313u);
        am_fb_rpi4_set_field(&fb, 0u, 0u);   /* LOF 0: the short field's word */
        g_salt = 2u; field(&fb, &G_TALL, 0, 312u);
        CHECK(cmp_all("long then short") && cols_zero(3136u, 0, 564u, 722u, 752u) && cols_zero(3136u, 0, 565u, 722u, 752u) && cols_zero(3136u, 0, 566u, 0u, 722u)
              && cols_zero(3136u, 0, 567u, 0u, 722u), "(a) long then short: rows 564/565 columns 722..751 and rows 566/567 columns 0..721 are BLACK after the short field");
        /* (b) a long field after it restores them from row 312 */
        am_fb_rpi4_set_field(&fb, 0u, 1u);
        g_salt = 3u; field(&fb, &G_TALL, 0, 313u);
        CHECK(cmp_all("restored") && px(3136u, 0, 566u, 5u) == lut(col_of(312u, 191u)) && px(3136u, 0, 564u, 722u) == lut(col_of(312u, 0u)), "(b) a long field after it restores line 311's tail and line 312's head from row 312");
        /* (c) a field that turns long mid-field: the short field's word, then rows 0..312 */
        mkfb(&fb, &G_TALL, 0u, 1u, 580u);
        g_salt = 4u; field(&fb, &G_TALL, 0, 313u);
        CHECK(cmp_all("turns long"), "(c) a field that turns long (parity 1, row 312 arrives after row 311): both correct at its end");
        /* (d) the long field's 1,504 black stores at vpos 311, then row 312 overwrites them */
        mkfb(&fb, &G_TALL, 0u, 0u, 580u);
        g_salt = 5u; field(&fb, &G_TALL, 0, 311u);
        {
            static uint8_t before[580u * 3136u];
            memcpy(before, mem(), sizeof before);
            arrive(&fb, &G_TALL, 0, 311u, 908u);
            nzero = 0u;
            for (i = 0; i + 3u < sizeof before; i += 4u) {
                uint32_t r = (uint32_t)(i / 3136u), c = (uint32_t)((i % 3136u) / 4u), now; memcpy(&now, mem() + i, 4);
                int blk = ((r == 564u || r == 565u) && c >= 722u && c < 752u) || ((r == 566u || r == 567u) && c < 722u);
                int own = ((r == 562u || r == 563u) && c >= 722u && c < 752u) || ((r == 564u || r == 565u) && c < 722u);   /* line 310's tail, line 311's head */
                if (memcmp(before + i, mem() + i, 4) != 0) { if (blk && now == 0u) nzero++; else if (!own) nzero += 100000u; }
            }
            CHECK(nzero == 1504u && cmp_all("vpos 311"), "(d) row 311's arrival writes EXACTLY 1,504 black pixels (rows 564/565 x 30 + rows 566/567 x 722), and no store outside rows 562..567 (count %u)", nzero);
            arrive(&fb, &G_TALL, 0, 312u, 908u);
            CHECK(cmp_all("then 312"), "(d) row 312 then overwrites every one of them");
        }
        /* (e) THE THREE NEW CASES (MA-R2-1): black at rows 564..567 after the field, whatever D held */
        {
            unsigned cse;
            for (cse = 0u; cse < 3u; cse++) {
                mkfb(&fb, &G_TALL, cse == 2u ? 1u : 0u, cse == 2u ? 1u : 0u, 580u);
                g_salt = 6u; field(&fb, &G_TALL, 0, 313u);                       /* D holds a long field (cse 2: a parity-1 woven field with line 312 on row 567) */
                if (cse == 0u) am_fb_rpi4_set_field(&fb, 0u, 1u);                 /* (i) the reset entry: the marker said long (parity 0), then 312 rows */
                if (cse == 1u) am_fb_rpi4_set_field(&fb, 0u, 1u);                 /* (ii) a parity-0 field that ends at 311 (a VPOSW that clears LOF) */
                if (cse == 2u) am_fb_rpi4_set_field(&fb, 1u, 0u);                 /* (iii) woven: parity 1 with 313 rows, then parity 1 with 312 rows */
                g_salt = 7u; field(&fb, &G_TALL, 0, 312u);
                if (cse < 2u) {
                    CHECK(cmp_all("new case") && fb.field_parity == 0u && cols_zero(3136u, 0, 564u, 722u, 752u) && cols_zero(3136u, 0, 565u, 722u, 752u)
                          && cols_zero(3136u, 0, 566u, 0u, 722u) && cols_zero(3136u, 0, 567u, 0u, 722u),
                          "(e-%s) %s: rows 564..567 black after the field (parity word 0, the field short)", cse ? "ii" : "i", cse ? "a parity-0 field that ends at 311" : "the reset entry, a 'long' marker followed by 312 rows");
                } else {
                    CHECK(cmp_all("woven 567") && cols_zero(3136u, 0, 565u, 722u, 752u) && cols_zero(3136u, 0, 567u, 0u, 722u),
                          "(e-iii) woven parity 1 with 313 rows, then parity 1 with 312 rows: row 565's tail and row 567's head black (no later short field leaves row 567 stale)");
                }
            }
        }
        /* (f) the 512 frames: nothing at vpos 311 (m-R2-1) */
        {
            static const geo_t *gs[3] = { &G_W512, &G_M512, &G_S512 };
            unsigned gi;
            for (gi = 0; gi < 3u; gi++) {
                mkfb(&fb, gs[gi], 0u, 0u, 520u);
                mkline(311u, 908u); draw(&fb);
                CHECK(rows_aa(gs[gi]->pitch, 0, 0u, 520u), "512 frame, margin %u: the arrival of vpos 311 writes nothing (the black is the tall frame's only)", gs[gi]->margin);
            }
            mkfb(&fb, &G_W512, 0u, 0u, 520u); fb.tall = 2u;
            mkline(311u, 908u); draw(&fb);
            CHECK(rows_aa(3136u, 0, 0u, 520u), "a stray tall = 2 is the 512 frame: vpos 311 writes nothing");
        }
        g_salt = 0u;
    }

    /* ================= T-S512 (FH-1.3, FH-2.7; regression) ================= */
    printf("--- T-S512\n");
    {
        static const geo_t *gs[3] = { &G_W512, &G_M512, &G_S512 };
        unsigned gi;
        for (gi = 0; gi < 3u; gi++) {
            mkfb(&fb, gs[gi], 0u, 0u, 520u);
            field(&fb, gs[gi], 0, 313u);
            CHECK(cmp_all("512 zero struct") && rows_aa(gs[gi]->pitch, 0, 512u, 520u), "a zero-tall struct, margin %u: exactly R0579's output (lines 44..299; row 300 the tail; 301.. nothing); nothing past row 511", gs[gi]->margin);
        }
        {
            am_fb_rpi4_t f; memset(&f, 0, sizeof f);
            CHECK(am_fb_rpi4_panel_top(&f) == 120u && am_fb_rpi4_first_line(&f) == 44u, "a zero struct: panel top 120, first line 44");
        }
#ifdef AM_CORES_FLIP
        {   /* built through init at 512: the tall request short (four buffers), then 784 x 512 whole */
            fw_step_t st[2] = {{ FW_GRANT, 784u, 572u, 2560u }, { FW_GRANT, 784u, 512u, 2560u }};
            am_fb_rpi4_t f;
            fw_reset(st, 2);
            CHECK(am_fb_rpi4_init(&f) == 0 && f.tall == 0u && f.height == 512u, "through init: the tall request short, 784 x 512 granted: tall = 0, height 512");
            f.base = (volatile uint32_t *)(void *)mem(); memset(mem(), 0xAA, 520u * 3136u);
            {
                const geo_t g = { 72u, 784u, 512u, 3136u, 0u };
                memcpy(&fb, &f, sizeof fb); fb.fc_on = 0; fb.double_buffered = 0; g_span = 520u * 3136u; memset(g_exp, 0xAA, g_span);
                field(&fb, &g, 0, 313u);
                CHECK(cmp_all("512 through init"), "through init: the field is R0579's 512 frame at the WIDE margin");
            }
        }
#else
        {
            fw_step_t st[1] = {{ FW_GRANT, 784u, 512u, 1024u }};
            am_fb_rpi4_t f;
            fw_reset(st, 1);
            CHECK(am_fb_rpi4_init(&f) == 0 && f.tall == 0u && f.height == 512u && fw_nreqs == 1 && fw_reqs[0].pw == 784u && fw_reqs[0].vh == 1024u,
                  "through init (non-flip): ONE request 784 x 512 / 1,024; tall = 0, height 512");
        }
#endif
    }

#ifdef AM_CORES_FLIP
    /* ================= T-TLADDER (FH-5.2, FH-5.3) ================= */
    printf("--- T-TLADDER\n");
    {
        unsigned g; uint32_t r;
        const uint32_t TR = AM_FB_RPI4_TALL_ROWS, RW = AM_FB_RPI4_WIDE_ROWS, NH = AM_FB_RPI4_FC_NREQ * AM_FB_RPI4_REQ_HEIGHT, H2 = 2u * AM_FB_RPI4_REQ_HEIGHT;
        CHECK(TR == 3432u && RW == 3072u && NH == 3072u && H2 == 1024u && AM_FB_EV_SHORTH == 3, "TALL_ROWS 3,432; WIDE_ROWS 3,072; 2H 1,024; AM_FB_EV_SHORTH = 3");
        CHECK(am_fb_rpi4_request_next(3u, TR, AM_FB_EV_REFUSED, &g, &r) == 1 && g == 2u && r == RW, "(3, TALL_ROWS) + REFUSED -> (2, WIDE_ROWS)");
        CHECK(am_fb_rpi4_request_next(3u, TR, AM_FB_EV_UNDERGRANT, &g, &r) == 1 && g == 2u && r == RW, "(3, TALL_ROWS) + UNDERGRANT -> (2, WIDE_ROWS)");
        CHECK(am_fb_rpi4_request_next(3u, TR, AM_FB_EV_SHORTH, &g, &r) == 1 && g == 2u && r == RW, "(3, TALL_ROWS) + SHORTH -> (2, WIDE_ROWS)");
        CHECK(am_fb_rpi4_request_next(2u, RW, AM_FB_EV_REFUSED, &g, &r) == 1 && g == 1u && r == RW, "(2, WIDE_ROWS) + REFUSED -> (1, WIDE_ROWS) (R0579's)");
        CHECK(am_fb_rpi4_request_next(2u, RW, AM_FB_EV_UNDERGRANT, &g, &r) == 1 && g == 1u && r == RW, "(2, WIDE_ROWS) + UNDERGRANT -> (1, WIDE_ROWS)");
        CHECK(am_fb_rpi4_request_next(1u, RW, AM_FB_EV_REFUSED, &g, &r) == 1 && g == 0u && r == NH, "(1, WIDE_ROWS) + REFUSED -> (0, NREQ*H)");
        CHECK(am_fb_rpi4_request_next(1u, RW, AM_FB_EV_UNDERGRANT, &g, &r) == 1 && g == 0u && r == NH, "(1, WIDE_ROWS) + UNDERGRANT -> (0, NREQ*H)");
        CHECK(am_fb_rpi4_request_next(0u, NH, AM_FB_EV_REFUSED, &g, &r) == 1 && g == 0u && r == H2, "(0, NREQ*H) + REFUSED -> (0, 2*H) [ADR-0084 D3.8 row 1]");
        CHECK(am_fb_rpi4_request_next(0u, NH, AM_FB_EV_UNDERGRANT, &g, &r) == 0, "(0, NREQ*H) + UNDERGRANT -> none [row 2]");
        CHECK(am_fb_rpi4_request_next(0u, H2, AM_FB_EV_REFUSED, &g, &r) == 0 && am_fb_rpi4_request_next(0u, H2, AM_FB_EV_UNDERGRANT, &g, &r) == 0, "(0, 2*H) + anything -> none");
        CHECK(am_fb_rpi4_request_next(2u, RW, AM_FB_EV_SHORTH, &g, &r) == 0 && am_fb_rpi4_request_next(1u, RW, AM_FB_EV_SHORTH, &g, &r) == 0
              && am_fb_rpi4_request_next(0u, NH, AM_FB_EV_SHORTH, &g, &r) == 0, "SHORTH at any rung but the tall one -> none (FH-5.2)");
        CHECK(am_fb_rpi4_request_next(3u, RW, AM_FB_EV_REFUSED, &g, &r) == 0 && am_fb_rpi4_request_next(2u, TR, AM_FB_EV_REFUSED, &g, &r) == 0
              && am_fb_rpi4_request_next(4u, TR, AM_FB_EV_REFUSED, &g, &r) == 0 && am_fb_rpi4_request_next(3u, TR, 0, &g, &r) == 0 && am_fb_rpi4_request_next(3u, TR, 4, &g, &r) == 0,
              "any other cell -> none (rung 3 with 3,072 rows; rung 2 with 3,432; rung 4; an unknown event)");
        {
            uint32_t seq, maxreq = 0u; int ok = 1, never_off = 1;
            for (seq = 0; seq < 6561u; seq++) {   /* every sequence of the three events, eight deep */
                unsigned cg = 3u; uint32_t cr = TR, nreq = 1u, k, s = seq;
                for (k = 0; k < 8u; k++) {
                    int ev = (int)(s % 3u) + 1; unsigned ng; uint32_t nr;
                    s /= 3u;
                    if (!am_fb_rpi4_request_next(cg, cr, ev, &ng, &nr)) { if (cg == 3u) never_off = 0; break; }
                    cg = ng; cr = nr; nreq++;
                    if (nreq > 8u) { ok = 0; break; }
                }
                if (nreq > maxreq) maxreq = nreq;
            }
            CHECK(ok && maxreq == 5u, "termination: from (3, 3,432 rows) every event sequence gives at most FIVE requests (max seen %u)", maxreq);
            CHECK(never_off, "the tall rung never ends the ladder: every event at rung 3 leads to the 784 x 512 request (the flip core is never left off by the height rung)");
        }
    }

    /* ================= T-TFLIP (FH-3.2, FH-3.3, FH-2.6, FH-3.2b) ================= */
    printf("--- T-TFLIP\n");
    {
        static fc_pub_t P; static fc_back_t B;
        static const uint32_t pitches[2] = { 3136u, 3200u };
        unsigned pi;
        for (pi = 0; pi < 2u; pi++) {
            const geo_t g = { 72u, 784u, 572u, pitches[pi], 1u };
            const size_t bsz = (size_t)572u * pitches[pi];
            uint32_t b;
            am_display_sink_t s;
            mkfb(&fb, &g, 0, 0, 5u * 572u + 4u);
            fb.fc_nbuf = 5u; fb.fc_virt_h = 3000u; fb.flip_resp = 0x80000000u; fb.virt_height = 3000u;
            for (b = 0; b < 5u; b++) { fb.flip_yoff = b * 572u; if (am_fb_rpi4_fc_shown(&fb) != b) break; }
            CHECK(b == 5u, "pitch %u: fc_shown accepts y = k * 572 for k < 5 (offsets k x 572 rows)", pitches[pi]);
            fb.flip_yoff = 512u;
            CHECK(am_fb_rpi4_fc_shown(&fb) == 0u, "pitch %u: y = 512 is not a whole tall buffer: fc_shown 0", pitches[pi]);
            CHECK(3000u / 572u == 5u && 2560u / 572u == 4u && 4u * 572u + 572u <= 3000u, "N = floor(3000 / 572) = 5 (the fifth buffer's offset 2,288 fits); floor(2560 / 572) = 4 (FC_NMIN not met)");
            fb.flip_yoff = 0u;
            am_fb_rpi4_fc_start(&fb, 0u);
            CHECK(fb.fc_on == 1 && fb.fc.d == 1u && fb.fc.nbuf == 5u, "pitch %u: start with shown 0 -> D = 1, nbuf 5", pitches[pi]);
            s = am_fb_rpi4_sink(&fb);
            for (w = 0u; w < 313u; w++) arrive(&fb, &g, bsz * 1u, w, 908u);
            CHECK(cmp_all("tall field into D"), "pitch %u: the long field (rows 0..312) lands in D = buffer 1 only, every row 29..312 in D before the marker; buffers 0, 2, 3, 4 untouched", pitches[pi]);
            CHECK(fb.fc_rows_after_marker[1] == 284u, "pitch %u: fc_rows_after_marker[D] = 284 (vpos 29..312, one per arrival that writes; FH-2.6)", pitches[pi]);
            s.on_frame(s.ctx);
            CHECK(fb.fc_rows_after_marker[1] == 0u, "pitch %u: the marker (row 312) zeroes D's count", pitches[pi]);
            memset(&P, 0, sizeof P);
            atomic_store(&B.back, fc_pack(0u, 1u << 0));
            CHECK(fc0_cut(&fb.fc, &P, &B) == 1 && fb.fc.closing[0] == 1u && fb.fc.d == 2u, "pitch %u: the cut after the marker closes buffer 1; D = 2", pitches[pi]);
            for (w = 0u; w < 46u; w++) arrive(&fb, &g, bsz * 2u, w, 908u);
            CHECK(cmp_all("field 2 first rows"), "pitch %u: field 2's rows 0..45 write nothing into the closed buffer 1, only into D = 2", pitches[pi]);
            CHECK(fb.fc_rows_after_marker[2] == 17u, "pitch %u: field 2 counted 17 arrivals (29..45) in D = 2", pitches[pi]);
            /* a short field: the marker is row 311 */
            for (; w < 312u; w++) arrive(&fb, &g, bsz * 2u, w, 908u);
            s.on_frame(s.ctx);
            memset(&P, 0, sizeof P);
            atomic_store(&B.back, fc_pack(0u, 1u << 0));
            CHECK(fc0_cut(&fb.fc, &P, &B) == 1 && fb.fc.nclosing == 2u && fb.fc.closing[1] == 2u && cmp_all("short field") && cols_zero(pitches[pi], bsz * 2u, 566u, 0u, 722u),
                  "pitch %u: a short field (marker row 311): rows 29..311 and the black of line 312 in D = 2 before the cut", pitches[pi]);
        }
        {   /* forced cuts after rows 29, 100, 311, 312: the next arrival writes into the NEW D only */
            static const uint32_t cuts[4] = { 29u, 100u, 311u, 312u };
            unsigned ci;
            const geo_t g = { 72u, 784u, 572u, 3136u, 1u };
            const size_t bsz = (size_t)572u * 3136u;
            for (ci = 0; ci < 4u; ci++) {
                mkfb(&fb, &g, 0, 0, 5u * 572u + 4u);
                fb.fc_nbuf = 5u; fb.fc_virt_h = 3000u; fb.virt_height = 3000u;
                am_fb_rpi4_fc_start(&fb, 0u);
                for (w = 0u; w <= cuts[ci]; w++) arrive(&fb, &g, bsz * 1u, w, 908u);
                memset(&P, 0, sizeof P);
                atomic_store(&B.back, fc_pack(0u, 1u << 0));
                (void)fc0_cut(&fb.fc, &P, &B);
                for (; w < 313u; w++) arrive(&fb, &g, bsz * 2u, w, 908u);
                CHECK(fb.fc.d == 2u && cmp_all("forced cut"), "a cut forced after row %u: rows after it write only into the new D (2); no store outside the arriving row's buffer or the grant", cuts[ci]);
            }
        }
        {   /* NOT STARTED (FH-3.2b): back_parity toggled between rows, LACE clear and set with a parity change at the seam, at the tall height */
            const geo_t g = { 72u, 784u, 572u, 3136u, 1u };
            const size_t bsz = (size_t)572u * 3136u;
            unsigned variant;
            for (variant = 0; variant < 2u; variant++) {
                const uint32_t seam = 120u;
                mkfb(&fb, &g, variant, 0u, 2u * 572u);
                fb.fc_nbuf = 0u; fb.fc_on = 0; fb.back_parity = 0u;
                for (w = 0u; w < seam; w++) arrive(&fb, &g, 0, w, 908u);
                fb.back_parity = 1u;
                if (variant) am_fb_rpi4_set_field(&fb, 1u, 0u);
                for (w = seam; w < 313u; w++) arrive(&fb, &g, bsz, w, 908u);
                CHECK(cmp_all("not started seam"), "not started, %s: line %u's head in buffer 0, its tail in buffer 1; every other store as the oracle (tall height, offsets k x 572)",
                      variant ? "LACE set and set_field parity 0 -> 1 at the seam" : "LACE clear", seam - 1u);
            }
        }
    }
#endif

    /* ================= T-TBOOT (FH-6.1 .. FH-6.3) ================= */
    printf("--- T-TBOOT\n");
    {
        static const uint32_t ws[3][3] = { { 784u, 796u, 784u }, { 672u, 700u, 783u }, { 640u, 660u, 600u } };
        static const uint32_t hs[3] = { 572u, 580u, 512u };
        unsigned n = 0u, bad = 0u, rung, wi, hi, t, f1, f2, tl;
        char want[2048];
        for (rung = 0; rung < 3u; rung++) for (wi = 0; wi < 3u; wi++) for (hi = 0; hi < 3u; hi++) for (t = 0; t < 4u; t++) for (f1 = 0; f1 < 3u; f1++) for (f2 = 0; f2 < 3u; f2++) for (tl = 0; tl < 4u; tl++) {
            am_fb_rpi4_t f; memset(&f, 0, sizeof f);
            f.margin_periods = rung == 2u ? 72u : rung == 1u ? 16u : 0u;
            f.width = ws[2u - rung][wi];
            f.height = hs[hi]; f.tall = (hs[hi] >= 572u) ? 1u : 0u;
            f.pitch = 4u * f.width + 64u * (wi + 1u);
            f.geom_tall = t; f.geom_tall_virt_h = 2560u + 40u * t; f.geom_tall_nbuf = 4u + (t == 3u); f.geom_tall_h = (t == 3u || (t == 2u && hi == 1u)) ? 540u : 572u;
            f.geom_fallback = f1; f.geom_wide_virt_h = 2438u + f1; f.geom_wide_nbuf = 4u; f.geom_wide_w = 784u;
            f.geom_second = f2; f.geom_mid_virt_h = 2049u + f2; f.geom_mid_nbuf = 3u + (f2 & 1u);
            if (!flip && (t != 0u || tl != 0u)) continue;
#ifdef AM_CORES_FLIP
            f.fc_rerequest = tl & 1u; f.fc_virt_h = (tl & 2u) ? 1024u : 3000u; f.fc_nbuf = (tl & 2u) ? 0u : 5u;
#endif
            expect_line(want, sizeof want, &f, flip);
            n++;
            if (strcmp(boot(&f), want) != 0) { if (bad < 3u) printf("         got : %s         want: %s", cap, want); bad++; }
        }
        CHECK(bad == 0u && n > 0u, "every form of FH-6.2 over rung x tall cause (none, 1, 2, 3) x first cause x second cause x tail parts x granted width x granted height: %u lines byte for byte (%u differ)", n, bad);
    }
    {
        am_fb_rpi4_t f; memset(&f, 0, sizeof f);
        f.margin_periods = 72u; f.width = 784u; f.height = 572u; f.pitch = 3136u; f.tall = 1u;
#ifdef AM_CORES_FLIP
        f.fc_virt_h = 3000u; f.fc_nbuf = 5u;
        CHECK(strcmp(boot(&f), "[R0581] presented area: 784 x 572 (periods 186..969, lines 29..312 and 2 black lines; machine data to period 907, then the next row's periods 0..29, "
                               "periods 938..969 black: horizontal blanking, AHRM node004C; line 312 has no tail: no row follows it in its field; vertical blanking above line 29, AHRM node0085); "
                               "granted width=784, height=572, pitch=3136; in force: virt_h=3000, 5 buffers\n") == 0,
              "the TALL line the sitting expects, spelled out once in full");
        f.tall = 0u; f.height = 512u; f.fc_virt_h = 2560u; f.geom_tall = 2u; f.geom_tall_virt_h = 2560u; f.geom_tall_nbuf = 4u; f.geom_tall_h = 572u;
        CHECK(strcmp(boot(&f), "[R0581] presented area: 784 x 512 (periods 186..969, lines 44..299; the AHRM's unblanked band (node004C), the standard window centred; machine data to period 907, "
                               "then the next row's periods 0..29, periods 938..969 black: horizontal blanking, AHRM node004C): the 784 x 572 request was granted virt_h=2560, 4 buffers; "
                               "784 x 512 requested again; granted width=784, height=512, pitch=3136; in force: virt_h=2560, 5 buffers\n") == 0,
              "the fell-back line of his 3 a (probe A's signature), spelled out once in full");
#else
        CHECK(strstr(boot(&f), "granted width=784, height=572, pitch=3136\n") != NULL, "non-flip: the line ends with the grant, no in-force clause");
#endif
        f.width = 777u; f.height = 599u; f.pitch = 3333u; f.margin_periods = 72u; f.tall = 1u;
        CHECK(strstr(boot(&f), "granted width=777, height=599, pitch=3333") != NULL, "a struct whose width, height and pitch differ from the constants prints the struct's (M3)");
        CHECK(strncmp(boot(&f), "[R0581] presented area: ", 24) == 0 && strstr(boot(&f), "[R0579]") == NULL, "the prefix is [R0581]; the [R0579] line is retired");
    }

    printf("test_full_height: %s (%d checks)\n", fails ? "FAILURES" : "every case as declared", checks);
    return fails ? 1 : 0;
}
