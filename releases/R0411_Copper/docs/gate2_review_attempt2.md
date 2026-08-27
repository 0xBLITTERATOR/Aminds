<!-- R0411 Gate 2, re-attempt - verdict PASS WITH CONDITIONS. Reviewer: gate-architecture-review subagent (fresh context, Opus), 2026-08-28. Both grave blockers verified fixed by independent execution (the mask against the manual's listings; the even parity against the code's own data). Twelve conditions, all text - the weightiest: rev 2's four correct decisions jointly retire R0410's bounded-denial guarantee and the ADR claimed the opposite. Applied as the rev 2 condition pass. -->

I have completed the verification. Every claim below was executed and its execution is shown.

---

# ADR-0027 rev 2 — Gate 2 Re-attempt Review

*R0411 (the Copper), Gate 2 second attempt. Run on Opus 5. Effort: the user-level `~/.claude/settings.json` names `effortLevel: xhigh` and `model: claude-fable-5[1m]`; this repository's `.claude/settings.json` carries a `permissions` block and no model pin (confirmed by reading both). This subagent's frontmatter default (Opus) governs and takes precedence over the session model, which is correct here: the Machine Timing design-phase override is CLOSED (`CLAUDE.md`), the active milestone is Custom Chipset, and the Gate Model Policy's ordinary rule-13 escalation applies. No fallback observed. Review only — no repository file was modified. Artifacts read via `cat`/`sed`/`grep`; primary sources from the AHRM node cache; the mask re-executed independently. This is a recommendation to Francesco, not a gate-pass.*

## Verdict

**PASS WITH CONDITIONS**

The two grave blockers are genuinely fixed and I verified both by independent execution, not by reading the claim. The mask is right; the parity is right, and the even reading is corroborated by the codebase's own data in a way rev 1's odd reading was not. What remains is not a new architectural error — it is **rev 1 text that survived into rev 2 and now contradicts rev 2's own decisions**, plus one false claim about a safety property R0410 established. Three of the thirteen conditions were decided but not carried through the whole document, which is precisely the failure mode the milestone's meta-corrective names. None of the residues requires another Gate 1 return; all are decisions or sentences, and all are diff-verifiable.

## Condition-by-condition

**1 — Correct the comparison mask; add F-CP10's sources. DISCHARGED.**
ADR D4 and design §3 both carry `mask = $8000 | (IR2 & $7F00) | (IR2 & $FE)`. I verified all four sources verbatim in the cache: node002A's BFD footnote *"Note that the V7 comparison cannot be masked."*; node005A's second paragraph *"Thus, you can not mask the most significant bit in WAIT or SKIP instructions."*; node004E's *"Bits 14-1 are normally set to all 1s"*; node005F's Table 2-2 (IR1 bit 15 = VP7, IR2 bit 15 = BFD, no VE7). I re-ran the corrected mask myself against the manual's listings (`/tmp/claude-1000/-home-francesco-projects-Aminds/bb2d4b3e-4dd7-4fbc-bae5-1b9bacf30f9a/scratchpad/copcmp2.py`):

```
case                                     rev1 (FAILED)   rev2 (under review)  expected
node0054  $9601,$FF00 'line 150'         line 22         line 150             line 150
node004D  WAIT (h=0,v=255)               line 127        line 255             line 255
node005B L2 $8F01,$8F00 'VP=1xxx1111'    line 15         line 143             line 143
node005B L2 $80E3,$80FE 'Horizontal $E2' line 0 h=$E2    line 128 h=$E2       vpos>=128
node005B L1 $7F01,$7F01 'Skip VP>=127'   2 of 313 lines  129 of 313 lines     vpos>=127
node005B END $FFFF,$FFFE                 never           never                NEVER
max composite reachable = $FFE2 (node004B: "the largest number that will ever appear")
node005B's own numeric sentence (waiting $0F, vpos 128..255 always true): rev2 TRUE 128/128; rev1 FALSE 8/128
```

The stop idiom never satisfies over the full PAL sweep. node005B's two-loop program holds end to end.

