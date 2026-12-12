/*
 * test_copper_skip_halt.c - R0585 (ADR-0027 Amendment A2, CC-50): a taken SKIP does not step over a MOVE the Copper may not write; the MOVE is fetched
 * (its two slots spent) and refused, and the Copper halts (CC-18', R0458). T-S1 .. T-S12 of releases/R0585_Copper_Skip_Halt/specs/spec.md section 4.
 * ONE SOURCE, BUILT TWICE (machine; Frozen Reference with R0585_TREE_REFERENCE). Written from the amendment text, the AHRM encodings (F-CP2/F-CP4) and the
 * emulators' order (both read IR2 before the protection test), never from the code's own values.
 */
#include "r0585_common.h"

static insn_t mv(uint16_t off, uint16_t val) { insn_t i; i.ir1 = move_ir1(off); i.ir2 = val; return i; }

static void report(const char *what, const outcome_t *o)
{
    printf("    (%s: armed %d halted %d marked %d state %u pc LIST1+%u claims_total %u cmp %d claims_after_cmp %u)\n", what, o->armed, o->halted, o->marked,
           (unsigned)o->state, (unsigned)(o->pc - LIST1), o->claims_total, o->compare_seen, o->claims_after_cmp);
}

int main(void)
{
    outcome_t o1, o5, o;
    insn_t i;
    unsigned k;
    static const uint16_t refused_clear[] = { 0x003Eu, 0x0040u, 0x007Eu };

    printf("R0585 - the Copper halts on a taken SKIP's skipped MOVE it may not write (%s)\n", TREE_NAME);

    /* T-S1 */
    run_list(&g_m, 0, 1, mv(OFF_BLTDDAT, 0xFFFFu), -1, &o1);
    report("T-S1", &o1);
    CHECK(o1.armed && o1.halted && o1.state == (uint8_t)AM_CHIPSET_COP_HALTED && !o1.marked && o1.pc == LIST1 + 12u,
          "*** T-S1 a taken SKIP over a MOVE to $000 HALTS the Copper: MARK not written, cop_pc past both words of the refused MOVE (LIST1 + 12)");

    /* T-S2 */
    CHECK(o1.halted && o1.compare_seen && !o1.halted_at_compare && o1.claims_after_cmp == 2u && o1.cck_after_cmp >= 4u,
          "*** T-S2 the halt costs the MOVE's TWO SLOTS: exactly 2 Copper claims after the SKIP's compare tick (IR1, IR2), HALTED not set on the compare tick itself");
    CHECK(o1.claims_total == 7u,
          "*** T-S2 the whole list claims 7 slots from the arm (WAIT 2 + WAKEUP 1 + SKIP 2 + MOVE 2), counted independently of the skip");

    /* T-S1b: Rainbow Islands' own word $F000,$317C */
    { insn_t w; w.ir1 = 0xF000u; w.ir2 = 0x317Cu; run_list(&g_m, 0, 1, w, -1, &o); }
    CHECK(o.halted && !o.marked && o.pc == LIST1 + 12u,
          "*** T-S1b the MOVE words $F000,$317C (register field 0, bits 15-9 set: Rainbow Islands' own) are refused: HALTED, cop_pc LIST1 + 12");

    /* T-S3 */
    run_list(&g_m, 0, 1, mv(OFF_BPL2MOD, XVAL), -1, &o);
    CHECK(o.armed && !o.halted && o.marked && g_m.chipset.bpl2mod != (int16_t)XVAL,
          "*** T-S3 a taken SKIP over an ALLOWED MOVE steps over it as before: no halt, X not written, MARK written");

    /* T-S4 */
    i.ir1 = wait_ir1(0xFFu, 0xFEu); i.ir2 = wait_ir2(0x7Fu, 0xFEu);
    run_list(&g_m, 0, 1, i, -1, &o);
    CHECK(o.armed && !o.halted && o.marked,
          "*** T-S4 a taken SKIP over a WAIT steps over it (the any-instruction skip, row R-COP-SKIP-MOVEONLY, unchanged): no halt, MARK written");
    i.ir1 = wait_ir1(0xFFu, 0xFEu); i.ir2 = skip_ir2(0x7Fu, 0xFEu);
    run_list(&g_m, 0, 1, i, -1, &o);
    CHECK(o.armed && !o.halted && o.marked,
          "*** T-S4 a taken SKIP over a SKIP steps over it (the same row): no halt, MARK written");

    /* T-S5 */
    run_list(&g_a, 0, 0, mv(OFF_BLTDDAT, 0xFFFFu), -1, &o5);
    report("T-S5", &o5);
    CHECK(o5.halted && !o5.marked && o5.pc == LIST1 + 12u && o5.compare_seen && o5.claims_after_cmp == 2u,
          "*** T-S5 a SKIP NOT taken leaves the MOVE to be fetched and refused by CC-18' (the old path): HALTED, cop_pc LIST1 + 12, the same 2 claims after the compare");

    /* T-S6 */
    run_list(&g_m, 1, 1, mv(OFF_BLTCON0, XVAL), -1, &o);
    CHECK(o.armed && !o.halted && o.marked && g_m.chipset.blt_con0 != XVAL,
          "*** T-S6 with CDANG set a taken SKIP over a MOVE to $040 steps over it (allowed): no halt, X not written, MARK written");
    run_list(&g_m, 0, 1, mv(OFF_BLTCON0, XVAL), -1, &o);
    CHECK(o.halted && !o.marked && o.pc == LIST1 + 12u && g_m.chipset.blt_con0 != XVAL,
          "*** T-S6 with CDANG clear the same list HALTS (offset $040 refused), cop_pc LIST1 + 12");

    /* T-S7 */
    for (k = 0u; k < 3u; k++) {
        run_list(&g_m, 0, 1, mv(refused_clear[k], XVAL), -1, &o);
        CHECK(o.halted && !o.marked && o.pc == LIST1 + 12u,
              "*** T-S7 CDANG clear: a taken SKIP over a MOVE to $%03X HALTS (the same cop_move_allowed as CC-18')", (unsigned)refused_clear[k]);
    }
    run_list(&g_m, 0, 1, mv(0x0080u, XVAL), -1, &o);
    CHECK(o.armed && !o.halted && o.marked, "*** T-S7 CDANG clear: a taken SKIP over a MOVE to $080 (COP1LCH, always allowed) steps over it");
    run_list(&g_m, 1, 1, mv(0x003Eu, XVAL), -1, &o);
    CHECK(o.halted && !o.marked && o.pc == LIST1 + 12u, "*** T-S7 CDANG set: a MOVE to $03E still HALTS (below $40 is never writable)");
    run_list(&g_m, 1, 1, mv(0x0040u, XVAL), -1, &o);
    CHECK(o.armed && !o.halted && o.marked, "*** T-S7 CDANG set: a MOVE to $040 is stepped over");
    run_list(&g_m, 1, 1, mv(0x007Eu, XVAL), -1, &o);
    CHECK(o.armed && !o.halted && o.marked, "*** T-S7 CDANG set: a MOVE to $07E is stepped over");

    /* T-S8: the word after the SKIP has bit 0 set (a WAIT) but would read as a refused MOVE offset; a WAIT for line 2 would stall the list if executed */
    i.ir1 = 0x0201u; i.ir2 = 0xFFFEu;
    run_list(&g_m, 0, 1, i, -1, &o);
    CHECK(o.armed && !o.halted && o.marked,
          "*** T-S8 a WAIT $0201,$FFFE after the taken SKIP (bit 0 set, offset field 0) is stepped over, not taken for a MOVE: no halt, MARK written promptly");
    i.ir1 = 0x0241u; i.ir2 = 0xFFFEu;
    run_list(&g_m, 0, 1, i, -1, &o);
    CHECK(o.armed && !o.halted && o.marked,
          "*** T-S8 a WAIT $0241,$FFFE (offset field $040, CDANG clear) is stepped over as well: no halt, MARK written promptly");

    /* T-S9 (a): the vertical-blank reload clears HALTED, the halt recurs the next field */
    run_list(&g_m, 0, 1, mv(OFF_BLTDDAT, 0xFFFFu), -1, &o);
    chip_write(&g_m, AM_CHIPSET_CUSTOM_DMACON, (uint16_t)DMACON_COPEN);   /* COPEN off: the reload alone is observed (test_copper group 3b's method) */
    CHECK(o.halted && drive_to(&g_m, 0u, 2u) && g_m.chipset.cop_state == (uint8_t)AM_CHIPSET_COP_FETCH1 && g_m.chipset.cop_pc == LIST1,
          "*** T-S9 the VERTICAL-BLANK RELOAD clears the new halt: FETCH1, cop_pc = COP1LC");
    chip_write(&g_m, AM_CHIPSET_CUSTOM_DMACON, (uint16_t)(DMACON_SET | DMACON_COPEN));   /* COPEN on again at the reload */
    CHECK(run_to_halt(&g_m, 300u) && g_m.chipset.cop_pc == LIST1 + 12u,
          "*** T-S9 and the same list halts again the next field (Rainbow Islands' pattern), cop_pc LIST1 + 12");
    /* (b): a CPU READ of COPJMP1 with a new list resumes it */
    run_list(&g_m, 0, 1, mv(OFF_BLTDDAT, 0xFFFFu), -1, &o);
    list_put(&g_m, LIST2, 0u, move_ir1(OFF_BPL1MOD), (uint16_t)MARK1);
    list_put(&g_m, LIST2, 1u, wait_ir1(0xFFu, 0xFEu), wait_ir2(0x7Fu, 0xFEu));
    chip_write(&g_m, AM_CHIPSET_CUSTOM_COP1LCH, (uint16_t)((LIST2 >> 16) & 0x0007u));
    chip_write(&g_m, AM_CHIPSET_CUSTOM_COP1LCL, (uint16_t)(LIST2 & 0xFFFEu));
    (void)bus_read16(&g_m, 0x00DFF088u);
    CHECK(o.halted && run_to_mark(&g_m, 64u),
          "*** T-S9 a CPU READ of COPJMP1 RESUMES the halted Copper at COP1LC (R0458's exit): the new list's MARK lands");

    /* T-S10: the halted state after the taken SKIP equals the halted state after the not-taken SKIP (the old path) */
    CHECK(o1.halted && o5.halted && o1.state == o5.state && o1.pc == o5.pc && o1.ir1 == o5.ir1 && o1.ir2 == o5.ir2 && o1.ir1 == move_ir1(OFF_BLTDDAT) && o1.ir2 == 0xFFFFu,
          "*** T-S10 the new path ends in exactly CC-18''s state: cop_state, cop_pc, cop_ir1, cop_ir2 equal to the not-taken SKIP's halt (IR1 $0000, IR2 $FFFF)");

    /* T-S11: residue (a), declared (his Q3 a) and pinned: the choice is made at the compare from COPCON then, the refusal at IR2 time from COPCON then */
    run_list(&g_m, 0, 1, mv(OFF_BLTCON0, XVAL), 1, &o);
    CHECK(o.armed && !o.halted && o.marked && g_m.chipset.blt_con0 == XVAL,
          "*** T-S11 residue (a), peek 'refused': CDANG set by the CPU after the compare and before the MOVE's IR2 -> the MOVE is EXECUTED (X written; the emulators skip it)");
    run_list(&g_m, 1, 1, mv(OFF_BLTCON0, XVAL), 0, &o);
    CHECK(o.armed && !o.halted && o.marked && g_m.chipset.blt_con0 != XVAL,
          "*** T-S11 residue (a), peek 'allowed': CDANG cleared after the compare -> the MOVE stays skipped (X not written; the emulators halt)");

    return r0585_finish("test_copper_skip_halt");
}
