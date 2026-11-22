import sys
root = sys.argv[1]
import os as _os; exec(open(_os.path.join(_os.path.dirname(_os.path.abspath(__file__)), "edit_lib.py")).read())
T = "src/machine/am_timing.c"
edit(T, """     * first: at the wrap vpos is 0 and every field count is at least
     * 262, and away from the wrap `lof` never changes.
     */""", """     * first: at the wrap vpos is 0 and every field count is at least
     * 262, and away from the wrap `lof` never changes.
     *
     * [R0565 (ADR-0040 Amendment A1, RATIFIED 2026-11-22): that premise
     * is gone - VPOSW bit 15 writes `lof` at any colour clock (G1,
     * am_timing_set_field_long). So the field test is made AT THE LINE
     * WRAP, as `vpos >= frame_line_count()` (C-IL7): a LOF change during
     * a field decides that field's length, and a LOF clear during line
     * 312 lets the line complete and ends the field after it (313 lines).
     * Without a mid-field write the two spellings are identical: `vpos`
     * changes only at a line wrap and `lof` only at the field wrap. The
     * invariant vpos < frame_line_count() now holds on return at every
     * colour clock except during that one line.]
     */""")
edit(T, """        timing->long_line = (uint8_t)(timing->long_line ^ 1u);
        timing->vpos = (uint16_t)(timing->vpos + 1u);
    }

    if (timing->vpos == frame_line_count(timing)) {
        timing->vpos = 0u;
        timing->frame += 1u;""", """        timing->long_line = (uint8_t)(timing->long_line ^ 1u);
        timing->vpos = (uint16_t)(timing->vpos + 1u);
        if (timing->vpos >= frame_line_count(timing)) {   /* C-IL7 (R0565, ADR-0040 A1): at the line wrap, >= */
            timing->vpos = 0u;
            timing->frame += 1u;""")
