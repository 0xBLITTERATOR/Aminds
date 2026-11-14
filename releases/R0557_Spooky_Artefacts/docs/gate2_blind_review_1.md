# R0557 — Gate 2, attempt 1: blind architecture review

- **Reviewer:** `gate-architecture-review`, Sonnet 5.5, run as the blind Gate 2 reviewer. No fallback was observed. The Gate Model Policy default was in force; the review found nothing that calls for an escalation (finding N1).
- **Read:** `gate0_findings.md` and its evidence directory, the Release Document, `adr_0028_a1.md`, `test_sprite_control_line.md`, `domande_ratifica.md`. Checked against:
  - `CLAUDE.md`, `GATE0_RESEARCH_PROTOCOL.md`, ADR-0028 (whole), ADR-0023 A1 and `reference/README.md` (the procedure), R0556's Gate 2 review and `adr_0036_a4.md` (the precedent for B1 and B2);
  - the AHRM nodes 00BE, 00BF, 00C0, 00C4, 0085 (opened);
  - `src/machine/am_chipset.c` and `reference/src/machine/am_chipset.c` around `spr_tick`, `am_bus.c:355-400`, `am_chipset.h:3080`, `am_timing.c`;
  - the pinned WinUAE `975a167c` (`custom.cpp`, `include/custom.h`) and vAmiga `7ae95310` (`Agnus.cpp`), fetched for this review and read at the cited sites.
- **A scratch prototype was built and run:** the early return, PAL only, applied to a scratch copy of the machine tree (`/home/francesco/aminds-build/r0557-g2-src`, build in `-build`; not committed). Eleven sprite-related suites were run. No ROM, ADF or title was run. Nothing in the repository was modified except this file.

