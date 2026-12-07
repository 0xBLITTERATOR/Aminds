/*
 * test_hash_fh.c - R0581 Gate 3 (ADR-0058 A6, RATIFIED by Francesco 2026-12-06, "a: ratifico; Q-1 (b) alleggerisci; Q-2 compila (Recommended)";
 * specs/full_height.txt revision 3, section 3, T-THASH; FH-2.1): THE BOARD ORACLE'S COMPARED QUANTITY IS INDEPENDENT OF THE VERTICAL MODE. Model in force:
 * Opus 5.5. The REAL am_fb_rpi4.c built with -DAM_CORES_FRAME_HASH -DAM_CORES_FLIP (scratch copy, common_fh.sh) and the REAL board_hash.c (R0579's
 * test_hash_va.c harness shape, reused by copy here; R0542's test_bf_e2e.c was NOT the harness that ran): the same full field (vpos 0..312) through the
 * shipped sink at tall = 0 (784 x 512) and tall = 1 (784 x 572), and at the three margins on the tall frame, gives the same bh_frame_row fold, because
 * fb_on_line's FIRST statement (the hash tap) folds every delivered row before the ready test, the vertical window and the tail/head/black steps. The rows
 * w = 0..28 (above the tall frame) and w = 313-class rows (a hand-built vpos 313, past every frame) still fold: leaving them out, or adding them, changes it.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "am_fb_rpi4.h"
#include "board_hash.h"
#include "fake_fw.h"

static char out[8192]; static size_t outn;
void uart0_putc(char c) { if (outn + 1 < sizeof out) out[outn++] = c; }
void uart0_puts(const char *s) { (void)s; }
uint32_t uart0_tx_room(void) { return 1u << 20; }
uint32_t uart0_tx_drain(void) { return 0u; }
void uart0_tx_flush(void) {}

static int fails;
#define CHECK(c, ...) do { if (c) { printf("  [PASS] "); } else { printf("  [FAIL] "); fails++; } printf(__VA_ARGS__); printf("\n"); } while (0)

static uint16_t colour[4096];
static uint32_t seed;
static uint32_t rnd(void) { seed = seed * 1664525u + 1013904223u; return seed >> 8; }

/* one field (rows 0..nrows-1, skipping [skip0, skip1)) through a fresh fb; returns the [BF] line's hash and row-count fields */
static void run(uint32_t margin, uint32_t width, uint32_t height, uint32_t tall, uint32_t nrows, uint32_t skip0, uint32_t skip1, char *dst, size_t cap)
{
    am_fb_rpi4_t fb; am_display_sink_t s; am_display_line_t line; uint32_t w, u;
    char *p;
    memset(&fb, 0, sizeof fb);
    fb.base = (volatile uint32_t *)(uintptr_t)(FW_BASE + (1u << 20)); fb.pitch = width * 4u; fb.width = width; fb.height = height; fb.ready = 1; fb.margin_periods = margin;
    fb.double_buffered = 1; fb.virt_height = 2u * height; fb.tall = tall;
    s = am_fb_rpi4_sink(&fb);
    seed = 777u;
    for (w = 0; w < nrows; w++) {
        for (u = 0; u < 4096u; u++) colour[u] = (uint16_t)(rnd() & 0x0FFFu);
        if (w >= skip0 && w < skip1) continue;
        memset(&line, 0, sizeof line); line.colour = colour; line.vpos = (uint16_t)w; line.units = 908u;
        s.on_line(s.ctx, &line);
    }
    s.on_frame(s.ctx);
    outn = 0; memset(out, 0, sizeof out);
    if (bh_frame_pending()) { bh_frame_emit(); bh_drain(); }
    out[outn] = 0;
    dst[0] = 0;
    p = strstr(out, "[BF] ");
    if (p) {   /* "[BF] <n> <hash> <lines> <check>": keep fields 3 and 4 */
        char *a = p; unsigned k = 0;
        while (*a && k < 2) { if (*a == ' ') k++; a++; }
        { char *b = a; unsigned k2 = 0; while (*b && k2 < 2) { if (*b == ' ') k2++; b++; } snprintf(dst, cap, "%.*s", (int)(b - a - 1), a); }
    }
}

int main(void)
{
    char a[128], b[128], c[128], d[128], e[128], f[128], g[128];
    printf("=== R0581 test_hash_fh: the frame hash is taken before the vertical window's steps (ADR-0058 A6, FH-2.1) ===\n");
    if (fw_map() != 0) return 1;
    run(72u, 784u, 512u, 0u, 313u, 999u, 999u, a, sizeof a);
    run(72u, 784u, 572u, 1u, 313u, 999u, 999u, b, sizeof b);
    run(16u, 672u, 572u, 1u, 313u, 999u, 999u, c, sizeof c);
    run(0u, 640u, 572u, 1u, 313u, 999u, 999u, d, sizeof d);
    printf("         tall 0, margin 72: [%s]\n         tall 1, margin 72: [%s]\n         tall 1, margin 16: [%s]\n         tall 1, margin  0: [%s]\n", a, b, c, d);
    CHECK(a[0] != 0 && strcmp(a, b) == 0, "T-THASH: the same 313 rows give the same bh_frame_row fold (hash and row count) at tall = 0 and tall = 1");
    CHECK(strcmp(b, c) == 0 && strcmp(b, d) == 0, "T-THASH: and at the three margins on the tall frame");
    run(72u, 784u, 572u, 1u, 313u, 0u, 29u, e, sizeof e);
    printf("         tall, without w=0..28: [%s]\n", e);
    CHECK(e[0] != 0 && strcmp(b, e) != 0, "T-THASH: w = 0..28 still fold on the tall frame (leaving them out changes the fold)");
    run(72u, 784u, 572u, 1u, 314u, 999u, 999u, f, sizeof f);
    run(72u, 784u, 512u, 0u, 314u, 999u, 999u, g, sizeof g);
    printf("         tall, with a vpos 313 row: [%s]\n         512, with a vpos 313 row: [%s]\n", f, g);
    CHECK(f[0] != 0 && strcmp(b, f) != 0 && strcmp(f, g) == 0, "T-THASH: a 313-class row (vpos 313, past every frame) folds, at tall = 1 as at tall = 0");
    printf("test_hash_fh: %s\n", fails ? "FAILURES" : "every case as declared");
    return fails ? 1 : 0;
}