**2 — Re-decide the parity; correct the "changes nothing" claims. PARTIALLY.**
The parity is correctly even, and better founded than the ADR says. Verified verbatim: node012B *"This effectively locks out the 68000 (as well as the blitter or Copper) from any memory access during the display"*; `include/aminds/am_chipset.h:468` transcribes Figure 6-9's label *"Slots available for Blitter, Copper and 68000"*; node002A's *"needs (and has) priority over only the blitter and microprocessor"* is vacuous under odd. Against the code the even reading is arithmetically confirmed: `am_chipset_slot_class` returns FREE for **every** even CCK (the fixed channels are all odd), so ADR D3's "F-CP1's printed 4-CCK best case holds EVERYWHERE except under bitplane theft" is true as data. `k_bpl_cell_plane_lores = {0,4,6,2,0,3,5,1}` gives even cells planes 0/6/0/5, so BPU ≤ 4 lores claims no even cell (the Copper is free) and BPU = 6 claims cells 2 and 6 (half the Copper's slots in the window). The Amends block and the release document are both corrected.

**Not discharged:** ADR-0027 line 256, in Consequences, still reads verbatim

> `- No bus, arbiter, trace or memory change of any kind — the fetch/dispatch lives entirely behind the chipset boundary...`

directly contradicting the Amends block eight lines into the same document. See NF-2.

**3 — The arbiter surface. PARTIALLY.**
`cop_claimed` present as the eighth scalar on the single-spelling pattern ✓. `cpu_slot_is_eligible` = even && !bpl_claimed && !cop_claimed ✓, and the ordering is sound: `enter_one_cck` ticks the chipset at CCK entry, `bpl_tick` runs last inside the tick and clears `bpl_claimed` at its head, so a Copper stage placed after it reads a current fact — the same contract `am_chipset.h` already documents for ADR-0026 D3. The trace resolution differs from the literal condition (widen `steal_wait` rather than add a discriminated counter) but is argued, declared under §24.2, and recorded on H-3's row with the deferral named; `am_bus.h` itself says the record has no reserve left and that the next field is "a decision about its size", so the choice is the one that header invited. I verified the widening does not break R0410: `test_bitplane_dma.c`'s `configure()` writes `DMACON_SET|DMAEN|BPLEN` and never COPEN, so `cop_claimed` stays 0 and the group-2 assertions (`steal_wait == 1 && waits == 1`, and the BPU=4 control `waits == 1 && steal_wait == 0`) are numerically untouched; their texts ("the denial Agnus caused") stay true, since the Copper is inside Agnus. **The ADR does not show that check** — it asserts survival.
**Not discharged:** the re-scoping of `am_bus.c`'s bounded-denial argument and its acceptance test. The ADR claims it "survives". It does not. See NF-1.

**4 — Re-decide CC-18. PARTIALLY.**
Decision 4 inverts correctly to suppress-and-continue, quotes node0052's full sentence — I verified it verbatim: *"Preventing the Copper from accessing the blitter control registers prevents a runaway Copper (caused by a poorly formed instruction list) from accidentally affecting system memory."* — and cites node0057's *"No stop instruction is provided for the Copper"*. The state-file row records the halt as the rival. The design and the accuracy table agree.
**Not discharged:** the Alternatives section (ADR lines 231-235) still reads *"**(D) Suppress-and-continue for a blocked MOVE (CC-18's rival).** Rejected: ... Halt-until-reload is the reading the rationale supports"* — rev 1's text, unchanged, rejecting what Decision 4 adopts. See NF-3.

**5 — Make the strobe fire on reads. PARTIALLY.**
Behaviourally discharged and well sourced. I verified all four listings: node0056 `MOVE.W COPJMP1(a1),d0`, node02CC `MOVE.W COPJMP1(a0),d0`, node02D1 `MOVE.W COPJMP1(a0),d0` — three reads — against node02D2's single write, and node002B's *"When written to"* as the outlier. Design §6 group 1 now asserts both directions. The memory change is declared in the Amends block.
**Not discharged:** the exact sentence this condition named ("No … memory change of any kind") survives at line 256 (NF-2), and the mechanism is unnamed (NF-5).

