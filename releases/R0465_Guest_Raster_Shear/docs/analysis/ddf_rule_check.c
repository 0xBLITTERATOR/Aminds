/*
 * R0465 Gate 0 — INDEPENDENT re-derivation of the DDF word count, written
 * by the orchestrating session from ADR-0026 D3's prose and from the
 * proposed amendment's prose, NOT copied from am_chipset.c and NOT copied
 * from the investigation agent's scratch patch. Its purpose is to decide,
 * mechanically, two questions:
 *
 *   (1) do the two rules agree on every figure the AHRM actually prints?
 *   (2) exactly which windows do they disagree on?
 *
 * Nothing here is shipped. Host-only, no project headers.
 */
#include <stdio.h>

#define DDF_MIN 0x18
#define DDF_MAX 0xD8

/* TODAY (ADR-0026 D3): units of 8 CCK lores / 4 CCK hires anchored at the
 * masked-clamped DDFSTRT; the last unit is the one starting at the
 * masked-clamped DDFSTOP, plus one further unit in hires only, suppressed
 * when it would start past the $D8 clamp. */
static int words_today(int hires, int strt, int stop)
{
    int mask = hires ? 0xFC : 0xF8;
    int unit = hires ? 4 : 8;
    int s = strt & mask, e = stop & mask, last, end;

    if (s < DDF_MIN) s = DDF_MIN;
    if (e > DDF_MAX) e = DDF_MAX;
    if (e < s) return 0;
    last = e;
    if (hires && e + unit <= DDF_MAX) last = e + unit;
    end = last + unit;
    return (end - s) / unit;
}

/* PROPOSED: the fetch runs in 8-CCK blocks anchored at the masked-clamped
 * DDFSTRT (lores one word per plane per block, hires two). The masked,
 * $D8-clamped DDFSTOP is compared each colour clock; the last block is the
 * FIRST BLOCK WHOSE START IS AT OR AFTER that stop. In hires a block
 * starting at $D8 fetches only its first half (F-BP9, unchanged).
 *
 * Written from that sentence directly — blocks are enumerated, not
 * arithmetic-shortcut — so that agreement with the shortcut is evidence. */
static int words_proposed(int hires, int strt, int stop)
{
    int mask = hires ? 0xFC : 0xF8;
    int s = strt & mask, e = stop & mask, b, n = 0;

    if (s < DDF_MIN) s = DDF_MIN;
    if (e > DDF_MAX) e = DDF_MAX;
    if (e < s) return 0;
    for (b = s; ; b += 8) {
        if (hires) n += (b == DDF_MAX) ? 1 : 2;   /* the $D8 half-block */
        else n += 1;
        if (b >= e) break;                        /* first block at/after stop is the last */
        if (b + 8 > DDF_MAX) break;               /* cannot run past the clamp */
    }
    return n;
}

int main(void)
{
    static const struct { int hires, strt, stop, figure; const char *what; } k[7] = {
        { 0, 0x38, 0xD0, 20, "lores $38/$D0  (AHRM node0072, printed)" },
        { 1, 0x3C, 0xD4, 40, "hires $3C/$D4  (AHRM node0072/node02CD, printed)" },
        { 0, 0x18, 0xD8, 25, "lores $18/$D8  (AHRM node0085, printed)" },
        { 1, 0x18, 0xD8, 49, "hires $18/$D8  (AHRM node0085, printed)" },
        { 0, 0x30, 0xD0, 21, "lores $30/$D0  (node0089 prints the register; count DERIVED)" },
        { 1, 0x3C, 0xD0, 39, "hires $3C/$D0  (NEVER PRINTED - relation only)" },
        { 1, 0x38, 0xD4, 41, "hires $38/$D4  (node008C: neither register nor count printed; both DERIVED)" }
    };
    int i, hires, strt, stop, diff = 0, first = 1;

    printf("=== the seven cases ADR-0026 D3's design checks ===\n");
    printf("%-46s  fig  today  proposed\n", "case");
    for (i = 0; i < 7; i++) {
        int a = words_today(k[i].hires, k[i].strt, k[i].stop);
        int b = words_proposed(k[i].hires, k[i].strt, k[i].stop);
        printf("%-46s  %3d  %5d  %8d%s\n", k[i].what, k[i].figure, a, b,
               (a == b) ? "" : "   <-- RULES DIFFER");
    }

    printf("\n=== relation check: node0072's hires formula on node0085's own printed maximum ===\n");
    printf("hires $18/$D8: relation gives %d, the AHRM prints 49 -> the relation is NOT the mechanism\n",
           (0xD8 - 0x18) / 4 + 2);

    printf("\n=== every legal window, both modes: where do the rules differ? ===\n");
    for (hires = 0; hires <= 1; hires++) {
        for (strt = DDF_MIN; strt <= DDF_MAX; strt += hires ? 4 : 8) {
            for (stop = DDF_MIN; stop <= DDF_MAX; stop += hires ? 4 : 8) {
                int a = words_today(hires, strt, stop);
                int b = words_proposed(hires, strt, stop);
                if (a != b) {
                    diff++;
                    if (first) {
                        printf("  first differing window: %s $%02X/$%02X  today=%d proposed=%d (span %d = %d mod 8)\n",
                               hires ? "hires" : "lores", strt, stop, a, b,
                               stop - strt, (stop - strt) & 7);
                        first = 0;
                    }
                    if (!hires) printf("  !!! A LORES WINDOW DIFFERS: $%02X/$%02X\n", strt, stop);
                    if (b - a != 1) printf("  !!! DIFFERENCE IS NOT +1: $%02X/$%02X today=%d proposed=%d\n",
                                           strt, stop, a, b);
                    if (((stop - strt) & 7) != 4) printf("  !!! SPAN NOT 4 MOD 8: $%02X/$%02X\n", strt, stop);
                }
            }
        }
    }
    printf("  windows that differ: %d (all hires, all +1 word, all span = 4 mod 8, if no !!! above)\n", diff);
    return 0;
}
