/*
 * fr_rel.h - R0575 (ADR-0086 A5.4; specs/menu_frame.txt 12.3): the relation between a row of the NEW composer N (AM_DM_COLS = 78 cells) and the same row of the PINNED
 * composer O (80 cells), used where an older release's test compared the two cell for cell. It is a function of the two rows alone (no copy of dm_put3):
 *   (ii)  O's cells 78 and 79 blank and no substitute in O (the row ends within 78 cells): N's cells 0..77 equal O's, cell for cell;
 *   (iii) O whole but reaching cell 78 or 79 (s = lp + ln + lq = 79 or 80): N is CUT: exactly one substitute (AM_DM_CELL_CUT) in N, at cell cN; the post (lq = 77 - cN cells)
 *         ends N at cell 77 and is O's last lq cells; N's cells before cN equal O's;
 *   (iv)  O cut (s >= 81, its substitute at cell c): N is O with its two name cells before the substitute removed: N = O[0..c-3] + O[c..79];
 *   (v)   row 0 with a position count: O's count (digits and a slash) ends at cell 78, N's at cell 76, the same text; the rest by (ii).
 * Returns 1 if the relation holds. `canary` is the byte the caller presets in cells 78 and 79 of the NEW row: it must be unchanged (the composer writes no cell beyond 77).
 */
#ifndef R0575_FR_REL_H
#define R0575_FR_REL_H
#include <string.h>
#include <ctype.h>

static int fr_rel(const char *n, const char *o, unsigned row, char canary)
{
    char oo[80], nn[80];
    int cutO = -1, cutN = -1, i, s;
    memcpy(oo, o, 80); memcpy(nn, n, 78);
    if (n[78] != canary || n[79] != canary) return 0;
    nn[78] = nn[79] = ' ';
    if (row == 0u) {   /* (v) the position count */
        int e = 79;
        if (isdigit((unsigned char)oo[78])) {
            int st = 78, sn = 76, lo, ln;
            while (st >= 0 && (isdigit((unsigned char)oo[st]) || oo[st] == '/')) st--;
            st++;
            lo = 78 - st + 1;
            if (!isdigit((unsigned char)nn[76])) return 0;
            while (sn >= 0 && (isdigit((unsigned char)nn[sn]) || nn[sn] == '/')) sn--;
            sn++;
            ln = 76 - sn + 1;
            if (lo != ln || memcmp(oo + st, nn + sn, (size_t)lo) != 0 || nn[77] != ' ' || oo[79] != ' ') return 0;
            memset(oo + st, ' ', (size_t)lo); memset(nn + sn, ' ', (size_t)ln);
        }
        (void)e;
    }
    for (i = 0; i < 80; i++) if ((unsigned char)oo[i] == 0x7Fu) { cutO = i; break; }
    for (i = 0; i < 78; i++) if ((unsigned char)nn[i] == 0x7Fu) { cutN = i; break; }
    for (s = 80; s > 0 && oo[s - 1] == ' '; s--) { }
    if (cutO < 0 && s <= 78) {                                             /* (ii) */
        return cutN < 0 && memcmp(nn, oo, 78) == 0;
    }
    if (cutO >= 0 && cutO >= 2) {                                          /* (iv): the substitute is the LAST name cell; a name byte 0x7F elsewhere is not in these tests */
        int c = cutO;
        char want[78];
        for (i = 0; i < 78; i++) want[i] = (i < c - 2) ? oo[i] : ((i == c - 2) ? (char)0x7F : oo[i + 2]);
        return memcmp(nn, want, 78) == 0;
    }
    /* (iii): O whole, reaching cell 78 or 79 */
    if (cutN < 0) return 0;
    {
        int lq = 77 - cutN;
        if (lq < 0 || s - lq < cutN) return 0;
        if (memcmp(nn, oo, (size_t)cutN) != 0) return 0;
        if (memcmp(nn + cutN + 1, oo + s - lq, (size_t)lq) != 0) return 0;
    }
    return 1;
}
#endif