**6 — Name the owner of the offset→select decode. PARTIALLY.**
Decision 4a names it: chipset-owned, one table, memory's window router delegates; both rejected placements recorded (duplicate table = two spellings; tick→memory callback = §14.2 inversion). The direction is right and I confirmed no reverse edge is needed for writes — the Copper calls it from inside the tick, memory calls it from the router, no cycle, and `am_chipset_custom_write`'s SET/CLR tail already carries `derive_ipl`, so the Copper's INTREQ MOVE reuses an existing derivation point rather than creating a third.
**Not discharged:** the interface named covers only the write direction. See NF-4.

**7 — Fix the scalar count. DISCHARGED.** Eight, enumerated identically in ADR Consequences and design §1 (`cop_pc`, `cop1lc`, `cop2lc`, `copcon`, `cop_ir1`, `cop_ir2`, `cop_state`, `cop_claimed`). The "nine equality suites" claim is correct — nine files contain `machine_state_equal`, and all nine compare the chipset with `memcmp(&a->chipset, &b->chipset, sizeof(a->chipset))`, so the new scalars are covered free.

**8 — Complete SRC-2's record. DISCHARGED.** All three verified verbatim: node0029 (*"This is a 1-bit register"*, *"This bit is cleared by power-on reset"* — `copcon` reset-0 is now sourced, not conventional); node0052's *"$80 through $FF"* ceiling recorded as contradicted by node0054's own `DC.W BPLCON0` ($100) and `DC.W COLOR00` ($180) MOVEs, which I confirmed in the sample list; node00AC's *"In the standard chip set, if this is set, the Copper can access the address range from $DFF03E through $DFF07E"* with the ECS subtext now sourced rather than conjectured.

**9 — Source the VB reload. DISCHARGED.** node0169's *"Bit 5, VERTB, causes an interrupt at line 0 (start of vertical blank)"* verified; node0050's two-sentence self-contradiction verified verbatim in its own "About Copper restart" box and recorded as the outlier; node005B's box (*"The COP1LC register is written at the end of the vertical blanking period by a graphics interrupt handler"*) verified and cited as the reconciliation. `am_chipset_tick`'s frame-wrap hook exists and already quotes node0169.

**10 — Pin FETCH1 == 0; §24.3 for the pre-first-VB window. PARTIALLY.** The pin is stated in three places ✓, and the reason (init's memset vs reset's explicit lines) is correct. The §24.3 line exists but its content is wrong. See NF-6.

**11 — Replace group 4 with the manual's own vectors. DISCHARGED.** node0054's `$9601,$FF00` → line 150, node004D's (0,255) → line 255, node005B's two-loop program end to end, the stop idiom against node004B's `$FFE2` ceiling. The 6-CCK figure is stated under its precondition, and the wake-up CCK is pinned by that same arithmetic (FETCH1 at H, FETCH2 at H+2, WAKEUP at H+4). One nuance in the new vectors: NF-8.

**12 — Record the misprints; fix "(R0398)". DISCHARGED.** node002A's inverted SKIP parenthetical is recorded in F-CP13 and referenced in Decision 6 beside COPEN/COPER. `grep -i R0398` over all four artifacts returns nothing.

**13 — Decide Gate 3's model against the enlarged scope. DISCHARGED.** Consequences restates it explicitly rather than inheriting it: Opus via `gate-new-mechanism-implementation`, on the argument that the enlarged scope strengthens rule 13's case. That is the rule-14 discipline correctly applied.

## New findings

**NF-1 — BLOCKING. R0410's bounded-denial guarantee is retired, not preserved, and the ADR claims the opposite. The design's own group-9 assertion cannot be written truthfully.**

`am_bus.c`'s denial loop is `while (!cpu_slot_is_eligible(bus)) { ...; enter_one_cck(...); }` with **no iteration guard**, bounded only by the hardware argument stated in its own comment:

> *"THE LOOP IS BOUNDED, and by hardware rather than by a guard: F-BP9's clamp puts the fetch window's end at $DF (lores) or $DB (hires), so hpos $00-$17's twelve even slots are CPU-eligible on every line whatever a program writes into DDFSTRT/DDFSTOP. No register value can starve the 68000 for a whole line, and the acceptance suite asserts exactly that."*

