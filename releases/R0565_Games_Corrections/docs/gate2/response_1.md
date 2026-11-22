R0565 - GATE 2, ATTEMPT 1: THE RESPONSE (THE GATE 1 REWORK)
2026-11-22. Opus 5.5. The review is docs/gate2/blind_review_1.md (blind, Opus; at 2ec7cacc): BLOCKED (narrowly) on
findings 1 and 2, with conditions 3-12 and notes N1-N6. Every item is applied below. NO RULE A-G CHANGES: every
fix is a text, a test, an annotation, a row, or the removal of a redundant test that an existing rule makes
unreachable (item 10). None needs to go back to Francesco under docs/gate0/risposte.md's bounds. The five DA
DECIDERE points and the sitting are decided by his answers (risposte.md, 2026-11-22), and are now marked so in
every text.

Paths are relative to releases/R0565_Games_Corrections/. Line numbers are those of the reworked files.
Status lines read "text at commit a9b279f2" for the coordinator to stamp.

BLOCKING
1. CC-47's instruction-fetch clause claimed a bound UM 6.3.9.1 does not give. RESOLVED (text and row).
   - docs/gate1/adr_0011_a1.md:33 (A1.2 item 3): the clause now reads "today's value kept unchanged, outside
     R0565's scope (his Q6 covered data accesses only)". It quotes 6.3.9.1's "in the vicinity of the current
     instruction, even if the current instruction is a branch, a jump, or a return instruction". It says the
     model stacks the odd target, which for a far JMP/JSR/RTS/RTE is not in that vicinity: a disclosed
     divergence, not a convention inside the UM.
   - :73 (CC-47 row): the fetch case is removed from CC-47, which now covers data accesses only, inside "2-10
     bytes".
   - :115 (A1.9): new register row R-AE-FETCHPC. Its trigger: a title or test that RTEs through an
     instruction-fetch Address Error frame, or ADR-0035's level-2 prefetch work.
   - specs/spec.md:298 area, T-E14: pins the kept value as a disclosed divergence (R-AE-FETCHPC).
2. G's evidence misquoted (one VPOSW write); goldens check (2) would stop Gate 3. RESOLVED (measured, text, check).
   - Measured now, on the host, as the coordinator allowed (two jobs, nice 19; the ROM and ADFs read in place):
     docs/gate2/evidence/vposw_values.txt, with the scratch hook in docs/gate2/evidence/vposw_hook.diff.txt.
     The hook sits at the top of a copy of path_word_write in the new machine at 71a71467, built with Gate 0's
     probe (no Reference), and ran 400 fields of Workbench 1.3 and of Shinobi. Result, identical on both
     titles:
       - two word writes to $DFF02A in field 105, at line 273 hpos 78 (CCK 7,498,569) and line 274 hpos 66
         (CCK 7,498,784);
       - both from PC $FCAF90, MOVE.W D0,42(A1), op $3340, A1 = $DFF000;
       - both of value $8001 (LOF = 1, and V8 = 1 because VPOSR was read past line 255); LOF was 0 before;
       - no other write in fields 0-399.
     The reviewer's reading is confirmed: Gate 0's $FC16D8 was the line-start PC sample (AllocMem), not a
     writer.
   - docs/gate1/adr_0040_a1_0025_a1.md:23 (A1.1): rewritten to "two VPOSW write cycles", with the measured
     values and writer. Under G1 the second write leaves LOF as the first set it, so field 105 is the first long
     field, as Gate 0 measured. V8 = 1 in the word moves no counter (G1; T-G10).
   - specs/goldens_plan.md:48 (check (2)): rewritten to require no write in fields 0-104; exactly two in field
     105 at lines 273 and 274, both $8001 from $FCAF90; and none after. Any other count, value or writer stops
     Gate 3. N6's self-contradiction is gone, and the old text is quoted as fixed.
   - The rule is unchanged: Gate 0 measured 313-line fields from field 105, and that is still the prediction.

