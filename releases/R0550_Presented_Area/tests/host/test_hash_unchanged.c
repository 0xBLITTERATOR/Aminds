/*
 * test_hash_unchanged.c - R0550 Gate 3 (ADR-0058 A3.6; specs/presented_area.md 2, T-HASH): THE BOARD ORACLE'S COMPARED QUANTITY IS INDEPENDENT OF THE
 * RECTANGLE. Model in force: Sonnet 5.5. The REAL am_fb_rpi4.c built with -DAM_CORES_FRAME_HASH (scratch copy, common.sh's substitutions) and the REAL
 * board_hash.c: the same 20 lines through the shipped sink at margin 16 and at margin 0 give the same bh_frame_row fold, because fb_on_line's FIRST
 * statement (the hash tap) folds every delivered row before the ready test and before any crop. Harness: this file, linking board_hash.c with four
 * uart0 functions of its own (R0535's test_board_method does the same); R0542's test_bf_e2e.c was not needed.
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
static uint32_t seed = 777u;
static uint32_t rnd(void) { seed = seed * 1664525u + 1013904223u; return seed >> 8; }

/* runs 20 lines through a fresh fb at the given margin; returns the [BF] line's "hash lines" fields (the ordinal and the check differ run to run) */
static void run(uint32_t margin, uint32_t width, char *dst, size_t cap)
{
    static const uint32_t unitsv[4] = { 908u, 700u, 242u, 100u };
    am_fb_rpi4_t fb; am_display_sink_t s; am_display_line_t line; uint32_t ln, u;
    char *p, *q; unsigned sp = 0;
    memset(&fb, 0, sizeof fb);
    fb.base = (volatile uint32_t *)(uintptr_t)(FW_BASE + (1u << 20)); fb.pitch = width * 4u; fb.width = width; fb.height = 512u; fb.ready = 1; fb.margin_periods = margin;
    fb.double_buffered = 1; fb.virt_height = 1024u;
    s = am_fb_rpi4_sink(&fb);
    seed = 777u;
    for (ln = 0; ln < 20u; ln++) {
        uint32_t vpos = 30u + rnd() % 290u, units = unitsv[rnd() & 3u];
        for (u = 0; u < 4096u; u++) colour[u] = (uint16_t)(rnd() & 0x0FFFu);
        memset(&line, 0, sizeof line); line.colour = colour; line.vpos = (uint16_t)vpos; line.units = (uint16_t)units;
        s.on_line(s.ctx, &line);
    }
    s.on_frame(s.ctx);
    outn = 0; memset(out, 0, sizeof out);
    if (bh_frame_pending()) { bh_frame_emit(); bh_drain(); }
    out[outn] = 0;
    /* "[BF] <n> <hash> <lines> <check>": keep fields 3 and 4 */
    p = strstr(out, "[BF] ");
    dst[0] = 0;
    if (p) {
        for (q = p; *q && *q != '\r' && *q != '\n'; q++) {
            if (*q == ' ') sp++;
        }
        {   /* copy hash and lines */
            char *a = p; unsigned k = 0;
            while (*a && k < 2) { if (*a == ' ') k++; a++; }
            { char *b = a; unsigned k2 = 0; while (*b && k2 < 2) { if (*b == ' ') k2++; b++; } snprintf(dst, cap, "%.*s", (int)(b - a - 1), a); }
        }
    }
    (void)sp;
}

int main(void)
{
    char a[128], b[128];
    printf("=== R0550 test_hash_unchanged: the frame hash is taken before the crop (ADR-0058 A3.6) ===\n");
    if (fw_map() != 0) return 1;
    run(16u, 672u, a, sizeof a);
    run(0u, 640u, b, sizeof b);
    printf("         margin 16: [%s]\n         margin  0: [%s]\n", a, b);
    CHECK(a[0] != 0 && strcmp(a, b) == 0, "T-HASH: the same 20 lines give the same bh_frame_row fold (hash and row count) at margin 16 and at margin 0");
    printf("test_hash_unchanged: %s\n", fails ? "FAILURES" : "every case as declared");
    return fails ? 1 : 0;
}