edit(T, """         * it short.
         */
        timing->lof = (uint8_t)(timing->lace ? (timing->lof ^ 1u) : 0u);
    }

    return AM_OK;
}""", """         * it short.
         *
         * [R0565 (ADR-0040 Amendment A1, RATIFIED 2026-11-22, his Q3 a):
         * C-IL3 IS RE-DECIDED - a wrap that finds LACE clear KEEPS the
         * flop. "Auto toggle" belongs to LACE (node0045); nothing states
         * that a non-interlaced wrap forces it, and VPOSW bit 15 writes it
         * (G1): after Kickstart 1.3's write at field 105 every
         * non-interlaced field is long, 313 lines. C-IL2's phase now
         * follows the written flop: with LOF = 1 the first interlaced field
         * is SHORT. Power-on and am_timing_reset still give 0 (G3).]
         */
            if (timing->lace) {
                timing->lof = (uint8_t)(timing->lof ^ 1u);   /* C-IL2; C-IL3 re-decided: kept */
            }
        }
    }

    return AM_OK;
}""")
# the C-IL comment block indentation: it sits between the two edits, inside the new nested block. Re-indent is cosmetic; leave.
edit(T, """am_status_t am_timing_field_is_long(const am_timing_t *timing, int *out_long)""", """/*
 * R0565 (ADR-0040 Amendment A1 G1, RATIFIED 2026-11-22) - THE FRAME FLOP WRITTEN. VPOSW bit 15 (node0045: "VPOSW 02A W A
 * Write vertical most significant bit (and frame flop)"; node015F: "Bit 15 LOF (Long-frame bit). Used to initialize
 * interlaced displays.") reaches here through am_bus_field_flop_write. It stores `is_long != 0` and advances nothing: the
 * current field's length follows it at the next line wrap (C-IL7), and VPOSR bit 15 reads it at once (ADR-0040 D4's
 * composition). `frame_line_count`'s "nothing writes any other value" stays true: the stored value is 0 or 1. The shape of
 * am_timing_set_interlace above.
 */
am_status_t am_timing_set_field_long(am_timing_t *timing, int is_long)
{
    if (timing == NULL) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    if (!timing->initialized) {
        return AM_ERROR_NOT_INITIALIZED;
    }
    timing->lof = (uint8_t)((is_long != 0) ? 1u : 0u);
    return AM_OK;
}

am_status_t am_timing_field_is_long(const am_timing_t *timing, int *out_long)""")
edit("include/aminds/am_timing.h", """am_status_t am_timing_tick(am_timing_t *timing);""", """am_status_t am_timing_tick(am_timing_t *timing);

/* R0565 (ADR-0040 Amendment A1 G1): writes the frame flop (VPOSW bit 15) - stores is_long != 0, advances nothing; the
 * current field's length follows it (C-IL7). Rejects NULL (AM_ERROR_INVALID_ARGUMENT) and an uninitialized clock
 * (AM_ERROR_NOT_INITIALIZED). Its one caller is am_bus_field_flop_write, the bus owning the clock's only non-const pointer. */
am_status_t am_timing_set_field_long(am_timing_t *timing, int is_long);""")
# ---- chipset class + select + decode
CH = "include/aminds/am_chipset.h"
edit(CH, """    AM_CHIPSET_CUSTOM_CLASS_READ_EFFECT /* am_chipset_custom_read_effect - READS */
};""", """    AM_CHIPSET_CUSTOM_CLASS_READ_EFFECT, /* am_chipset_custom_read_effect - READS */
    /*
     * R0565 (ADR-0040 Amendment A1 / ADR-0025 Amendment A1, G1,
     * RATIFIED 2026-11-22) - THE BEAM-WRITE CLASS, for VPOSW $02A
     * alone: its bit 15 writes the frame flop, which belongs to the
     * clock, not to the chipset. A WORD WRITE only, and only when the
     * memory has both the bus and the clock attached (else the
     * window's placeholder, the bench posture); memory routes it to
     * am_bus_field_flop_write (memory -> bus -> clock, R0467's shape)
     * and am_chipset_custom_write never receives it. V8 and VHPOSW stay
     * unclaimed: a write that rewrote the counters would let a memory
     * access move machine time backwards (ADR-0025 D4); the flop moves
     * no counter. A byte write stays ignored (CC-7); the Copper cannot
     * write it ($02A is below $40, node0052, cop_move_allowed).
     */
    AM_CHIPSET_CUSTOM_CLASS_BEAM_WRITE  /* am_bus_field_flop_write via memory - WORD WRITES */
};""")
edit(CH, """    AM_CHIPSET_CUSTOM_CLXDAT  = 186    /* $DFF00E, READ EFFECT   (R0429) */
};""", """    AM_CHIPSET_CUSTOM_CLXDAT  = 186,   /* $DFF00E, READ EFFECT   (R0429) */
    AM_CHIPSET_CUSTOM_VPOSW   = 187    /* $DFF02A, BEAM WRITE: bit 15, the frame flop (R0565, ADR-0040 A1 G1) */
};""")
edit("src/machine/am_chipset.c", """    case 0x0024u: select = AM_CHIPSET_CUSTOM_DSKLEN;    cls = AM_CHIPSET_CUSTOM_CLASS_WRITE; break;""",
     """    case 0x0024u: select = AM_CHIPSET_CUSTOM_DSKLEN;    cls = AM_CHIPSET_CUSTOM_CLASS_WRITE; break;
    case 0x002Au: select = AM_CHIPSET_CUSTOM_VPOSW;     cls = AM_CHIPSET_CUSTOM_CLASS_BEAM_WRITE; break;   /* R0565 (ADR-0040 A1 G1): bit 15 only, routed by memory */""")
# ---- memory
MM = "src/machine/am_memory.c"
edit(MM, """    case AM_CHIPSET_CUSTOM_CLASS_STROBE:
        break;          /* ANY access - ADR-0027 D1, F-CP12 */""", """    case AM_CHIPSET_CUSTOM_CLASS_STROBE:
        break;          /* ANY access - ADR-0027 D1, F-CP12 */
    case AM_CHIPSET_CUSTOM_CLASS_BEAM_WRITE:
        /* R0565 (ADR-0040 A1 G1): VPOSW, WORD WRITES only, and only with the
         * bus (the route) and the clock (the flop's owner) attached; the
         * bench posture and every read keep the window's placeholder. */
        if (!is_write || memory->bus == NULL || memory->timing == NULL) {
            return 0;
        }
        break;""")
