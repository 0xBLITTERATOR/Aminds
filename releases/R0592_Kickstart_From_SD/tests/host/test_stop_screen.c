/*
 * test_stop_screen.c - R0592 AT-5 (spec KS-8.3, KS-8.4, KS-13 AT-5): the stop screen's geometry over every grant the images use, on the host.
 *   (a) the pure renderer am_stop_screen_render drawn into a buffer whose rows are laid out with the firmware's pitch (which may exceed 4 * width),
 *       compared pixel by pixel with an INDEPENDENT per-pixel reference written here (a different structure from the renderer's), plus the geometry
 *       numbers recomputed from the spec's text, a canary proof that nothing outside the half (below it, in the other half, past the width inside the
 *       pitch) is written, the colour census, and the logo region equal to am_splash_logo;
 *   (b) the board's wrapper am_fb_rpi4_stop_screen, whose text is extracted from src/hal/rpi4/am_fb_rpi4.c by check_stop_screen.sh (WRAP_INC) and compiled
 *       here against fakes of am_fb_rpi4_flip / am_fb_rpi4_flush: it presents the half it drew (grants of 5 buffers; the single-buffer
 *       fall-back flushes and never flips; a not-ready framebuffer does nothing).
 * A line is never wrapped: a line longer than the width is clipped (checked with a synthetic over-wide line).
 */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "am_fb_rpi4.h"
#include "am_stop_screen.h"
#include "am_kickstart_rom.h"
#include "am_splash_logo.h"
#include "am_menu_font.h"

static int g_checks, g_fail;
#define CHECK(c, ...) do { g_checks++; if (!(c)) { g_fail++; printf("  [FAIL] %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

#define CANARY 0xC0FFEE11u
#define NBUF 5u

/* fakes of the two presentation calls the wrapper uses */
static int g_flips, g_flushes;
static unsigned g_flip_parity;
static const uint32_t *g_probe_base;     /* what the fakes look at, at the moment of the call */
static uint32_t g_probe_pitch, g_probe_width, g_probe_height;
static int g_drawn_at_flip;                /* the flipped half was drawn when flip was called (a logo-region pixel is no longer the canary) */
static int g_drawn_at_flush;
void am_fb_rpi4_flip(am_fb_rpi4_t *fb, unsigned parity)
{
    uint32_t y0 = g_probe_height / 8u + 10u, x0 = (g_probe_width - AM_SPLASH_LOGO_W) / 2u + 200u;
    const uint32_t *row = (const uint32_t *)((const uint8_t *)g_probe_base + (size_t)(parity * g_probe_height + y0) * g_probe_pitch);
    (void)fb;
    g_flips++;
    g_flip_parity = parity;
    g_drawn_at_flip = (row[x0] != CANARY);
}
void am_fb_rpi4_flush(const am_fb_rpi4_t *fb)
{
    (void)fb;
    g_flushes++;
    g_drawn_at_flush = (g_probe_base[0] == AM_STOP_SCREEN_COLOUR_BG);
}
#include WRAP_INC

typedef struct { const char *name; uint32_t w, h, pitch_extra; } geo_t;

static uint32_t *g_buf;

static uint32_t *px(const geo_t *g, uint32_t row, uint32_t x)
{
    uint32_t pitch = 4u * g->w + g->pitch_extra;
    return (uint32_t *)((uint8_t *)g_buf + (size_t)row * pitch) + x;
}

/* the independent reference: the colour the spec says pixel (x, y) of the half has */
static uint32_t expect_px(const geo_t *g, const char *const *lines, const uint8_t *acc, unsigned n, uint32_t longest, uint32_t x, uint32_t y)
{
    uint32_t top = g->h / 8u;
    uint32_t lx = g->w > 450u ? (g->w - 450u) / 2u : 0u;
    uint32_t tx = g->w > 16u * longest ? (g->w - 16u * longest) / 2u : 0u;
    uint32_t first = top + 120u + 32u;

    if (y >= top && y < top + 120u && x >= lx && x < lx + 450u) {
        return am_splash_logo_palette[am_splash_logo[(y - top) * 450u + (x - lx)] & 7u];
    }
    if (y >= first && n > 0u) {
        uint32_t rel = y - first, l = rel / 24u, r = rel % 24u;
        if (l < n && r < 16u && x >= tx) {
            uint32_t c = (x - tx) / 16u, gx = ((x - tx) % 16u) / 2u, gy = r / 2u;
            if (c < strlen(lines[l])) {
                const uint8_t *gl = am_menu_font_glyph((uint8_t)lines[l][c]);
                if (gl[gy] & (0x80u >> gx)) {
                    return (acc != NULL && acc[l]) ? 0x00EE4466u : 0x00EEEEFFu;
                }
            }
        }
    }
    return 0x00000022u;
}

