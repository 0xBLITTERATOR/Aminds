/*
 * test_presented_area.c - R0550 Gate 3 (ADR-0058 Amendment A3, RATIFIED by Francesco 2026-11-02, "R0550 A3: sì; D1 a; D2 a; D3 a; D4 a»";
 * specs/presented_area.md 2). Model in force: Sonnet 5.5.
 * The presented rectangle on the host, against the REAL src/hal/rpi4/am_fb_rpi4.c (run_presented_area_tests.sh builds it twice, with and without
 * -DAM_CORES_FLIP, and the flip build a second time with the D4 (b) request of 2,560 rows):
 *   T-GEOM T-WIDE T-STD T-LACE T-SHORT T-GRANTW T-LADDER T-FLIP5W T-BOOT.
 * DEVIATION from the specification's wording, recorded in gate3_implementation_notes.md: the specification says this file "reaches no mailbox
 * call". The colour table (g_xrgb_lut) is a static of the driver filled only by am_fb_rpi4_init, so without one init every pixel is lut[0] and a
 * wrong column could not be told from a right one. This file therefore runs am_fb_rpi4_init ONCE through the fake firmware of fake_fw.h (the
 * same seam as T-INIT) to fill the table, and then builds every struct by hand, as the specification says.
 *
 * R0579: A5 replaced this rule (ADR-0058 Amendment A5, RATIFIED by Francesco 2026-12-04, "a: ratifico (Recommended)"; R0579 specs/visible_area.txt 4,
 * VA-1.3, VA-2.1 .. VA-2.6, VA-4.1, VA-6.2). An older release's assertions amended IN PLACE because a ratified rule changed; no new case. A3's rectangle
 * (margin 16, 672 columns, periods 242..913) is A5's MID rung: its constants are re-read as AM_FB_RPI4_MID_*; its six columns 666..671 are no longer
 * black - they are the TAIL, the NEXT row's periods 0..5, written by that row's arrival (A5.D2), so the assertions that read them black now read them
 * untouched after the row's own arrival and holding the next row's periods 0..5 after the next one's; line 300 writes line 299's tail; the copy range of
 * a rung with a tail is (0, 908) over 257 lines (A5.D8); a margin above the largest legal value snaps down to the WIDE margin 72; the ladder's cells
 * keep their values with rung 1 now MID (A5.D5); the boot line's prefix is [R0579] and its forms are VA-6.2's (granted width and pitch in every form).
 *
 * R0581: A6 replaced this rule (ADR-0058 Amendment A6, RATIFIED by Francesco 2026-12-06, "a: ratifico; Q-1 (b) alleggerisci; Q-2 compila (Recommended)";
 * R0581 specs/full_height.txt section 4, FH-5.2, FH-6.1, FH-6.2). Amended IN PLACE, no new case: the setup's init (init-built) refuses the tall rung a flip
 * build asks first, so the struct is the 512 frame as before; T-BOOT's strings carry the prefix [R0581], the granted width, height and pitch, and (a flip
 * build, no tall cause) the 784 x 572 request in the narrow form. Every hand-built struct stays the 512 frame.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "am_fb_rpi4.h"
#include "fake_fw.h"

void uart0_puts(const char *s) { (void)s; }

static int fails;
#define CHECK(c, ...) do { if (c) { printf("  [PASS] "); } else { printf("  [FAIL] "); fails++; } printf(__VA_ARGS__); printf("\n"); } while (0)

/* compile-time half of T-GEOM. R0579: A5 replaced this rule - A3's rectangle is the MID rung, its constants re-read as AM_FB_RPI4_MID_* (the PRES_* names are A5's WIDE) */
_Static_assert(AM_FB_RPI4_MID_MARGIN_PERIODS == 16u, "16 periods");
_Static_assert(AM_FB_RPI4_MID_MARGIN_PERIODS == 2u * AM_FB_RPI4_MID_BORDER_LORES, "two periods a lores pixel");
_Static_assert(AM_FB_RPI4_MID_FIRST_PERIOD == 242u, "first 242");
_Static_assert(AM_FB_RPI4_MID_PERIODS == 672u, "672 periods");
_Static_assert(AM_FB_RPI4_REQ_WIDTH_MID == 672u && AM_FB_RPI4_REQ_HEIGHT == 512u, "672 x 512");
_Static_assert(AM_FB_RPI4_MID_FIRST_PERIOD + AM_FB_RPI4_MID_PERIODS / 2u == AM_CHIPSET_PAL_STD_WINDOW_FIRST_PERIOD + AM_CHIPSET_PAL_STD_WINDOW_PERIODS / 2u, "centred: 578");
_Static_assert(672u * 512u * 4u == 1376256u && (672u * 512u * 4u) % 64u == 0u && (672u * 512u * 4u) % 65536u == 0u, "a buffer is 1,376,256 bytes");
_Static_assert(AM_CHIPSET_PAL_STD_WINDOW_FIRST_PERIOD == 258u && AM_CHIPSET_PAL_STD_WINDOW_PERIODS == 640u
               && AM_CHIPSET_PAL_STD_WINDOW_FIRST_LINE == 44u && AM_CHIPSET_PAL_STD_WINDOW_LINES == 256u, "the model's standard window is unchanged");

