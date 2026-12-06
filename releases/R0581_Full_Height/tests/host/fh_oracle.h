/*
 * fh_oracle.h - R0581 Gate 3 (ADR-0058 Amendment A6, RATIFIED by Francesco 2026-12-06, "a: ratifico; Q-1 (b) alleggerisci; Q-2 compila (Recommended)";
 * specs/full_height.txt revision 3, section 3). Model in force: Opus 5.5.
 * THE ORACLE shared by test_full_height.c, test_fh_panel.c, test_clean_fh.c and test_det_fh.c: what the arrival of a row writes, by the specification's TEXT
 * (FH-2.1 .. FH-2.4, FH-2.3b, FH-2.7; R0579's VA-2.1 .. VA-2.4; A2.D1; tables 0.1, 0.2), per column, with the numbers spelled as the spec's literals - NOT
 * through the driver's helpers. The includer defines uart0_puts and includes am_fb_rpi4.h and R0550's fake_fw.h first.
 *   the 512 frame: lines 44..299; row w writes line w-1's tail (w in 45..300, a rung with a tail) and line w's head (w in 44..299)
 *   the TALL frame: lines 29..312; row w writes line w-1's tail (w in 30..312) and line w's head (w in 29..312); AND at w == 311, in every field, BLACK over
 *                   line 311's tail columns and line 312's head columns (FH-2.3b); nothing past line 312 (no tail for it)
 * Fixture (spec 3): colour[u] = ((u * 7 + w * 13 + 1) & 0x0FFF) for u < 908, the stale sentinel 0x0FED in colour[908..911].
 */
#ifndef R0581_FH_ORACLE_H
#define R0581_FH_ORACLE_H
#include <stdio.h>
#include <string.h>
#include <stdint.h>
typedef struct { uint32_t margin, first, cols, head, tail, pad; } rung_t;
static const rung_t R_WIDE = { 72u, 186u, 784u, 722u, 30u, 32u };
static const rung_t R_MID  = { 16u, 242u, 672u, 666u,  6u,  0u };
static const rung_t R_STD  = {  0u, 258u, 640u, 640u,  0u,  0u };
__attribute__((unused)) static const rung_t *rung_of(uint32_t margin) { return margin == 72u ? &R_WIDE : margin == 16u ? &R_MID : &R_STD; }

__attribute__((unused)) static uint32_t lut(uint16_t c)
{
    uint32_t r4 = (uint32_t)((c >> 8) & 0xFu), g4 = (uint32_t)((c >> 4) & 0xFu), b4 = (uint32_t)(c & 0xFu);
    return (r4 | (r4 << 4)) | ((g4 | (g4 << 4)) << 8) | ((b4 | (b4 << 4)) << 16);
}
static uint32_t g_salt;   /* a per-field salt so two fields of one test carry different colours (T-SHORT: "whatever D held") */
__attribute__((unused)) static uint16_t col_of(uint32_t w, uint32_t u)
{
    if (u >= 908u) return 0x0FEDu;
    return (uint16_t)((u * 7u + w * 13u + 1u + g_salt * 0x155u) & 0x0FFFu);
}

__attribute__((unused)) static uint8_t *mem(void) { return (uint8_t *)(uintptr_t)(FW_BASE + (1u << 20)); }
#define EXP_BYTES (6u * 580u * 3200u)
static uint8_t g_exp[EXP_BYTES];
static size_t g_span;
static uint16_t colour[4096];
static am_display_line_t line;

/* tall: 1 = the TALL frame (fb->tall = 1), else the 512 frame (fb->tall = tall: a stray value tests the snap) */
typedef struct { uint32_t margin, width, height, pitch, tall; } geo_t;
__attribute__((unused)) static int g_tall(const geo_t *g) { return g->tall == 1u; }

