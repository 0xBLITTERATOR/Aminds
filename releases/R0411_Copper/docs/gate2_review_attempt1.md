<!-- R0411 Gate 2, first attempt - verdict FAIL (five blockers: the comparison mask zeroing the unmaskable VP7 - the manual's own sample list fired at line 22; the Copper's parity reversed against F-13's ratified resolution and Figure 6-9's own box label; CC-18's halt on a truncated quote; the read-strobe of the manual's own startup code; the MOVE decode with no architectural home). Reviewer: gate-architecture-review subagent (fresh context, Opus), 2026-08-29. Recommendation: return to Gate 1 with the parity settled first. Archived verbatim; ADR-0027 revision 2 is the Gate 1 rework around the even-parity Copper. -->

I have completed the verification. Every claim below was executed and its execution is shown.

---

# ADR-0027 — Gate 2 Architecture Review

*Gate 2, R0411 (the Copper). Run on Opus 5 at effort Max — the Machine Timing design-phase override is CLOSED (`CLAUDE.md`), so this Gate reverts to its frontmatter default; no fallback was observed. Review only: no repository file was modified. Artifacts read via `cat`/`sed`/`grep`; primary sources read from `/tmp/claude-1000/-home-francesco-projects-Aminds/bb2d4b3e-4dd7-4fbc-bae5-1b9bacf30f9a/scratchpad/ahrm_full/`. This is a recommendation to Francesco, not a gate-pass.*

## Verdict

**FAIL**

## Summary