CONDITIONS
3. D's annotation list incomplete; Release Document item 6 false. RESOLVED.
   - docs/gate1/adr_0026_a3.md:26: the $DB bound is ADR-0026 Decision 2's own text (docs/adr/0026-bitplane-dma.md
     :167-169), relied on by A1 at :788, :917, :929-933 and :951-957. It is restated as "$DF in either mode".
   - :76 (A3.5): A1's dependent sections, each annotated under B-iv. They are A1.3.2 :629-640, whose argument
     from node0085's 49 loses its premise at $D8 while A1's rounding stands ratified; the A1.3.3 table :660-668
     (hires $18/$D8 becomes 50); A1.4 :805-812 ("six AHRM figures" becomes five); A1.7's I-8 and dissent A/B rows
     :915-917; :929-933; A1.8 :951-957; and :637.
   - :45 (A3.3): A1's two dissents under A3, counted (specs/tools/ddf_dissent.py.txt and _output.txt, which
     reproduce A1.7's own 49 and 24):
       - dissent A: 25 windows resolved (clamped stop $D8, $18/$D8 among them); 24 remain one word short of the
         emulators ($38/$D4: 41 against 42);
       - dissent B (24 windows, $3C/$D8 among them): survives at one word (41 against 42), as the reviewer said.
   - :11 (A3.0): the 480 windows Gate 0's scratch changed are where the emulators also read one word more; this
     is stated in fairness. Q4 asked for the manual's formula at $D8 only.
   - :69: the missing code comments and constants (Ref :4331 / new :4354; Ref :4452 / new :4475; am_chipset.h Ref
     :2888 / new :2901; am_denise.h:21). The landing cap of 64 still covers 50.
   - :110: the missing test sites, which are test_bitplane_dma.c's own oracle ddf_units/ddf_end (:304-324), :1308
     and :1642-1652.
   - specs/spec.md:218: the same list in section D.
   - R0565_Games_Corrections.md:63: item 6's false sentence is struck and annotated "fixed, not worked around".
   - The reviewer's independent sweep agrees with Gate 1's (8,800 / +1 / formula / 0 lores / end $E0): no change.
4. C's overlay clause omitted adjacent evidence. RESOLVED (rule unchanged).
   - docs/gate1/adr_0016_a1.md:36 (A1.3): "with OVL clear the two agree; with OVL set they do not". The rework
     read both at the same pins:
       - WinUAE maps the ROM over all 32 banks while OVL is set (memory.cpp:2702-2713: size = 32;
         map_banks(rb, 0, size, 0x80000)): a dissent;
       - vAmiga blends the ROM into pages $00-$07 only (Memory.cpp:935-938): agrees for $080000 and above.
     It also records vAmiga's $040000-$07FFFF ROM against H-M6 as adjacent, not R0565's; and node0171's "On some
     Amiga models, portions of the RAM still respond. On other models, no RAM responds", as text that names no
     range and decides nothing.
   - :21 (A1.2 item 4): one sentence pointing to the evidence.
   - :91 (A1.8): new dissent row R-CHIP-OVL, with CC-46's own trigger.
5. E's decoder table contradicted T-E-LEN's "0 mismatches". RESOLVED (both remedies).
   - specs/spec.md:263: MOVE's size code converted to bytes (1 -> 1, 3 -> 2, 2 -> 4) before ea_extension_bytes.
   - :267: the six CCR/SR immediates are a row of their own, returning 4.
   - :275: line-E register shifts (ss != 11) are a row of their own, returning 2. The memory form keeps
     2 + ea(op).
   - :307: T-E-LEN is limited to opcodes that can raise a data Address Error (word or long memory operand, or an
     implicit stack access). The excluded classes are named, and counts per class are recorded.
   - :318: new T-E-PREMISE. For every such opcode with an odd operand, it requires stacked PC = X +
     ae_consumed_bytes(op, SSW R/W). This is the dynamic counterpart of the regex scan.
   - docs/gate1/adr_0011_a1.md:98-99 (A1.7 items 3-4): the same.