**Verdict: PASS WITH CHANGES.** B1 and B2 are blocking, and both are textual. C1-C10 follow.
- **The design holds.** It is the smallest change: one constant and one early return, no new state, no layer, HAL or ownership boundary moved. The `spr_tick` body is byte-identical in the two trees, so the same edit applies to both.
- **What must change is the evidence text, the §2.3.1 reading, and the account of what lines 1-24 lose** (the draft names the blitter only; the 68000, the sprite header reads and Denise's armed flag are also touched). No code design changes.
- Gate 2 counts as passed once B1 and B2 are fixed in Gate 1 revision 2 and B2's reading is put to Francesco as a ratification line.

## What is genuinely new

- **A convention re-decided, not a mechanism added.**
  - CC-21 moves from line 1 to line 25 on PAL.
  - There is no new state field, data path or process.
  - The barrier hash's field set is unchanged.
- **A standard-dependent fork in a convention:** PAL reads line 25, NTSC stays at line 1 (`timing->standard`, as `am_timing.c:57`). It is his decision (Q3 a), and it adds no mechanism.
- **S2 is a statement of existing structure, not a new rule.** Checked in code (finding C5).

## BLOCKING

**B1 — The upper bound "25 <= L <= 30" is not carried by the recorded evidence, and "the demo proves" overstates what a program's intent can show.**
- `gate0_findings.md:47` and `adr_0028_a1.md:23` say the latest line is "bounded by channel 4's first display line, 31 (its header `VSTART`)".
  - **No record carries a header `VSTART` of 31 for channel 4's list.** The only 31 in the evidence is `copper_sprite_excerpt.txt:44`: `v=2 ch=4 vstart=31 pos=1FFF ctl=E000`.
  - That is the **stale** word pair read at line 1 from `$3A09C`, a display word taken as a header (the same excerpt, `:38-39`: `w=1FFF`, `w=E000`). It is the garbage the proposal removes, not the demo's header at `$39FC0`.
  - Channel 4's real header is not in the excerpt at all. The upper bound is therefore unsupported as recorded.
- **Fix:**
  - record the measurement (read `$39FC0`'s first words from the ADF in the scratch run, as text numbers only, no pixels), or delete the upper bound;
  - the decision does not use it (25 is chosen from the lower bound and the emulators), but Francesco read "25..30" at Q1.
  - Say so in the ratification text.
- **The "proves" wording** (`adr_0028_a1.md:23`, bold sentence at the end; `gate0_findings.md:47`, "So the demo proves"):
  - the lower bound 25 follows only if the demo was designed to work as built on the machine its author used. That is [inferred] (`findings:35`), and the ADF is a "versione fixata" of unknown provenance (R0556 Gate 2 B1; `bpu7_sources.md:207`);
  - the bound is a *program-intent* bound. Write "is consistent with" or "intent bound", not "proves".

**B2 — The §2.3.1 reading and the cycle-level checks are missing (R0556 Gate 2 B2, the same defect).**
- A search of the Release Document, the findings, the amendment and the questions for "§2.3.1", "§4.3.1", "§28.5" and "§31.4" finds **nothing**.
- This is a Reference-correcting release. §2.3.1 allows the Reference to change "only to correct a behaviour shown wrong against the Authorized Technical Ground Truth (§4.3.1)".
- The Ground Truth is silent on the line (findings §4 says so, correctly). So this is **a convention the Ground Truth leaves open, re-decided on a program's intent plus hypothesis-grade emulator behaviour**, weaker than R0549's and R0551's bases.
  - R0556's `adr_0036_a4.md:115-121` shows the form (A4.7, put to him as the ratification line, with the label corrected).
  - R0557 needs the same: an A1.8 "The §2.3.1 reading" with the cycle-level checks, and the sentence as a **ratification line** among S1-S3.
- **A §4.3.1 reliability evaluation of *Spooky Town* as a source** is also absent. Findings §3, §4 and §9 lean on the demo as evidence of the author's design.
  - State: unknown provenance, a modified copy, no capture of any real machine, and Amiberry's behaviour is UAE's (as `findings:§9` already says).
  - Q1 was put to him as "the same evidence class as R0556", and R0556's own class label had to be corrected at ratification (R0556 B1). Disclose in one line that the two emulators are one hypothesis, not two (R0530's framing, `0023-interrupt-backbone.md:458`, which `adr_0028_a1.md:25` already cites; `findings:56` still says "Both agree with each other").
- **Cycle-level checks (§28.5, §31.4)** to state in the new section:
  - blit timing and the CPU's slot grants change in the sprite slots of lines 1-24 (C1);
  - the field's slot accounting elsewhere is unchanged;
  - Denise's registers are written at line 25, not line 1 (C3).

## CHANGES

**C1 — "Lines 2-24 take nothing" is false, and the timing consequence names the blitter only.**
- `adr_0028_a1.md:37` (D-A1.4): "today line 1 takes a control pair and lines 2-24 take nothing". That holds only for a channel at the wrap whose header VSTART is outside 2-24.
  - In the code, a channel in `WAIT_VSTART` whose `spr_vstart` equals a line in 2-24 matches at slot A (`am_chipset.c:4947-4959`), goes `ACTIVE` and takes data slots on those lines.
  - After A1, a header read at line 25 whose VSTART is <= 25 never matches this field (the edge the code comment already discloses, `:4855-4861`). **Sprites with VSTART in 2-24 stop being displayed.**
  - It is outside any displayable line (Table 3-13: PAL display from 29), but it is an observable change the amendment must state, and a test must pin it (add T12: header VSTART 10, and the VSTART = 25 corner, which cannot match; neither sprite displays).
- `adr_0028_a1.md:55` ("Timing consequence") says the freed slots are open "to the blitter's odd-slot rule (ADR-0036 A2, C-BL22)". They are also open **to the 68000**:
  - `am_bus.c:367-397` and `am_chipset.h:3080-3083`: `am_chipset_fixed_slot_taken` is `dma_slot_taken != 0`, and R0506 grants the 68000 the first open slot at either parity, so a taken sprite slot denies it;
  - line 1's sixteen taken slots (and any data slots on lines 2-24) now stay open to the CPU. That is a CPU timing change on every machine with `SPREN` on, whether or not a blit runs. It is the likelier cause of a title's golden moving at an arbitrary field than the blitter, since most code that issues bus cycles at `$15-$33` on line 1 does not blit.
- **Fix:** state the CPU in A1.4 and in T5/T6 (a CPU access, not only a blit, sees the slots open on lines 1-24 and taken on line 25). Gate 3's per-title obligation (C6) names the 68000's grants as a candidate cause next to the blitter's.

**C2 — The early return: give the literal text, and fix the mutant list.**
- D-A1.2 says "in `spr_tick`, after the slot-owner test, `return` when `vpos < 25` (PAL)". Checked against the code (`am_chipset.c:4915-4979`, Reference `:5017-5081`, identical bodies): **the placement is right.**
  - It goes between the `spr_slot_owner` return (`:4930`) and `state = chipset->spr_state[channel]` (`:4945`).
  - That is before `can_fetch`'s use, `dma_slot_taken = 1u` (`:4979`) and any `spr_deliver`.
  - The vpos 0 -> 1 reset (`:4915`) and the DMACON gate (`:4925`) stay before it, so the state reset is ungated and a shut gate freezes a channel, as D-A1.2 and D-A1.3 say.
- The literal edit, which the prototype ran: `if (timing->standard == AM_TIMING_STANDARD_PAL && timing->vpos < AM_CHIPSET_SPR_CTRL_LINE_PAL) { return; }`. Put it in the amendment so "exactly specified" is met. Say that on PAL `can_fetch`'s `vpos != 0u` term becomes dead code and stays live on NTSC (the line-0 rule), and say where the comment sweep goes (`spr_tick`'s header, the CC-21 paragraph at `:4814-4880`, and "THE SLOT IS SPENT", `:4962-4978`; the file header at `:4663`).
- **Mutants, in `specs/test_sprite_control_line.md:29`:**
  - **Equivalent, cannot be killed, remove or reword:** "the early return placed before the slot-owner test" (no observable difference: both orders only return); "state reset moved from line 1 to line 25" (the reset is ungated and runs before the slots either way, so only a direct `spr_state` read at lines 1-24 distinguishes it. T1's `spr_state` assertion does, if the scenario starts a channel in a non-`FETCH_CONTROL` state at the wrap; say so); "`can_fetch`'s line-0 test removed" (dead on PAL, so T7 passes either way; add an NTSC line-0 case to T11 or the mutant survives).
  - **Missing, meaningful:** the return placed **before the vpos 0 -> 1 reset block** (T8 kills it); the return placed **after** `dma_slot_taken = 1u` (T5 kills it); the return conditioned on `vpos <= 25`; and a return that skips the DMACON gate order (T10).
  - Run them in both trees, as R0549 and R0556 did.

**C3 — Denise's armed flag and the collision word are touched, and not disclosed.**
- A CTL write disarms (`am_chipset.c:1688-1700`, `am_denise.c:2180`) and a DATA write arms. Today every channel's line-1 pair writes CTL, so every sprite is disarmed at line 1.
- After A1 a sprite still armed at the end of a field (a channel at the wrap, or any state a program leaves) stays armed on lines 1-24, until its CTL write at line 25. Denise's sprite engine and `den_collide` can draw it and set `CLXDAT` bits on lines before the display window. (`am_denise.c:547`, `:1774`.)
- Probably outside every title's presented area, but it is a new observable on lines 1-24. A1 says "the only line-level change is the pair moving"; it is not the only one.
- **Fix:** disclose in D-A1.4 and in A1.4, add a probe (an armed channel at the wrap: `spr_armed` and CLXDAT on lines 2-24), and name it in Gate 3's explanation duty (C6).

**C4 — The AHRM constraint is one-sided in the findings, and A1.5's rejection of other lines is overstated.**
- Citations checked by opening the nodes. All carry what is quoted:
  - node00BE step 4 ("during the vertical blanking interval, rewrite the sprite pointers"), node00C0 ("necessary because during the display field, the pointers are incremented"), node00BF (the pointers are dynamic);
  - node0085 Table 3-13 (NTSC `$15` (21), PAL `$1D` (29), with the columns in that order);
  - node00C4's blank-line sentence (it concerns the **reuse** of a sprite in one field, not the field's start; ADR-0028 uses it for the VSTART edge, and A1.2 should say that).
