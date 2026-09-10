# R0450 — Blitter LINE fidelity: the start bit and the D pointer, corrected on Kickstart 1.3's own evidence

**Status:** OPENED 2026-09-10 from R0449's Gate 0 finding (the milestone's
first model defect). Gate 0 = the R0449 investigation record
(`../R0449_Kickstart_Cold_Start/docs/gate0_hand_investigation.md`) plus
`docs/research_gate0.md` here (the AHRM re-read). **Gate 1 = ADR-0036
Amendment A1 (PROPOSED, in `docs/adr/0036-…md`); Gate 2 blind Opus
pending; ratification Francesco's.** **Milestone:** Historical Boot.
**Design owner:** ADR-0036 D4/D10/D11 (amended in place). **Model
policy:** Gate 2 by `gate-architecture-review` (Opus) — a ratified
convention (C-BL13) is narrowed and two conventions added on inferred
hardware behaviour; Gates 3–4 main session (two local changes + one test).
**Ground truth:** AHRM node0129, node001A, node0020, node011F, node012D,
node02DF/node02E0 (the two listings); the ROM's register program as
evidence.

## Objective

Kickstart 1.3's fourteen line blits draw every pixel their programs
specify, so the ROM's hand screen completes and displays. Nothing else
in the blitter changes; every AREA-mode behaviour, every existing oracle
and every frozen guest stays bit-identical.

## Scope

IN: `blt_start` (LINE: `blt_a_hold := rot16(blt_adat, START)` at
BLTSIZE), `blt_line_pixel` (LINE vertical step: D by BLTCMOD), the
comments, C-BL13 narrowed, C-BL20/21 added, C-BL4's wording,
`test_blitter_line_kickstart.c` (the sixteen ROM programs + the two
manual-order oracles + the two convention probes), the structural
clauses, the end-to-end frame. OUT: anything AREA-mode; the fill path;
timing (D5–D7); the ONEDOT/texture rules (unchanged and not exercised
by the ROM's programs — stated, not assumed: the programs use LF $CA
with texture $FFFF).

## Acceptance (Gate 4, pre-declared)

1. `verify` green with the new suite; every golden and frozen guest
   bit-identical (busy/busy_real 134,784,170 CCK, timed 134,782,603);
   `sizeof(am_machine_t)` 1,320,176.
2. The sixteen ROM line programs: pixel sets equal to the independently
   derived Bresenham sets (the test), and the readiness instrument with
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