static uint32_t lut(uint16_t c)
{
    uint32_t r4 = (uint32_t)((c >> 8) & 0xFu), g4 = (uint32_t)((c >> 4) & 0xFu), b4 = (uint32_t)(c & 0xFu);
    return (r4 | (r4 << 4)) | ((g4 | (g4 << 4)) << 8) | ((b4 | (b4 << 4)) << 16);
}

#define PITCH_CAN 2752u      /* 672 * 4 + 64 canary bytes at the end of every row */
static uint8_t *mem(void) { return (uint8_t *)(uintptr_t)(FW_BASE + (1u << 20)); }
static uint16_t colour[4096];
static am_display_line_t line;

static void mkfb(am_fb_rpi4_t *fb, uint32_t margin, uint32_t width, uint32_t height, uint32_t pitch, unsigned lace, unsigned parity)
{
    memset(fb, 0, sizeof *fb);
    fb->base = (volatile uint32_t *)(void *)mem();
    fb->pitch = pitch; fb->width = width; fb->height = height; fb->depth = 32u; fb->ready = 1;
    fb->margin_periods = margin; fb->lace = lace; fb->field_parity = parity;
    fb->double_buffered = 1; fb->virt_height = 2u * height;
    memset(mem(), 0xAA, 3u * (size_t)height * pitch);
}
static void mkline(uint32_t vpos, uint32_t units)
{
    uint32_t u;
    for (u = 0; u < 4096u; u++) colour[u] = (uint16_t)(((u * 7u) + 1u) & 0x0FFFu);
    colour[908] = colour[909] = colour[910] = colour[911] = 0x0FEDu;   /* stale: am_chipset.h says these entries are stale */
    memset(&line, 0, sizeof line);
    line.colour = colour; line.vpos = (uint16_t)vpos; line.units = (uint16_t)units;
}
static uint32_t px(const am_fb_rpi4_t *fb, uint32_t row, uint32_t col) { return *(volatile uint32_t *)(mem() + (size_t)row * fb->pitch + (size_t)col * 4u); }
static int row_untouched(const am_fb_rpi4_t *fb, uint32_t row) { uint32_t c, ok = 1; for (c = 0; c < fb->pitch; c++) if (mem()[(size_t)row * fb->pitch + c] != 0xAA) ok = 0; return ok; }
static int canary_ok(const am_fb_rpi4_t *fb, uint32_t row, uint32_t from_col) { uint32_t c, ok = 1; for (c = from_col * 4u; c < fb->pitch; c++) if (mem()[(size_t)row * fb->pitch + c] != 0xAA) ok = 0; return ok; }
/* columns [0, ndata) hold lut(colour[first + x]); [ndata, total) are black */
static int cols_ok(const am_fb_rpi4_t *fb, uint32_t row, uint32_t first, uint32_t ndata, uint32_t total)
{
    uint32_t x; int ok = 1;
    for (x = 0; x < total; x++) {
        uint32_t want = (x < ndata) ? lut(colour[first + x]) : 0u;
        if (px(fb, row, x) != want) { ok = 0; }
    }
    return ok;
}
static int has_value(const am_fb_rpi4_t *fb, uint32_t row, uint32_t ncols, uint32_t v) { uint32_t x; for (x = 0; x < ncols; x++) if (px(fb, row, x) == v) return 1; return 0; }
/* R0579: A5 replaced this rule - columns [from, to) of a row hold the buffer's previous content (the TAIL before the next row arrives) */
static int cols_untouched(const am_fb_rpi4_t *fb, uint32_t row, uint32_t from, uint32_t to) { uint32_t c, ok = 1; for (c = from * 4u; c < to * 4u; c++) if (mem()[(size_t)row * fb->pitch + c] != 0xAA) ok = 0; return ok; }
/* R0579: A5 replaced this rule - columns [666, 672) hold the NEXT row's periods 0..5 (the tail, A5.D2; every line of this file has the same colour table) */
static int tail_ok(const am_fb_rpi4_t *fb, uint32_t row) { uint32_t x; int ok = 1; for (x = 0; x < 6u; x++) if (px(fb, row, 666u + x) != lut(colour[x])) ok = 0; return ok; }

