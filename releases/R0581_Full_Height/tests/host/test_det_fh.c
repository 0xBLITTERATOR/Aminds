/*
 * test_det_fh.c - R0581 Gate 3 (ADR-0058 A6, RATIFIED by Francesco 2026-12-06, "a: ratifico; Q-1 (b) alleggerisci; Q-2 compila (Recommended)"; Manifest
 * v2.2 4.4; specs/full_height.txt revision 3, section 3, T-TDET; FH-3.1): SCANLINE DETERMINISM OF THE TALL FRAME. Model in force: Opus 5.5.
 * R0579's test_det.c shape (reused by copy; R0579's file untouched): the REAL driver (scratch copy, common_fh.sh) and the REAL machine
 * (libaminds_machine.a) on a synthetic ROM (R0528's synth_rom.h assembler): the 68000 writes a Copper list of 37 COLOR00 moves and a COPJMP1 strobe
 * into chip RAM at $1000 (152 colour clocks, which does not divide the 227-clock line: every row's colours differ, the changes fall in the TAIL too),
 * points COP1LC at it, enables DMAEN | COPEN and parks. TWO ROMS: BPLCON0 = 0 (every field SHORT: vpos 0..311 - the model's LOF is 0 from power-on
 * and a non-interlaced wrap keeps it, ADR-0040 A1 C-IL3; this ROM writes no VPOSW, so the FH-2.3b black of line 312 is what row 566 holds) and
 * BPLCON0 = LACE (the machine alternates long and short fields: vpos 0..312, then 0..311). The driver is given LACE clear or set by hand, as the test's
 * variable, independently of the ROM. (Gate 3 wrote "every field long" for the first ROM at first; the printed vpos maximum, 311, corrected it.) The same machine time (four fields after the setup) is delivered to the sink:
 *   (a) IN-CLOCK: no presentation log;
 *   (b) THROUGH THE REAL LOG with the declared copy range of the frame (am_fb_rpi4_copy_first_line/_lines/_first/_periods: (29, 284, 0, 908) on the
 *       tall frame), drained by am_bus_present in batches of 1, 7, 64 and 1,024 lines;
 *   (c) as (b) with 7-line batches, every row's on_line followed by a sink call of another driver struct on a SECOND buffer (a junk row);
 * at the TALL frame (784 x 572, 672 x 572, 640 x 572), LACE clear and set (parity 0 and 1). The framebuffers (572 rows and 8 canary rows) must be
 * byte-equal to (a)'s; the comparison is not vacuous (many colours; line 29's rows and line 312's head written).
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "aminds/am_machine.h"
#include "aminds/am_present.h"
#include "aminds/am_display_sink.h"
#include "am_fb_rpi4.h"
#include "fake_fw.h"
#include "../../../R0528_Presentation/tests/host/synth_rom.h"

void uart0_puts(const char *s) { (void)s; }
static int fails, checks;
#define CHECK(c, ...) do { checks++; if (c) { printf("  [PASS] "); } else { printf("  [FAIL] "); fails++; } printf(__VA_ARGS__); printf("\n"); } while (0)

static am_machine_t M;
static am_present_log_t L;
static unsigned char ROM[262144];
#define ROWS 580u
#define BUFB (ROWS * 3136u)
static uint8_t *region(unsigned k) { return (uint8_t *)(uintptr_t)(FW_BASE + (1u << 20) + k * (2u << 20)); }

static void rom_copper(unsigned char *rom, uint16_t bplcon0)
{
    asm_t a; unsigned k;
    rom_init(&a, rom);
    w16(&a, 0x41F9); w32(&a, 0x00001000u);                                   /* lea $1000,a0 */
    for (k = 0; k < 37u; k++) { w16(&a, 0x20FC); w32(&a, 0x01800000u | ((k * 0x2D3u + 0x111u) & 0x0FFFu)); }   /* move.l #$0180cccc,(a0)+: MOVE COLOR00 */
    w16(&a, 0x20FC); w32(&a, 0x00880000u);                                   /* move.l #$00880000,(a0)+: MOVE COPJMP1 (the loop) */
    w16(&a, 0x2D7C); w32(&a, 0x00001000u); w16(&a, 0x0080);                  /* move.l #$1000,COP1LC(a6) */
    w16(&a, 0x3D7C); w16(&a, 0x0000); w16(&a, 0x0088);                       /* move.w #0,COPJMP1(a6) */
    w16(&a, 0x3D7C); w16(&a, bplcon0); w16(&a, 0x0100);                      /* BPLCON0: no bitplanes; LACE ($0004) in the second ROM */
    w16(&a, 0x3D7C); w16(&a, 0x8280); w16(&a, 0x0096);                       /* DMACON: SET DMAEN COPEN */
    rom_park(&a);
}

