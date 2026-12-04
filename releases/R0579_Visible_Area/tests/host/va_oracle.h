/*
 * va_oracle.h - R0579 Gate 3 (ADR-0058 Amendment A5, RATIFIED by Francesco 2026-12-04, "a: ratifico (Recommended)"; specs/visible_area.txt 3).
 * Model in force: Opus 5.5. THE ORACLE shared by test_visible_area.c, test_va_panel.c and test_det.c: what the arrival of a row writes, by the
 * specification's TEXT (VA-2.1 .. VA-2.4, A2.D1, table 0.2), per column, with the rungs' numbers spelled as the spec's literals - not through the
 * driver's helpers. The includer defines uart0_puts and includes am_fb_rpi4.h and R0550's fake_fw.h first (mem() is inside fake_fw.h's block).
 */
#ifndef R0579_VA_ORACLE_H
#define R0579_VA_ORACLE_H
#include <stdio.h>
#include <string.h>
#include <stdint.h>
/* ---- the spec's numbers, as literals (table 0.2) ---- */
typedef struct { uint32_t margin, first, cols, head, tail, pad, write_end; } rung_t;
static const rung_t R_WIDE = { 72u, 186u, 784u, 722u, 30u, 32u, 938u };
static const rung_t R_MID  = { 16u, 242u, 672u, 666u,  6u,  0u, 914u };
static const rung_t R_STD  = {  0u, 258u, 640u, 640u,  0u,  0u, 898u };
static const rung_t *rung_of(uint32_t margin) { return margin == 72u ? &R_WIDE : margin == 16u ? &R_MID : &R_STD; }

static uint32_t lut(uint16_t c)
{
    uint32_t r4 = (uint32_t)((c >> 8) & 0xFu), g4 = (uint32_t)((c >> 4) & 0xFu), b4 = (uint32_t)(c & 0xFu);
    return (r4 | (r4 << 4)) | ((g4 | (g4 << 4)) << 8) | ((b4 | (b4 << 4)) << 16);
}
#define POISON 0x0F0Fu
static int g_poison_std;   /* T-STD: colour[0..257] and colour[898..] hold POISON (never read at margin 0) */
static uint16_t col_of(uint32_t w, uint32_t u)
{
    if (u >= 908u) return 0x0FEDu;
    return (uint16_t)((u * 7u + w * 13u + 1u) & 0x0FFFu);
}

static uint8_t *mem(void) { return (uint8_t *)(uintptr_t)(FW_BASE + (1u << 20)); }
#define EXP_BYTES (6u * 520u * 3200u)
static uint8_t g_exp[EXP_BYTES];
static size_t g_span;
static uint16_t colour[4096];
static am_display_line_t line;

typedef struct { uint32_t margin, width, height, pitch; } geo_t;

static void mkfb(am_fb_rpi4_t *fb, const geo_t *g, unsigned lace, unsigned parity, uint32_t span_rows)
{
    memset(fb, 0, sizeof *fb);
    fb->base = (volatile uint32_t *)(void *)mem();
    fb->pitch = g->pitch; fb->width = g->width; fb->height = g->height; fb->depth = 32u; fb->ready = 1;
    fb->margin_periods = g->margin; fb->lace = lace; fb->field_parity = parity;
    fb->double_buffered = 1; fb->virt_height = 2u * g->height;
    g_span = (size_t)span_rows * g->pitch;
    memset(mem(), 0xAA, g_span);
    memset(g_exp, 0xAA, g_span);
}
static void mkline(uint32_t w, uint32_t units)
{
    uint32_t u;
    for (u = 0; u < 4096u; u++) colour[u] = col_of(w, u);
    if (g_poison_std) { for (u = 0; u < 258u; u++) colour[u] = POISON; for (u = 898u; u < 4096u; u++) colour[u] = POISON; }
    memset(&line, 0, sizeof line);
    line.colour = colour; line.vpos = (uint16_t)w; line.units = (uint16_t)units;
}
static void o_put(size_t boff, uint32_t pitch, uint32_t row, uint32_t col, uint32_t v) { memcpy(g_exp + boff + (size_t)row * pitch + (size_t)col * 4u, &v, 4); }
/* THE ORACLE: what the arrival of row w (units U) writes, by the spec's text (VA-2.1, VA-2.3, VA-2.4, A2.D1), into the buffer at boff */
static void o_arrive(const geo_t *g, size_t boff, uint32_t w, uint32_t U, unsigned lace, unsigned parity)
{
    const rung_t *r = rung_of(g->margin);
    uint32_t x, k;
    if (r->tail != 0u && w >= 45u && w <= 300u) {                      /* the tail of line w-1: columns head + x, x < tail, head + x < width */
        uint32_t v = w - 1u, rows[2], nr;
        if (lace) { rows[0] = 2u * (v - 44u) + parity; nr = (rows[0] < g->height) ? 1u : 0u; }
        else { rows[0] = 2u * (v - 44u); rows[1] = rows[0] + 1u; nr = (rows[1] < g->height) ? 2u : 0u; }
        for (k = 0; k < nr; k++)
            for (x = 0; x < r->tail && r->head + x < g->width; x++)
                o_put(boff, g->pitch, rows[k], r->head + x, (x < U) ? lut(g_poison_std ? POISON : col_of(w, x)) : 0u);
    }
    if (w >= 44u && w <= 299u) {                                       /* the head of line w: column c = period first + c, c < head, c < width */
        uint32_t rows[2], nr;
        if (lace) { rows[0] = 2u * (w - 44u) + parity; nr = (rows[0] < g->height) ? 1u : 0u; }
        else { rows[0] = 2u * (w - 44u); rows[1] = rows[0] + 1u; nr = (rows[1] < g->height) ? 2u : 0u; }
        for (k = 0; k < nr; k++)
            for (x = 0; x < r->head && x < g->width; x++) {
                uint32_t u = r->first + x;
                o_put(boff, g->pitch, rows[k], x, (u < U) ? lut(col_of(w, u)) : 0u);
            }
    }
}
static int cmp_all(const char *what)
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
__attribute__((unused)) static int rows_aa(uint32_t pitch, size_t boff, uint32_t r0, uint32_t r1)
{
    size_t i; for (i = boff + (size_t)r0 * pitch; i < boff + (size_t)r1 * pitch; i++) if (mem()[i] != 0xAA) return 0; return 1;
}

#endif