- `findings:42` argues that a rewrite at line 24 is inside the manual's blank interval, "so the manual's own rule is not honoured by a control fetch at line 1". True. But it holds **equally for line 25**: PAL's blank interval ends at line 29, so a program rewriting at lines 25-28 is also within the manual's interval and would not be honoured by a line-25 fetch.
  - The manual read literally points to L >= 29, which the (unrecorded, B1) upper bound 30 would allow.
  - A1.5 says "any other number is invented" (`adr_0028_a1.md:69`). Rather: 25 is chosen over 29 because both emulators agree on 25 (one hypothesis) and the demo is consistent with it, **and the manual's reading would give 29**. State that the manual's blank-interval wording is not honoured at 25-28 either. Honest labelling (§6.4) costs one sentence, and the trigger already covers it.

**C5 — S2 (DMACON on after line 25): the draft's claims are correct; the framing needs one change.**
- **"It is the machine's current behaviour":** verified. The gate test (`:4925-4928`) precedes the slot-owner test, so a shut gate freezes the channel at `FETCH_CONTROL` (the reset at `:4915` is before the gate and ungated). With A1, and the return placed after the gate and slot-owner tests, a gate shut through line 25 and opened at line 30 fetches the pair at the first sprite slot of line 30. The same as today for a gate shut at line 1.
- **"Differs from both emulators":** verified in the pinned sources.
  - vAmiga `Agnus.cpp:837-840`: the reset to line 25 requires `sprdma()` (the gate) at that moment, so with the gate shut the pair is lost.
  - WinUAE `custom.cpp:11410-11416` (the `!vb_end_line && s->dmacycle` advance at every sprite slot): `dmacycle` runs 1 -> 2 -> 0 whether or not DMA is on, so the pair is lost.