static void run_case(const geo_t *g, const char *label, const char *const *lines, const uint8_t *acc, unsigned n, unsigned parity)
{
    uint32_t pitch = 4u * g->w + g->pitch_extra;
    size_t words = (size_t)NBUF * g->h * pitch / 4u, i;
    uint32_t longest = 0u, x, y, bad = 0u, outside = 0u, census_bad = 0u;
    unsigned l;
    uint32_t logo_bad = 0u;

    for (l = 0u; l < n; l++) { uint32_t k = (uint32_t)strlen(lines[l]); if (k > longest) longest = k; }
    for (i = 0u; i < words; i++) g_buf[i] = CANARY;
    am_stop_screen_render((volatile uint32_t *)g_buf, pitch, g->w, g->h, parity, lines, acc, n);

    /* geometry numbers, recomputed from the spec's text */
    CHECK(am_stop_screen_top(g->h) == g->h / 8u, "%s %s: top", g->name, label);
    CHECK(am_stop_screen_logo_x(g->w) == (g->w - 450u) / 2u, "%s %s: logo x", g->name, label);
    CHECK(am_stop_screen_text_x(g->w, longest) == (g->w > 16u * longest ? (g->w - 16u * longest) / 2u : 0u), "%s %s: text x", g->name, label);
    for (l = 0u; l < n; l++) {
        CHECK(am_stop_screen_text_row(g->h, l) == g->h / 8u + 120u + 32u + 24u * l, "%s %s: text row %u", g->name, label, l);
        if (n <= AM_KSROM_MAX_LINES && longest <= 38u) {
            CHECK(g->h / 8u + 120u + 32u + 24u * l + 16u <= g->h, "%s %s: line %u's last row is inside the height %u", g->name, label, l, g->h);
        }
    }
    for (y = 0u; y < g->h; y++) {
        for (x = 0u; x < g->w; x++) {
            uint32_t got = *px(g, parity * g->h + y, x), want = expect_px(g, lines, acc, n, longest, x, y);
            if (got != want) { if (bad++ < 3u) printf("    pixel (%u,%u): got %08x want %08x\n", x, y, got, want); }
            if (got != 0x00000022u && got != 0x00EEEEFFu && got != 0x00EE4466u) {
                uint32_t k; int in_pal = 0;
                for (k = 0u; k < 8u; k++) if (got == am_splash_logo_palette[k]) in_pal = 1;
                if (!in_pal) census_bad++;
            }
        }
    }
    CHECK(bad == 0u, "%s %s: %u pixels differ from the reference", g->name, label, bad);
    CHECK(census_bad == 0u, "%s %s: %u pixels of a colour outside {screen, text, headline, logo palette}", g->name, label, census_bad);
    /* the logo region equals am_splash_logo exactly (when it fits) */
    if (g->w >= 450u) {
        uint32_t top = g->h / 8u, lx = (g->w - 450u) / 2u;
        for (y = 0u; y < 120u; y++) for (x = 0u; x < 450u; x++)
            if (*px(g, parity * g->h + top + y, lx + x) != am_splash_logo_palette[am_splash_logo[y * 450u + x] & 7u]) logo_bad++;
        CHECK(logo_bad == 0u, "%s %s: the logo differs from am_splash_logo in %u pixels", g->name, label, logo_bad);
    }
    /* nothing outside the half: every other row, and every word past the width inside the pitch, is still the canary */
    for (y = 0u; y < NBUF * g->h; y++) {
        int in_half = (y >= parity * g->h && y < (parity + 1u) * g->h);
        for (x = in_half ? g->w : 0u; x < pitch / 4u; x++) if (*px(g, y, x) != CANARY) outside++;
    }
    CHECK(outside == 0u, "%s %s: %u words written outside the half (other half, buffers 2..%u, or past the width)", g->name, label, outside, NBUF - 1u);
}

