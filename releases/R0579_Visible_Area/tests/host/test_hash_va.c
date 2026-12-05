/*
 * test_hash_va.c - R0579 Gate 3 (ADR-0058 A5; specs/visible_area.txt 3, T-HASH; VA-2.4): THE BOARD ORACLE'S COMPARED QUANTITY IS INDEPENDENT OF THE
 * RECTANGLE. Model in force: Opus 5.5. The REAL am_fb_rpi4.c built with -DAM_CORES_FRAME_HASH -DAM_CORES_FLIP (scratch copy, common.sh) and the REAL
 * board_hash.c (R0550's test_hash_unchanged.c harness shape, reused by copy here: four uart0 functions of its own; R0542's test_bf_e2e.c was NOT the
 * harness that ran): the same full field (vpos 0..311) through the shipped sink at the WIDE margin (784), 16 (672) and 0 (640) gives the same
 * bh_frame_row fold, because fb_on_line's FIRST statement (the hash tap) folds every delivered row before the ready test, the window guard and the
 * tail/head steps. The rows w = 300 and w = 0..43 still fold: leaving either out changes the fold; a driver not ready (fb->ready = 0) folds the same.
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

/* one field through a fresh fb at the given margin, skipping rows [skip0, skip1); returns the [BF] line's hash and row-count fields */
static int g_ready = 1;
static void run(uint32_t margin, uint32_t width, uint32_t skip0, uint32_t skip1, char *dst, size_t cap)
{
    am_fb_rpi4_t fb; am_display_sink_t s; am_display_line_t line; uint32_t w, u;
    char *p;
    memset(&fb, 0, sizeof fb);
    fb.base = (volatile uint32_t *)(uintptr_t)(FW_BASE + (1u << 20)); fb.pitch = width * 4u; fb.width = width; fb.height = 512u; fb.ready = g_ready; fb.margin_periods = margin;
    fb.double_buffered = 1; fb.virt_height = 1024u;
    s = am_fb_rpi4_sink(&fb);
    seed = 777u;
    for (w = 0; w < 312u; w++) {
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
    char a[128], b[128], c[128], d[128], e[128];
    printf("=== R0579 test_hash_va: the frame hash is taken before the rectangle's steps (ADR-0058 A5, VA-2.4) ===\n");
    if (fw_map() != 0) return 1;
    run(72u, 784u, 999u, 999u, a, sizeof a);
    run(16u, 672u, 999u, 999u, b, sizeof b);
    run(0u, 640u, 999u, 999u, c, sizeof c);
    printf("         margin 72: [%s]\n         margin 16: [%s]\n         margin  0: [%s]\n", a, b, c);
    CHECK(a[0] != 0 && strcmp(a, b) == 0 && strcmp(a, c) == 0, "T-HASH: the same 312 rows give the same bh_frame_row fold (hash and row count) at margins 72, 16 and 0");
    run(72u, 784u, 300u, 301u, d, sizeof d);
    run(72u, 784u, 0u, 44u, e, sizeof e);
    printf("         without w=300: [%s]\n         without w=0..43: [%s]\n", d, e);
    CHECK(d[0] != 0 && strcmp(a, d) != 0, "T-HASH: w = 300 still folds (leaving it out changes the fold)");
    CHECK(e[0] != 0 && strcmp(a, e) != 0, "T-HASH: w = 0..43 still fold (leaving them out changes the fold)");
    {
        char r0[128];
        g_ready = 0; run(72u, 784u, 999u, 999u, r0, sizeof r0); g_ready = 1;
        printf("         not ready: [%s]\n", r0);
        CHECK(r0[0] != 0 && strcmp(a, r0) == 0, "T-HASH: a driver not ready folds the same rows (the tap precedes the ready test)");
    }
    printf("test_hash_va: %s\n", fails ? "FAILURES" : "every case as declared");
    return fails ? 1 : 0;
}