static void draw(am_fb_rpi4_t *fb) { am_display_sink_t s = am_fb_rpi4_sink(fb); s.on_line(s.ctx, &line); }

/* ---- T-BOOT capture ---- */
static char cap[2048];
static void cap_puts(const char *s) { strncat(cap, s, sizeof cap - strlen(cap) - 1u); }
static void cap_putu(uint32_t v) { char t[16]; snprintf(t, sizeof t, "%u", v); cap_puts(t); }
static const char *boot(const am_fb_rpi4_t *fb) { cap[0] = 0; am_fb_rpi4_geom_print(fb, cap_puts, cap_putu); return cap; }

/* R0579: A5 replaced this rule - the prefix is [R0579]; A3's wide line is A5's MID form; every form carries the granted width and pitch and, in a flip
 * build, the in-force tail (VA-6.2). TAIL_INF0 is the tail of a hand-built struct whose fc_virt_h and fc_nbuf are 0. */
/* R0581: A6 replaced this rule (ADR-0058 Amendment A6, RATIFIED by Francesco 2026-12-06; FH-6.1, FH-6.2, specs/full_height.txt section 4): the prefix is
 * [R0581]; "; granted width=<w>, height=<h>, pitch=<p>" (from the struct) replaces "; pitch=<p>" in every form; a struct with no tall cause (geom_tall 0)
 * names the FIRST 784-wide request in a narrow form - 784 x 572 in a flip build (the tall rung is first there, FH-5.2), 784 x 512 without the flip core
 * (G3 D-2). These structs stay hand-built 512 frames. Was: [R0579], "; pitch=<p>", and 784 x 512 in every build. */
#define HEAD_STD "[R0581] presented area: 640 x 512 (periods 258..897, the standard window only): "
#define MID_HEAD "[R0581] presented area: 672 x 512 (periods 242..913, lines 44..299; the previous rectangle, ADR-0058 A3): "
#ifdef AM_CORES_FLIP
#define TAIL_INFORCE "; in force: virt_h=2560, 5 buffers"
#define TAIL_INF0    "; in force: virt_h=0, 0 buffers"
#define TAIL_REREQ   "; the 640 x 512, 3072-row request was also refused, 1024 rows requested"
#define FIRST_RQ     "784 x 572"
#else
#define TAIL_INFORCE ""
#define TAIL_INF0    ""
#define TAIL_REREQ   ""
#define FIRST_RQ     "784 x 512"
#endif
#define WIDE_LINE MID_HEAD "the firmware granted width=672 for the " FIRST_RQ " request; granted width=672, height=512, pitch=2752" TAIL_INF0 "\n"