static am_fb_rpi4_t FB, FJ;
static am_display_sink_t S_FB, S_J;
static int g_interleave;
static am_display_line_t g_junk;
static uint16_t g_junk_colour[912];
static uint32_t g_jseed = 99u;
static uint32_t g_rows_seen, g_vmax;
static void w_line(void *ctx, const am_display_line_t *line)
{
    (void)ctx;
    g_rows_seen++; if (line->vpos > g_vmax) g_vmax = line->vpos;
    S_FB.on_line(S_FB.ctx, line);
    if (g_interleave) {
        unsigned u;
        g_jseed = g_jseed * 1664525u + 1013904223u;
        for (u = 0; u < 912u; u++) g_junk_colour[u] = (uint16_t)((g_jseed >> 8) + u);
        g_junk.colour = g_junk_colour; g_junk.vpos = (uint16_t)(25u + (g_jseed >> 20) % 290u); g_junk.units = 908u;
        S_J.on_line(S_J.ctx, &g_junk);
    }
}
static void w_frame(void *ctx) { (void)ctx; S_FB.on_frame(S_FB.ctx); }

static void setfb(am_fb_rpi4_t *fb, unsigned k, uint32_t margin, uint32_t width, unsigned lace, unsigned parity)
{
    memset(fb, 0, sizeof *fb);
    fb->base = (volatile uint32_t *)(void *)region(k); fb->pitch = width * 4u; fb->width = width; fb->height = 572u; fb->depth = 32u; fb->ready = 1; fb->tall = 1u;
    fb->margin_periods = margin; fb->double_buffered = 1; fb->virt_height = 1144u; fb->lace = lace; fb->field_parity = parity;
    memset(region(k), 0xAA, BUFB);
}

static int run(unsigned mode, unsigned batch, unsigned k, uint32_t margin, uint32_t width, unsigned lace, unsigned parity)
{
    am_display_sink_t ds;
    unsigned i;
    const uint32_t total = 4u * 313u * 227u;
    uint32_t done = 0u;
    setfb(&FB, k, margin, width, lace, parity);
    setfb(&FJ, 4, 0u, 640u, 0u, 0u);
    S_FB = am_fb_rpi4_sink(&FB); S_J = am_fb_rpi4_sink(&FJ);
    g_rows_seen = 0u; g_vmax = 0u;
    memset(&M, 0, sizeof M);
    if (am_machine_init(&M) != AM_OK || am_memory_load_rom(&M.memory, ROM, (uint32_t)sizeof ROM) != AM_OK || am_machine_reset(&M) != AM_OK) return 0;
    if (mode == 1u) {
        if (am_machine_present_start(&M, &L) != AM_OK) return 0;
        if (am_machine_present_window(&M, am_fb_rpi4_copy_first_line(&FB), am_fb_rpi4_copy_lines(&FB), am_fb_rpi4_copy_first(&FB), am_fb_rpi4_copy_periods(&FB)) != AM_OK) return 0;
    }
    for (i = 0; i < 200u; i++) if (am_machine_step(&M) != AM_OK) return 0;
    ds.ctx = NULL; ds.on_line = w_line; ds.on_frame = w_frame;
    if (am_machine_attach_display_sink(&M, &ds) != AM_OK) return 0;
    while (done < total) {
        uint32_t n = (mode == 0u) ? 227u : 227u * batch;
        if (n > total - done) n = total - done;
        if (am_bus_elapse(&M.bus, n, &M.memory) != AM_OK) return 0;
        if (mode == 1u) am_bus_present(&M.bus);
        done += n;
    }
    return 1;
}