The Copper is genuinely new architecture — the first guest-programmable agent, a second instruction-executing participant inside the per-CCK tick — and ADR-0027 gets several hard things right: SRC-2 is adjudicated correctly (I re-derived it independently from Appendix A's address-ordered layout), COPINS is correctly refused, the VB reload is anchored at the right event, and the state shape respects the no-pointer/memcmp constraint. But the WAIT/SKIP comparison mask is arithmetically wrong: it masks VP7, which four separate primary passages say cannot be masked, and it makes the AHRM's own Complete Sample Copper List fire "Wait for line 150" at **line 22** — verified by execution against the record's own quoted example. Second, Decision 3 puts the Copper on **odd** slots by keeping half of node0048's sentence and discarding the half that justifies it; under R0395's ratified F-13 resolution, node012B's "locks out the 68000 as well as the blitter or Copper", and this codebase's own transcription of Figure 6-9's open boxes ("Slots available for Blitter, Copper and 68000"), the Copper belongs on the **even** class — which destroys the release's headline claim that nothing in the bus or arbiter changes. Third, CC-18's halt-on-blocked-MOVE rests on a truncated quote of node0052 and invents a stop mechanism node0057 says does not exist. Fourth, the AHRM's own startup code strobes COPJMP1 with a **read**, which the design routes to the placeholder and the acceptance suite would lock in. Fifth, the MOVE's offset→select decode has no architectural home and the ADR asserts "no memory change of any kind" without noticing it needs one. The sweep's node counts reproduce exactly, but four on-point chapter-2 nodes the record calls "all read" were never triaged — and one of them, node005F, is the encoding's authoritative table.

## Findings

---

**F-1 — BLOCKING. The WAIT/SKIP comparison mask zeroes VP7. Four primary passages say VP7 cannot be masked, and the manual's own sample list breaks.**

*Falsifiable claim:* `mask = ((IR2 >> 8 & $7F) << 8) | (IR2 & $FE)` (ADR Decision 4; design §3) produces `mask` bit 15 = 0, so bit 15 of the composite — VP7 — is excluded from every comparison. The hardware always compares it.

*Verified evidence — four independent sources, three of them in nodes the record says it read:*

- **node002A** (Appendix A / COPINS — the ADR cites this node for CC-17 and for COPINS), verbatim, in the BFD footnote: *"Note that the V7 comparison cannot be masked."*
- **node005A** (the node F-CP5 quotes for the if-and-only-if rule), the paragraph immediately after the one quoted: *"Not all of the bits in the beam counter may be masked. … bit 15 is the blitter-finished-disable bit. This bit is not part of the beam counter comparison mask … **Thus, you can not mask the most significant bit in WAIT or SKIP instructions.**"*
- **node005F** ("Summary of Copper Instructions" — quoted nowhere in the record) and node002A's identical Table: IR1 bit 15 = `VP7`, IR2 bit 15 = `BFD`. There is no `VE7`. The if-and-only-if rule therefore cannot reach VP7 at all.
- **node004E** (unquoted): *"Bits 14-1 are normally set to all 1s"* — the enable field is 14 bits wide, bits 14-1, not 15-1.

*Executed evidence.* I evaluated the ADR's formula and the corrected one (`mask |= $8000`) against every worked Copper listing in the manual:

```
case                                                     ADR-0027 formula       VP7-always-compared
node0054/F-CP3  DC.W $9601,$FF00  'Wait for line 150'    line 22, h=$00         line 150, h=$00       <-- DIFFERS
node004D idiom  WAIT (h=0, v=255)                        line 127, h=$00        line 255, h=$00       <-- DIFFERS
node005B L2     DC.W $8F01,$8F00  'VP=1xxx1111'          line 15, h=$00         line 143, h=$00       <-- DIFFERS
node005B L2     DC.W $80E3,$80FE  'Wait for Horizontal $E2' line 0, h=$E2        line 128, h=$E2       <-- DIFFERS
node005B        DC.W $7F01,$7F01  'Skip if VP>=127'      satisfied on {127,255}  satisfied 127..255    <-- 127 lines differ
node004B/0054   DC.W $FFFF,$FFFE  'never happens'        never                  never
```

`DC.W $9601,$FF00` is the AHRM's own Complete Sample Copper List (node0054) **and** the worked example F-CP3 itself quotes. Under ADR-0027 the model fires it at line 22.

node005B is the decisive one, because it is the source stating this failure as a *numeric* case and building a two-loop program around it: *"When the Copper is waiting for $0F and the vertical position is past 128 (hex $80), this test will always be true. In this case, the minimum value in the comparison will be $80, which is always greater than $0F."* Under ADR-0027's mask that sentence is false of the model, node005B's second loop collapses into the first, and its SKIP guard fires on 2 lines instead of 127.

*What resolves it:* `mask = $8000 | (IR2 & $7F00) | (IR2 & $FE)`. Add node002A's V7 sentence, node005A's second paragraph, node004E and node005F to the research record; add node005B's and node004D's listings as acceptance vectors (see F-11).

---

**F-2 — BLOCKING. Decision 3 puts the Copper on the wrong parity class, and the release's headline claim ("Amends NOTHING in the bus or the arbiter") is an artifact of that error.**

*Falsifiable claim:* under this codebase's ratified parity convention the Copper's eligible slots are the **even** ones — the same class as the 68000 and the blitter — not the odd ones.

*Verified evidence.* Decision 3 keeps node0048's *"requests the bus only during odd-numbered memory cycles"* while discarding the next clause of the same sentence, *"This prevents collision with audio, disk, refresh, sprites … all of which use only the even-numbered memory cycles."* Those two clauses are one statement, and the second is the justification of the first. R0395 resolved F-13 by declaring **that statement** the outlier and adopting Figure 6-9/Chapter 6 (fixed = odd, 68000 = even), on the decisive argument that only that labelling makes the CPU *"appear to have the memory all of the time."* Applying the resolution consistently swaps the Copper's label with everything else in the sentence. Three further checks:

- **node012B** (Ch. 6, the chapter F-13 was resolved *in favour of*, unquoted by the record): *"This effectively locks out the 68000 (as well as the blitter or Copper) from any memory access during the display."* The three are locked out together, so they share one class; the 68000's class is EVEN.
- **node002A**: *"It therefore needs (and has) priority over only the blitter and microprocessor."* Under Decision 3 the Copper never contends with the 68000 at all (even-only CPU, odd-only Copper), so the source's stated priority relation is vacuous — the ADR notices this and banks it to H-3, but it is a symptom, not a residual.
- **This codebase's own transcription**, `include/aminds/am_chipset.h`: `AM_SLOT_CLASS_FREE = 0, /* Figure 6-9's open boxes: "Slots available for Blitter, Copper and 68000" */`. Figure 6-9 puts the Copper in the same boxes as the 68000.

The ADR's counter-argument — *"the F-13/SRC dissent concerned the OTHER devices' labels, which partially rehabilitates node0048"* — is the one reading that makes **both** of node0048's and node002A's functional claims false simultaneously. Chapter 6 is silent on the Copper's parity; it does not "AGREE" with node0048, and Figure 6-9's box label points the other way.

*Executed evidence of the observable consequence.* Against `am_chipset_slot_class`'s actual data there are **86 odd FREE slots** per PAL line, but only **one** ($0F) below $38. Against `k_bpl_cell_plane_lores = {0,4,6,2,0,3,5,1}` and `bpl_ddf_window` (`start = ddfstrt & 0xF8`, always even, so cell parity ≡ hpos parity), with BPU = 4 lores every odd cell carries a plane. So under Decision 3, **a 4-plane lores display locks the Copper out of the entire DDF window** — the precise inverse of node012B (*"If the display contains four or fewer low resolution bitplanes, the 68000 can be granted alternate memory cycles"*) and of node0048 (*"prevents collision with … most low resolution display DMA access"*). Under the even reading, BPU ≤ 4 claims no even cell (Copper free), BPU = 6 claims cells 2 and 6 (node012B's *"steals 50 percent of the open slots"*), hires-4 claims all (node012B's lockout) — all three match.

*Second-order consequences the ADR must then own.* On the even class the Copper contends with the CPU, so: `am_bus.c`'s denial loop must consult a `cop_claimed` predicate exactly as it consults `am_chipset_bitplane_claims`; the trace needs a discriminated counter, or Copper theft silently inflates `steal_wait` and destroys the discrimination R0410's own Gate 2 (F-14) fought for; the tick needs an eighth scalar for the single-spelling pattern; and `am_bus.c`'s bounded-denial argument (*"No register value can starve the 68000 for a whole line"*) becomes false for Copper lists, correctly — a back-to-back MOVE run takes every slot in its class, which is exactly what *"steals memory cycles from … the 680x0"* means.

*What resolves it:* either adopt the even class and re-scope the release (this sends it back to Gate 0/Gate 1: "no bus, arbiter or trace change" is no longer true), or keep odd and *earn* it — a numbered SRC row that confronts node012B's lockout sentence and Figure 6-9's box label, plus a §24.3 disclosure of the lores display-window lockout. I recommend the first; the second reading contradicts three sources to preserve one clause of a sentence already ruled an outlier.

---

**F-3 — BLOCKING. CC-18 (blocked MOVE halts the Copper) invents a stop mechanism the sources contradict, on a truncated quote.**

*Falsifiable claim:* node0052's rationale does not support halting; the sources describe the protection as denying the *write*, and node0057 states no stop mechanism exists beyond an impossible WAIT and COPEN.

*Verified evidence.* The ADR quotes the rationale as *"prevents a runaway Copper"*. node0052's actual sentence, verbatim: *"**Preventing the Copper from accessing the blitter control registers** prevents a runaway Copper (caused by a poorly formed instruction list) **from accidentally affecting system memory**."* The truncation inverts the meaning: the source describes letting an already-runaway Copper run *harmlessly* by gating the write, not stopping it. Both range statements are write-worded — node004A *"cannot write into"*, node0052 *"cannot affect at all"*. And node0057: *"**No stop instruction is provided for the Copper.** To ensure that it will stop and do nothing … the last instruction should be to WAIT for an event that cannot occur … You can also stop the Copper by disabling its ability to use DMA."* Two mechanisms are enumerated; CC-18 adds a third the sources do not mention.

Note also that node0052's rationale is specific to the **blitter** registers ($40-$7E), because those are the ones whose writes could reach memory. It is not a rationale for anything in $00-$3E, which is where the ADR's Alternative-D rejection actually bites.

*Observable cost as designed:* one stray MOVE to, say, VPOSW $02A — currently an unclaimed offset that would vanish — stops the Copper for the remainder of the frame, losing every subsequent mid-screen write. That is a §7.3-priority-1 fidelity regression against Alternative D, which the ADR rejected on the misread. This is §6.4 territory: the halt is not a convention over a silence; the sources speak, and they speak the other way.

*What resolves it:* adopt Alternative D (suppress-and-continue) and record CC-18's halt as the recorded rival, inverting the current pair; or retain the halt only with a rationale that engages node0057's enumeration and node0052's full sentence.

---

**F-4 — BLOCKING. The AHRM's own Copper startup strobes COPJMP1 with a *read*; the design routes reads to the placeholder and the acceptance suite would lock that in.**

*Falsifiable claim:* the documented startup sequence does not start the Copper in this model.

*Verified evidence.* node0056 (*"Starting the Copper After Reset"*), the canonical sequence, verbatim:

```
 MOVE.L a0,COP1LC(a1)   ; Write whole longword address
 MOVE.W COPJMP1(a1),d0  ; Causes copper to load PC from COP1LC
```

That is a **read** of $DFF088. The same idiom appears in node02CC (`MOVE.W COPJMP1(a0),d0 ; Force copper to $20000`) and node02D1 (`; Force load into Copper P.C.`); only node02D2 writes. Three of the manual's four startup listings strobe by reading. node002B's summary says *"When written to"* — an internal source conflict the record did not find, resolvable on the manual's own executable code.

*Verified against the code.* `custom_reg_for_cycle` in `src/machine/am_memory.c` carries one `writable` flag per address and returns 0 on `is_write != writable`, so a read of $088 falls to the window's placeholder. Honouring the read-strobe therefore **requires a memory-decode change** — a third direction category — contradicting the ADR's *"No bus, arbiter, trace or memory change of any kind."* Design §6 group 1 currently asserts *"reads of $088/$08A/$08C hit the placeholder"*, which would freeze the wrong behaviour into the suite.

*Compounding effect with CC-17.* R0409's disclosed first-frame gap (`am_chipset_tick`'s VERTB comment: *"the machine's reset ends at CCK 20, so the chipset never observes CCK 0"*) means the first VB reload also does not happen in the first frame. So a guest following node0056 verbatim gets: strobe ignored → PC stays at CC-17's 0 → DMACON enables COPEN → the Copper executes the 68000 exception vector table as a Copper list for a full frame. The ADR's *"nothing happens until DMAEN && COPEN anyway, and the first frame wrap reloads PC regardless"* does not cover this window.

*What resolves it:* make the strobe class fire on **any** access to $088/$08A, decide the read's returned value explicitly (placeholder $0000 is fine and is the existing convention), amend the memory-change claim, and rewrite the group-1 assertion. Add a §24.3 note for the pre-first-VB CC-17 window.

---

**F-5 — BLOCKING. The MOVE's destination decode has no architectural home, and "zero new plumbing" is asserted without noticing it needs some.**

*Falsifiable claim:* the Copper cannot dispatch a MOVE using anything that exists today.

*Verified evidence.* `am_chipset_custom_write(chipset, reg, value)` takes a **select** (`AM_CHIPSET_CUSTOM_*`), not a register offset, and rejects an unknown select as a caller routing defect. The only offset→select mapping in the codebase is `custom_reg_for_cycle` in `src/machine/am_memory.c`, keyed on full 24-bit addresses (`case 0x00DFF09Cu:` …) with a direction flag. ADR-0027 says a MOVE *"dispatches through the chipset's own register classes"* and *"a write to an unclaimed offset vanishes"*, but never says where the $000-$1FE → select decode lives.

The three available answers are all architectural decisions this ADR must make and does not:
(a) duplicate the table inside `am_chipset.c` — a **second spelling** of the decode, precisely the defect R0396 found in the parity rule and ADR-0026 D3 pre-empted;
(b) move the mapping behind the chipset boundary — a real memory change, contradicting the ADR;
(c) call back into memory from the tick — a layering inversion (§14.2) and a new Chipset → Memory-decode edge ADR-0015's acyclicity rules exist to prevent.

This is the release's single largest genuinely-new architectural surface and it is undecided. §14.2, §16.3 and §7.2 all bear on it.

*What resolves it:* a Decision naming the owner of the offset→select mapping and the argument for it, plus a corrected Consequences line.

---

**F-6 — CONDITION. "Eight scalars" is seven.**

ADR Consequences: *"`am_chipset_t` gains eight scalars … `am_chipset_reset` gains eight explicit lines."* Decision 2 and design §1 enumerate `cop_pc`, `cop1lc`, `cop2lc`, `copcon`, `cop_ir1`, `cop_ir2`, `cop_state` — **seven**. (Under F-2's resolution an eighth, `cop_claimed`, becomes necessary — but that is not what the ADR counted.) The "nine equality suites" claim is correct: I confirmed nine files containing `machine_state_equal` (`test_agnus_skeleton`, `test_bitplane_dma`, `test_esync_access`, `test_machine_boundary_poll`, `test_machine_cia`, `test_machine_interrupts`, `test_machine_skeleton`, `test_machine_timed_bus`, `test_timing_master_clock`). The seven-address claim is also correct.

---

**F-7 — CONDITION. SRC-2's resolution is right; its record is one source short in three directions.**

I adjudicated SRC-2 independently by extracting the address-ordered register map from Appendix A. **node0052 wins decisively:**

- `$00-$3E` = DMACONR $002 … STRLONG $03E: all read-only registers, the disk pointer/length/data, REFPTR, VPOSW, VHPOSW, **COPCON $02E**, serial, POTGO, JOYTEST, the four strobes. node0052's *"The Copper control register is within this group"* is verified true.
- `$40-$7E` = BLTCON0 $040 … BLTxDAT $074, DENISEID $07C, DSKSYNC $07E. node0052's *"This range includes the blitter control registers"* is verified true — the band **is** the blitter block.
- node004A is incoherent against the layout: its CDANG band $10-$20 contains **only read-only registers** (ADKCONR, POT0DAT/1DAT, POTGOR, SERDATR, DSKBYTR, INTENAR, INTREQR) — gating read-only registers behind a danger bit is meaningless — and its "always" floor $20 lands inside DSKPTH/DSKPTL/DSKLEN, which is exactly the runaway hazard node0052 exists to prevent. Rejecting Alternative C was correct.

Three gaps in the record:
1. **node0029** (COPCON's own Appendix A entry) is a COPCON-sweep hit and is unquoted. It is the authority for two of the ADR's own claims: *"This is a 1-bit register"* and *"This bit is cleared by power-on reset"* — which makes `copcon` reset = 0 **sourced**, not conventional.
2. **node0052's printed upper bound is wrong and the ADR silently re-reads it.** *"always affect are numbered $80 through $FF inclusive"* — but node0054's own sample list MOVEs to COLOR00 **$180** and BPLCON0 **$100** with CDANG never set. "$80+" is the only workable reading and the ADR adopts it, but adopting it unrecorded is a §7.2 gap on the very node being elevated.
3. **node00AC** (ECS / *"Interpretational Differences"*, a CDANG-sweep hit, unquoted) gives a **third** OCS range: *"In the standard chip set, if this is set, the Copper can access the address range from **$DFF03E** through $DFF07E."* That is $03E, not $040 — STRLONG. Observable under CC-18: halt vs. continue. It also converts the record's speculation *"an ECS question may also lurk here"* into a sourced fact, and shows the ECS relaxation runs the other way (CDANG set → **all** registers), which further isolates node004A.

*Collision check, executed against the claimed set:* no currently-claimed **write** select falls in $00-$3E ($09A, $09C, $096, $08E-$094, $100, $108/$10A, $0E0-$0F6, $110-$11A are all ≥ $80; VPOSR $004 and DMACONR $002 are read selects a MOVE never reaches; COPCON $02E, newly claimed, is correctly unwritable by the Copper). The ADR's rule is collision-free on today's map. Its only real bite is F-3's halt on offsets that would otherwise vanish.

---

**F-8 — CONDITION. The VB reload is anchored correctly but under-sourced, and node0050 contains an unrecorded self-contradiction.**

Decision 5's placement at the frame wrap is **right**, and the codebase already has the evidence: node0169, quoted in `am_chipset_tick` since R0409 — *"Bit 5, VERTB, causes an interrupt at line 0 (start of vertical blank) … The range starts at line 0 and ends at line 20 for NTSC or line 25 for PAL."* So "start of the vertical blanking period" (node005A, node002A) = line 0 = the frame wrap. Neither the ADR nor the record makes that identification.

The unrecorded conflict is inside node0050's own "About Copper restart" box: *"**At the start** of each vertical blanking interval, COP1LC is automatically used to start the program counter. That is, no matter what the Copper is doing, when the **end** of vertical blanking occurs, the Copper is automatically forced to restart."* Two timings, two consecutive sentences, ~25 lines apart in beam terms. node005B resolves it and is also unquoted: *"The COP1LC register is written at the end of the vertical blanking period **by a graphics interrupt handler**"* — the end-of-VB event is a *software* act, not the hardware reload. Record the outlier and its reconciliation.

---

**F-9 — CONDITION. CC-17 needs `FETCH1 == 0` pinned, and a §24.3 line for the pre-first-VB window.**

`am_chipset_init` memsets the whole struct; `am_chipset_reset` may not (it must preserve `initialized`) and writes each field explicitly. If `FETCH1` is not the enum's zero, init and reset disagree and the init path leaves an invalid `cop_state`. The ADR says *"all zeros, `cop_state = FETCH1`"*, implying but never stating `FETCH1 = 0`. Pin it. The §24.3 line is F-4's compounding effect. The RESET-instruction path itself is confirmed sound: `am_machine.c:446` calls `am_chipset_reset` on `cpu.reset_line`, so the new scalars are covered provided each gets its line.

---

**F-10 — CONDITION. The sweep's numbers reproduce exactly; the chapter-2 reading claim does not.**

I re-ran every grep over all 745 nodes. Counts match the record to the node: COP1LC 15, COP2LC 10, COPJMP 10, COPCON 7, COPINS 2, COPEN 5, SKIP 8. That part of the record is sound and reproducible.

But *"chapter 2 enumerated by title (node0048-005F, all read)"* is not borne out. Four on-point nodes are quoted nowhere and were evidently not triaged: **node004D** (Vertical Beam Position — the V8 wrap sourced verbatim, *"line 256 will appear as a zero in the comparison"*, plus the canonical last-six-lines idiom), **node004E** (the 14-bit enable field), **node005B** (the loop example — the numeric case that falsifies F-1), **node005F** (the instruction-summary table — the authoritative encoding). Likewise *"the example listings … triaged"*: node0056/02CC/02D1's read-strobe idiom (F-4) went unsurfaced.

Two unquoted hits *corroborate* and should be banked: **node0170** (COPEN = DMACON bit 7, confirming F-CP7 from a second node) and **node002A**'s *"This actually occurs every Copper cycle except for the second (IR2) cycle of the MOVE instruction"* plus *"DA … used during IR2 time on RGA bus"* — which independently confirms both that the wake-up is a **real** bus cycle (the ADR's claim is sourced, not inferred) and that the MOVE's register write lands at IR2 time, exactly where the design puts it.

---

**F-11 — CONDITION. Two timing statements are true only under unstated preconditions, and the suite cannot detect F-1.**

- Design §5's *"WAIT = 2 fetch slots + 1 wakeup = 6 CCK (F-CP1's 'six')"* holds only when the condition is already satisfied at FETCH2 time. A WAIT that actually waits spans two fetch slots, an arbitrary wait, then the wake-up. Say so.
- The comparison can only newly become true at an **even** hpos, because `beam` uses `hpos & $FE` — hpos 2k and 2k+1 give an identical composite. So per-CCK evaluation and per-slot evaluation differ by at most one CCK, and the WAKEUP claim's CCK is determined by that. The ADR rejects Alternative E correctly (node0048: the waiting Copper *"does not use the memory bus at all"* and *"examines the … counter directly"*), but the convention for which CCK the wake-up claims is unstated. Under F-2's resolution it becomes observable to the CPU.
- **Design §6 group 4 cannot detect F-1.** Every assertion it names ("exact-position wait", "$FF00 idiom", "the V8 blind spot", "H0 never compared") passes under the broken mask. Add the manual's own vectors: node0054's `$9601,$FF00` → line 150; node004D's WAIT (0,255) → line 255; node005B's two-loop program end-to-end.

---

**F-12 — OBSERVATION. Two more source misprints, unrecorded.** node002A's SKIP line reads *"Skip if beam counter is equal to or greater than (skips following MOVE instruction **unless** beam position has been reached)"* — the parenthetical inverts its own headline and contradicts node0059. Resolution is obvious (2:1), but the project recorded the COPEN/COPER misprint under the same standard and should record this. The COPEN/COPER finding itself I verified: node005E's Table 2-1 does label bit 4 "COPEN", node0036 does say `04 COPER 3 Copper`, node002F/node0170 both say COPEN is DMACON bit 7 — and node005B's own code `DC.W INTREQ,$8010` confirms SET/CLR + bit 4, corroboration the record missed.

**F-13 — OBSERVATION. Stale identifier.** ADR-0027's status line reads *"Gate 2 independent review before freeze (R0398)"*. R0398 is a frozen release from the previous milestone; the phrase is inherited verbatim from `CUSTOM_CHIPSET_MILESTONE_STATE.md`'s *superseded* next-action paragraph. ADR-0025 and ADR-0026 carry no such reference. Given R0400's existence, worth one edit.

---

## Area-by-area

**A1 — Source fidelity and the sweep. FAIL.** F-CP1, F-CP2, F-CP3, F-CP4, F-CP6, F-CP7, F-CP8, F-CP9 are verbatim-accurate against nodes 0049, 004A, 004B, 0059, 0050/0051, 0055/0056/0057, 0048, 005E — I checked each. The record's node counts reproduce exactly. The failure is completeness, not transcription, and it is the milestone's named recurrent failure mode: node005F (the encoding table), node004D, node004E and node005B were not triaged, and node005B carries the numeric case that falsifies the ADR's central formula. node0029, node00AC, node0170, node012B and node0169 are on-point and unquoted. The example listings' read-strobe idiom was missed. **node005F specifically corroborates F-CP1–F-CP4's encodings (DA8-1 at IR1 bits 8-1; HP8-HP2 at bits 7-1, consistent with node004C's single dropped LSB under Commodore's H1-H8 counter naming; VP7-VP0 at bits 15-8) and *contradicts* the ADR's mask** by showing IR2 bit 15 is BFD with no VE7.

**A2 — SRC-2's resolution. PASS on the conclusion, CONDITION on the record.** node0052 is the right pick and I verified it independently against Appendix A's address-ordered layout rather than taking the ADR's word: COPCON $02E sits inside $00-$3E as node0052 claims, and $40-$7E is exactly the blitter block. node004A's ranges are incoherent against that layout. The $00-$3E never-range collides with nothing the model claims today (checked address by address; DMACON $096, INTREQ $09C, COPJMP $088/$08A, DDFSTRT $092 all ≥ $80; VPOSR $004 is read-only and unreachable by a MOVE). Three record gaps: node0029, node0052's own contradicted $FF ceiling, node00AC's $03E. **The CC-18 halt is the wrong reading** (F-3) — the sources gate the write, and node0057 enumerates the only two stop mechanisms. Halt-until-reload *is* deterministic under all paths as specified (VB reload is unconditional and reachable every frame after the first — I confirmed the `hpos == 0 && vpos == 0` hook exists in `am_chipset_tick`), but determinism is not the issue; fidelity is.

**A3 — The comparison. FAIL.** The masked-≥ *form* is right and better sourced than the record shows: node0053's out-of-order example (WAIT (64,64) then WAIT (60,60), both MOVEs performed), node004B's *"as soon as the line number becomes higher than the entered number, the comparison will evaluate to true"*, and node004B's *"the largest number that will ever appear in the comparison is $FFE2"* all confirm a single 16-bit composite compared with ≥. The **mask is wrong** (F-1). On the V8 question: V8 must not enter — that is sourced, by node004D (*"only eight bits of resolution"*, *"the comparison works on the least significant bits of the vertical count"*) and node004B (*"line 256 will appear as a zero"*), neither cited. A WAIT at line 300 compares as 44, so the ADR's characterisation is right in direction; the design's group-4 assertion is *true but insufficient*, since it passes under both the broken and the corrected mask. Per-CCK evaluation is correct (node0048: off the bus, counters examined directly); at slot granularity the only difference is the wake-up CCK, which is unstated (F-11).

**A4 — Slot claiming and the no-arbiter-change claim. FAIL.** Odd FREE slots do exist where claimed — I enumerated them from `am_chipset_slot_class`'s actual branches: 86 per PAL line, but only `$0F` below `$38`, so the ADR's 4-CCK figure holds only in the `≥$39` region. The Copper-vs-bitplane ordering via `bpl_claimed` is mechanically sound: `bpl_claimed` is cleared at the head of `bpl_tick`, `bpl_tick` is last in `am_chipset_tick`, so a Copper stage placed after it reads a current fact (the single-spelling pattern, ADR-0026 D3). Two caveats: with `storage == NULL` `bpl_claimed` stays 0 even in-window (harmless, the Copper also does not fetch); and cell parity ≡ hpos parity because `start = ddfstrt & 0xF8`. **"No bus change" is not true**, for two independent reasons: it rests on the wrong parity (F-2), and even at the ADR's own parity the MOVE dispatch and the read-strobe need machinery that does not exist (F-4, F-5). The trace's silence about Copper cycles *is* consistent with R0410's precedent — `bpl_tick` calls `am_memory_storage_read16` directly, never through the bus, so no trace record is emitted — but under F-2 the Copper's theft becomes CPU-visible and needs its own counter or it corrupts `steal_wait`. **The wake-up cycle's slot claim is genuinely sourced**, not inferred: node0049's *"three memory cycles"* against node002A's *"All instructions (except for WAIT) require two bus cycles"*, plus node002A's COPINS-on-every-Copper-cycle statement. **The H-3 row update says the wrong thing:** F-CP8's "steals from the 680x0" is not H-3's territory (H-3 is CPU slot phase / mis-phase waiting) and, more importantly, banking it there disposes of the *symptom* while the *cause* — the Copper limb of the F-13 parity dissent — has no numbered row anywhere in the live register. Under F-2's resolution the banking disappears entirely, because the Copper does steal from the 68000.

**A5 — The strobe class and the self-strobe. CONDITION (plus F-4's blocker).** The self-strobe is unambiguous **as the design sequences it**: FETCH2 reads IR2, advances `cop_pc`, *then* dispatches; a MOVE to COPJMP2 overwrites `cop_pc` with `cop2lc` and sets FETCH1, so the next fetch comes from the new PC — node0051's programmed jump, node002B's *"The Copper itself can write to these addresses"*. There is no ordering ambiguity, but the ordering is load-bearing and is stated only by the design's prose sequence; the ADR should name the rule (ADR-0019's advance-then-commit shape is the precedent). The CPU-side strobe does not race: the chipset tick for CCK N runs at the head of N, the CPU's transfer lands later in N, so a strobe is observed at N+1 — deterministic. Under the ADR's parity the CPU and Copper are never on the same CCK at all; under F-2's resolution they are, and this ordering becomes a decision rather than a coincidence. The strobe class itself is a legitimate fourth class beside SET/CLR, direct-register and the beam pair, and `am_chipset_custom_write` accommodates it cleanly — but F-4 means "write-only" is the wrong direction contract.

**A6 — CC-17's reset and the VB reload. CONDITION.** Coherent in structure: the VB reload is unconditional and overwrites CC-17's state, and the reload hook exists (`timing->hpos == 0 && timing->vpos == 0`). Two gaps: something *is* observable before the first VB, because R0409's disclosed first-frame gap means no wrap is seen in frame 1 — combined with F-4 that is the manual's own startup sequence running the Copper from address $000000 (F-9); and `FETCH1 == 0` must be pinned or init and reset disagree. The RESET-instruction clause does cover the new scalars — verified at `am_machine.c:446` → `am_chipset_reset` — provided each field gets its explicit line, which the ADR promises (miscounted, F-6). CC-17's quote of node002A is verbatim-accurate; node0056's parallel sentence (*"This ensures a known start address and known state"*) corroborates and is uncited.

**A7 — Manifest compliance.**

| § | Judgement | Evidence |
|---|---|---|
| **§6.4 No Fabricated Knowledge** | **VIOLATED** | CC-18's halt is invented behaviour, not a convention over a silence: node0052 gates the write, node0057 enumerates the only two stop mechanisms (F-3). |
| **§6.5 Smallest Correct Change** | Satisfied | Scope is one component; deferrals (BFD, blitter registers, ECS width, interlace) are named with triggers. |
| **§7.2 No Magic** | **VIOLATED** | node0052's "$80 through $FF" is silently re-read as "$80+" (F-7); the offset→select decode's owner is unnamed (F-5); the mask formula has no derivation shown, and none exists that reaches it from the sources (F-1). |
| **§7.3 Priority Order** | **VIOLATED at priority 1** | F-1 and F-2 are Historical Fidelity failures; F-2's "no bus change" reads as Development Convenience (priority 6) prevailing, since the finding the ADR is proudest of is what the wrong parity buys. |
| **§7.5 ADR content** | Structurally complete | Problem, five alternatives, decisions, consequences, future implications all present. Alternative C's rejection is correct; Alternative D's is not (F-3); Alternative A's rests on F-2. |
| **§7.7 Historical Behavior Preservation** | At risk | Under F-2 the Copper is locked out of the lores display window — its documented primary purpose (node0053, node0054) — inverting node012B. |
| **§14.2 Layer Responsibility** | **TOUCHED, undecided** | F-5: the MOVE decode's placement is precisely a layer-responsibility question and no Decision answers it. |
| **§14.3 No Leakage** | Not touched | No platform detail enters the model; the threaded storage view is reused unchanged. |
| **§14.4 HAL boundaries** | Not touched | Correctly so; ADR-0008's HAL Gate 2 fires at Paula per the state file. |
| **§15.6 State Ownership** | Satisfied | "custom registers, DMA state, hardware event state" are the chipset's outright; `cop_*` scalars sit there with no shared state and no pointer. |
| **§16.2 Component Isolation** | Satisfied as far as it goes | Nine memcmp suites inherit the new fields free; the no-pointer constraint holds. |
| **§16.3 No Hidden Coupling** | **TOUCHED, at risk** | F-5(a) would create a second, undocumented spelling of the register decode — an implicit communication path between memory's table and the chipset's. F-2 creates a real Copper→bus coupling the ADR denies exists. |
| **§17.6 Accuracy Classification** | Present but overstated | Design §7 classes instruction cycles "cycle-accurate in machine time" and the comparison "cycle-accurate"; neither survives F-1/F-2. |
| **§24.2 Backward Compatibility** | Correctly invoked | Seven addresses leaving the placeholder is a controlled redefinition; the count is right. |
| **§24.3 Debt Management** | Incomplete | Missing: the lores display-window lockout (F-2), the pre-first-VB CC-17 window (F-9), node00AC's $03E boundary (F-7), node0050's contradiction (F-8). |

**A8 — Other material items.** *Determinism:* sound. All seven fields are scalars, `am_chipset_init` memsets so padding stays zero, and the nine suites cover them at no cost — the claim is accurate and I verified the file count. *Tick cost:* the idle gate is one mask test, the same shape as `bpl_tick`'s early return; acceptable, and Gate 4 measurement is scheduled. *F-CP1's "four memory cycle times":* it counts CCK, not slots — node002A pins it, *"four memory cycle times are required per instruction (memory cycles are 280 ns.)"*, and 280 ns is one colour clock. The two requested cycles land 2 CCK apart **only when both slots in the Copper's class are free**; an intervening fixed-channel slot stretches the instruction, so the printed figure is a best case. Under the ADR's odd parity that best case is unavailable for hpos $01-$0D and $11-$37 (a MOVE beginning at $0F completes at $39, 42 CCK later); under the even class every slot in the class is grid-FREE and the printed figure holds except under bitplane theft — which is one more piece of evidence for F-2. *H-3's row text:* addressed in A4. *Roadmap:* R0411 is inside the active Custom Chipset milestone, component-order position 3 (Roadmap v1.4 §, line 277), after Agnus — confirmed in scope.

---

## Conditions for approval

Gate 2 cannot pass in the current revision. These are what a re-attempt must show applied — verified by `git show`/diff, per the milestone's own meta-corrective, not by a commit message.

1. **Correct the comparison mask** to `$8000 | (IR2 & $7F00) | (IR2 & $FE)`. Add node002A's *"the V7 comparison cannot be masked"*, node005A's second paragraph, node004E and node005F's table to the research record as F-CP10.
2. **Re-decide the Copper's slot parity.** Adopt the even class under F-13's ratified resolution, node012B and Figure 6-9's own box label — or, if odd is retained, open a numbered SRC row that confronts node012B's lockout sentence and the box label, and disclose the lores display-window lockout under §24.3. Whichever way it goes, correct the ADR's *"Amends: NOTHING in the bus or the arbiter"* and the release document's *"NO bus or arbiter change at all"*.
3. **If the parity becomes even:** return to Gate 1 for the arbiter surface — `cop_claimed` as an eighth scalar on the single-spelling pattern, `cpu_slot_is_eligible`'s consultation of it, a discriminated trace counter so Copper theft does not corrupt `steal_wait`, and a re-scoping of `am_bus.c`'s bounded-denial argument and its acceptance test.
4. **Re-decide CC-18.** Adopt suppress-and-continue (Alternative D) with the halt recorded as the rival; or keep the halt with a rationale that engages node0052's full sentence and node0057's *"No stop instruction is provided"*. Quote node0052's rationale in full either way.
5. **Make the strobe fire on reads.** $088/$08A trigger on any access; the read returns the window placeholder. Amend *"No … memory change of any kind"* — the decode needs a third direction category — and rewrite design §6 group 1's assertion.
6. **Name the owner of the MOVE's offset→select decode** in a Decision, with the argument against the two rejected placements, and correct the "zero new plumbing" claim.
7. **Fix the scalar count** (seven, or eight if condition 3 applies) in both the ADR's Consequences and the design.
8. **Complete SRC-2's record:** cite node0029 (COPCON is 1-bit, reset-0 sourced), record node0052's contradicted "$FF" ceiling against node0054's own COLOR00 $180 MOVE, and add node00AC's $03E-$07E OCS statement to the SRC-2 row with its ECS subtext now sourced rather than conjectured.
9. **Source the VB reload** with node0169 (line 0 = start of vertical blank), record node0050's "end of vertical blanking" sentence as the outlier, and cite node005B's software-restart box as its reconciliation.
10. **Pin `FETCH1 == 0`**, and add a §24.3 line for the pre-first-VB CC-17 window created by R0409's disclosed first-frame gap.
11. **Replace design §6 group 4 with the manual's own vectors:** node0054's `$9601,$FF00` → line 150; node004D's WAIT (0,255) → line 255; node005B's two-loop program end to end. State the precondition on the 6-CCK WAIT figure and the wake-up CCK convention.
12. **Record the two remaining misprints** (node002A's inverted SKIP parenthetical) and correct the stale "(R0398)" in ADR-0027's status line.
13. **Decide Gate 3's model explicitly in the revised ADR**, per the Gate Model Policy's rule-13/rule-14 discipline. The current line ("Gate 3 on Opus per rule 13") is right, but if condition 3 fires the release grows a bus/arbiter/trace surface and that decision should be re-stated against the enlarged scope rather than inherited.

---

## Closing question, answered explicitly

**"If this is implemented as decided, what is the most likely way it causes trouble later, and is that acceptable?"**

The most likely trouble is not a bug report — it is a *silent* one, arriving at the Historical Boot milestone, and it has two heads that will look like one.

Implemented as decided, the machine will run Kickstart's Copper lists and produce a display that is stable, deterministic, plausible, and wrong in ways no test in this repository can see. `$9601,$FF00` — the manual's own "wait for line 150" — will fire at line 22, so every mid-screen event lands roughly an eighth of the way down the screen instead of where the guest asked. Simultaneously, the odd-parity choice will lock the Copper out of the entire lores display window, so most of those mis-timed events will not execute at all until after DDFSTOP. The two defects partly *mask* each other: a Copper that cannot run mid-screen cannot visibly demonstrate that its mid-screen timing is wrong. When Denise arrives and pixels finally exist, the symptom will present as "colours change at the wrong line and sometimes not at all", and the natural instinct will be to look at Denise — the newest code — rather than at a ratified ADR two components upstream. That is the expensive failure: the debugging distance between where the symptom appears and where the defect lives.

The second head is architectural and compounds slowly. "No bus change, no arbiter change, no memory change" is the sentence this ADR is built around, and three separate mechanisms need exactly those changes: the read-strobe needs a memory-decode direction, the MOVE dispatch needs an owner for the offset→select map, and the correct parity needs the arbiter. If the release ships on the current claim, each of those will be added later as an unargued patch — the second spelling of the decode being the likeliest, since it is the path of least resistance and the one R0396 already had to unwind once. A codebase whose founding claim about a component is "it touches nothing" acquires its couplings without ADRs, which is precisely the §16.3 failure the Manifest names.

**Is that acceptable? No** — and it is also not necessary. Every defect here is cheap to fix *now* and expensive to fix later, which is the exact shape Gate 2 exists to catch. The mask is one constant. The parity is one decision, already made once by R0395 and merely applied inconsistently. CC-18 is a choice between two alternatives the ADR already enumerated, decided on a truncated quote. What is *not* cheap is condition 3: if the parity is corrected, R0411 stops being "the release that changes nothing outside the chipset" and becomes the release that gives the arbiter its second real competitor — a larger, more interesting release, and an honest one. That is the change I would recommend to Francesco: not a repair to ADR-0027, but a return to Gate 1 with the parity settled first, because the parity is what the rest of the document is shaped around.

---

## Files

- ADR under review: `/home/francesco/projects/Aminds/docs/adr/0027-copper.md`
- Design: `/home/francesco/projects/Aminds/releases/R0411_Copper/docs/copper_design.md`
- Research record: `/home/francesco/projects/Aminds/releases/R0411_Copper/docs/research_copper_ground_truth.md`
- Release document: `/home/francesco/projects/Aminds/releases/R0411_Copper/R0411_Copper.md`
- Code verified: `/home/francesco/projects/Aminds/src/machine/am_chipset.c`, `/home/francesco/projects/Aminds/include/aminds/am_chipset.h`, `/home/francesco/projects/Aminds/src/machine/am_bus.c`, `/home/francesco/projects/Aminds/src/machine/am_memory.c`, `/home/francesco/projects/Aminds/src/machine/am_machine.c`
- Precedent: `/home/francesco/projects/Aminds/releases/R0395_Fixed_DMA_Slot_Grid/R0395_Fixed_DMA_Slot_Grid.md` and `.../specs/fixed_slot_grid_semantics.md` (F-13), `/home/francesco/projects/Aminds/CUSTOM_CHIPSET_MILESTONE_STATE.md`
- Reproduction script for F-1's table (scratchpad, not repository): `/tmp/claude-1000/-home-francesco-projects-Aminds/bb2d4b3e-4dd7-4fbc-bae5-1b9bacf30f9a/scratchpad/copcmp.py`

Per this project's convention (`releases/R0409_.../docs/gate2_review_attempt1.md`, `releases/R0410_.../docs/gate2_review_attempt1.md`), the invoking session should archive this report as `releases/R0411_Copper/docs/gate2_review_attempt1.md`; I did not write it, per instruction.