__attribute__((unused)) static void mkfb(am_fb_rpi4_t *fb, const geo_t *g, unsigned lace, unsigned parity, uint32_t span_rows)
{
    memset(fb, 0, sizeof *fb);
    fb->base = (volatile uint32_t *)(void *)mem();
    fb->pitch = g->pitch; fb->width = g->width; fb->height = g->height; fb->depth = 32u; fb->ready = 1;
    fb->margin_periods = g->margin; fb->lace = lace; fb->field_parity = parity; fb->tall = g->tall;
    fb->double_buffered = 1; fb->virt_height = 2u * g->height;
    g_span = (size_t)span_rows * g->pitch;
    memset(mem(), 0xAA, g_span);
    memset(g_exp, 0xAA, g_span);
}
__attribute__((unused)) static void mkline(uint32_t w, uint32_t units)
{
    uint32_t u;
    for (u = 0; u < 4096u; u++) colour[u] = col_of(w, u);
    memset(&line, 0, sizeof line);
    line.colour = colour; line.vpos = (uint16_t)w; line.units = (uint16_t)units;
}
__attribute__((unused)) static void o_put(size_t boff, uint32_t pitch, uint32_t row, uint32_t col, uint32_t v) { memcpy(g_exp + boff + (size_t)row * pitch + (size_t)col * 4u, &v, 4); }
/* the rows of line v (first line fl), by A2.D1 and the guard on the TARGET rows: progressive both or none; woven the one */
__attribute__((unused)) static uint32_t o_rows(const geo_t *g, uint32_t fl, uint32_t v, unsigned lace, unsigned parity, uint32_t rows[2])
{
    if (lace) { rows[0] = 2u * (v - fl) + parity; return (rows[0] < g->height) ? 1u : 0u; }
    rows[0] = 2u * (v - fl); rows[1] = rows[0] + 1u; return (rows[1] < g->height) ? 2u : 0u;
}
/* THE ORACLE: what the arrival of row w (units U) writes into the buffer at boff */
__attribute__((unused)) static void o_arrive(const geo_t *g, size_t boff, uint32_t w, uint32_t U, unsigned lace, unsigned parity)
{
    const rung_t *r = rung_of(g->margin >= 72u ? 72u : g->margin >= 16u ? 16u : 0u);
    const int tall = g_tall(g);
    const uint32_t fl = tall ? 29u : 44u, last = tall ? 312u : 299u;
    uint32_t x, k, rows[2], nr;
    if (r->tail != 0u && w >= fl + 1u && w <= (tall ? 312u : 300u)) {     /* the tail of line w-1 */
        nr = o_rows(g, fl, w - 1u, lace, parity, rows);
        for (k = 0; k < nr; k++)
            for (x = 0; x < r->tail && r->head + x < g->width; x++)
                o_put(boff, g->pitch, rows[k], r->head + x, (x < U) ? lut(col_of(w, x)) : 0u);
    }
    if (tall && w == 311u) {                                                 /* FH-2.3b: line 311's tail and line 312's head black */
        nr = o_rows(g, fl, 311u, lace, parity, rows);
        for (k = 0; k < nr; k++) for (x = 0; x < r->tail && r->head + x < g->width; x++) o_put(boff, g->pitch, rows[k], r->head + x, 0u);
        nr = o_rows(g, fl, 312u, lace, parity, rows);
        for (k = 0; k < nr; k++) for (x = 0; x < r->head && x < g->width; x++) o_put(boff, g->pitch, rows[k], x, 0u);
    }
    if (w >= fl && w <= last) {                                              /* the head of line w */
        nr = o_rows(g, fl, w, lace, parity, rows);
        for (k = 0; k < nr; k++)
            for (x = 0; x < r->head && x < g->width; x++) {
                uint32_t u = r->first + x;
                o_put(boff, g->pitch, rows[k], x, (u < U) ? lut(col_of(w, u)) : 0u);
            }
    }
}
__attribute__((unused)) static int cmp_all(const char *what)
{
    size_t i;
    for (i = 0; i < g_span; i++) if (mem()[i] != g_exp[i]) break;
    if (i < g_span) printf("         %s: first difference at byte %zu (got 0x%02x, oracle 0x%02x)\n", what, i, mem()[i], g_exp[i]);
    return i == g_span;
}
__attribute__((unused)) static void draw(am_fb_rpi4_t *fb) { am_display_sink_t s = am_fb_rpi4_sink(fb); s.on_line(s.ctx, &line); }
__attribute__((unused)) static void arrive(am_fb_rpi4_t *fb, const geo_t *g, size_t boff, uint32_t w, uint32_t U)
{
    mkline(w, U); draw(fb); o_arrive(g, boff, w, U, fb->lace & 1u, fb->field_parity & 1u);
}
__attribute__((unused)) static uint32_t px(uint32_t pitch, size_t boff, uint32_t row, uint32_t col) { uint32_t v; memcpy(&v, mem() + boff + (size_t)row * pitch + (size_t)col * 4u, 4); return v; }
__attribute__((unused)) static int cols_aa(uint32_t pitch, size_t boff, uint32_t row, uint32_t c0, uint32_t c1)
{
    uint32_t c; for (c = c0 * 4u; c < c1 * 4u; c++) if (mem()[boff + (size_t)row * pitch + c] != 0xAA) return 0; return 1;
}
__attribute__((unused)) static int cols_zero(uint32_t pitch, size_t boff, uint32_t row, uint32_t c0, uint32_t c1)
{
    uint32_t c; for (c = c0 * 4u; c < c1 * 4u; c++) if (mem()[boff + (size_t)row * pitch + c] != 0u) return 0; return 1;
}
__attribute__((unused)) static int rows_aa(uint32_t pitch, size_t boff, uint32_t r0, uint32_t r1)
{
    size_t i; for (i = boff + (size_t)r0 * pitch; i < boff + (size_t)r1 * pitch; i++) if (mem()[i] != 0xAA) return 0; return 1;
}
#endif
