#include <stdio.h>
#include <stdint.h>
typedef struct { uint16_t ddfstrt, ddfstop; } am_chipset_t;
typedef struct bpl_window {
    uint16_t start;   /* first CCK of the first unit, masked AND clamped */
    uint16_t end;     /* one past the last CCK the window covers */
    uint16_t unit;    /* 8 CCK lores, 4 CCK hires */
    int      valid;   /* 0 when the window is inverted after clamping */
} bpl_window_t;
#define AM_CHIPSET_DDF_MIN 0x0018u
#define AM_CHIPSET_DDF_MAX 0x00D8u
static bpl_window_t win_r0565(const am_chipset_t *chipset, int hires)
{
    bpl_window_t w;
    uint16_t mask = hires ? 0x00FCu : 0x00F8u;
    uint16_t start = (uint16_t)(chipset->ddfstrt & mask & 0x00FFu);
    uint16_t stop = (uint16_t)(chipset->ddfstop & mask & 0x00FFu);
    uint16_t clamped_stop;
    uint16_t last;

    w.unit = hires ? 4u : 8u;
    if (start < AM_CHIPSET_DDF_MIN) {
        start = AM_CHIPSET_DDF_MIN;
    }
    if (stop > AM_CHIPSET_DDF_MAX) {
        stop = AM_CHIPSET_DDF_MAX;
    }
    clamped_stop = stop;   /* R0565 (ADR-0026 A3): the masked-clamped stop, before A1's rounding */
    w.start = start;
    if (stop < start) {
        /* CONVENTION CC-15, re-scoped to the genuine residue: a window
         * INVERTED AFTER CLAMPING claims nothing. Deterministic, and
         * numbered rather than left to fall out of the arithmetic. */
        w.end = start;
        w.valid = 0;
        return w;
    }
    /*
     * R0465, ADR-0026 AMENDMENT A1 (RATIFIED 2026-09-17): THE STOP IS
     * FIRST ROUNDED UP TO THE DDFSTRT-ANCHORED 8-CCK BLOCK GRID, unless
     * the rounded stop would pass the $D8 clamp, in which case it
     * stands unrounded. Fact 4 above then runs on that stop, unchanged.
     * [R0565 (ADR-0026 A3): fact 4 runs on it with A3's one clause - the
     * further hires unit is also fetched when the CLAMPED stop (kept
     * below as clamped_stop, before this rounding) is $D8.]
     *
     * IT IS PLACED HERE, AFTER CC-15's RETURN, AND THE ORDER IS THE
     * RULE: an INVERTED window is never rounded, because rounding one
     * would pull it back into validity and claim colour clocks CC-15
     * says it must not. (A1's condition C-1, raised by two of the four
     * blind Gate 2 attempts.)
     *
     * THE LORES NO-OP NEEDS NO `hires` TEST, and deliberately has none:
     * $F8 makes both masked values multiples of 8 and both clamp bounds
     * are multiples of 8, so in lores (stop - start) is ALREADY a
     * multiple of 8 and the round-up returns it unchanged. The
     * arithmetic states that property instead of a mode test asserting
     * it.
     */
    {
        uint16_t rounded = (uint16_t)(start + (((stop - start) + 7u) & 0xFFF8u));

        if (rounded <= AM_CHIPSET_DDF_MAX) {
            stop = rounded;
        }
    }
    last = stop;
    /* R0565 (ADR-0026 A3): the further hires unit, suppressed past the $D8
     * clamp except at a masked-clamped stop of $D8 itself (node0072's
     * formula; node0085 the dissent). There the rounding never moved the
     * stop ($D8 is on the grid, or the rounding would pass $D8), so
     * stop == clamped_stop == $D8 and last is $DC. */
    if (hires && ((uint16_t)(stop + w.unit) <= AM_CHIPSET_DDF_MAX || clamped_stop == AM_CHIPSET_DDF_MAX)) {
        last = (uint16_t)(stop + w.unit);
    }
    w.end = (uint16_t)(last + w.unit);
    w.valid = 1;
    return w;
}

