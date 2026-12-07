/* geom_lines_fh.c - R0581 Gate 3 (ADR-0058 Amendment A6, RATIFIED by Francesco 2026-12-06, "a: ratifico; Q-1 (b) alleggerisci; Q-2 compila (Recommended)";
 * specs/full_height.txt revision 3, section 3, T-TGRAM; 7.5, 7.6; FH-6.1, FH-6.2). Model in force: Opus 5.5. R0579's geom_lines_va.c shape (not edited): prints,
 * one per line, the boot lines the REAL am_fb_rpi4_geom_print produces for every form of FH-6.2 and every cause product the sitting's injector needs, so
 * that run_grammar_fh.sh can insert them into a capture and tests/target/inject_s1_r0581.py takes its boot lines from the real function (spec 7.5).
 * Built flip with the cut (the F image's build). argv[1] = "tagged" prefixes each line with its form's tag and a TAB; no argument: the bare lines.
 * Each struct is what am_fb_rpi4_init leaves for that event sequence (test_init_fh.c proves init writes these fields): tall from the GRANT, the margin
 * from the granted width, geom_tall and its digits set once by the tall rung's cause, geom_fallback / geom_second by the 512 rungs' causes. */
#include <stdio.h>
#include <string.h>
#include "am_fb_rpi4.h"
#include "fake_fw.h"
void uart0_puts(const char *s) { fputs(s, stdout); }
static void pu(uint32_t v) { printf("%u", v); }
static int g_tag;
static void pr(const char *tag, const am_fb_rpi4_t *f) { if (g_tag) printf("%s\t", tag); am_fb_rpi4_geom_print(f, uart0_puts, pu); }
/* a granted frame: margin m, width w, height h (tall iff h >= 572), virt_h v, n buffers */
static void base(am_fb_rpi4_t *f, uint32_t m, uint32_t w, uint32_t h, uint32_t v, uint32_t n)
{
    memset(f, 0, sizeof *f); f->margin_periods = m; f->width = w; f->height = h; f->pitch = 4u * w; f->fc_virt_h = v; f->fc_nbuf = n;
    f->tall = am_fb_rpi4_tall_for_height(h);
    f->geom_wide_virt_h = 2438u; f->geom_wide_nbuf = 4u; f->geom_mid_virt_h = 2049u; f->geom_mid_nbuf = 4u;
}
static void tallc(am_fb_rpi4_t *f, uint32_t cause, uint32_t h, uint32_t v, uint32_t n) { f->geom_tall = cause; f->geom_tall_h = h; f->geom_tall_virt_h = v; f->geom_tall_nbuf = n; }
int main(int argc, char **argv)
{
    am_fb_rpi4_t f;
    g_tag = (argc > 1 && strcmp(argv[1], "tagged") == 0);
    base(&f, 72u, 784u, 572u, 3000u, 5u); pr("TALL", &f);
    base(&f, 72u, 796u, 572u, 3000u, 5u); pr("TALL-PADDED", &f);
    base(&f, 72u, 784u, 580u, 3000u, 5u); pr("TALL-PADDED-H", &f);
    base(&f, 72u, 784u, 572u, 2288u, 4u); pr("TALL-N4", &f);                       /* not produced by init (N4 jumps); the reader's STOP row */
    base(&f, 72u, 796u, 580u, 2320u, 4u); pr("TALL-PADDED-N4", &f);                /* the same, padded */
    base(&f, 72u, 784u, 512u, 2560u, 5u); tallc(&f, 2u, 572u, 2560u, 4u); pr("FELL-CONFIG", &f);
    base(&f, 72u, 784u, 512u, 3000u, 5u); tallc(&f, 1u, 0u, 0u, 0u); pr("FELL-REFUSED", &f);
    base(&f, 72u, 784u, 512u, 2800u, 5u); tallc(&f, 2u, 572u, 2800u, 4u); pr("FELL-2800", &f);
    base(&f, 72u, 784u, 512u, 3000u, 5u); tallc(&f, 3u, 540u, 3000u, 5u); pr("TALL-SHORT-H", &f);
    base(&f, 72u, 784u, 512u, 2560u, 5u); tallc(&f, 2u, 540u, 2560u, 4u); pr("TALL-N4-SHORT-H", &f);
    base(&f, 16u, 672u, 512u, 3072u, 5u); tallc(&f, 2u, 572u, 2560u, 4u); f.geom_fallback = 2u; pr("FELL-MID", &f);
    base(&f, 16u, 672u, 512u, 3072u, 5u); tallc(&f, 1u, 0u, 0u, 0u); f.geom_fallback = 1u; pr("FELL-MID-REFUSED", &f);
    base(&f, 0u, 640u, 512u, 3072u, 5u); tallc(&f, 2u, 572u, 2560u, 4u); f.geom_fallback = 2u; f.geom_second = 2u; pr("FELL-STD", &f);
    base(&f, 16u, 700u, 512u, 3000u, 5u); tallc(&f, 2u, 572u, 2560u, 4u); pr("FELL-NARROW", &f);
    base(&f, 0u, 660u, 512u, 3000u, 5u); tallc(&f, 2u, 572u, 2560u, 4u); f.geom_fallback = 1u; pr("FELL-STD-NARROW-MID", &f);
    base(&f, 0u, 640u, 512u, 1024u, 0u); tallc(&f, 2u, 572u, 2560u, 4u); f.geom_fallback = 2u; f.geom_second = 2u; f.fc_rerequest = 1u; pr("FLIPOFF", &f);
    base(&f, 16u, 700u, 572u, 3000u, 5u); pr("TALL-NARROW", &f);                   /* F-2: tall and narrow (I7) */
    base(&f, 0u, 660u, 572u, 3000u, 5u); pr("TALL-STD-NARROW", &f);
    base(&f, 72u, 784u, 512u, 3072u, 5u); pr("STD512", &f);                         /* the 512 frame with no tall cause (the calibration image's rung 2, D-1) */
    return 0;
}
