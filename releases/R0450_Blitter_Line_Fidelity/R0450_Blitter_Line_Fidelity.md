# R0450 — Blitter LINE fidelity: the start bit and the D pointer, corrected on Kickstart 1.3's own evidence

> **Status, recorded 2026-09-11 by R0455 (Documentary Consistency):**
> **SHIPPED 2026-09-10** — merged to `main` (`b4b198df`). Host Gate 4 was
> all green: 28 ROM line programs exact, and the amended library draws
> the hand. The ADR history is in `docs/adr_history.md`, and the target
> confirmation rides on R0449's session. The "OPENED" line below is the
> line as written; the Gate 5 act did not update it (§36.2).

**Status:** OPENED 2026-09-10 from R0449's Gate 0 finding (the milestone's
first model defect). Gate 0 = the R0449 investigation record
(`../R0449_Kickstart_Cold_Start/docs/gate0_hand_investigation.md`) plus
`docs/research_gate0.md` here (the AHRM re-read). **Gate 1 = ADR-0036
Amendment A1 (PROPOSED, revision 3, in `docs/adr/0036-…md`). Gate 2
attempt 1 (blind Opus) FAIL — B-1 a misattributed node012D example, B-2
three on-topic nodes unread; C-1…C-9; M-1…M-7; all applied
(`docs/gate2_review_attempt1.md`). Attempt 2 (blind Opus) FAIL — three
citation seams in the Gate 0 record, C-1…C-6, M-1…M-10; design and
numbers confirmed by execution; all applied (revision 3,
`docs/gate2_review_attempt2.md`, `docs/gate3_stale_comment_sweep.md`).
Attempt 3 (blind Opus) PASS WITH CONDITIONS — applied
(`docs/gate2_review_attempt3.md`). **RATIFIED by Francesco 2026-09-10 ("ratifico"), with the evidence-class
ruling granted (recorded in the Gate 0 protocol). Gate 3 (Opus) OPEN.** **Gate 3 and host Gate 4 DONE 2026-09-10 on `release/r0450-blitter-line-fidelity` (not merged): `docs/gate3_notes.md`, `docs/gate4_result.md` — every oracle holds, the three single-correction runs end white, the hand is drawn with the display enabled at frame 394. Gate 5 and the target capture (acceptance 4, Francesco's) remain.** **Milestone:** Historical Boot.
**Design owner:** ADR-0036 D4/D10/D11 (amended in place). **Model
policy:** Gate 2 by `gate-architecture-review` (Opus) — a ratified
convention (C-BL13) is narrowed and two conventions added on inferred
hardware behaviour; Gate 3 on Opus (`gate-new-mechanism-implementation`), decided once under
rule 13 — the release is escalated by its Gate 0 finding; Gate 4 main
session.
**Ground truth:** AHRM node001A, node001D, node001E, node001F, node0020,
node011B, node011F, node0128, node0129, node012C, node012D,
node02DF/node02E0 (the two listings); the ROM's register program as
evidence.

## Objective

Kickstart 1.3's 28 line blits (14 line pairs, one per bitplane) draw
every pixel their programs specify, so the ROM's hand screen completes and displays. Nothing else
in the blitter changes; every AREA-mode behaviour, every existing oracle
and every frozen guest stays bit-identical.

## Scope

IN: `blt_start` (LINE: `blt_a_hold := rot16(blt_adat, START)` at
BLTSIZE), `blt_line_pixel` (LINE vertical step: D by BLTCMOD), the
comments, C-BL13 narrowed, C-BL20/21 added, C-BL4's wording,
`test_blitter_line_kickstart.c` (the 28 ROM programs from a committed
per-program write stream, the plane-2 programs made discriminating, the
manual-order oracles, the C-BL20/continuation/C-BL21 probes — ADR-0036
A1.6), the structural
clauses, the end-to-end frame. OUT: anything AREA-mode; the fill path;
timing (D5–D7); the ONEDOT/texture rules (unchanged and not exercised
by the ROM's programs — stated, not assumed: the line programs use LF
`$EA` (plane 1, A + C) and `$2A` (plane 2, C·¬A) with texture `$FFFF`
and SING = 0 in all 28; `$CA` is the flood segments' AREA function).

## Acceptance (Gate 4, pre-declared)

1. `verify` green with the new suite; every golden and frozen guest
   bit-identical (busy/busy_real 134,784,170 CCK, timed 134,782,603);
   `sizeof(am_machine_t)` 1,320,176.
2. **The rejection, shown (R-2):** the readiness instrument with
   DSKCHANGE* low on scratch libraries with the START correction only, the
   D correction only, and neither — each ends on the white screen (logs
   and frames committed); any other outcome goes back to Gate 2.
2b. The 28 ROM line programs: pixel sets equal to the independently
   derived sets (j_k = ⌊(2k·dy + dx)/(2dx)⌋, ties per C-BL4 — #27 and
   #33 asserting the convention), and the readiness instrument with
   DSKCHANGE* low shows the complete hand with the display enabled
   (frame ≈ 394; the frame committed).
3. Both cross builds clean (warning sets identical to main's).
4. On the target, with R0449: Francesco's capture of the hand screen.

## Gate plan

- Gate 0: done (R0449's investigation + `docs/research_gate0.md`).
- Gate 1: ADR-0036 Amendment A1 (drafted).
- Gate 2: blind Opus review of the amendment.
- Gate 3–4: after ratification, on `release/r0450-blitter-line-fidelity`.
- Gate 5: `--no-ff` merge; C-BL20/21 into the register; C-BL13 row
  narrowed.