edit(MM, """    if (timed && (address & 1u) == 0u
            && custom_reg_for_cycle(memory, address & 0x00FFFFFFu, 1, &reg, &cls)) {""", """    if (timed && (address & 1u) == 0u
            && custom_reg_for_cycle(memory, address & 0x00FFFFFFu, 1, &reg, &cls)) {
        /*
         * R0565 (ADR-0040 Amendment A1 G1, RATIFIED 2026-11-22): VPOSW's bit
         * 15 writes the frame flop, in the colour clock of this transfer -
         * memory -> bus -> clock (the bus owns the clock's only non-const
         * pointer, ADR-0015 E3; R0467's am_bus_drive_pins_event route). The
         * status is discarded on the structural argument above: the class
         * is admitted only with the bus and the clock attached.
         */
        if (cls == (uint8_t)AM_CHIPSET_CUSTOM_CLASS_BEAM_WRITE) {
            (void)am_bus_field_flop_write(memory->bus, (int)((value >> 15) & 1u));
            return;
        }""")
# ---- bus
edit("include/aminds/am_bus.h", """am_status_t am_bus_drive_pins_event(am_bus_t *bus);
""", """am_status_t am_bus_drive_pins_event(am_bus_t *bus);

/*
 * R0565 (ADR-0040 Amendment A1 G1, RATIFIED 2026-11-22) - VPOSW bit 15, the frame flop, written by a CPU word write to
 * $DFF02A. Memory calls it from its custom-register write branch (memory -> bus, the R0467 shape of
 * am_bus_drive_pins_event); it calls am_timing_set_field_long(bus->timing, is_long), the bus owning the clock's only
 * non-const pointer (ADR-0015 E3). Rejects NULL (AM_ERROR_INVALID_ARGUMENT) and an uninitialized bus
 * (AM_ERROR_NOT_INITIALIZED), as every bus entry does; the clock's own status otherwise.
 */
am_status_t am_bus_field_flop_write(am_bus_t *bus, int is_long);
""")
edit("src/machine/am_bus.c", """am_status_t am_bus_drive_pins_event(am_bus_t *bus)
{
    if (bus == NULL || !bus->initialized || bus->drive == NULL) {
        return AM_OK;               /* the bench posture, not an error */
    }
    return am_drive_pins_event(bus->drive, bus->chipset, bus->timing->cck);
}""", """am_status_t am_bus_drive_pins_event(am_bus_t *bus)
{
    if (bus == NULL || !bus->initialized || bus->drive == NULL) {
        return AM_OK;               /* the bench posture, not an error */
    }
    return am_drive_pins_event(bus->drive, bus->chipset, bus->timing->cck);
}

/* R0565 (ADR-0040 Amendment A1 G1): the frame flop's write, memory -> bus -> clock. The contract is at the declaration. */
am_status_t am_bus_field_flop_write(am_bus_t *bus, int is_long)
{
    if (bus == NULL) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    if (!bus->initialized) {
        return AM_ERROR_NOT_INITIALIZED;
    }
    return am_timing_set_field_long(bus->timing, is_long);
}""")
# ---- the VPOSW sentence in am_memory.h
edit("include/aminds/am_memory.h", """ *   - $DFF02A VPOSW and $DFF02C VHPOSW are DELIBERATELY NOT CLAIMED
 *     (Decision 4): the counters are Master Machine Time's own, and a
 *     device-window write that rewrote them would let a memory access
 *     move machine time BACKWARDS. Trigger: A REAL CONSUMER - R0431
 *     narrowed it (ADR-0025 D4 as amended by ADR-0040 D4): the
 *     interlace work arrived and needed neither register, because the
 *     field mechanism never writes the counters.""", """ *   - $DFF02A VPOSW and $DFF02C VHPOSW are DELIBERATELY NOT CLAIMED
 *     (Decision 4): the counters are Master Machine Time's own, and a
 *     device-window write that rewrote them would let a memory access
 *     move machine time BACKWARDS. Trigger: A REAL CONSUMER - R0431
 *     narrowed it (ADR-0025 D4 as amended by ADR-0040 D4): the
 *     interlace work arrived and needed neither register, because the
 *     field mechanism never writes the counters.
 *     [R0565 (ADR-0025 Amendment A1 = ADR-0040 Amendment A1, RATIFIED
 *     2026-11-22): VPOSW's BIT 15 IS CLAIMED - the frame flop is not a
 *     counter. A word write with the bus and the clock attached sets
 *     LOF to bit 15 (class BEAM_WRITE, routed to am_bus_field_flop_write);
 *     V8 and VHPOSW stay unclaimed, for the reason above.]""")
print("G ok", root)
