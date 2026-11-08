# R0556 — Gate 2, attempt 1: blind architecture review

- **Reviewer:** `gate-architecture-review`, Opus 5.5. No fallback was observed.
- **Read:** both drafts and the Release Document. Checked against:
  - ADR-0036 (D4, A1, A3), 0026, 0037, 0039, 0053, 0023 A1;
  - the register rows, `reference/README.md`, Manifest v2.1 §2.3.1, §4.3.1, §28.5, §31.4;
  - the cited code lines in both trees and the cited AHRM nodes;
  - the pinned WinUAE and vAmiga files, and both scratch prototypes.
- Nothing was modified. Recorded by the session (Opus 5.5); every finding, citation and fix is kept.

**Recommended verdict: PASS WITH CONDITIONS.** B1 and B2 are blocking, but textual. C1–C14 follow.
- **The design holds:** the smallest change, no new state, no layer, HAL or ownership boundary moved.
- **What must change is text, evidence wording and Gate 3/4 obligations; no code design changes.**
- Gate 2 counts as passed once B1 and B2 are fixed in Gate 1 revision 2 and B2's reading is put to Francesco as a ratification line.

## What is genuinely new

- **C-BL21:** the D address in LINE mode depends on C (pixel 0 at BLTDPT, then D := C after every pixel).
- **CC-14 and C-DN3:** Agnus and Denise decode one BPLCON0 field differently, 4 planes against 6. That is consistent with node0022's "A D".
- No new state, data path or process. The barrier hash's field set is unchanged (`am_machine.c:1318`).
- **Timing, structurally:** no slot or claim decision reads `blt_pt[3]`. Its only readers are `am_chipset.c:6913` (the AREA `d_addr`) and `:7009` (the LINE write), so blit timing is unchanged by construction. The drafts do not say so (C1).

**§16.3 is touched at the evaluation level:** R0555's goal is measured on *Spooky Town*, whose Denise load this release changes (C12).

## BLOCKING

**B1 — A4.1 claims an evidence class its citation does not carry.**
- A4.1 (`adr_0036_a4.md:36`) says "It is the class of R0450 (A1.5) and R0504", and the same claim is in `gate0_findings.md:44`, the text Francesco read before deciding.
- **What those precedents admit:**
  - A1.5 admits "the universally observed behaviour of original Commodore system software on the original machine": "Only original-hardware observation counts; emulator captures are non-admitted and would be circular" (`0036-blitter.md:1301-1311`).
  - R0504 rested on *State of the Art* having been "shown … on A500s for three decades" (`R0504_Line_D_Write.md:28-31`).
- **What R0556 has: no original-machine observation at all.**
  - Whether the videos are real hardware: "2.non lo so".
  - One reference is Amiberry, an emulator.
  - The ADF is a "versione fixata" of unknown origin (`findings.md:5`), with no Pouet or Demozoo listing (`bpu7_sources.md:207`).
- **The two emulators** are presented as two agreeing cross-checks (`:31-34`). R0530 ratified the opposite framing: "their independence is not established; they are one hypothesis, not two" (`0023-interrupt-backbone.md:458`).
- **Fix:**
  - restate A4.1 as his decision of 2026-11-08 on a base that lacks A1.5's and R0504's original-hardware outcome: a program's evident intent (unknown provenance, a modified copy) plus one hypothesis in two emulators whose independence is not established;
  - add a §4.3.1 reliability evaluation of *Spooky Town* as a source;
  - disclose the correction to him in one line at ratification. The base he accepted stands; only the label was wrong.

**B2 — The §2.3.1 reading is missing.**
- §2.3.1 lets the Reference change "only to correct a behaviour shown wrong against the Authorized Technical Ground Truth (§4.3.1)".
- Both precedents stated how they met it and put it to him: R0549 A3.7 ("C5 sì"); R0551 A1.7, "a second new reading … put to him as the ratification line".
- C-BL21's basis is weaker than either precedent. BPU = 7's is close to R0551's: one community photograph, ECS Agnus, plus the emulators.
- **Fix:** add A4.7 and A2.7, "The §2.3.1 reading", with the cycle-level checks (C1), as the ratification line.

## CONDITIONS

