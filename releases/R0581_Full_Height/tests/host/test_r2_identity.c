/*
 * test_r2_identity.c - R0581 Gate 3 ROUND 2 (his "a: ratifico; Q-1 (b) alleggerisci; Q-2 compila (Recommended)": the lightening of core 0's draw, EVERY PIXEL
 * IDENTICAL; docs/gate3/round2_design.txt section 6, T-R2-ID). Model in force: Opus 5.5.
 * THE IDENTITY, DIFFERENTIAL: this program is built twice by run_r2_identity.sh - against round 1's driver (tests/host/r2/am_fb_rpi4_round1.c.txt, byte for byte
 * the am_fb_rpi4.c of dc27e438, its sha256 checked by the runner) and against the tree's src/hal/rpi4/am_fb_rpi4.c - std and flip with the cut. Each build draws
 * the SAME scripted fields through the REAL sink (am_fb_rpi4_sink's on_line) into a poisoned region and prints, after every field, one line with a 64-bit
 * FNV-1a digest of the whole region (every buffer row and a canary margin before and after it). The runner requires the two builds' lines equal, line by line.
 * Lines starting with '#' are the round-2 seam's report (how many rows took the quad path), excluded from the comparison and checked by the runner.
 * THE SCRIPT: geometries - the TALL frame 784 x 572 (pitch 3136), the 512 frame 784 x 512 (WIDE margin), MID 672 x 512, STD 640 x 512, the tall MID 672 x 572,
 * a narrow WIDE grant 700 x 572 (width below the 722 head columns), a short grant 784 x 400 (rows below the frame), a padded grant 800 x 580 (pitch 3200);
 * LACE clear and set, parity 0 and 1; the started mode (fc_on, buffer D = 2) and not (std builds have only the latter); alignment - base 4 KiB and the given
 * pitch (the quad path), base + 8 (8-aligned rows: round 1's loop), base + 4, and a pitch of 3,144 (16-aligned base, rows alternately 8-aligned: round 1's
 * loop on every row whose start is not 16-aligned); for each, field A long (vpos 0..312) with mixed units (908, 904, 912 and short rows) and field B short
 * (vpos 0..311) with other colours and units first + n for n = 0..11 (n mod 4 = 0..3), colour words with the high nibble set (the & 0x0FFF mask). A final group
 * draws single lines with n = 0..40 at every alignment. Field A also draws vpos 313 (past the frame) and vpos 0..28 (above the first line). The PRNG is a fixed xorshift: the script is the same in every build.
 * With -DR2_EXPECT (the round-2 build) the program also checks, per scenario, that the quad path ran exactly when every written row starts on a 16-byte
 * boundary and some row had n >= 4 (the seam counter, am_test_quads) - so the identity is not vacuously proved on round 1's loop alone.
 */
#define _POSIX_C_SOURCE 200112L   /* posix_memalign under -std=c17 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "am_fb_rpi4.h"
#include "fake_fw.h"

void uart0_puts(const char *s) { (void)s; }
unsigned long am_test_quads;   /* the round-2 seam (run_r2_identity.sh): incremented by each helper's quad return; stays 0 against round 1 */

static uint64_t g_rng = 0x9E3779B97F4A7C15ull;
static uint32_t rnd(void) { g_rng ^= g_rng << 13; g_rng ^= g_rng >> 7; g_rng ^= g_rng << 17; return (uint32_t)(g_rng >> 16); }

#define CANARY 8192u
#define REGION (3u * 600u * 3208u + 2u * CANARY + 64u)   /* three buffers (the started mode draws into D = 2) of the largest grant, pitch + 8 */
static uint8_t *g_mem;          /* 4 KiB-aligned */
static uint16_t g_col[4096];
static am_display_line_t g_line;
static int g_fail;

typedef struct { const char *name; uint32_t margin, width, height, pitch, tall; } geo_t;
static const geo_t GEO[] = {
    { "tall-784x572",   72u, 784u, 572u, 3136u, 1u },
    { "wide-784x512",   72u, 784u, 512u, 3136u, 0u },
    { "mid-672x512",    16u, 672u, 512u, 2688u, 0u },
    { "std-640x512",     0u, 640u, 512u, 2560u, 0u },
    { "tallmid-672x572", 16u, 672u, 572u, 2688u, 1u },
    { "narrow-700x572", 72u, 700u, 572u, 2800u, 1u },
    { "short-784x400",  72u, 784u, 400u, 3136u, 1u },
    { "padded-800x580", 72u, 800u, 580u, 3200u, 1u },
};
typedef struct { const char *name; uint32_t base_off; int pitch_plus8; } al_t;
static const al_t AL[] = { { "base4k", 0u, 0 }, { "base+8", 8u, 0 }, { "base+4", 4u, 0 }, { "pitch+8", 0u, 1 } };

static uint64_t digest(void)
{
    uint64_t h = 0xcbf29ce484222325ull;
    uint32_t i;
    for (i = 0; i < REGION; i++) { h ^= g_mem[i]; h *= 0x100000001b3ull; }
    return h;
}