6. E test cases that could not work. RESOLVED.
   - specs/spec.md:293, T-E6: `CMP.W (d16,PC),D0` ($B07A $0001), with PRM p.4-193 quoted. The model correctly
     raises vector 4 for $4A7A.
   - :298 onwards, T-E11/T-E12: user mode (SR $0000), an odd USP and an even SSP, with the SSWs stated ($0001
     for the push, $0011 for RTS's read). The odd-SSP double fault is named R-AE-DOUBLE.
   - docs/gate1/adr_0011_a1.md:93-94: the same in the acceptance.
7. F's failure path broke the retry contract. RESOLVED.
   - specs/spec.md:347: trace_pending is cleared on any non-AM_OK return of am_cpu_execute_instruction
     (ADR-0015 D6's retry; the retry samples T at its own top). T-F13 (:392) pins it, and F-M6 is its mutant.
   - :355: am_cpu_take_trace clears trace_pending and stopped only on success.
   - docs/gate1/adr_0087.md:32 (D1): the same.
   - :48 (D4): the primitive's steps are re-ordered as raise, then clear on success, then untouched on failure.
     They now match the spec.
8. Where F's clause goes. RESOLVED.
   - specs/spec.md:360 and docs/gate1/adr_0087.md:39: the clause goes immediately after clause (1)'s
     `bus.cpu_word_cycles = 0` (Ref am_machine.c:251, new :440), in the Reference's am_machine_step (:219) and in
     the new machine's static machine_step (:408), not in the wrapper (:336).
   - The "THE OBLIGATION TO REVISIT IS NAMED HERE ... trace" comment (Ref :274-280, new :463-469) is annotated as
     discharged for trace. The external reset stays named.
9. F tests. RESOLVED.
   - specs/spec.md:385, T-F6: the traced instruction raises the request itself (MOVE.W #$8020,$DFF09C, with
     INTENA $C020 beforehand), so step 1's poll cannot take it first. The interrupt's step follows CC-41,
     computed from the recorded cpu_req_cck. T-F11 inherits the corrected sequence.
   - :376 (setup): an RTE at $5000 (the level-3 handler); handlers at $6000/$6100/$6200 for vectors 5/6/7.
   - T-F12: the vector-5 handler is named.
   - :393: new T-F14 (CHK) and T-F15 (TRAPV), for D3. F-M2 is widened to vectors 5/6/7/32.
   - docs/gate1/adr_0087.md:110, :116: the same in the acceptance.
10. Mutant B-M4 could not be killed. RESOLVED (the smaller change: the test is dropped).
   - specs/spec.md:102: the tick's SPMODE test is removed. sdr_out_left != 0 implies SPMODE = 1, because rule 1
     starts only with SPMODE = 1 and CC-44 clears on 1 -> 0. The invariant is asserted by the new T-B10 (:126).
   - :133: Gate 1's B-M4 is withdrawn, and a killable B-M4 is named.
   - docs/gate1/adr_0022_a2.md:16 (A2.2 item 2) and the A2.5 code item: "while SPMODE = 1" needs no test of its
     own. The rule's text is unchanged in meaning.
11. G changes the interlace phase, unstated. RESOLVED (a stated consequence; rule unchanged).
   - docs/gate1/adr_0040_a1_0025_a1.md:41 (A1.2): after Kickstart's write the first interlaced field is SHORT
     (1 -> 0), where today it is long. This is the "312, then 313" order node004D prints. The board's weave
     (am_fb_rpi4.c:1340) and present gate (main.c:1441, :2173) follow LOF itself.
   - :81: C-IL2's row is annotated (rule unchanged).
   - :118 and specs/spec.md:448, T-G5: asserts the order both ways.
12. C-IL6 already used (R0431 drafted and struck it). RESOLVED: renamed C-IL7 everywhere.
   - docs/gate1/adr_0040_a1_0025_a1.md:8 records the reason (releases/R0431_Interlace_Timing/docs/adr_history.md
     :24) and the old spelling at eb8c6adf.
   - Renamed in spec.md, reference_correction_plan.md, ratifica.md and the Release Document.

NOTES
N1. SBCD/ABCD are byte-only. APPLIED.
    - docs/gate1/adr_0011_a1.md:67: R-AE-PREFETCH's real scope is MOVE writes, ADDX/SUBX/CMPM in .W/.L, and
      MOVE from SR.
    - specs/spec.md section E item 5: the same.
    - E-M3 being killed only by T-E-LEN is now explicit, through T-E-LEN's recorded class counts.
N2. node0171 and G4. APPLIED.
    - docs/gate1/adr_0040_a1_0025_a1.md:44: node0171 is quoted ("The 68000 RESET instruction works much like
      external reset or power on ... the ROM image appears at location $00000000"). It is weighed as naming the
      map and the overlay, not Agnus's frame flop, so G4 (his "a: solo l'accensione") stays a convention with
      C-IL3's trigger.
    - The loose "come gia' per LACE" is corrected: LACE does become 0 after RESET (BPLCON0 cleared and
      republished); only the clock is not reset.
N3. R0561 composes with B through am_cia_e_tick. APPLIED.
    - docs/gate1/adr_0022_a2.md:74: R0561's row is to read "on rebase onto R0565, re-check L1's text and
      check_cia_lazy_structure.sh against am_cia_e_tick's new output-mode block".
N4. The ROM's handshake never writes SDR. APPLIED, and verified independently.
    - docs/gate1/adr_0022_a2.md:88 cites the offsets.
    - The rework re-read them in the Kickstart 1.3 disassembly: $FE5286 MOVE.B 3072(A0),D0 (SDR read);
      $FE528A ORI.B #$40,3584(A0) (CRA6 set); $FE53A2 ANDI.B #$BF,$BFEE01 (CRA6 clear). Nothing in
      $FE527E-$FE53A8 writes SDR.
N5. The order of a CPU write against an E tick in the same E period. APPLIED.
    - docs/gate1/adr_0022_a2.md:63 (CC-45 row) and specs/spec.md:105: the E tick runs inside the chipset tick of
      every CCK with cck % 5 == 0 (Ref am_chipset.c:10455-10469, new :8195-8209). enter_one_cck ticks the chipset
      before any CPU transfer at that CCK, so an underflow in the write's own colour clock is not counted.
    - New T-B11 pins it.
N6. Goldens check (2)'s self-contradiction. APPLIED with finding 2 (specs/goldens_plan.md:48).

THE FIVE POINTS AND THE SITTING (his answers, as received, docs/gate0/risposte.md, 2026-11-22)
- E-1: "a: solo questa istruzione (Recommended)". docs/gate1/adr_0011_a1.md A1.4 heading and status; spec E item 5.
- G4: "a: solo l'accensione (Recommended)". adr_0040_a1_0025_a1.md G4 and status.
- CC-45, C-IL7's line-312 case and CC-48 (1): "a: tutte raccomandate (Recommended)". adr_0022_a2.md CC-45 row;
  adr_0040_a1_0025_a1.md C-IL7; adr_0087.md D8; each status line.
- The sitting: "a: tre righe (Recommended)". spec.md section M; the Release Document; ratifica.md.
No "in attesa" / "pending" / "outside the advance ratification" marker remains in the texts. ratifica.md's
"DA DECIDERE" section reads "Niente".

WHAT THE REWORK DID NOT DO
- No src/ or reference/ change, nothing on the board.
- The VPOSW probe is scratch, outside the repository's trees: only its diff and output are committed, as
  evidence.
- The things the reviewer could not verify are still open for Gate 3: Gate 0's golden differences and the
  11-CCK shift at field 57, re-run there by goldens_plan.md; the stage-anchor rule in practice; the premise scan
  beyond its regex, now backed by T-E-PREMISE.
- A targeted blind re-review of the changed texts is the review's own recommendation, and is the next step.
