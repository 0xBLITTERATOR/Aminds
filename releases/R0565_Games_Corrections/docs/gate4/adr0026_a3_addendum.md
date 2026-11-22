ADR-0026 Amendment A3 - ADDENDUM D-A3.1 (A3.2), REVISION 2 (RATIFIED 2026-11-22)
================================================================================

Status: RATIFIED by Francesco 2026-11-22, on the approach, before this text was written. The question, as the session put it to him:
  "R0565, Spooky Town t=10: ratifichi un'aggiunta in stile D-A3.8? La condizione D si scrive in un modo equivalente (identico su tutti i
   2.097.152 casi), solo nella macchina, mentre la Reference tiene il testo della specifica. Dopo: Gate 2 cieco sul testo, prove sul PC e
   una seduta di 2 avvii (Spooky Town per la regola L, Workbench 1.3 per l'Oracolo)."
His answer, as received: "a: ratifico (Recommended)".
Blind Gate 2, attempt 1 (docs/gate4/gate2_d_a3_1_blind_review_1.md): BLOCKED on B-1 (two text claims), conditions C-1 to C-4, notes
N-1 to N-5; this revision 2 answers it point by point (docs/gate4/gate2_d_a3_1_response_1.txt). No src/ change, no new image. Where this text and the question differ, the
question is what he ratified; one difference is declared in item 9 (the sitting: one boot, not two, by the coordinator's plan after boot
2 was already run; it is his to confirm).

Name. ADR-0026 A3 numbers its sections A3.0 to A3.9 and states its one decision, unnumbered, in A3.2 ("The decision"). This addendum is the
first numbered decision in that sequence: D-A3.1. Other texts cite it as "ADR-0026 D-A3.1 (A3.2)", so that it is read neither as A3's
section A3.1 ("Why") nor as ADR-0023's D-A3.1 (R0563). The form is D-A3.8's (ADR-0023 A3, R0563): decision, rationale, evidence, what
stays, the checks, the section 7.2 disclosure, the board obligation.
Model in force: Opus 5.5 (claude-opus-5-5), the gate-new-mechanism-implementation subagent on the coordinator's brief.
Paths are under releases/R0565_Games_Corrections/ unless they start with / or name a top-level directory (docs/adr/, src/, reference/,
tests/).

Revision history:
  - Revision 1 (db70243a / c0980f98, R0565 Gate 4 rework, 2026-11-22): blind Gate 2 attempt 1 BLOCKED on B-1.
  - Revision 2 (this text): B-1 (a) (t7c was not the only text to give x1's block order back; what selected it is the smallest structural
    distance from x1: "Why", item 5, item 10 (D)); B-1 (b) (t7c's residual difference from x1 is mostly its own reshape of the tick, not
    B's: "Why", item 5, item 6); C-1 (the investigation's evidence committed in docs/gate4/evidence_t7c/investigation/ and cited; the
    "21, B's only" figure corrected to the check's 24); C-2 (item 9's outcomes completed); C-3 (item 9: the two differences from D-A3.8
    item 9 stated beside c4's cost, for his answer); C-4 option (a) (item 5: what "there" means in the source comment); N-1, N-2, N-3
    ("Why"); N-5 (item 8: the register row). Evidence paths below are under docs/gate4/evidence_t7c/ ("investigation/" its subfolder).


Why. Boot 1 of the sitting (docs/gate4/sitting_notes.md) read rule L failing on Spooky Town on the c1 F image (eb4cfcf4...): t = 10,
lead_min_us -9,905 us, 29 strict-late fields; every other window held. The investigation (docs/gate4/t10_investigation.md, run by the
gate-deep-investigation subagent on Opus 5.5, host only) found:

  ESTABLISHED
  - The guest's work at t = 5-10 is comparable in the two machines [N-1; revision 1 said "the same"]: 1,755,726 68000 instructions in R0565 against 1,759,749 in the base
    (09482676 against df21fe79, work_count); the disk LED off at colour clock 27,797,867 against 27,804,222. No correction adds emulated
    work at t = 10 (G gives a 313-line field one more line of deadline, counted in colour clocks).
  - D's text causes the re-layout of the per-colour-clock function enter_one_cck.part.0, into which bpl_ddf_window is inlined: base plus D
    alone changes it (2,796 -> 2,768 instructions, 1,813 in changed regions; the sat image 1,827), and R0565 minus D (imgg-nod) is 24
    instructions in changed regions from x1, exactly what base plus B alone (img-pB) reads; A, C, E, F and G alone read 0 (each figure
    check_cck_structure.sh's strict SC1 against x1's ELF, investigation/variants_sc1_vs_x1.txt). [C-1; revision 1 said "21, B's only":
    21 was one side of the investigation's DWARF attribution count (14 regions, 17 / 21 instructions), not the check's figure.] A, C, E, F
    and G change other functions (C the memory accessors and the step loop, E and F the step loop, G the bus functions and
    am_memory_write16). Base plus all seven corrections rebuilds the sat image byte for byte (eb4cfcf4...).
  - D's clause never runs at t = 10 (no BPLEN). What moves is the block order: aud_arc from +0x468 to +0x720, behind cop_tick (+0x480) and
    spr_tick (+0x510) (investigation/block_order_vs_x1.txt, from the attr-* files). The audio arcs run on every colour clock for every
    channel only at AUDxPER = 1 with audio DMA on. Over the WHOLE title (work_count over all 18,500 fields of Spooky Town, field-end
    samples, investigation/wc-t7c-18500.audio.txt) an enabled audio channel has a period under 100 only in fields 313-391, its DMA switched
    off during field 392: the t = 10 stretch. Elsewhere the smallest enabled period is 113. A period set and cleared inside one field would
    not be seen by a field-end sample. [N-3; revision 1 cited a source of 1,000 fields for a claim about the whole title.]
  - In the 56 windows with slack in both boots, R0565 equals or beats x1 (median +66.5 us, better in 34); t = 120 is much better (-468 us,
    3 late, against x1's -4,388 us, 71).
  INFERRED, NOT ESTABLISHED
  - That the re-layout costs the 7.4 ms at t = 10. It is the more likely reading: the loss stays inside the period-1 stretch, there are
    fewer late fields each deeper, and R0563 found the same correlation between this function's layout and t = 10 across seven images.
    A one-off stall of 7.4 ms or more inside a 1.6 s stretch cannot be excluded from one boot (its likelihood is not quantified [N-2; revision 1 repeated the investigation's "a
    few percent", which has no derivation]).
  - Why that layout costs time on the Cortex-A72: unknown (no counter was read; the sources the Manifest authorises say nothing about the
    A72).


D-A3.1 (A3.2): In the new machine, D's clause is written in an equivalent form.
-------------------------------------------------------------------------------

1. The text. In src/machine/am_chipset.c, bpl_ddf_window's extra-unit test, which A3.5 and specs/spec.md section D give as
     if (hires && ((uint16_t)(stop + w.unit) <= AM_CHIPSET_DDF_MAX || clamped_stop == AM_CHIPSET_DDF_MAX)) {
   is written in the new machine as
     if (hires && (uint16_t)(stop + w.unit) <= (uint16_t)(AM_CHIPSET_DDF_MAX + (uint16_t)((clamped_stop == AM_CHIPSET_DDF_MAX) * w.unit))) {
   (the investigation's variant t7c, edit-t7c.py, taken literally), with a reason comment above it (item 5). Nothing else in src/ or
   include/ changes. The Frozen Reference keeps the spec's text: reference/ is untouched, and so are the eighth correction's patch,
   MANIFEST.sha256 and the REFGUARD.
   Why the two texts are the same function. At this point stop is at most $D8: the clamp makes it so, and A1's rounding is applied only
   when the rounded stop is at most $D8. If the masked-clamped stop is $D8, the spec's test is true by its second term, and the new test
   reads stop + unit <= $D8 + unit, which is stop <= $D8, also true. Otherwise the new test's right side is $D8 and both read
   stop + unit <= $D8. The sums are at most $D8 + 4 = $DC, so the uint16_t casts never wrap; in lores, hires is 0 and neither test is read.
   This CONTRADICTS, for the new machine, the letter of two ratified texts, and leaves the rule they state unchanged:
   - specs/spec.md:182-186 (section D, "Rule, exactly"), which gives the condition's code word for word;
   - docs/adr/0026-bitplane-dma.md:1213 (A3.5, "Code (both trees, ...)"), which names the condition in the spec's form.
   The rule, A3.2 (docs/adr/0026-bitplane-dma.md:1172), is unchanged: the same windows, in both trees, for every input (item 4).
   And it qualifies spec J item 7 (specs/spec.md:500, the twin texts "statement for statement"): D now has one declared substitution (item 3).

2. The annotations. Each is added BELOW the ratified text it qualifies; no ratified sentence is rewritten or deleted. The form:
   "> **[Annotated by D-A3.1 (A3.2), the addendum to ADR-0026 Amendment A3 (R0565), RATIFIED by Francesco 2026-11-22 ("a: ratifico
   (Recommended)"); 2026-11-22.]** *...*". Line numbers are those of 294e90d0, before any annotation.
   (a) docs/adr/0026-bitplane-dma.md:1213 (A3.5's code bullet): "In the new machine the condition is written in D-A3.1's equivalent form
       (stop + unit <= $D8 + unit * (clamped_stop == $D8)); the Frozen Reference keeps the text above. check_r0565_twins.sh declares the one
       substitution and check_d_addendum_equiv.sh holds the two texts the same function over every input."
   (b) specs/spec.md, after the rule's code block and its sentence (:182-187): the same, with the reason in one line.
   (c) specs/spec.md:500-508 (J item 7): "For D, statement for statement but for one declared substitution (D-A3.1 (A3.2))."
   (d) docs/adr/0026-bitplane-dma.md, below A3's first status paragraph (:1151): a pointer to this addendum at the end of the ADR.

3. The text check. check_r0565_twins.sh (tests/host/) compared D's whole function (bpl_ddf_window, comments included) in the two trees.
   It now compares it with ONE declared, exact substitution, in the manner of R0563's check_ipl_text.sh declared(): D_OLD, the Reference's
   condition line, must occur EXACTLY ONCE in the Reference's function, and D_NEW, the reason comment followed by the new condition line,
   EXACTLY ONCE in the new machine's; with D_OLD replaced by D_NEW, the Reference's function must equal the new machine's character for
   character. So no other statement of the function, and not the comment either, can drift between the trees without failing verify. The
   signature check ("clamped_stop == AM_CHIPSET_DDF_MAX" present in the new machine's function) stays.
   Shown to fail (scratch copies, docs/gate4/t7c_record.md): with the spec's text back in the machine; with one other character of the
   machine's function changed; with one word of the comment changed; and with a wrong clause in the addendum's shape (clamped_stop >= $D4).
   The mutants. mutate_games.py's D-M1 to D-M3 named the spec's text, which the new machine no longer holds. Each now carries one anchor per
   tree, the same mutation of the same rule in that tree's text:
     D-M1  the extra unit always fetched in hires        ref: the spec's condition -> "if (hires) {"; new: the addendum's condition -> the same
     D-M2  D's clause removed                            ref and new: -> "if (hires && (uint16_t)(stop + w.unit) <= AM_CHIPSET_DDF_MAX) {"
     D-M3  the clause widened to clamped_stop >= $D4     ref: "|| clamped_stop >= 0x00D4u"; new: "(clamped_stop >= 0x00D4u) * w.unit"
   Each pair is the same function over all 2,097,152 inputs (a scratch program built from both trees' texts with the mutants applied:
   0 differences in each pair; each mutant differs from the rule on 7,680, 140,800 and 7,680 inputs). All three must be killed in both
   trees by the tests the spec names.

4. The equivalence test. tests/host/check_d_addendum_equiv.sh reads bpl_ddf_window, bpl_window_t and AM_CHIPSET_DDF_MIN/MAX from BOTH trees'
   am_chipset.c as they are (the type and the bounds required equal; the function required to read ddfstrt and ddfstop only), builds them
   into one host program beside a two-field am_chipset_t, and compares the windows (start, end, unit, valid) for every DDFSTRT and DDFSTOP
   from 0 to 1023 in both modes: 1024 x 1024 x 2 = 2,097,152 cases. PASS iff 0 differ. Its control, so that a harness that cannot see a
   difference cannot pass: the Reference's function with D's clause removed must differ from the Reference on exactly 140,800 cases, D's own
   effect (A3.0's 8,800 raw pairs, each repeated 16 times over the 10-bit range). It is the investigation's ddf_equiv.c reading the live
   texts instead of copies. Wired into ctest (games_d_addendum_equiv) and verify.

5. Disclosure under Manifest section 7.2 (No Magic). The clause written in a second form is not a behavioural choice: both forms compute
   the same function of the same inputs (items 1 and 4), and the host shows the machine unchanged (the record). Its one reason is a board
   reading. What that reason rests on, stated exactly:
   ESTABLISHED
   - the layout difference and its cause: D's || form re-lays out enter_one_cck.part.0 (above, "Why"); with t7c the tick has x1's block
     order of the audio arcs, the Copper and the sprites again (aud_arc +0x468, cop_tick +0x738, spr_tick +0x7c8), and the audio path is
     x1's instruction for instruction apart from register renames, which R0565 minus D shows as well (the investigation, DWARF attribution
     of -g builds, investigation/attr-*; evidence_t7c/layout_vs_x1.txt);
   - but the tick is NOT x1's: SC1 still reads DIFFERS, 553 instructions in changed regions (50 regions) against 1,827 (377 regions) for
     the sat image. Those 553 are mostly t7c's OWN reshape of the tick (by attribution: blt_step 55, blt_line_pixel 49, apply_clock_bits 30,
     word_boundary 25, memset 21, bpl_ddf_window 10, ...), not B's: B alone and R0565 minus D read 24, so at least 529 of the 553 (about
     95 %) are not B's. R0565 without D is closer to x1 (24) than t7c is (553). [B-1 (b); revision 1 attributed the residual to B];
   - the machine is unchanged by it: the exhaustive equivalence (item 4); work_count over 1,000 fields byte-identical (the investigation);
     the barrier streams, the Oracles and the goldens (the record, docs/gate4/t7c_record.md);
   - the board image is the research image: the release's F Spooky image built from the commit by the Gate 3 recipe is cmp-identical to
     the investigation's 8d83b210... (item 7).
   NOT ESTABLISHED
   - that the re-layout costs the time at t = 10 (inferred; above), and so that t7c fixes it: only the board can say (item 9);
   - the processor mechanism on the Cortex-A72;
   - that t7c's remaining differences from x1 in the tick (553 instructions, mostly its own reshape) and the SC2 functions C and G change
     cost nothing: check_cck_structure.sh still reads DIFFERS (item 6).
   HOW t7c WAS CHOSEN [B-1 (a); revision 1 said t7c alone gave x1's block order back and none of the others did, which the investigation's
   own files contradict]. The investigation built ten other texts of the clause (t2, t3, t4, t6 a __builtin_expect hint, t7, t7b, t7d, t8,
   t9, t10) and one noinline variant (t5) (investigation/README.txt, edit-*.py). Three of the other texts also give x1's block order back:
   t7, t7b and t7d (t7 and t7d build the same image, e6629f03); t4, t8 and t10 put aud_arc first with cop_tick at +0x6c8; t2, t3, t6 and t9
   keep the sat image's order (t9 builds the sat image itself) (investigation/block_order_vs_x1.txt). The selection rule was the
   SMALLEST STRUCTURAL DISTANCE FROM x1 (SC1 against x1's ELF): t7c 553, t7b 604, t7 = t7d 713; the other texts 1,280 to 1,828; the
   noinline 2,589 (investigation/variants_sc1_vs_x1.txt). So the others range from 604 to 2,589. Only t7c's equivalence is proved.
   The source says the same at the clause (comment text only):
     /* ADR-0026 A3, addendum D-A3.1 (A3.2) (R0565 Gate 4; RATIFIED by Francesco 2026-11-22, "a: ratifico (Recommended)"): THE NEW MACHINE
      * WRITES D's CLAUSE IN AN EQUIVALENT FORM, ON PURPOSE. The spec's "stop + unit <= $D8 || clamped_stop == $D8" is written here as
      * "stop + unit <= $D8 + unit * (clamped_stop == $D8)". The two are the same function: stop is at most $D8 at this point, so with a
      * clamped stop of $D8 both are true, and otherwise both read stop + unit <= $D8. Checked exhaustively: every DDFSTRT and DDFSTOP from 0
      * to 1023, in both modes, gives the same window (R0565 tests/host/check_d_addendum_equiv.sh, 0 of 2,097,152 differ). The reason is not
      * behaviour. With the spec's text the board compiler (GCC 15.2.1, -O3, LTO) lays out the inlined per-colour-clock function
      * (enter_one_cck.part.0) differently, the audio arcs placed behind cop_tick and spr_tick, and on Spooky Town rule L failed at t = 10
      * (-9,905 us, boot 1 of R0565's sitting); this text gives back R0563's sat layout there. That the layout costs the time is INFERRED, not
      * established (R0565 docs/gate4/t10_investigation.md). The Frozen Reference keeps the spec's text; check_r0565_twins.sh declares this
      * one substitution. */
   (In the source it is wrapped at 80 columns.) Read it with this precision [C-4, option (a)]: "this text gives back R0563's sat layout
   there" means the BLOCK ORDER of the audio arcs, the Copper and the sprites (above); the tick as a whole still differs from x1 (SC1 553).
   The comment stays as written, so that the image stays the research image 8d83b210 (item 7). Stated that way it rests where D-A3.8 rests (ADR-0023 A3, R0563) and where R0559's F1
   rests: a compiler heuristic that nothing behavioural can see, read on one research boot, guarded by a structural check of the board
   compiler's output. One difference from D-A3.8: there the research boot came first and the ratification after; here he ratified the
   approach before the boot, so the condition of item 9 is what decides.

6. The structural check (check_cck_structure.sh, D-A3.8 item 4) is unchanged. On the release's F image it still reads DIFFERS (SC1: 553
   instructions in changed regions, mostly t7c's own reshape of the tick, B's alone being 24 [B-1 (b)]; SC2: C and G change
   am_memory_read16/write16 and the bus functions), so D-A3.8 item 4 (f)'s obligation stands:
   the sitting carries the Spooky Town rule-L row on this F image. Its base (R0564's sat F Spooky image) does not move here; it may move
   only at R0565's freeze, by D-A3.8 item 4 (g) (ii), if that row holds.

7. The identity, and the rebase clause (D-A3.8 item 6's form).
   - From a clean clone of the commit that carries this text in src/, build_r0565_images.sh's F recipe (name r0565-f, disk
     spooky_town_fixed.adf, the F configuration) must give a kernel8.img cmp-identical to the research image
     8d83b2106298d5de9b0303cd377ee6da5415b5709d450de62fef33c20e38314a (955,620 bytes), the image the sitting boots. Measured at db70243a:
     identical, and its ELF identical to the research ELF (cf3d89b7...). It holds because the commit's src/ differs from the research
     tree (src-t7c-chk, the slim R0565 tree with edit-t7c.py) only in the comment: the comment strips are equal (gcc -fpreprocessed -dD -E
     -P), and no file in src/ or include/ depends on line numbers or file text.
   - The cmp is repeated at the freeze commit and on the commit that lands on main. If main changes any build input of the board image
     (src/, include/, tools/rpi4-baremetal.toolchain.cmake, third_party/fatfs, src/hal/rpi4/CMakeLists.txt) before R0565 merges, the
     identity no longer holds by construction and the Spooky Town rule-L row is read again on the rebased F image before the freeze.

8. Consequences.
   - D's condition is written twice (spec form in the Reference, t7c in the machine): a maintainability cost (Manifest section 7.3, fourth)
     taken for performance (third), held by items 3 and 4. It is the second such text in the machine after D-A3.8's derive_ipl.
   - Any later release that touches am_chipset.c, am_bus.c, am_memory.c or am_machine.c can reshape the tick again; D-A3.8's check reports
     it, and by his answer b it guards by an obligation, not by a block.
   - Pins that move with this text: B12 (tests/check_smp_barrier.sh, src/machine/am_chipset.c b3224207... -> 53277fbf...) and CS7's R0565
     declared hunk for am_chipset.c (re-cut by R0563's method; the method first reproduced the old hunk byte for byte). No barrier pin and
     no golden moves.
   - No rule A-G changes.
   - The standing debt, registered [N-5]: twice now (D-A3.8 in R0563, D-A3.1 here) the board compiler's layout of the per-colour-clock
     function was steered by writing the code's text differently, with no mechanism established. The row R-CCK-TEXT-STEER, beside
     R-IPL-STAMPS in SIMD_PATHS_MILESTONE_STATE.md, carries it with its owner and trigger.

9. The board obligation, and the condition declared in advance.
   - THE ONE BOOT: kernel8-r0565-c3-f-spooky.img (8d83b210..., the F image, Spooky Town in DF0), Spooky Town to its end with the menu
     closed, log r0565_c3_f_spooky.log, rule L read by rule_l_reader.py in every window.
   The outcomes, declared before the boot [C-2: revision 1 had two; the run sheet carries the same cases in Italian]:
   - INVALID BOOT, NOT A VERDICT: the banner is not r0565-f, or the card's kernel is not 8d83b210... (its folder's SHA256SUMS); any FATAL
     line; the F12 menu opened; the log truncated before Spooky Town's end; or "aw: fields=" not 249 or 250 after t = 5. The boot is
     repeated; nothing is concluded from it.
   - CONFIRMS THE FIX: lead_min_us >= -5,000 us in EVERY window, t = 10 and t = 120 included, throttled 0 in every status line, AND his
     word that he noticed no slowdown and no crackle. Then D-A3.1 is adopted on that reading, and D-A3.8 item 4 (g) (ii) allows the
     structural check's base to move at R0565's freeze to the freeze's F Spooky image.
   - RULE L HOLDS, BUT throttled is not 0 somewhere, or he reports a slowdown or crackle: NOT a confirmation. The reading is reported to
     him as found (the windows, the throttle lines, his words) and the fix is not adopted on it until he decides.
   - t = 10 HOLDS BUT ANOTHER WINDOW FAILS: it supports the inferred cause at t = 10 and does not refute it; it reports a new failure. Rule L
     does not hold on this image, R0565 does not freeze on the reading, and that window is investigated on its own.
   - t = 10 FAILS AGAIN (below -5,000 us): the inferred cause is refuted for t7c, and R0565 does not freeze on this reading. The next
     suspects: t7c's own residual reshape of the tick (553 instructions from x1, item 5); the CPU-path reshapes the investigation named
     (G's bus functions, C's accessors, the E and F step loop); or a one-off stall. The controls that separate them: a repeat boot of c1
     or c3 (one-off against systematic), and a research boot of R0565 minus D (imgg-nod, SC1 24 from x1: the tick nearest x1, without D's
     rule, so a research image only, never a shipped one). Whether to keep t7c then (it costs nothing on the host and changes no behaviour)
     is a separate question for him.
   - THE BOARD ORACLE ROW. His question named two boots, the second Workbench 1.3 for the Oracle. Boot 2 of the first sitting (the c2 H
     image, 950a944d..., the Gate 3 code, log r0565_c2_h_wb13.log) had already been run, and its board Oracle has since been read:
     tools/board_compare_exit.sh with build-r0565-cmp, "PASS over 10720 fields (script 0 events, host 10722 fields)", EXIT 0, on his copy
     of the card's Wb13_1.adf ("ok copiato"; docs/gate4/sitting_notes.md, 41fbbe16). The coordinator's plan counts that row for the t7c
     machine too, by D-A3.8 item 9's ARGUMENT (recorded as an argument, not as a board measurement of the new code): the host output of the
     t7c machine equals the Gate 3 machine's (the same barrier stream on five titles, the Oracle at epsilon = 0; the record), the change is
     a C text with the same meaning that changes only how the compiler lays out the code, and the board Oracle compares the board's output
     with the host's, which has not changed. This turns his "2 avvii" into one: it is his to confirm. The c4 H image (built, not booted)
     is the fallback row, used only if he does not accept the argument and wants the Oracle read on the t7c code.
     THE TWO DIFFERENCES FROM D-A3.8 ITEM 9, for him to weigh beside c4's cost [C-3; the coordinator asks him and records his answer
     before the freeze]:
     (1) one leg of D-A3.8's argument is missing here: D-A3.8's restored text was main's, which had passed the board Oracle in every
         release up to R0564; t7c's code has never run under a board Oracle;
     (2) Manifest section 17.8: "Correctness under v2.x is measured, not argued", and on the board the comparison is against the
         scanline machine's own host run, "the same build, the same published state". c2 is the Gate 3 build, not c3's.
     THE COST OF MEASURING INSTEAD: one boot of c4 (499216d0..., id db70243a), Workbench 1.3 to at least t = 200 with the menu closed, and
     board_compare against the host run of the same id.
     [2026-11-22, after c0980f98: this paragraph said c2's board_compare was waiting on the card's ADF, true only until 41fbbe16. Fixed,
     not worked around.]

10. Alternatives (Manifest section 7.5).
   (A) Accept the c1 reading (t = 10 -9,905 us). Rule L would not hold on the shipped machine.
   (B) Re-cut the Reference's patch to t7c's text, so both trees carry it. Rejected: it would correct the Frozen Reference a second time for a
       reason that is not behaviour (D-A3.8 alternative D's reasoning), and the Reference is the spec's text by A3.5.
   (C) Steer the compiler with attributes, a per-file flag or a pragma. The investigation's noinline variant still reshaped the tick; the
       others are untested and less transparent (the reason would live in a build flag).
   (D) Another equivalent text. Ten were built besides t7c; three (t7, t7b, t7d) also give x1's block order back, and none is as close
       to x1 as t7c (604 and 713 against 553; item 5). [B-1 (a); revision 1 said none gave the order back.]
   (E) More evidence first (a repeat boot of c1, to tell a one-off from a systematic cost). Not needed to adopt t7c (the investigation); it
       costs a boot. Not chosen: his answer a.


What the host shows: docs/gate4/t7c_record.md (the equivalence, the twins, the mutants, the Oracles serial and cores, the barrier streams
against R0565's Gate 3 code, the goldens, the layout against x1, check_cck_structure.sh, verify, the images).