Under the design's own arithmetic a MOVE claims even slots H and H+2 and the next FETCH1 lands at H+4 — so a back-to-back MOVE run claims **every** even slot, with no gap, indefinitely. The three reasons ADR D3 gives for survival do not hold: "WAIT lists release the bus" is true only of lists containing a WAIT; "the VB reload bounds every frame" reloads the PC and frees no slot; and "the acceptance suite asserts the CPU's progress under a worst-case MOVE run" is unwritable, because under a genuine worst case the CPU makes no progress at all. Design §6 group 9's *"and provably progresses within the frame"* is therefore false as stated.

This is reachable from the model's own documented reset state, and it is the **joint** consequence of three rev-2 decisions that no artifact considers together. CC-17 leaves `cop_pc = 0` and `cop1lc = 0`; the Copper's fetch is overlay-blind (like `bpl_tick`'s, ADR-0016 U10) so it reads physical chip RAM, which `am_chipset_init`/`am_memory` leave zeroed; `IR1 = $0000` has bit 0 = 0, so it is a MOVE to offset $000, which is inside SRC-2's never-range; and CC-18's **inversion** — correct on the sources — means it is suppressed and the Copper *continues*. Rev 1's halt was the only thing that stopped that runaway, and rev 2 removed it in the same revision that gave the Copper the power to starve the CPU. The result is an all-MOVE runaway claiming every even slot forever. Kickstart runs from ROM (UNCONDITIONED, verified in `am_memory.c`'s window table) so it does not stall, but the first chip-RAM or custom-register access — ARBITRATED, both of them — enters the denial loop and never returns. `am_machine_step` has no budget; I checked.

The behaviour is historically faithful (a real 68000 is locked out the same way), which is why the fix is a *declaration*, not a guard. But "the bounded-denial argument survives" is a false statement about a load-bearing safety property in a document about to become normative, and `am_bus.c`'s comment above becomes misleading the day this ships — an Amends item the ADR does not list.

**NF-2 — BLOCKING. The ADR contradicts itself about the release's entire blast radius.** Amends (lines 18-36) declares a bus/arbiter change, a widened `steal_wait`, a new STROBE direction category in memory's decode, and a memory refactor. Consequences (line 256) says *"No bus, arbiter, trace or memory change of any kind."* Both survive in the ratification candidate. Under §11.1 the ADR is the approved architecture; an implementer at Gate 3 looking in Consequences for "what does this touch" is told "nothing". This is the exact target of conditions 2 and 5, and pure churn residue.

**NF-3 — BLOCKING. Alternative (D) is still recorded as Rejected while Decision 4 adopts it.** A reader of the Alternatives section alone learns that suppress-and-continue was rejected and *"Halt-until-reload is the reading the rationale supports"* — rev 1's conclusion, in a document whose Decision 4 and CC-18 row say the opposite. §7.5 makes the alternatives record normative content, not commentary.

**NF-4 — CONDITION. The chipset-owned decode is named for writes only; the read direction would keep the second spelling Decision 4a exists to prevent.** `custom_reg_for_cycle` in `am_memory.c` is not a bare offset→select table. It carries four things: the 24-bit address match, a per-address `writable` direction flag, the beam-select special case (`custom_reg_is_beam(reg) && memory->timing == NULL → placeholder`, ADR-0025 D2), and now a third direction category for strobes. Decision 4a names exactly one entry point, `am_chipset_custom_write_offset(chipset, offset, value)`. Memory's **read** path (`path_word_read` clause 1 → `custom_read_word` → `am_chipset_beam_read` or `am_chipset_custom_read`) still needs offset→select plus the direction flag plus the beam routing. If the chipset owns the table and exposes only the write dispatch, memory must keep its own copy for reads — the two-spelling defect, in the one direction that now matters most, because the STROBE class fires on reads. Name the complete interface (a pure lookup both directions can share is the obvious shape, and is a clean memory→chipset call with no reverse edge; §14.2 is satisfied either way).

**NF-5 — CONDITION. The read-strobe is an undeclared side effect on a const path.** `am_memory_read16` and `path_word_read`/`timed_byte_read` take `const am_memory_t *`, and `am_chipset_custom_read` is declared `const am_chipset_t *`. A read of $088 that mutates `cop_pc` and `cop_state` cannot go through either. The precedent exists and is legal — `timed_byte_read` already calls the non-const `am_cia_read` from a const memory, and `am_memory.c:591` documents exactly why (*"a CIA read can carry a documented side effect (ICR clear, TOD latch - node0142/013C)"*) — but §16.3 prohibits *undocumented* side effects, and neither the ADR nor the design names the entry point, states that `am_chipset_custom_read`'s const contract is preserved by a separate strobe call, or records the CIA precedent. Two mechanical details also want stating, both determinate: a word read resolves in clause (1) and strobes **once**; a byte read of $089 strobes too (same select via `& 0xFFFFFE`), and a longword read of $088 strobes COPJMP1 then COPJMP2 — the same shape as `path_word_write`'s documented "$DFF09A longword = INTENA then INTREQ".

**NF-6 — CONDITION. The §24.3 zero-PC disclosure is too narrow, and it is NF-1's trigger.** Consequences says *"the CC-17 zero-PC window is real only for a guest that enables COPEN with NEITHER strobe nor VB"*. But the VB reload sets `cop_pc := cop1lc`, and `cop1lc`'s reset value is 0. A guest that enables COPEN having initialised neither the location register nor a strobe — exactly the error node0056 warns against — gets the same zero PC re-armed every frame, permanently. The window is not bounded by the first VB; R0409's first-frame gap is a separate, smaller issue on top of it.

**NF-7 — CONDITION. Two small determinism questions Gate 3 would otherwise have to guess.** (a) Does a suppressed MOVE still consume its 4 CCK? It does, and the design's structure implies it (both slots are claimed before the CDANG gate is evaluated at FETCH2's dispatch), and node002A makes it more than an implementation choice — *"RD = RAM data moved by MOVE instruction at IR2 time directly from RAM to the address given by the DA field"*, i.e. the fetch and the write are the same cycle, so the gate blocks the destination, never the cycle. One sentence, sourced. (b) Design §3's *"NULL storage view: no fetch (bench posture — the Copper freezes in FETCH states)"* does not say whether the frozen Copper still **claims** the slot. `bpl_tick`'s precedent leaves `bpl_claimed` at 0 when `storage == NULL`; the Copper should say so explicitly, because the answer is CPU-timing-visible on the bench.

**NF-8 — OBSERVATION, and a trap for group 4.** node005B's second-loop skip is `DC.W $FF01,$FE01 ; Skip if VP>=255`. IR2 $FE01 has VE0 = 0, so VP0 is not enabled: the encoding skips from **VP >= 254**, not 255, and my execution confirms it (first satisfied at line 254 under the corrected mask). The manual's own comment is loose. A group-4 test written from the comment will fail against a correct model, and the natural repair would be to bend the model. Write the vector from the encoding and record the comment as the source's imprecision.

**NF-9 — OBSERVATION. The "odd cycles" sentence exists twice, and F-CP11 names only one instance.** node002A repeats node0048 nearly verbatim: *"The Copper is basically a two-cycle machine that requests the bus only during odd memory cycles (4 memory cycles per instruction). This prevents collisions with display, audio, disk, refresh, and sprites, all of which use only even cycles."* The ADR's argument is that F-13 ruled *node0048's* sentence the outlier whole. That argument is sound and covers node002A too — the justification clause is identical, and it is the clause F-13 ruled against — but the record should say there are two printed instances, not one, or the completeness failure mode the milestone has four errata against recurs on the very finding that repaired it.

**NF-10 — OBSERVATION, uncited corroboration for the new class.** node002B's Appendix A direction column reads `COPJMP1 088 S` and `COPJMP2 08A S` — **S**, not W, where every other register in that table is R, W or R/W. The manual's own register summary already classifies these as a third direction category, which is precisely what the STROBE class is. It is the strongest single piece of evidence for Decision 1 and it is in a node the record already quotes.

**NF-11 — OBSERVATION. Two stale provenance strings.** The ADR's Ground-truth line still reads *"research record F-CP1…F-CP9"*, though both repaired blockers are sourced in F-CP10 and F-CP11. F-CP1's gloss in the research record still reads *"MOVE/SKIP = 2 odd-slot fetches spanning 4 CCK"* (the quotation itself is correct and must stay; the gloss is rev 1's).

**NF-12 — OBSERVATION. The impedance statement is lores-only, and the strongest confirming vector is missing.** Design §5's *"Impeded (>4-plane bitplane theft of even cells)"* is true of lores. In hires, cell parity is the same (`start = ddfstrt & $FC`, always even) and `k_bpl_cell_plane_hires = {4,2,3,1}` puts planes 4 and 3 on the two even cells — so BPU >= 3 hires steals an even cell and **BPU = 4 hires locks the Copper out of the whole DDF window**. That is node012B's own joint lockout, verbatim, and it is the single most convincing observable the even reading produces. It belongs in group 9 as a vector, not omitted by a lores-shaped sentence.

**NF-13 — OBSERVATION. One ordering consequence worth a sentence.** With the Copper stage placed after `bpl_tick`, a Copper MOVE to BPLCON0/DDFSTRT/a bitplane pointer at CCK N is first seen by the fetch engine at N+1. That is deterministic and defensible (the write lands at IR2 time on the RGA bus), but it is a contract, and R0411 is where Denise's future mid-screen writes will be reasoned about. The good news, which the ADR could state as reassurance rather than leave to be discovered: the Copper's INTREQ MOVE reuses `am_chipset_custom_write`'s existing `derive_ipl` tail, so ADR-0023 D3's "exactly two derivation points" survives untouched.

## Conditions for approval

Verifiable by diff, per the milestone's meta-corrective. Conditions 1-3 are of blocker weight; the rest are single edits or single sentences.

1. **Delete or rewrite ADR-0027's Consequences line 256** (*"No bus, arbiter, trace or memory change of any kind"*). It must state the same blast radius as the Amends block: arbiter, `steal_wait` semantics, memory decode.
2. **Rewrite Alternative (D)** as ADOPTED at rev 2, with rev 1's halt recorded as the rejected rival — the disposition Decision 4 and the CC-18 state-file row already carry.
3. **Retire the bounded-denial guarantee honestly.** State in the ADR that R0411 ends R0410's hardware bound: a back-to-back MOVE run claims every even slot, the denial loop is no longer bounded by any register value, and this is historically faithful (F-CP8's *"steals memory cycles from … the 680x0"*). Add it to the Amends list — `am_bus.c`'s bounded-denial comment and its acceptance assertion are both amended by this release — add a §24.3 debt row (explanation, impact, resolution path: a step budget or an explicit non-termination posture, owner and trigger named), and rewrite design §6 group 9 to assert what is true: total CPU starvation for the duration of a MOVE run, and progress only once the list reaches a WAIT.
4. **Name the complete chipset decode interface** (NF-4), including the read direction, the direction flag, the beam-select routing and its clock precondition, and the strobe's third category — or state explicitly which of these stay in memory and why that is still one spelling.
5. **Declare the read-strobe's mechanism** (NF-5): the entry point, the const-path crossing, the CIA read-side-effect precedent it follows, and the byte/word/longword strobe counts.
6. **Correct the §24.3 zero-PC disclosure** (NF-6): with `cop1lc` also 0, the VB reload re-arms the same runaway every frame; the window is not bounded by the first VB.
7. **State the suppressed MOVE's cycle cost** (sourced to node002A's DA/RD note) **and the NULL-storage Copper's claim behaviour** (NF-7).
8. **Write group 4's node005B vector from the encoding, not the comment** — the `$FF01,$FE01` skip fires from VP >= 254 — and record the manual's loose comment (NF-8).
9. **Record that the "odd cycles" sentence is printed twice** (node0048 and node002A) and that F-13's resolution covers both (NF-9); **cite node002B's own "S" direction column** as corroboration for the STROBE class (NF-10).
10. **Fix the two stale provenance strings** (NF-11): "F-CP1…F-CP13" in the Ground-truth line, and F-CP1's "odd-slot" gloss.
11. **Extend the impedance statement to hires** and add the BPU=4 hires lockout to group 9 (NF-12); **state the Copper-after-`bpl_tick` ordering contract**, and that the INTREQ path creates no third derivation point (NF-13).
12. **Show the R0410 regression check rather than asserting it.** I verified it (`test_bitplane_dma.c`'s `configure()` never writes COPEN, so both group-2 assertions are numerically untouched); the ADR should carry that evidence, because §24.2 requires the redefinition to demonstrate the preserved behaviour, not to promise it.

## Closing question, answered explicitly

**"What is the most likely way revision 2 causes trouble later, and is that acceptable?"**

Not the mask and not the parity — those are now right, and I confirmed both against the sources and by execution. The most likely trouble is the one this revision *created* while correctly repairing rev 1, and it will arrive as a hang rather than as a wrong picture.

Rev 1 was internally coherent in a bad way: an odd-parity Copper could not starve the CPU, and a halting Copper could not run away. Rev 2 corrects both premises — the Copper now competes with the 68000, and a runaway Copper is no longer stopped — and inherits the sentence "the bounded-denial argument survives" from the world where neither was true. From the model's own reset state (`cop_pc = 0`, `cop1lc = 0`, zeroed chip RAM, overlay-blind fetch), a guest that enables COPEN without initialising a location register produces an unbroken stream of suppressed MOVEs that claims every even slot forever, and the first CPU chip-RAM access after that never returns. During the Historical Boot milestone, "Kickstart hangs early, sometimes" will look like a CPU or a memory-map defect, and the debugging distance from the symptom to a Copper ADR two components upstream is exactly the expensive kind. The second-order version is quieter: `am_bus.c` will be carrying a comment asserting a bound that no longer exists, and a comment that was true when written and false afterwards is worse than no comment, because it is trusted.

**Is that acceptable? Not as written — but nothing here needs re-deciding.** The architecture is right: the Copper belongs on the even class, it outranks the CPU, display outranks it, and a blocked MOVE is suppressed rather than fatal. What is missing is the sentence that admits what those four correct decisions cost, plus a §24.3 row and an acceptance assertion that asserts the truth instead of a comfort. That is condition 3, and it is an hour of writing. The other eleven conditions are text repairs of rev 1 sentences that outlived their decisions — cheap now, and precisely the residue that becomes folklore if it ships. What I would not accept is ratifying a document that says both "the arbiter changes" and "no arbiter change of any kind"; whichever sentence a future reader trusts, the project will have taught itself that its ADRs are not to be read literally, and this repository's entire authority order (§11.1) rests on the opposite habit.

## Files

- ADR under review: `/home/francesco/projects/Aminds/docs/adr/0027-copper.md`
- Design: `/home/francesco/projects/Aminds/releases/R0411_Copper/docs/copper_design.md`
- Research record: `/home/francesco/projects/Aminds/releases/R0411_Copper/docs/research_copper_ground_truth.md`
- Release document: `/home/francesco/projects/Aminds/releases/R0411_Copper/R0411_Copper.md`
- Attempt-1 checklist: `/home/francesco/projects/Aminds/releases/R0411_Copper/docs/gate2_review_attempt1.md`
- Code verified: `/home/francesco/projects/Aminds/src/machine/am_chipset.c`, `/home/francesco/projects/Aminds/include/aminds/am_chipset.h`, `/home/francesco/projects/Aminds/src/machine/am_bus.c`, `/home/francesco/projects/Aminds/include/aminds/am_bus.h`, `/home/francesco/projects/Aminds/src/machine/am_memory.c`, `/home/francesco/projects/Aminds/include/aminds/am_memory.h`, `/home/francesco/projects/Aminds/src/machine/am_machine.c`, `/home/francesco/projects/Aminds/tests/machine/test_bitplane_dma.c`
- Precedent: `/home/francesco/projects/Aminds/CUSTOM_CHIPSET_MILESTONE_STATE.md` (the meta-corrective at §115; H-3's row at §202)
- My re-execution of the mask (scratchpad, not repository): `/tmp/claude-1000/-home-francesco-projects-Aminds/bb2d4b3e-4dd7-4fbc-bae5-1b9bacf30f9a/scratchpad/copcmp2.py`

Per this project's convention, the invoking session should archive this report as `/home/francesco/projects/Aminds/releases/R0411_Copper/docs/gate2_review_attempt2.md`; I did not write it, per instruction.