static bpl_window_t win_t7c(const am_chipset_t *chipset, int hires)
{
    bpl_window_t w;
    uint16_t mask = hires ? 0x00FCu : 0x00F8u;
    uint16_t start = (uint16_t)(chipset->ddfstrt & mask & 0x00FFu);
    uint16_t stop = (uint16_t)(chipset->ddfstop & mask & 0x00FFu);
    uint16_t clamped_stop;
    uint16_t last;

    w.unit = hires ? 4u : 8u;
    if (start < AM_CHIPSET_DDF_MIN) {
        start = AM_CHIPSET_DDF_MIN;
    }
    if (stop > AM_CHIPSET_DDF_MAX) {
        stop = AM_CHIPSET_DDF_MAX;
    }
    clamped_stop = stop;   /* R0565 (ADR-0026 A3): the masked-clamped stop, before A1's rounding */
    w.start = start;
    if (stop < start) {
        /* CONVENTION CC-15, re-scoped to the genuine residue: a window
         * INVERTED AFTER CLAMPING claims nothing. Deterministic, and
         * numbered rather than left to fall out of the arithmetic. */
        w.end = start;
        w.valid = 0;
        return w;
    }
    /*
     * R0465, ADR-0026 AMENDMENT A1 (RATIFIED 2026-09-17): THE STOP IS
     * FIRST ROUNDED UP TO THE DDFSTRT-ANCHORED 8-CCK BLOCK GRID, unless
     * the rounded stop would pass the $D8 clamp, in which case it
     * stands unrounded. Fact 4 above then runs on that stop, unchanged.
     * [R0565 (ADR-0026 A3): fact 4 runs on it with A3's one clause - the
     * further hires unit is also fetched when the CLAMPED stop (kept
     * below as clamped_stop, before this rounding) is $D8.]
     *
     * IT IS PLACED HERE, AFTER CC-15's RETURN, AND THE ORDER IS THE
     * RULE: an INVERTED window is never rounded, because rounding one
     * would pull it back into validity and claim colour clocks CC-15
     * says it must not. (A1's condition C-1, raised by two of the four
     * blind Gate 2 attempts.)
     *
     * THE LORES NO-OP NEEDS NO `hires` TEST, and deliberately has none:
     * $F8 makes both masked values multiples of 8 and both clamp bounds
     * are multiples of 8, so in lores (stop - start) is ALREADY a
     * multiple of 8 and the round-up returns it unchanged. The
     * arithmetic states that property instead of a mode test asserting
     * it.
     */
    {
        uint16_t rounded = (uint16_t)(start + (((stop - start) + 7u) & 0xFFF8u));

        if (rounded <= AM_CHIPSET_DDF_MAX) {
            stop = rounded;
        }
    }
    last = stop;
    /* R0565 (ADR-0026 A3): the further hires unit, suppressed past the $D8
     * clamp except at a masked-clamped stop of $D8 itself (node0072's
     * formula; node0085 the dissent). There the rounding never moved the
     * stop ($D8 is on the grid, or the rounding would pass $D8), so
     * stop == clamped_stop == $D8 and last is $DC. */
    if (hires && (uint16_t)(stop + w.unit) <= (uint16_t)(AM_CHIPSET_DDF_MAX + (uint16_t)((clamped_stop == AM_CHIPSET_DDF_MAX) * w.unit))) {
        last = (uint16_t)(stop + w.unit);
    }
    w.end = (uint16_t)(last + w.unit);
    w.valid = 1;
    return w;
}

static bpl_window_t win_base(const am_chipset_t *chipset, int hires)
{
    bpl_window_t w;
    uint16_t mask = hires ? 0x00FCu : 0x00F8u;
    uint16_t start = (uint16_t)(chipset->ddfstrt & mask & 0x00FFu);
    uint16_t stop = (uint16_t)(chipset->ddfstop & mask & 0x00FFu);
    uint16_t last;

    w.unit = hires ? 4u : 8u;
    if (start < AM_CHIPSET_DDF_MIN) {
        start = AM_CHIPSET_DDF_MIN;
    }
    if (stop > AM_CHIPSET_DDF_MAX) {
        stop = AM_CHIPSET_DDF_MAX;
    }
    w.start = start;
    if (stop < start) {
        /* CONVENTION CC-15, re-scoped to the genuine residue: a window
         * INVERTED AFTER CLAMPING claims nothing. Deterministic, and
         * numbered rather than left to fall out of the arithmetic. */
        w.end = start;
        w.valid = 0;
        return w;
    }
    /*
     * R0465, ADR-0026 AMENDMENT A1 (RATIFIED 2026-09-17): THE STOP IS
     * FIRST ROUNDED UP TO THE DDFSTRT-ANCHORED 8-CCK BLOCK GRID, unless
     * the rounded stop would pass the $D8 clamp, in which case it
     * stands unrounded. Fact 4 above then runs on that stop, unchanged.
     *
     * IT IS PLACED HERE, AFTER CC-15's RETURN, AND THE ORDER IS THE
     * RULE: an INVERTED window is never rounded, because rounding one
     * would pull it back into validity and claim colour clocks CC-15
     * says it must not. (A1's condition C-1, raised by two of the four
     * blind Gate 2 attempts.)
     *
     * THE LORES NO-OP NEEDS NO `hires` TEST, and deliberately has none:
     * $F8 makes both masked values multiples of 8 and both clamp bounds
     * are multiples of 8, so in lores (stop - start) is ALREADY a
     * multiple of 8 and the round-up returns it unchanged. The
     * arithmetic states that property instead of a mode test asserting
     * it.
     */
    {
        uint16_t rounded = (uint16_t)(start + (((stop - start) + 7u) & 0xFFF8u));

        if (rounded <= AM_CHIPSET_DDF_MAX) {
            stop = rounded;
        }
    }
    last = stop;
    if (hires && (uint16_t)(stop + w.unit) <= AM_CHIPSET_DDF_MAX) {
        last = (uint16_t)(stop + w.unit);
    }
    w.end = (uint16_t)(last + w.unit);
    w.valid = 1;
    return w;
}

int main(void){ unsigned long n=0,bad=0,diffbase=0; am_chipset_t c; int h;
 for(unsigned s=0;s<1024;s++) for(unsigned e=0;e<1024;e++) for(h=0;h<2;h++){ c.ddfstrt=(uint16_t)s; c.ddfstop=(uint16_t)e;
   bpl_window_t a=win_r0565(&c,h), b=win_t7c(&c,h), z=win_base(&c,h); n++;
   if(a.start!=b.start||a.end!=b.end||a.unit!=b.unit||a.valid!=b.valid){ if(bad<5) printf("MISMATCH s=%x e=%x h=%d\n",s,e,h); bad++; }
   if(a.start!=z.start||a.end!=z.end||a.unit!=z.unit||a.valid!=z.valid) diffbase++; }
 printf("cases %lu, R0565 vs t7c mismatches %lu; R0565 vs base (D's own effect) %lu\n",n,bad,diffbase); return bad!=0; }