static void run_wrapper(const geo_t *g)
{
    uint32_t pitch = 4u * g->w + g->pitch_extra;
    static const char *const lines[3] = { "STOPPED", "second line", "third" };
    static const uint8_t acc[3] = { 1u, 0u, 0u };
    am_fb_rpi4_t fb;
    size_t words = (size_t)NBUF * g->h * pitch / 4u, i;
    unsigned p;

    for (p = 0u; p < 2u; p++) {   /* double-buffered: the half it draws is the half it presents */
        for (i = 0u; i < words; i++) g_buf[i] = CANARY;
        memset(&fb, 0, sizeof fb);
        fb.base = (volatile uint32_t *)g_buf; fb.pitch = pitch; fb.width = g->w; fb.height = g->h; fb.ready = 1; fb.double_buffered = 1; fb.back_parity = p;
        g_probe_base = g_buf; g_probe_pitch = pitch; g_probe_width = g->w; g_probe_height = g->h;
        g_flips = g_flushes = 0; g_flip_parity = 9u; g_drawn_at_flip = 0;
        am_fb_rpi4_stop_screen(&fb, lines, acc, 3u);
        CHECK(g_flips == 1 && g_flushes == 0, "%s wrapper p%u: one flip, no flush (flips %d flushes %d)", g->name, p, g_flips, g_flushes);
        CHECK(g_flip_parity == p, "%s wrapper: presented half %u, drew half %u", g->name, g_flip_parity, p);
        CHECK(g_drawn_at_flip, "%s wrapper p%u: the presented half was not drawn when flip was called", g->name, p);
        CHECK(*px(g, (1u - p) * g->h + 5u, 5u) == CANARY, "%s wrapper p%u: the other half was touched", g->name, p);
        CHECK(*px(g, p * g->h + 5u, 5u) == AM_STOP_SCREEN_COLOUR_BG, "%s wrapper p%u: the drawn half's corner is not the screen colour", g->name, p);
    }
    /* single buffer: draws into the one buffer, flushes, never flips; back_parity is ignored */
    for (i = 0u; i < words; i++) g_buf[i] = CANARY;
    memset(&fb, 0, sizeof fb);
    fb.base = (volatile uint32_t *)g_buf; fb.pitch = pitch; fb.width = g->w; fb.height = g->h; fb.ready = 1; fb.double_buffered = 0; fb.back_parity = 1u;
    g_flips = g_flushes = 0; g_drawn_at_flush = 0;
    am_fb_rpi4_stop_screen(&fb, lines, acc, 3u);
    CHECK(g_flips == 0 && g_flushes == 1, "%s single-buffer: flush once, no flip (flips %d flushes %d)", g->name, g_flips, g_flushes);
    CHECK(g_drawn_at_flush, "%s single-buffer: drawn into the first buffer before the flush", g->name);
    CHECK(*px(g, g->h + 5u, 5u) == CANARY, "%s single-buffer: the second half was touched", g->name);
    /* not ready / NULL: nothing happens */
    for (i = 0u; i < words; i++) g_buf[i] = CANARY;
    fb.ready = 0; g_flips = g_flushes = 0;
    am_fb_rpi4_stop_screen(&fb, lines, acc, 3u);
    am_fb_rpi4_stop_screen(NULL, lines, acc, 3u);
    CHECK(g_flips == 0 && g_flushes == 0 && g_buf[0] == CANARY, "%s not ready / NULL: no draw, no present", g->name);
}