- **Is the departure justified under No Magic?** Yes, as a retention of an existing ratified rule (C-17, node00BE's freeze reading), at the smallest change, with the departure disclosed and put to him as S2. It needs no new evidence, because it adds nothing: S2 (b) would be the new rule.
- **Change:** T10 (a) passes on the unchanged tree too (gate shut at line 1, opened at 30: the same fetch). It is a characterisation test, not a discriminating one; mark it so in the spec instead of the generic "per S2". Say so in S2's text. Do not describe S2 (a) as "rare corner, nobody hits it" until the Gate 3 trace of the three titles' DMACON writes in lines 1-25 is done (the draft already defers it).

**C6 — The golden changes: the duty is stated strongly in the Release Document, but the candidate causes must be widened.**
- The binding list (`R0557_Spooky_Artefacts.md`, "What Gate 3 owes for Q2 a", four points, "return to Francesco before any golden is touched", *Capricorn One* identical) **is strong enough**. Nothing to add on strength.
- **Candidate causes visible from the code, to be tested first** (the draft names one, the blitter, as [inferred]):
  1. the 68000's grants in the sprite slots of line 1 (C1; `am_bus.c:367-397`);
  2. the blitter's odd-slot rule (ADR-0036 A2), as drafted;
  3. a sprite header read at line 25 instead of line 1 from a pointer the program rewrote in between (the pointer a vertical-blank routine sets after line 1). A sprite-shaped difference fits *State of the Art*'s first change, "a 32 x 139-pixel strip in one field", better than a timing shift does;
  4. a sprite whose header VSTART is in 2-24 (C1);
  5. the armed flag on lines 1-24 (C3).
- **Capricorn One identical is consistent with all five** (SPREN may be off, or the CPU idle on line 1); it does not discriminate between them. The per-title counter proposed for R0556 (C8 there) applies: count, per title, the field and line of the first sprite-slot grant that differs, and the first changed pixel's channel.
- **Missing from Gate 4:** the board rule of R0549/R0551/R0556 (R0556 C13). Two of the three titles' goldens move, so the board sitting needs the H-image Oracle on all three, his eye on *Workbench 1.3* and *State of the Art* at the moved fields, and his ear on *State of the Art*'s sound from field 244 (one sample). The Release Document's Gate 4 row says "the board sitting is Francesco's alone" with no content. Add it.
- **Spooky Town's frames** as a Gate 4 item are in the spec; add a host Oracle on *Spooky Town* (new machine against patched Reference), R0556 C8's point: it is the workload the change was made for.

**C7 — The frozen tests that pin line 1: identified here; the draft's list is incomplete as a list but properly deferred.**
- Measured in the scratch prototype (the early return only, PAL):
  - **`tests/machine/test_sprite_dma.c`: 29 CHECKs fail.** They are the control pair at line 1 (`:856-859`), the line-1 slot checks of the first groups, group 6 (CC-21 clauses, the demonstration across two engines, the window-denial corners, the null sprite, the DMACON line-0 case) and the "CC-21's demonstration, end to end" check. Every failure message names line 1 or the control pair.
  - **`tests/machine/test_blitter.c`: 3 CHECKs fail** (`:1532-1544`: an odd slot in which a sprite transfers is not open; the sprite channel untouched; the words fetched).
  - **Pass unchanged:** `test_interlace_timing` (its CC-21 count is once per field, so the draft's "any line number moves" is not needed), `test_denise_sprites`, `test_denise_quiescence`, `test_denise_collisions`, `test_denise_trace`, `test_display_sink`, `test_chipset_slot_grid`, `test_audio_dma`, `test_bitplane_dma`.
- `adr_0028_a1.md:57-62` lists the same files; replace "to be checked" by these results at Gate 3, each failing check classed as a line-1 pin and moved to line 25, none silenced. There is **no existing NTSC sprite test**, so T11 is new coverage and its "unchanged tree passes" claim is vacuous as a regression guard.
- The sprite test files remain frozen history where they live; the draft says they are amended where they live (ADR-0023 A1's rule, CLAUDE.md), which is right.

**C8 — The new test's spec: it fails on the unchanged tree and passes after, with three construction defects.**
- T1-T6, T8, T9 do fail on the unchanged tree for the reasons stated (line 1 reads S and takes sixteen slots); I checked each against the code path. T7 and T11 pass both sides by design. T10 (a) passes both sides (C5).
- **Harness reuse is not implementable as written.** `specs/...:3` says the harness is "included, not copied" from `tests/machine/test_sprite_dma.c`. That file defines `main` (`:2076`) and its helpers are `static` in the same translation unit, so `#include`-ing it duplicates `main`. Use `#define main sprite_dma_main` before the include (and name it), or copy the five helpers with a comment of origin. R0556's `test_spooky_pictures.c` includes only library headers.
- **T3's gloss "(SV8 `VSTART` = 300, never)":** 300 is a line the beam reaches in a 312-line field; the channel only never matches because the Copper rewrites `SPR7POS` ahead of the beam from line 43 on. Say that, or the assertion looks wrong to a reader.
- Add T12 (VSTART 2-24 and 25, C1), the armed-at-wrap probe (C3), and an NTSC line-0 case (C2).

**C9 — Procedure: patch base, constant name, register rows.**
- `reference/README.md` step 1 says "a unified diff against the **named commit**". `adr_0028_a1.md:47` says the patch is "cut against the result of the earlier patches, as R0556's was". Both appear in the repository (R0556's review treated the same point); state that it follows R0556's precedent and that `git apply --check` is run on the clean extract and on the previous result (README step 2).
- The constant `AM_CHIPSET_SPR_CTRL_LINE_PAL` is placed "beside `AM_CHIPSET_SPR_SLOT_FIRST`" (`am_chipset.c:4708`, Reference `:4810`): correct lines. Note that the file's own comment at `:4660-4710` ("every function whose body this release edits has its own header re-read", ADR-0039 D5) means `spr_tick`'s header must be re-read and edited, as the draft says.
- Name the new register rows: CC-21 rev 2 (PAL line 25; trigger carried over, which the draft does) and an NTSC row ("NTSC unreconciled; WinUAE 20 and vAmiga 19 disagree by one"). `findings:§7` writes "vAmiga 19+1": vAmiga's code sets the reset when `pos.v + 1 == 19` and fetches at `pos.v == 19`; WinUAE's `VBLANK_STOP_NTSC` is 20. Write "19" and "20".
- ADR-0028's amendment letter A1 is right: no prior "Amendment An" in that file.

**C10 — The questions to Francesco: add what he must now be told.**
- S1-S3 are well-formed and in his own style; S2 and S3 give both sides with the cost. Add:
  1. **The §2.3.1 reading as a ratification line** (B2), with the corrected evidence label (B1): "the Ground Truth is silent; this is a program's intent plus one emulator hypothesis, not two".
  2. **The two further observables** (C1, C3): the CPU's grants on line 1 move for every title with sprite DMA on, and sprites with VSTART 2-24 stop displaying.
  3. **The manual's blank interval ends at 29**, not 25 (C4): so a program that rewrites at lines 25-28 is still within the manual but outside the machine.
- His Q1 a was given on a text that said "the same evidence class as R0556" and "proves 25..30"; ratify the revised text, not the Q1 sentence alone.

## NOTES

- **N1 — Not genuinely new architecture; no Gate Model escalation.** One constant and one early return in an existing state machine, no state, no process, no interface; the same shape as R0549's and R0551's. The PAL/NTSC fork is a convention-level choice he made (Q3 a). The one point worth care at Gate 3 is that the Reference correction is a ratified convention changed on hypothesis-grade evidence, which is what B2 handles. Sonnet is right for Gate 3; the draft's escalation analysis (`findings:§8`) stands.
- **N2 — D-A1.4 can now be sourced.** The draft says WinUAE's treatment of a channel left active across the wrap "was not read to the bottom"; I read it. `decide_sprites_fetch` returns at once while `vb_state` is true (`custom.cpp:11326-11329`; `vb_state` runs from the previous field's last line to line 24: `:7674-7684`), so WinUAE performs no sprite DMA on lines 0-24, an active channel's included. vAmiga disables every channel's DMA in the last line (`Agnus.cpp:843-846`) and a channel's VSTOP reset at line 25 (`:837-841`). So D-A1.4 ("no fetch on lines 0-24") **agrees with both** (hypothesis-grade). Replace "hypothesis, no source".
- **N3 — Both emulators also suppress sprite DMA on the field's last line** (WinUAE `vb_start_line` at `vpos == maxvpos + lof - 1`, `:7678-7680`; vAmiga `:843`). The machine does not, and A1 does not propose it. A different convention, unevidenced beyond the same two hypotheses. Record it as a row (trigger: a sprite channel reaching VSTOP = last line, or hardware evidence), not in this release.
- **N4 — Interlace, long and short fields (D-A1.5): sound.** `vpos` restarts at 0 in both field lengths (`am_timing.c:68-80`), the CC-21 reset runs once per field of either length (`test_interlace_timing.c:1040-1045`, which passes on the prototype), and line 25 is the same `vpos` in both. The one asymmetry (the long field's half-line phase) is not modelled for any sprite rule and stays an open trigger.
- **N5 — NTSC (S3) is coherent as code, not as a convention.** Staying at line 1 breaks nothing, and the mode has no sprite test. But it leaves a rule that is line 25 on PAL and line 1 on NTSC with no source for the difference. His Q3 a settles it; it is honest as long as the NTSC row exists (C9) and the code comment names it. S3 (b), the refusal, would break `am_timing`'s NTSC users for no gain.
- **N6 — The line-0 and wrap claims were checked and hold.** CC-21 clause (2) is subsumed on PAL (nothing before line 25); the `vpos == 1` reset runs before the gate and is unaffected; a channel `ACTIVE` at the wrap is reset at line 1 and idle until line 25.
- **N7 — The research record is otherwise honest.** Hypothesis-grade is stated three times and is the correct label; `findings:§6`'s golden changes are labelled [measured; cause not run down]; the claim that the Reference shares the artefact is measured (`§10`); the correction of R0556's "the demo's own animation" is disclosed (`§5`). Pins and sites for both emulators check out at the lines cited (a few lines of offset in my fetch of `custom.cpp`, 3-4 lines, no claim affected).
- **N8 — Release Document `:3`** says "Gate 2 blind next, run by the coordinator"; update on revision 2.

## Summary of what the revision must do

1. **B1:** record or drop channel 4's header VSTART; replace "proves" by "consistent with" (the intent bound).
2. **B2:** add A1.8, the §2.3.1 reading and the cycle-level checks, as a ratification line; add the §4.3.1 evaluation of *Spooky Town* and the one-hypothesis disclosure.
3. **C1, C3:** disclose the 68000's slots, the VSTART 2-24 sprites and the armed flag on lines 1-24; add T12 and the armed-at-wrap probe.
4. **C2:** the literal edit; fix the mutant list (three equivalent, three missing).
5. **C4:** state the manual's blank interval ends at 29, one-sided as drafted.
6. **C5, C7, C8:** S2 characterisation label; the measured pin list (29 + 3 checks); harness reuse, T3's gloss, an NTSC line-0 case.
7. **C6, C9, C10:** the widened cause list and the board rule; the register rows and NTSC wording; the questions to Francesco.
