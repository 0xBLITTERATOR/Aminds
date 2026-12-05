/* geom_lines.c - R0550 Gate 3 (T-GRAM): prints, one per line, the boot lines the REAL am_fb_rpi4_geom_print produces for every form and tail, so that
 * run_grammar_check.sh can insert them into a capture. Model in force: Sonnet 5.5. Built flip (the tails exist only there).
 * R0579: A5 replaced this rule (ADR-0058 Amendment A5, RATIFIED by Francesco 2026-12-04; R0579 specs/visible_area.txt 4, VA-6.2): the function now prints
 * the [R0579] forms; the structs below are unchanged, so A3's "wide" struct (margin 16, width 672) prints A5's MID form and the margin-0 structs the STD
 * forms (one cause, a narrow grant of the MID request). No new case here: R0579's geom_lines_va.c prints all ten forms. */
#include <stdio.h>
#include <string.h>
#include "am_fb_rpi4.h"
#include "fake_fw.h"
void uart0_puts(const char *s) { fputs(s, stdout); }
static void pu(uint32_t v) { printf("%u", v); }
static void pr(const am_fb_rpi4_t *f) { am_fb_rpi4_geom_print(f, uart0_puts, pu); }
int main(void)
{
    am_fb_rpi4_t f;
    memset(&f, 0, sizeof f); f.margin_periods = 16u; f.width = 672u; pr(&f);                                           /* wide (A3); the MID form (R0579: A5 replaced this rule) */
    memset(&f, 0, sizeof f); f.geom_fallback = 2u; f.geom_wide_virt_h = 2438u; f.geom_wide_nbuf = 4u; pr(&f);        /* short, bare tail */
    f.fc_virt_h = 2560u; f.fc_nbuf = 5u; pr(&f);                                                                      /* short + in force */
    f.fc_rerequest = 1u; f.fc_virt_h = 1024u; f.fc_nbuf = 0u; pr(&f);                                                 /* short + also refused + in force */
    memset(&f, 0, sizeof f); f.geom_fallback = 1u; f.fc_virt_h = 2560u; f.fc_nbuf = 5u; pr(&f);                       /* refusal + in force */
    f.fc_rerequest = 1u; f.fc_virt_h = 1024u; f.fc_nbuf = 0u; pr(&f);                                                 /* refusal + also refused */
    memset(&f, 0, sizeof f); f.width = 660u; pr(&f);                                                                  /* narrow */
    return 0;
}
