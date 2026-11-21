# R0563 — Eon's missing wolf head and lower bird flock: when the 68000 sees an interrupt it raised itself

**Status (2026-11-21, later): Gate 3 on ADR-0023 Amendment A3 DONE on the host** (Opus 5.5, branch `r0563-gate3-a3` on `main` after R0564's freeze; `docs/gate3_a3/gate3_record.txt`). A3 is written into ADR-0023 with its annotations (ADR-0033's among them) and the register rows R-IPL-STAMPS, R-STOP-BATCH and R-PERIOD1. The new machine carries the sentinel, the clock read at the write through `ipl_clock_src` and no per-step or per-colour-clock store; the Reference is unchanged (Q2 a). The tests fail first on A2's tree and pass after; every mutant is killed; the barrier streams equal alpha(A2)'s on T7(b) and five titles (C-7); the Oracle at epsilon = 0 passes; *Eon*'s wolf part switches at field 4913, late 0; no slow-path poll while the CPU is stopped (C-4). **Next: Gate 4, the board sitting, Francesco's alone** (`docs/gate3_a3/run_sheet.txt`). *(2026-11-21: the status below said Gate 3 on Opus was next, true only until it ran. Fixed, not worked around.)* Before it: **Status (2026-11-21): ADR-0023 Amendment A3 RATIFIED by Francesco** ("ratifico, tutte a (Recommended)", as received: Q1 a, Q2 a, Q3 a, Q4 a, Q5 a; `docs/gate1_rev3/`). How it came: the joint sitting's boot 2 (stack R0563 + R0564, *Spooky Town*) failed rule L at t = 10 (-46,940 us) and t = 120 (-8,872 us); the host attributed it to A2's poll cost in the stopped-CPU fields; his answer to how to proceed, as received: "b: subito al Gate 1". A3 keeps CC-41 and changes its representation: the window sentinel `ipl_hold_until`, `ipl_poll_cck` removed, the clock read at the write through a scoped pointer (ADR-0033 annotated); the Reference keeps A2's representation (Q2 a). The blind Gate 2 passed with conditions C-1..C-8, all applied (`docs/gate2_a3_blind_review_1.md`). **Next: Gate 3 on Opus**, on `main` after R0564's freeze. *(2026-11-21: the status below said Gate 4 was next; the sitting ran and failed rule L. Fixed, not worked around.)* Before it: **Status (2026-11-18, later): Gate 3 DONE on the host (Opus 5.5, branch `r0563-gate3`; `docs/gate3/gate3_record.md`).** The ratification's document edits are made (ADR-0023 A2 appended, A2.6's annotations, A2.7's rows in the Reference's residual register). The rule is in both trees: the Reference by its seventh correction, `reference/corrections/R0563_register_write_latency.patch` (tag `frozen-reference-r0563` created locally, not pushed), and the new machine by the same edit. The new tests fail first and pass after (101 checks in each tree); the 14 mutants are killed in both trees; the goldens moved on exactly Gate 1's 70 F lines and three END totals; the Oracle at epsilon = 0 passes on the three titles, *Spooky Town* and *Eon*; *Eon*'s wolf part switches at field 4913, late 0. **Next: Gate 4, the board sitting, Francesco's alone** (`docs/gate3/run_sheet.md`). *(2026-11-18: the status below said Gate 3 on Opus was next, true only until Gate 3 ran. Fixed, not worked around.)* Before it: **Status (2026-11-18): ADR-0023 Amendment A2 (convention CC-41), revision 2, RATIFIED by Francesco**. His answer, as received: *"ratifico, tutte a (Recommended)"*: R1 (a) one amendment with in-place annotations; R3 (a) overlapping writes merge into one window, retired only by a poll; R4 (a) the Disable race accepted; R6 (a) CC-41 and H-7 restated in the Reference's residual register; R7 (a) Gate 3 on Opus. Gate 1 revision 2 is `docs/gate1/amendments_draft_rev2.md` and `docs/gate1/spec_rev2.md`. Gate 2 (blind, `docs/gate2_blind_review_1.md`) passed with conditions C-1..C-12, all applied. **Next: Gate 3 on Opus** (branch `r0563-gate3`). It opens with the ratification's document edits: A2 appended to ADR-0023, the annotations of A2.6 and the registers of A2.7. *(2026-11-18: the status below said Gate 1 was next, true only until revision 2 was ratified. Fixed, not worked around.)* Before it: **Status (2026-11-17): Francesco has answered the evidence-class questions.** His words, as received: *"R0563: Q1 a; Q2 a; Q3 a"*. That gives:
- **Q1 (a):** candidate C3. A rise or fall of the interrupt level caused by a custom-register write (INTREQ, INTENA, the direct-mode AUDxDAT path; the writer the CPU or the Copper) reaches the CPU's sample 3 CCK later. Chipset events keep today's timing.
- **Q2 (a):** the same rule for a CPU stopped in STOP.
- **Q3 (a):** 3 CCK is stated as a convention, not as a sourced fact: *"a change made by a register write is never recognised at the end of the instruction that writes it; it is recognised at the next boundary"*.