- **C1 — The cycle-level checks (§28.5, §31.4)** stated in A4.7 and A2.7, including the structural reason timing is unchanged (no claim reads `blt_pt[3]`).
- **C2 — C-BL21's exact text:**
  - (a) the assignment after **every** pixel, including ONEDOT-suppressed ones and pixels not written because USEC is clear (C-BL23); WinUAE `blitter.cpp:933` is unconditional, vAmiga's REPEAT likewise (`SlowBlitter.cpp:1474`);
  - (b) "every later pixel at the address C held when its step began" (`:41`) is false after a mid-blit BLTCPT write. Make the assignment the rule, put back "a pointer write during a running LINE blit is C-BL6's", and state what a mid-blit BLTDPT write and a BLTSIZE restart do;
  - (c) pixel 0's word: d = LF(a, b, the word at BLTCPT), written at BLTDPT;
  - (d) the end value: after the blit D = C's final value (node0020, "plus increment and modulo");
  - (e) remove DESC from the frame: with LINE = 1 that bit is SING (`test_blitter.c:488-491`); octants are irrelevant.
- **C3 — "*Spooky Town*'s scratch word absorbs either" (`:47`) is unproven.** If "dropped" suppresses the write and leaves `blt_line_dot_done` at 0, then under SING a second row-0 pixel is written at C's address. Define "dropped", measure the variant, or delete the claim.
- **C4 — Mutants and probes:**
  - "D reassigned only on vertical steps" survives the steep probe (`test_blitter_line_kickstart.c:841`, SUD = 0); add a shallow probe (SUD = 1);
  - add a SING probe with C ≠ D (*Spooky Town*'s actual mode), which kills "assign only when written";
  - add a structural clause next to `check_blitter_structure.sh` (6) (one `blt_pt[3] = blt_pt[2]` in `blt_line_pixel`, after the advance) and update (6)'s rationale (`:59-63`, `:262-267`).
- **C5 — The full Amends list, with quotes:**
  - ADR-0037 D3 step 3 (`:277-279`) and D4 step 3 (`:450`, EHB "BPU = 6");
  - ADR-0026: Status (`:7-9`, CC-14's mid-line clause), `:190-194`, item 5 (`:293`);
  - ADR-0053 `:134`, `:188` (check `:390`);
  - `test_bitplane_dma.c` `:360-361` (`expected_plane` encodes CC-14) and group 8's second CHECK (`bpl_dat[0]` stays 0);
  - the stale code comments in both trees: machine `am_chipset.c:7073-7083`, the horizontal-step comment, `:4069-4070`; Reference `:4155`, `:7175-7183`;
  - A4.3 strikes a "C-BL21" row that D10 does not have (D10 ends at C-BL25; C-BL21 lives at `0036-blitter.md:1202-1209` and the register). Say where the rewritten row goes.
- **C6 — The Reference sites are wrong or incomplete:**
  - `reference/src/machine/` has no `am_denise.c`; `:8736` and `:8914` are in `reference/src/machine/am_chipset.c`;
  - omitted: `:8749` (EHB), `:7994` and `:8032` (the colour self-test copy), `:9098` (the shift self-test copy), `:10103` (`am_ep_bpl_class`);
  - both prototypes changed only `src/`: the Reference side has never been built.
- **C7 — The procedure:**
  - (a) "one patch … or one each" against README step 1, "Add one new patch file": commit to one, or get his ruling;
  - (b) F1/F3 ran `refexport_new`, the machine. Name README step 6: regenerate the three titles with the patched Reference and compare them with `golden/`, then run the Oracle, machine against patched Reference;
  - (c) rebase onto `main` (the branch lacks `83fd9416`, `509dc636`, `90871c78`).
- **C8 — The one workload that exercises both rules is not in Gate 4.**
  - Add a host Oracle run on *Spooky Town* (frames and audio): machine against patched Reference.
  - Add Gate 3 counters per title: LINE blits with BLTCPT ≠ BLTDPT at BLTSIZE, and BPLCON0 writes with BPU = 7.
  - "or the F lines would have moved" (`adr_0036_a4.md:75`) is a non sequitur.
- **C9 — Dead code:** with D := C, the D increments at `am_chipset.c:7058`, `:7067` and `:7089` are dead. Decide: remove them in both trees, or keep them with a comment.
- **C10 — BPU = 7 rules left unspecified:**
  - (a) DBLPF: 3 + 3 planes with planes 5 and 6 static, to state as a hypothesis;
  - (b) planes 5 and 6 are "last written by any writer": a switch from BPU 5/6 to 7 keeps the last DMA word;
  - (c) mid-line BPU changes: rewrite CC-14's edge (6 → 7 stops planes 5/6 at the next slot, 7 → 6 starts them, 7 lores → hires stops all), with tests;
  - (d) collision: C-CX6 as a hypothesis with a test; "no title in the evidence reads CLXDAT" (`:38`): measure it or delete it;
  - (e) a trigger for planes 5/6 pointers or modulo seen to move.
- **C11 — The AHRM quoted inexactly** (`:20`). node008F's "must be set … 101 or 110" is a necessary condition, not a sufficient one, and node0092 and node0022 make EHB conditional on "BPU=6". Quote them exactly. D-A2 rests on the hypothesis that Denise decodes 111 as 110, which the ECS photograph supports (EHB fires there with BPU = 7).
- **C12 — Coupling with R0555:** R0556 changes *Spooky Town*'s Denise work. R0555's *Spooky Town* readings are re-taken on the integrated tree; read `ratio`, `throttled` and the core waits inside the stretches at the sitting.
- **C13 — The board rule** (R0549, R0551, R0553's precedent):
  - add the three acceptance titles: F images with his eye, and the H board Oracle on *Capricorn One* and *Workbench 1.3*;
  - his ear inside the three stretches;
  - correct the audio mechanism: a ≤ 4-plane lores fetch uses slots the CPU never had (ADR-0026 `:182-183`, F-AG3), so the 68000 is moved indirectly, through the Copper's and the blitter's competition.
- **C14 — What he accepted, stated exactly.** The rule text in `gate0_findings.md:64` is the session's gloss; his words are only "Accetto questa base per cambiare la regola C-BL21". "1.si"'s question text is a paraphrase (`PLATFORM_INPUT_MILESTONE_STATE.md:234`). Mark both, and confirm the rule text at ratification.

## NOTES

- **N1:** the Release Document is stale: `:3` says "OPEN" and "DONE"; `:40-41` still say "cause not known" and "picture 7 not located"; the Gates table `:56`.
- **N2:** on `main`, `90871c78` appended a fourth cell without a closing pipe to the three-column C-BL21 row (`HISTORICAL_BOOT_MILESTONE_STATE.md:247`).
- **N3:** the third stretch's BPL5/6DAT write is [inferred]; tag it.
- **N4:** A4.6 lacks the "new ADR" alternative. Say which D-A2 items go to ADR-0026 (item 1) and which to ADR-0037 (items 2–4).
- **N5:** the citations checked carry their claims: WinUAE `:727-733`, `:804-847`, `:933`, `:1680`; vAmiga `:1404`, `:1474`, `Blitter.cpp:435-441`; the AHRM quotes for nodes 0020, 0128, 0129, 0023, 0068; the machine sites. Minor: A1's alternative starts at `0036-blitter.md:1233`. Detail: WinUAE moves C vertically only with USEC set (`:818-830`), which changes nothing drawn (C-BL23).
- **N6:** $7777/$CCCC giving R, G, B, B checks out under ADR-0037 D4 step 2. C-DN3's other open half (HAM with BPU ≤ 4) is correctly untouched.

## B1 disclosed, and his reconfirmation (2026-11-08)

The session told him in Italian, before ratification:
- revision 1 called C-BL21's evidence "the class of R0450 (A1.5) and R0504", which was wrong: there is no original-hardware observation;
- WinUAE and vAmiga are one hypothesis, not two (R0530);
- the disk is a modified copy of unknown provenance;
- for BPU = 7 the photograph is ECS-Agnus and covers only the EHB case; the HAM case is inferred.

His answer, verbatim: ***"C-BL21:Confermo;  BPU = 7: Confermo"***.

**B1 is discharged:** the base he accepted is now stated exactly, and he reconfirmed it knowing the correct label.