static void mkfb(am_fb_rpi4_t *fb, const geo_t *g, const al_t *a, unsigned lace, unsigned parity, int started)
{
    memset(fb, 0, sizeof *fb);
    fb->base = (volatile uint32_t *)(void *)(g_mem + CANARY + a->base_off);
    fb->pitch = g->pitch + (a->pitch_plus8 ? 8u : 0u);
    fb->width = g->width; fb->height = g->height; fb->depth = 32u; fb->ready = 1;
    fb->margin_periods = g->margin; fb->lace = lace; fb->field_parity = parity; fb->tall = g->tall;
    fb->double_buffered = 1; fb->virt_height = 2u * g->height;
#ifdef AM_CORES_FLIP
    if (started) { fb->fc_on = 1; fb->fc.d = 2u; }
#else
    (void)started;
#endif
}

static uint32_t pick_units(uint32_t w, int mode)
{
    uint32_t r = rnd() % 16u;
    if (mode == 1) return 186u + (w % 12u);                 /* field B: n = 0..11 on the WIDE margin, so n mod 4 = 0..3 */
    if (r < 9u) return 908u;
    if (r < 11u) return 904u;
    if (r < 13u) return 912u;
    return rnd() % 1000u;                                   /* short rows, units below first too */
}

static void draw_line(am_fb_rpi4_t *fb, uint32_t vpos, uint32_t units)
{
    uint32_t u;
    for (u = 0; u < 4096u; u++) g_col[u] = (uint16_t)rnd();   /* the high nibble set at random: the 0x0FFF mask is exercised */
    memset(&g_line, 0, sizeof g_line);
    g_line.colour = g_col; g_line.vpos = (uint16_t)vpos; g_line.units = (uint16_t)units;
    am_display_sink_t s = am_fb_rpi4_sink(fb);
    s.on_line(s.ctx, &g_line);
}

/* does any row this scenario writes start on a 16-byte boundary? (the quad path's condition, for R2_EXPECT) */
static int rows16(const am_fb_rpi4_t *fb)
{
    return (((uintptr_t)fb->base | (uintptr_t)fb->pitch) & 15u) == 0u;
}

static void scenario(const geo_t *g, const al_t *a, unsigned lace, unsigned parity, int started)
{
    am_fb_rpi4_t fb;
    unsigned long q0 = am_test_quads;
    uint32_t w;
    int any16 = 0;
    memset(g_mem, 0xAA, REGION);
    mkfb(&fb, g, a, lace, parity, started);
    for (w = 0; w <= 313u; w++) draw_line(&fb, w, pick_units(w, 0));                 /* field A: long, and vpos 313 (no row: ignored); 311 blacks (FH-2.3b) */
    printf("%s %s lace=%u parity=%u started=%d A %016llx\n", g->name, a->name, lace, parity, started, (unsigned long long)digest());
    fb.field_parity = parity ^ 1u;
    for (w = 0; w <= 311u; w++) draw_line(&fb, w, pick_units(w, 1));                 /* field B: short, n = 0..11 */
    printf("%s %s lace=%u parity=%u started=%d B %016llx\n", g->name, a->name, lace, parity, started, (unsigned long long)digest());
    any16 = rows16(&fb);
    /* pitch+8 makes every second row 16-aligned: the quad path runs on those (LACE clear needs BOTH rows aligned, so never there) */
    if (a->pitch_plus8 && lace) any16 = 1;
    printf("# quads %s %s lace=%u parity=%u started=%d %lu rows16=%d\n", g->name, a->name, lace, parity, started, am_test_quads - q0, any16);
#ifdef R2_EXPECT
    if ((am_test_quads - q0 > 0u) != (any16 != 0)) {
        printf("# [FAIL] quad path %s where rows16=%d (%s %s lace=%u)\n", (am_test_quads - q0) ? "taken" : "not taken", any16, g->name, a->name, lace);
        g_fail++;
    }
#endif
}

int main(void)
{
    am_fb_rpi4_t init;
    size_t gi, ai;
    unsigned lace, parity;
    int started, n, k;
    if (fw_map()) return 2;
    { fw_step_t st[1] = { { FW_GRANT, 784u, 572u, 3000u } }; fw_reset(st, 1); if (am_fb_rpi4_init(&init)) { printf("init failed\n"); return 2; } }   /* the LUT */
    if (posix_memalign((void **)&g_mem, 4096u, REGION)) return 2;
    for (gi = 0; gi < sizeof GEO / sizeof GEO[0]; gi++)
        for (ai = 0; ai < sizeof AL / sizeof AL[0]; ai++)
            for (lace = 0; lace < 2u; lace++)
                for (parity = 0; parity < (lace ? 2u : 1u); parity++)
#ifdef AM_CORES_FLIP
                    for (started = 0; started < 2; started++)
#else
                    for (started = 0; started < 1; started++)
#endif
                        scenario(&GEO[gi], &AL[ai], lace, parity, started);
    /* single lines, n = 0..40, every alignment, both LACE values: the remainder after the quads at every n mod 4 */
    for (ai = 0; ai < sizeof AL / sizeof AL[0]; ai++)
        for (lace = 0; lace < 2u; lace++) {
            am_fb_rpi4_t fb;
            memset(g_mem, 0xAA, REGION);
            mkfb(&fb, &GEO[0], &AL[ai], lace, 1u, 0);
            for (n = 0; n <= 40; n++)
                for (k = 0; k < 3; k++) draw_line(&fb, 29u + (uint32_t)(n * 3 + k) % 284u, 186u + (uint32_t)n);
            printf("single %s lace=%u %016llx\n", AL[ai].name, lace, (unsigned long long)digest());
        }
    printf("# quads total %lu\n", am_test_quads);
    printf("# r2_identity: %s\n", g_fail ? "FAIL" : "done");
    return g_fail ? 1 : 0;
}