int main(void)
{
    static const uint32_t margins[3] = { 72u, 16u, 0u }, widths[3] = { 784u, 672u, 640u };
    static const unsigned batches[4] = { 1u, 7u, 64u, 1024u };
    static const uint16_t bplcon0s[2] = { 0x0000u, 0x0004u };
    am_fb_rpi4_t init_fb;
    unsigned ri, mi, lv;
    printf("=== R0581 test_det_fh: the tall frame's rows are a function of the machine's rows, not of the delivery (FH-3.1, Manifest 4.4) ===\n");
    if (fw_map() != 0) return 1;
    { fw_step_t st[1] = {{ FW_GRANT, 784u, 572u,
#ifdef AM_CORES_FLIP
        3000u
#else
        1024u
#endif
      }}; fw_reset(st, 1); CHECK(am_fb_rpi4_init(&init_fb) == 0, "setup: init through the fake firmware fills the colour table"); }
    for (ri = 0; ri < 2u; ri++) {
        memset(ROM, 0, sizeof ROM);
        rom_copper(ROM, bplcon0s[ri]);
        for (mi = 0; mi < 3u; mi++) for (lv = 0; lv < 3u; lv++) {
            unsigned lace = lv ? 1u : 0u, parity = lv == 2u ? 1u : 0u, bi;
            uint32_t m = margins[mi], w = widths[mi];
            const char *rn = ri ? "LACE ROM (long and short fields)" : "BPLCON0 0 (short fields)";
            CHECK(run(0u, 0u, 0, m, w, lace, parity) && g_vmax == (ri ? 312u : 311u), "%s, margin %u lace %u parity %u: (a) in-clock ran four fields (%u rows, vpos up to %u)", rn, m, lace, parity, g_rows_seen, g_vmax);
            {
                uint32_t distinct = 0u, i, seen[64]; unsigned ns = 0, r0 = lace ? parity : 0u;
                for (i = 0; i < BUFB; i += 4u) {
                    uint32_t v, j; memcpy(&v, region(0) + i, 4);
                    for (j = 0; j < ns && seen[j] != v; j++) {}
                    if (j == ns && ns < 64u) { seen[ns++] = v; distinct++; }
                }
                CHECK(distinct >= 20u && region(0)[(size_t)r0 * w * 4u + 3u] == 0u && region(0)[(size_t)(566u + r0) * w * 4u + 3u] == 0u,
                      "%s, margin %u lace %u parity %u: %u distinct values; line 29 (row %u) and row %u (line 312's head, or its black after a short field) written (not vacuous)", rn, m, lace, parity, distinct, r0, 566u + r0);
            }
            for (bi = 0; bi < 4u; bi++) {
                CHECK(run(1u, batches[bi], 1, m, w, lace, parity) && memcmp(region(0), region(1), BUFB) == 0,
                      "%s, margin %u lace %u parity %u: (b) the log with range (%u, %u, %u, %u), drained every %u lines: byte-equal to in-clock",
                      rn, m, lace, parity, am_fb_rpi4_copy_first_line(&FB), am_fb_rpi4_copy_lines(&FB), am_fb_rpi4_copy_first(&FB), am_fb_rpi4_copy_periods(&FB), batches[bi]);
            }
            g_interleave = 1;
            CHECK(run(1u, 7u, 2, m, w, lace, parity) && memcmp(region(0), region(2), BUFB) == 0,
                  "%s, margin %u lace %u parity %u: (c) every row followed by a junk row into a SECOND buffer: byte-equal to in-clock", rn, m, lace, parity);
            g_interleave = 0;
        }
    }
    printf("test_det_fh: %s (%d checks)\n", fails ? "FAILURES" : "every case as declared", checks);
    return fails ? 1 : 0;
}
