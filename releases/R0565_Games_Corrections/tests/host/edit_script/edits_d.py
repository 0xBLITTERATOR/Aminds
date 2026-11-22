import sys
root = sys.argv[1]
import os as _os; exec(open(_os.path.join(_os.path.dirname(_os.path.abspath(__file__)), "edit_lib.py")).read())
C = "src/machine/am_chipset.c"
edit(C, """ * LOOP: a clamped window always ends by $DF (lores) or $DB (hires), so
 * hpos $00-$17's twelve even slots are CPU-eligible on every line no""", """ * LOOP: a clamped window always ends by $DF (lores) or $DB (hires), so
 * [R0565 (ADR-0026 Amendment A3): "ends by $DF in either mode" - at a
 * clamped hires stop of $D8 the unit after the stop is fetched and the
 * window ends at $E0; $DF < $E2 and hpos $00-$17 are not reached, so
 * the argument holds as written]
 * hpos $00-$17's twelve even slots are CPU-eligible on every line no""")
edit(C, """ *  4. THE LAST UNIT IS THE ONE STARTING AT THE CLAMPED STOP, plus - IN
 *     HIRES ONLY - one further unit, suppressed when it would start
 *     past the $D8 clamp. This is what makes F-BP9's "only one word is
 *     fetched at this limit" MECHANICAL rather than a named exception:
 *     at stop $D8 the pair's second unit would start at $DC, so it does
 *     not happen; at stop $D4 it starts at $D8 and does.""", """ *  4. THE LAST UNIT IS THE ONE STARTING AT THE CLAMPED STOP, plus - IN
 *     HIRES ONLY - one further unit, suppressed when it would start
 *     past the $D8 clamp. This is what makes F-BP9's "only one word is
 *     fetched at this limit" MECHANICAL rather than a named exception:
 *     at stop $D8 the pair's second unit would start at $DC, so it does
 *     not happen; at stop $D4 it starts at $D8 and does.
 *     [R0565 (ADR-0026 Amendment A3, RATIFIED 2026-11-22, his Q4 a):
 *     EXCEPT WHEN THE MASKED-CLAMPED DDFSTOP ITSELF IS $D8 - then the
 *     further unit IS fetched, at $DC, and the window ends at $E0:
 *     node0072's "DDFSTRT = DDFSTOP - (4 * (word count - 2)) for high
 *     resolution", 44 words at $30/$D8 (Lionheart) and 50 at $18/$D8.
 *     node0085's "only one word is fetched at this limit" is the
 *     recorded dissent, R-DDF-D8. A stop of $D4-$D7 that A1's rounding
 *     lands on $D8 keeps the suppression ($38/$D4 = 41).]""")
edit(C, """     * stands unrounded. Fact 4 above then runs on that stop, unchanged.""",
     """     * stands unrounded. Fact 4 above then runs on that stop, unchanged.
     * [R0565 (ADR-0026 A3): fact 4 runs on it with A3's one clause - the
     * further hires unit is also fetched when the CLAMPED stop (kept
     * below as clamped_stop, before this rounding) is $D8.]""")
edit(C, """    if (stop > AM_CHIPSET_DDF_MAX) {
        stop = AM_CHIPSET_DDF_MAX;
    }
    w.start = start;
    if (stop < start) {""", """    if (stop > AM_CHIPSET_DDF_MAX) {
        stop = AM_CHIPSET_DDF_MAX;
    }
    clamped_stop = stop;   /* R0565 (ADR-0026 A3): the masked-clamped stop, before A1's rounding */
    w.start = start;
    if (stop < start) {""")
edit(C, """    uint16_t stop = (uint16_t)(chipset->ddfstop & mask & 0x00FFu);
    uint16_t last;

    w.unit = hires ? 4u : 8u;""", """    uint16_t stop = (uint16_t)(chipset->ddfstop & mask & 0x00FFu);
    uint16_t clamped_stop;
    uint16_t last;

    w.unit = hires ? 4u : 8u;""")
edit(C, """    last = stop;
    if (hires && (uint16_t)(stop + w.unit) <= AM_CHIPSET_DDF_MAX) {
        last = (uint16_t)(stop + w.unit);
    }""", """    last = stop;
    /* R0565 (ADR-0026 A3): the further hires unit, suppressed past the $D8
     * clamp except at a masked-clamped stop of $D8 itself (node0072's
     * formula; node0085 the dissent). There the rounding never moved the
     * stop ($D8 is on the grid, or the rounding would pass $D8), so
     * stop == clamped_stop == $D8 and last is $DC. */
    if (hires && ((uint16_t)(stop + w.unit) <= AM_CHIPSET_DDF_MAX || clamped_stop == AM_CHIPSET_DDF_MAX)) {
        last = (uint16_t)(stop + w.unit);
    }""")
edit(C, """ *   $DB in hires (4-CCK unit) and $DF in lores (8-CCK unit) - both
 *   short of the 227/228-CCK line, so the ordinary clause above has""", """ *   $DB in hires (4-CCK unit) and $DF in lores (8-CCK unit) - both
 *   [R0565 (ADR-0026 A3): "$DF in either mode" - a clamped hires stop
 *   of $D8 fetches its further unit at $DC and the window ends at $E0]
 *   short of the 227/228-CCK line, so the ordinary clause above has""")
edit(C, """                 * ON OVERFLOW - the 50th landing of a line the DDF clamps
                 * to at most 49 - the run is flushed and the landing""", """                 * ON OVERFLOW - the 50th landing of a line the DDF clamps
                 * to at most 49 - the run is flushed and the landing
                 * [R0565 (ADR-0026 A3): at most 50 - $18/$D8 hires
                 * lands 50 times, ending at $E0; 64 still covers it]""")
edit("include/aminds/am_chipset.h", """     * carries at most (220 - 24)/4 = 49 landings (lores 25). 64 is the""",
     """     * carries at most (220 - 24)/4 = 49 landings (lores 25). 64 is the
     * [R0565 (ADR-0026 A3): 50 hires landings for $18/$D8, the last
     * unit at $DC and the window ending at $E0; still under 64]""")
print("D ok", root)