int main(void)
{
    am_fb_rpi4_t fb;
    uint32_t x;
    int rc;

    printf("=== R0550 test_presented_area: the presented rectangle on the host (ADR-0058 A3) ===\n");
    if (fw_map() != 0) return 1;
    {   /* one init through the fake firmware, to fill the driver's colour table */
        /* R0581: A6 replaced this rule (ADR-0058 Amendment A6, RATIFIED by Francesco 2026-12-06; FH-5.2, specs/full_height.txt section 4): a flip build
         * asks the tall rung (784 x 572) FIRST; the fake firmware refuses it, so the 784 x 512 request this setup always answered comes second and the
         * struct is the 512 frame as before. Was: the one GRANT step alone. */
#ifdef AM_CORES_FLIP
        fw_step_t st[2] = {{ FW_REFUSE, 0u, 0u, 0u }, { FW_GRANT, 672u, 512u, AM_FB_RPI4_WIDE_ROWS }};
        fw_reset(st, 2);
#else
        fw_step_t st[1] = {{ FW_GRANT, 672u, 512u, 1024u }};
        fw_reset(st, 1);
#endif
        rc = am_fb_rpi4_init(&fb);
        CHECK(rc == 0, "setup: am_fb_rpi4_init through the fake firmware returns 0 (the colour table is filled)");
    }

    /* ---------------- T-GEOM ---------------- */
    CHECK(am_fb_rpi4_margin_for_width(672u) == 16u && am_fb_rpi4_margin_for_width(640u) == 0u && am_fb_rpi4_margin_for_width(704u) == 16u && am_fb_rpi4_margin_for_width(0u) == 0u,
          "T-GEOM: margin_for_width(672) = 16, (640) = 0, (704) = 16, (0) = 0");
    mkfb(&fb, 16u, 672u, 512u, PITCH_CAN, 0, 0);
    /* R0579: A5 replaced this rule - a rung with a tail declares the copy range (0, 908) over 257 lines (A5.D8; the tail reads row v+1's periods 0..5) */
    CHECK(am_fb_rpi4_pres_first(&fb) == 242u && am_fb_rpi4_pres_cols(&fb) == 672u && am_fb_rpi4_copy_first(&fb) == 0u && am_fb_rpi4_copy_periods(&fb) == 908u
          && am_fb_rpi4_copy_lines(&fb) == 257u,
          "T-GEOM: margin 16 -> first 242, cols 672, copy range (0, 908) over 257 lines: 0 + 908 <= 912, the log slot (R0579: A5 replaced this rule)");
    CHECK(am_fb_rpi4_pres_first(&fb) + am_fb_rpi4_pres_cols(&fb) / 2u == 578u, "T-GEOM: the rectangle is centred on 578");
    mkfb(&fb, 0u, 640u, 512u, 2560u, 0, 0);
    CHECK(am_fb_rpi4_pres_first(&fb) == 258u && am_fb_rpi4_pres_cols(&fb) == 640u && am_fb_rpi4_copy_first(&fb) == 258u && am_fb_rpi4_copy_periods(&fb) == 640u,
          "T-GEOM: margin 0 -> (258, 640), the standard window");
    mkfb(&fb, 99u, 672u, 512u, PITCH_CAN, 0, 0);
    /* R0579: A5 replaced this rule - the largest legal margin not above 99 is now the WIDE margin 72 (VA-1.3) */
    CHECK(am_fb_rpi4_margin(&fb) == 72u && am_fb_rpi4_pres_first(&fb) == 186u && am_fb_rpi4_pres_cols(&fb) == 784u, "T-GEOM: margin_periods = 99 is clamped to 72 (R0579: A5 replaced this rule)");
    CHECK(am_fb_rpi4_req_width(1u) == 672u && am_fb_rpi4_req_width(0u) == 640u, "T-GEOM/T-LADDER: req_width(1) = 672, req_width(0) = 640 (Gate 2 C3)");

    /* ---------------- T-WIDE ---------------- */
    mkfb(&fb, 16u, 672u, 512u, PITCH_CAN, 0, 0);
    mkline(44u, 908u); draw(&fb);
    /* R0579: A5 replaced this rule - columns 666..671 are the TAIL: untouched by line 44's own arrival, written with line 45's periods 0..5 by line 45's */
    CHECK(cols_ok(&fb, 0, 242u, 666u, 666u) && cols_ok(&fb, 1, 242u, 666u, 666u) && cols_untouched(&fb, 0, 666u, 672u) && cols_untouched(&fb, 1, 666u, 672u),
          "T-WIDE: line 44, rows 0 and 1: columns 0..665 hold periods 242..907, columns 666..671 untouched until the next row (R0579: A5 replaced this rule)");
    CHECK(canary_ok(&fb, 0, 672u) && canary_ok(&fb, 1, 672u), "T-WIDE: nothing is written in column 672 or beyond (the canary bytes of the rows)");
    CHECK(row_untouched(&fb, 2) && row_untouched(&fb, 511), "T-WIDE: rows 2 and 511 are untouched by line 44");
    CHECK(!has_value(&fb, 0, 672u, lut(0x0FEDu)), "T-WIDE: the stale sentinel of colour[908..911] never appears");
    CHECK(!has_value(&fb, 0, 672u, lut(colour[241])), "T-WIDE: period 241 appears nowhere");
    mkline(45u, 908u); draw(&fb);
    CHECK(tail_ok(&fb, 0) && tail_ok(&fb, 1) && canary_ok(&fb, 0, 672u) && canary_ok(&fb, 1, 672u),
          "T-WIDE: after line 45, columns 666..671 of rows 0 and 1 hold line 45's periods 0..5 (the six columns with no machine data of C-PA1 are the tail; R0579: A5 replaced this rule)");
    mkfb(&fb, 16u, 672u, 512u, PITCH_CAN, 0, 0);
    mkline(299u, 908u); draw(&fb);
    /* R0579: A5 replaced this rule - the tail columns of line 299 await line 300; line 299's arrival also writes line 298's tail (rows 508, 509, columns 666..671) */
    CHECK(cols_ok(&fb, 510, 242u, 666u, 666u) && cols_ok(&fb, 511, 242u, 666u, 666u) && cols_untouched(&fb, 510, 666u, 672u)
          && cols_untouched(&fb, 509, 0u, 666u) && tail_ok(&fb, 509) && canary_ok(&fb, 509, 672u) && row_untouched(&fb, 507),
          "T-WIDE: line 299 -> rows 510 and 511 (columns 666..671 untouched), and line 298's tail only in rows 508 and 509 (R0579: A5 replaced this rule)");
    /* a TALL buffer (600 rows) so that the window's own line guards, not the short-grant guard, are what stops lines 43 and 300 */
    mkfb(&fb, 16u, 672u, 600u, PITCH_CAN, 0, 0);
    mkline(43u, 908u); draw(&fb); mkline(300u, 908u); draw(&fb); mkline(301u, 908u); draw(&fb);
    /* R0579: A5 replaced this rule - line 300 writes line 299's tail (rows 510 and 511, columns 666..671) and nothing else; lines 43 and 301 write nothing */
    { uint32_t r, all = 1; for (r = 0; r < 600u; r++) if (r != 510u && r != 511u && !row_untouched(&fb, r)) all = 0;
      if (!cols_untouched(&fb, 510, 0u, 666u) || !cols_untouched(&fb, 511, 0u, 666u) || !tail_ok(&fb, 510) || !tail_ok(&fb, 511) || !canary_ok(&fb, 510, 672u) || !canary_ok(&fb, 511, 672u)) all = 0;
      CHECK(all, "T-WIDE: lines 43 and 301 change no row of a 600-row buffer, line 300 only line 299's tail columns 666..671 of rows 510 and 511 (the vertical rectangle is unchanged, Q2 (a); R0579: A5 replaced this rule)"); }

    /* ---------------- T-STD ---------------- */
    mkfb(&fb, 0u, 640u, 512u, 2560u + 64u, 0, 0);
    mkline(44u, 908u); draw(&fb);
    CHECK(cols_ok(&fb, 0, 258u, 640u, 640u) && cols_ok(&fb, 1, 258u, 640u, 640u) && canary_ok(&fb, 0, 640u) && canary_ok(&fb, 1, 640u),
          "T-STD: margin 0, width 640: periods 258..897 at columns 0..639, exactly today's output, nothing beyond column 639");

    /* ---------------- T-LACE ---------------- */
    for (x = 0; x < 2u; x++) {
        uint32_t other = 1u - x;
        mkfb(&fb, 16u, 672u, 512u, PITCH_CAN, 1u, x);
        mkline(44u, 908u); draw(&fb);
        /* R0579: A5 replaced this rule - 666..671 are line 45's periods 0..5, written into the same ONE row by line 45's arrival */
        CHECK(cols_ok(&fb, x, 242u, 666u, 666u) && cols_untouched(&fb, x, 666u, 672u) && row_untouched(&fb, other),
              "T-LACE: parity %u: line 44 goes to the ONE row %u, columns 0..665 from the machine, 666..671 untouched; row %u keeps what it had (R0579: A5 replaced this rule)", x, x, other);
        mkline(45u, 908u); draw(&fb);
        CHECK(tail_ok(&fb, x) && row_untouched(&fb, other), "T-LACE: parity %u: line 45 writes line 44's tail into row %u only; row %u keeps what it had (R0579: A5 replaced this rule)", x, x, other);
    }
    mkfb(&fb, 16u, 672u, 511u, PITCH_CAN, 1u, 1u);
    mkline(299u, 908u); draw(&fb);
    /* R0579: A5 replaced this rule - line 299's arrival writes line 298's tail into row 509 (inside the grant); its own row 511 is refused */
    { uint32_t r, all = 1; for (r = 0; r < 512u; r++) if (r != 509u && !row_untouched(&fb, r)) all = 0;
      if (!cols_untouched(&fb, 509, 0u, 666u) || !tail_ok(&fb, 509) || !canary_ok(&fb, 509, 672u)) all = 0;
      CHECK(all, "T-LACE: a short grant (height 511) still refuses the parity-1 row of line 299; only line 298's tail (row 509, columns 666..671) is written (R0579: A5 replaced this rule)"); }

    /* ---------------- T-SHORT ---------------- */
    {
        unsigned lace;
        for (lace = 0; lace < 2u; lace++) {
            mkfb(&fb, 16u, 672u, 512u, PITCH_CAN, lace, 0);
            /* R0579: A5 replaced this rule - a short row blacks its own HEAD's unfillable columns (0..665); 666..671 are the next row's tail */
            mkline(44u, 700u); draw(&fb);
            CHECK(cols_ok(&fb, 0, 242u, 458u, 666u) && cols_untouched(&fb, 0, 666u, 672u) && (lace || cols_ok(&fb, 1, 242u, 458u, 666u)),
                  "T-SHORT (lace %u): units 700: columns 458..665 black, 666..671 the next row's (R0579: A5 replaced this rule)", lace);
            mkfb(&fb, 16u, 672u, 512u, PITCH_CAN, lace, 0);
            mkline(44u, 242u); draw(&fb);
            CHECK(cols_ok(&fb, 0, 242u, 0u, 666u) && cols_untouched(&fb, 0, 666u, 672u), "T-SHORT (lace %u): units 242: the whole head black (R0579: A5 replaced this rule)", lace);
            mkfb(&fb, 16u, 672u, 512u, PITCH_CAN, lace, 0);
            mkline(44u, 100u); draw(&fb);
            CHECK(cols_ok(&fb, 0, 242u, 0u, 666u) && cols_untouched(&fb, 0, 666u, 672u), "T-SHORT (lace %u): units 100: the whole head black (R0579: A5 replaced this rule)", lace);
            mkfb(&fb, 16u, 672u, 512u, PITCH_CAN, lace, 0);
            mkline(44u, 912u); draw(&fb);
            /* R0579: A5 replaced this rule - the line ends at period 908 (A5.D2): a 912-unit row's periods 908..911 are never read as its own */
            CHECK(cols_ok(&fb, 0, 242u, 666u, 666u) && cols_untouched(&fb, 0, 666u, 672u),
                  "T-SHORT (lace %u): units 912 (NTSC long line, defined not in scope): columns 0..665 from the machine, 666..671 the next row's (R0579: A5 replaced this rule)", lace);
        }
    }

    /* ---------------- T-GRANTW ---------------- */
    mkfb(&fb, 16u, 660u, 512u, PITCH_CAN, 0, 0);
    mkline(44u, 908u); draw(&fb);
    CHECK(cols_ok(&fb, 0, 242u, 660u, 660u) && canary_ok(&fb, 0, 660u) && canary_ok(&fb, 1, 660u), "T-GRANTW: width 660 with margin 16: n capped at 660, no byte beyond column 659 written");
    mkfb(&fb, 0u, 640u, 512u, 2560u + 64u, 0, 0);
    mkline(44u, 908u); draw(&fb);
    CHECK(cols_ok(&fb, 0, 258u, 640u, 640u) && canary_ok(&fb, 0, 640u), "T-GRANTW: width 640 with margin 0 as T-STD");

#ifdef AM_CORES_FLIP
    /* ---------------- T-LADDER ---------------- */
    {
        unsigned w; uint32_t r;
        const uint32_t RW = AM_FB_RPI4_WIDE_ROWS, NH = AM_FB_RPI4_FC_NREQ * AM_FB_RPI4_REQ_HEIGHT, H2 = 2u * AM_FB_RPI4_REQ_HEIGHT;
        CHECK(am_fb_rpi4_request_next(1u, RW, AM_FB_EV_REFUSED, &w, &r) == 1 && w == 0u && r == NH, "T-LADDER: (wide, WIDE_ROWS) + REFUSED -> (std, NREQ*H)");
        CHECK(am_fb_rpi4_request_next(1u, RW, AM_FB_EV_UNDERGRANT, &w, &r) == 1 && w == 0u && r == NH, "T-LADDER: (wide, WIDE_ROWS) + UNDERGRANT -> (std, NREQ*H)");
        CHECK(am_fb_rpi4_request_next(0u, NH, AM_FB_EV_REFUSED, &w, &r) == 1 && w == 0u && r == H2, "T-LADDER: (std, NREQ*H) + REFUSED -> (std, 2*H) [ADR-0084 D3.8 row 1]");
        CHECK(am_fb_rpi4_request_next(0u, NH, AM_FB_EV_UNDERGRANT, &w, &r) == 0, "T-LADDER: (std, NREQ*H) + UNDERGRANT -> none [row 2]");
        CHECK(am_fb_rpi4_request_next(0u, H2, AM_FB_EV_REFUSED, &w, &r) == 0 && am_fb_rpi4_request_next(0u, H2, AM_FB_EV_UNDERGRANT, &w, &r) == 0, "T-LADDER: (std, 2*H) + anything -> none");
        CHECK(am_fb_rpi4_request_next(1u, RW + 512u, AM_FB_EV_REFUSED, &w, &r) == 0 && am_fb_rpi4_request_next(1u, H2, AM_FB_EV_REFUSED, &w, &r) == 0, "T-LADDER: (wide, any other rows) -> none (unreachable)");
        {   /* termination: from (wide, RW), every sequence of events gives at most three requests and then 0 */
            uint32_t seq, maxreq = 0u; int ok = 1;
            for (seq = 0; seq < 256u; seq++) {
                unsigned cw = 1u; uint32_t cr = RW, nreq = 1u, k;
                for (k = 0; k < 8u; k++) {
                    int ev = ((seq >> k) & 1u) ? AM_FB_EV_REFUSED : AM_FB_EV_UNDERGRANT;
                    unsigned nw; uint32_t nr;
                    if (!am_fb_rpi4_request_next(cw, cr, ev, &nw, &nr)) break;
                    cw = nw; cr = nr; nreq++;
                    if (nreq > 8u) { ok = 0; break; }
                }
                if (nreq > maxreq) maxreq = nreq;
            }
            /* R0579: A5 replaced this rule - rung 1 is A5's MID (A3's wide); from it the ladder still gives at most three requests, from the boot's WIDE rung (2) four */
        CHECK(ok && maxreq <= 3u, "T-LADDER: termination: from (rung 1 = MID, %u rows) any sequence of events gives at most three requests (max seen %u)", RW, maxreq);
        }
    }

    /* ---------------- T-FLIP5W ---------------- */
    {
        static fc_pub_t P; static fc_back_t B;
        uint32_t b, i, changed[5];
        am_display_sink_t s;
        mkfb(&fb, 16u, 672u, 512u, 2688u, 0, 0);
        fb.fc_nbuf = 5u; fb.fc_virt_h = 2560u; fb.flip_resp = 0x80000000u;
        for (b = 0; b < 5u; b++) { fb.flip_yoff = b * 512u; if (am_fb_rpi4_fc_shown(&fb) != b) break; }
        CHECK(b == 5u, "T-FLIP5W: fc_shown accepts y = k * 512 for k < 5");
        fb.flip_yoff = 5u * 512u;
        CHECK(am_fb_rpi4_fc_shown(&fb) == 0u, "T-FLIP5W: y = 5 * 512 gives 0");
        memset(mem(), 0xAA, 5u * 512u * 2688u);
        am_fb_rpi4_fc_start(&fb, 0u);
        CHECK(fb.fc_on == 1 && fb.fc.d == 1u && fb.fc.nbuf == 5u, "T-FLIP5W: start with shown 0 -> D = 1, nbuf 5");
        mkline(44u, 908u);
        s = am_fb_rpi4_sink(&fb); s.on_line(s.ctx, &line);
        for (b = 0; b < 5u; b++) { changed[b] = 0u; for (i = 0; i < 2u * 2688u; i++) if (mem()[(size_t)b * 512u * 2688u + i] != 0xAA) { changed[b] = 1u; break; } }
        CHECK(changed[1] && !changed[0] && !changed[2] && !changed[3] && !changed[4], "T-FLIP5W: the draw lands in D (buffer 1, offset 1 * 512 rows) and in no other buffer");
        {
            uint32_t xx, good = 1u;
            for (xx = 0; xx < 666u; xx++) if (*(volatile uint32_t *)(mem() + (size_t)1 * 512u * 2688u + (size_t)xx * 4u) != lut(colour[242u + xx])) good = 0;
            /* R0579: A5 replaced this rule - 666..671 are the tail, untouched until line 45 */
            for (xx = 666u; xx < 672u; xx++) if (*(volatile uint32_t *)(mem() + (size_t)1 * 512u * 2688u + (size_t)xx * 4u) != 0xAAAAAAAAu) good = 0;
            CHECK(good, "T-FLIP5W: buffer 1's row 0 holds columns 0..665 from the machine and 666..671 untouched (the tail) at pitch 2688 (R0579: A5 replaced this rule)");
        }
        CHECK(fb.fc_rows_after_marker[1] == 1u, "T-FLIP5W: the rows-after-marker counter counted the row in D");
        memset(&P, 0, sizeof P);
        atomic_store(&B.back, fc_pack(0u, 1u << 0));
        CHECK(fc0_cut(&fb.fc, &P, &B) == 1 && fb.fc.nclosing == 1u && fb.fc.closing[0] == 1u && fb.fc.d == 2u, "T-FLIP5W: the cut closes buffer 1; D moves to 2");
        am_fb_rpi4_fc_publish_closing(&fb, &P);
        CHECK(atomic_load(&P.head) == 1u && P.slot_idx[0] == 1u && fb.fc.nclosing == 0u, "T-FLIP5W: buffer 1 published (its clean covers 512 rows at the new pitch)");
    }
#endif

    /* ---------------- T-BOOT ---------------- */
    mkfb(&fb, 16u, 672u, 512u, PITCH_CAN, 0, 0);
    CHECK(strcmp(boot(&fb), WIDE_LINE) == 0, "T-BOOT: margin 16, geom_fallback 0: A3's wide form is A5's MID form for a 672 grant, byte for byte (R0579: A5 replaced this rule)");
    mkfb(&fb, 0u, 640u, 512u, 2560u, 0, 0);
    fb.geom_fallback = 2u; fb.geom_wide_virt_h = 2438u; fb.geom_wide_nbuf = 4u; fb.geom_wide_w = 672u;
#ifdef AM_CORES_FLIP
    fb.fc_virt_h = 2560u; fb.fc_nbuf = 5u; fb.fc_rerequest = 0u;
#endif
    /* R0579: A5 replaced this rule - the first cause is the WIDE (784) request's; with no second cause the STD rung was granted for the MID request (VA-6.2) */
    /* R0581: A6 replaced this rule - "; granted width=640, height=512, pitch=2560" for "; pitch=2560" (FH-6.2), here and in the four STD strings below */
    CHECK(strcmp(boot(&fb), HEAD_STD "the firmware granted virt_h=2438 for 784 x 512, 4 buffers; the firmware granted width=640 for the 672 x 512 request; granted width=640, height=512, pitch=2560" TAIL_INFORCE "\n") == 0,
          "T-BOOT: the short-grant form with the wide grant's digits (2438, 4) beside the in-force digits (2560, 5), byte for byte (R0579: A5 replaced this rule)");
    fb.geom_fallback = 1u;
    CHECK(strcmp(boot(&fb), HEAD_STD "the 784 x 512 request was refused; the firmware granted width=640 for the 672 x 512 request; granted width=640, height=512, pitch=2560" TAIL_INFORCE "\n") == 0,
          "T-BOOT: the refusal form, byte for byte (R0579: A5 replaced this rule)");
#ifdef AM_CORES_FLIP
    fb.fc_rerequest = 1u;
    CHECK(strcmp(boot(&fb), HEAD_STD "the 784 x 512 request was refused; the firmware granted width=640 for the 672 x 512 request; granted width=640, height=512, pitch=2560" TAIL_REREQ TAIL_INFORCE "\n") == 0,
          "T-BOOT: the tail names the request that was also refused (R0579: A5 replaced this rule)");
    fb.geom_fallback = 2u;
    {
        const char *b2 = boot(&fb);
        CHECK(strcmp(b2, HEAD_STD "the firmware granted virt_h=2438 for 784 x 512, 4 buffers; the firmware granted width=640 for the 672 x 512 request; granted width=640, height=512, pitch=2560" TAIL_REREQ TAIL_INFORCE "\n") == 0
              && strstr(b2, "the 784 x 512 request was refused") == NULL,   /* R0579: A5 replaced this rule */
              "T-BOOT: geom_fallback = 2 with fc_rerequest = 1 prints the short form with the second refusal in the tail, never the refusal form (Gate 2 C2.2)");
    }
    fb.fc_rerequest = 0u;
#endif
    mkfb(&fb, 0u, 660u, 512u, 2640u, 0, 0);
    CHECK(strcmp(boot(&fb), HEAD_STD "the firmware granted width=660 for the " FIRST_RQ " request; granted width=660, height=512, pitch=2640" TAIL_INF0 "\n") == 0   /* R0579: A5 replaced this rule; R0581: A6 replaced this rule (FIRST_RQ, the granted triple) */
          && strstr(boot(&fb), "840") == NULL,
          "T-BOOT: margin 0, geom_fallback 0, width 660 prints the narrow form and never the wide one (Gate 2 C2.3)");
    CHECK(strstr(boot(&fb), "machine data to period") == NULL, "T-BOOT: the narrow form carries no wide-form text");

    printf("test_presented_area: %s\n", fails ? "FAILURES" : "every case as declared");
    return fails ? 1 : 0;
}