int main(void)
{
    const geo_t geos[] = {
        { "STD 640x512",   AM_FB_RPI4_REQ_WIDTH_STD, AM_FB_RPI4_REQ_HEIGHT,  0u },
        { "STD pitch+256", AM_FB_RPI4_REQ_WIDTH_STD, AM_FB_RPI4_REQ_HEIGHT,  256u },
        { "MID",           AM_FB_RPI4_REQ_WIDTH_MID, AM_FB_RPI4_REQ_HEIGHT,  0u },
        { "WIDE (REQ)",    AM_FB_RPI4_REQ_WIDTH,     AM_FB_RPI4_REQ_HEIGHT,  64u },
        { "WIDE 908x512",  908u,                     512u,                   0u },
        { "TALL 572",      AM_FB_RPI4_REQ_WIDTH,     AM_FB_RPI4_TALL_HEIGHT, 0u },
        { "TALL STD",      AM_FB_RPI4_REQ_WIDTH_STD, AM_FB_RPI4_TALL_HEIGHT, 128u },
    };
    char msg[AM_KSROM_MAX_LINES][AM_KSROM_LINE_MAX];
    char worst[AM_KSROM_MAX_LINES][AM_KSROM_LINE_MAX];
    const char *lp[AM_KSROM_MAX_LINES];
    uint8_t acc[AM_KSROM_MAX_LINES];
    char overwide[160];
    size_t g, k;
    unsigned kind, l, nl;
    uint32_t sizes[2] = { 0u, 12345u };

    CHECK(AM_FB_RPI4_REQ_HEIGHT == 512u && AM_FB_RPI4_TALL_HEIGHT == 572u && AM_FB_RPI4_REQ_WIDTH_STD == 640u, "the grants' constants are the spec's");
    CHECK(AM_KSROM_MAX_ENTRIES == 8u && AM_KSROM_MAX_LINES == 11u && AM_KSROM_TEXT_MAX == 38u, "the message bounds are the spec's");
    g_buf = malloc((size_t)NBUF * 572u * (4u * 1000u + 512u));
    if (g_buf == NULL) { printf("out of memory\n"); return 2; }

    for (g = 0u; g < sizeof geos / sizeof geos[0]; g++) {
        for (kind = 0u; kind < AM_KSROM_MSG_COUNT; kind++) {   /* all five message sets as the board prints them */
            for (k = 0u; k < 2u; k++) {
                nl = am_ksrom_message(kind, sizes[k], msg);
                CHECK(nl >= 1u && nl <= AM_KSROM_MAX_LINES, "kind %u: %u lines", kind, nl);
                for (l = 0u; l < nl; l++) { lp[l] = msg[l]; acc[l] = (l == 0u); }
                run_case(&geos[g], "message", lp, acc, nl, (unsigned)k);
                if (kind != AM_KSROM_MSG_SIZE) break;
            }
        }
        /* the worst case by hand: AM_KSROM_MAX_LINES lines of AM_KSROM_TEXT_MAX of the widest glyph */
        for (l = 0u; l < AM_KSROM_MAX_LINES; l++) { memset(worst[l], 'W', AM_KSROM_TEXT_MAX); worst[l][AM_KSROM_TEXT_MAX] = '\0'; lp[l] = worst[l]; acc[l] = (l == 0u); }
        run_case(&geos[g], "worst 11x38", lp, acc, AM_KSROM_MAX_LINES, 1u);
        run_case(&geos[g], "no accent array", lp, NULL, 3u, 0u);
        run_case(&geos[g], "no lines", lp, NULL, 0u, 1u);
        /* a line wider than the screen is clipped, never wrapped (the reference clips) */
        memset(overwide, 'M', sizeof overwide - 1u); overwide[sizeof overwide - 1u] = '\0';
        lp[0] = overwide; lp[1] = "short";
        run_case(&geos[g], "over-wide line clipped", lp, NULL, 2u, 0u);
        {   /* more lines than the height holds: the row clip is the only thing between the text and the other half */
            const char *many[24];
            for (l = 0u; l < 24u; l++) many[l] = "MMMM";
            run_case(&geos[g], "24 lines clipped at the height", many, NULL, 24u, 0u);
        }
        run_wrapper(&geos[g]);
    }
    free(g_buf);
    printf("=== %d checks, %d failures ===\n", g_checks, g_fail);
    return g_fail ? 1 : 0;
}
