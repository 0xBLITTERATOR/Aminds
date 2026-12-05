/* geom_lines_va.c - R0579 Gate 3 (specs/visible_area.txt 3, T-GRAM; VA-6.1, VA-6.2): prints, one per line, the boot lines the REAL
 * am_fb_rpi4_geom_print produces for every form of VA-6.2 and every tail part, so that run_grammar_va.sh can insert them into a capture and the
 * sitting's reader (tests/target/inject_s1.py) can take its boot lines from the real function. Model in force: Opus 5.5. Built flip (the tails exist
 * only there). argv[1] = "tagged" prefixes each line with its form's tag and a TAB (the reader's injector); no argument: the bare lines. */
#include <stdio.h>
#include <string.h>
#include "am_fb_rpi4.h"
#include "fake_fw.h"
void uart0_puts(const char *s) { fputs(s, stdout); }
static void pu(uint32_t v) { printf("%u", v); }
static int g_tag;
static void pr(const char *tag, const am_fb_rpi4_t *f) { if (g_tag) printf("%s\t", tag); am_fb_rpi4_geom_print(f, uart0_puts, pu); }
static void base(am_fb_rpi4_t *f, uint32_t m, uint32_t w)
{
    memset(f, 0, sizeof *f); f->margin_periods = m; f->width = w; f->pitch = 4u * w; f->fc_virt_h = 3072u; f->fc_nbuf = 5u;
    f->geom_wide_virt_h = 2438u; f->geom_wide_nbuf = 4u; f->geom_mid_virt_h = 2049u; f->geom_mid_nbuf = 4u;
}
int main(int argc, char **argv)
{
    am_fb_rpi4_t f;
    g_tag = (argc > 1 && strcmp(argv[1], "tagged") == 0);
    base(&f, 72u, 784u); pr("WIDE", &f);
    base(&f, 72u, 796u); pr("WIDE-PADDED", &f);
    base(&f, 72u, 784u); f.fc_nbuf = 4u; f.fc_virt_h = 2438u; pr("WIDE-N4", &f);
    base(&f, 16u, 672u); f.geom_fallback = 2u; pr("MID-SHORT", &f);
    base(&f, 16u, 672u); f.geom_fallback = 1u; pr("MID-REFUSED", &f);
    base(&f, 16u, 700u); pr("MID-NARROW", &f);
    base(&f, 0u, 640u); f.geom_fallback = 2u; f.geom_second = 2u; pr("STD-2", &f);
    base(&f, 0u, 640u); f.geom_fallback = 1u; f.geom_second = 1u; f.fc_rerequest = 1u; f.fc_virt_h = 1024u; f.fc_nbuf = 0u; pr("STD-2-REREQ", &f);
    base(&f, 0u, 660u); pr("STD-NARROW", &f);
    base(&f, 0u, 660u); f.geom_fallback = 1u; pr("STD-NARROW-MID", &f);
    return 0;
}