The evidence is indirect: the program's intent, WinUAE and vAmiga (hypothesis grade), and his recording. The precedent is R0556's answer 1. **Next: Gate 1**, the amendments of H-7, ADR-0013 D2, ADR-0015 D10, ADR-0023 F-10 and ADR-0024 D7, and the correction's specification. Then a blind Gate 2 on Opus and his ratification. Then Gate 3: the correction patch to the Reference, the new machine, the goldens.

*(2026-11-17: this said "Gate 0 DONE 2026-11-16 ... The evidence-class question is Francesco's", true only until he answered. Fixed, not worked around.)* Before it: Gate 0 DONE 2026-11-16 (`docs/gate0_research.md`). Before that: OPENED 2026-11-16 at Gate 0.

**Milestone.** *SIMD Paths* (`SIMD_PATHS_MILESTONE_STATE.md`), where the Reference corrections R0556 and R0557 also sit. It runs beside R0564 (Disk Menu), which touches no machine code. The two meet only at integration.

**Model.** Opus 5.5, the session in force. This is a deviation under rule 14: the default is Sonnet. A Reference correction changes a ratified convention (H-7), so Gate 2 runs blind on Opus, as at R0549, R0551, R0556 and R0557.

## What opens it

- **His observation on the board.** *"IO ho fatto girare la demo con un kernel ed avevo notato sia l'assenza del lupo poligonale che il numero di uccelli (sembra che manchi lo storno in basso)"*. He sent two frames of a YouTube recording, at 1:40 and 1:44. Their origin hardware is not known, and they are not committed.
- **His decision.** *"1:a;2:a;"*, where answer 2 means: open a Reference-correcting release. Gate 0 looks for a primary source for the 68000's interrupt sampling point and inspects the differences on the three titles. If no primary source exists, the evidence class goes back to him.

## What the research established (host, 2026-11-16)

- **`docs/research/eon_birds/`** (`research-eon-birds` `dd74572c`):
  - the birds are blitter bobs, all drawn every field;
  - the wolf part starts at field 5053 instead of 4913, 139 fields late, behind the demo's own background loader;
  - the demo's script cuts the part at field 5656, before the lower flock and the wolf head.
- **`docs/research/eon_wolf/`** (`research-eon-wolf` `4f2046a4`):
  - the loader is starved because the demo's main loop runs every other field. The loop raises its own SOFT interrupt with `move.w #$8004,$DFF09C` at `$C033B0`, and under convention H-7 the 68000 takes it at the very next instruction boundary, before the overrun test `cmp.l $C09580,d2` at `$C033B8`;
  - H-7 is a reading the sources leave open (`CORRECTNESS_CAMPAIGN_STATE.md:350`: "Figure 5-11 does not fix the point relative to the instruction's last bus cycle"). It is not a rule shown wrong;
  - vAmiga (hypothesis grade, `7ae95310`) runs the loop every field and keeps the script on time.
- **Candidate C3** (scratch only): an IPL change made by an INTREQ/INTENA write reaches the CPU's sample 3 CCK later.
  - On *Eon* it puts the part on time and shows both the lower flock and the wolf head.
  - It changes the goldens: *Workbench 1.3* differs on 68 of 6,000 F lines (audio hashes only), *Capricorn One* on 1 of 12,000 (field 219) and *State of the Art* on 1 of 12,800 (field 4008).
  - The latency 3 is vAmiga's pipe depth and is not sourced.

## Gate 0 — to do

1. **Primary sources.** Sweep the authorized ground truth (Manifest §4.3.1) for the point at which the 68000 samples IPL relative to an instruction's last bus cycle, and for Paula's latency from an INTREQ/INTENA write to its IPL outputs:
   - the MC68000 Family Programmer's Reference Manual;
   - Figure 5-11 re-read, as H-7's own trigger asks *(Gate 0: the figure is in the MC68000 User's Manual, not the AHRM, whose chapter 5 ends at Figure 5-8. Fixed, not worked around.)*;
   - any Motorola text the corpus holds.

   Both the completeness and the source-weighting families of `docs/guides/GATE0_RESEARCH_PROTOCOL.md` apply.
2. **The golden differences.** Inspect each of the 70 differing F lines under C3: what changes and why. Say whether each is a correction or a regression.
3. **The rule's shape.** Should the change apply to register writes only (C3), or to every level change (C2, rejected on the goldens)? And the latency value, from a source or stated as a convention.
4. **What it amends.** H-7 (`CORRECTNESS_CAMPAIGN_STATE.md`, `MACHINE_TIMING_MILESTONE_STATE.md:1606`), ADR-0013 D2, ADR-0023 F-10, ADR-0024 D7, and the new machine's own copy of the rule.
5. **The evidence class**, if no primary source carries the rule: put it to Francesco. Precedent: R0556 answer 1, indirect evidence accepted for BPU = 7.
