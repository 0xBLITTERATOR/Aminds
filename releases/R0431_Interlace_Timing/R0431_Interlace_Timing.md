# R0431 — Interlace timing: LACE, the long/short field flop (LOF), the NTSC line flop

**Status:** **FROZEN (Gate 5), 2026-09-04.** Gates 0–5 complete.
ADR-0040 ratified with conditions C-R1/C-R2 and implemented per D1–D6;
merged to main at dd550d6; verify 28,205 / 0 (`test_interlace_timing`
109 checks). Host-side release; **obligation 11's bare-metal R0375
measurement is HANDED OFF to Francesco and outstanding at the freeze**
(commands in `tests/host/validation_report.md`; the figure goes to the
state file's §3d). The clean ratified ADR text was produced at this
gate; the attempt history is `docs/adr_history.md`.
**Date opened:** 2026-09-04. Written at kickoff. **Milestone:** Custom
Chipset — the release the component order left behind at R0429 and the
discharge trigger of interpretation I-6 (open since R0409). **ADR:** a
new ADR (ADR-0040, Gate 1), blind-reviewed (Gate 2), ratified before
implementation (§4.1, §6.3); amends ADR-0013 Decision 1 and its
interlace Future-implications bullet, and ADR-0015 Decision 4 (the
per-CCK order), in place.
**Model policy:** decided once by Gate 0's dependency analysis: Opus
for Gates 2 and 3 — the change touches the master clock's frame
structure and adds the clock's first input from the chipset. **Ground
truth:** AHRM node004D (fields and the four-field pattern), node0045 /
node015F / node018A (LOF), node0069 (LACE), node0085 (Table 3-13),
node005C (the Copper across fields), node0074, node02CD
(hires_playfield.asm). Gate 0 record: `docs/research_gate0.md`.

## Objective

Make BPLCON0's LACE bit do to the beam counter what the hardware does:
alternate long and short fields (PAL 313/312, NTSC 263/262), expose the
field type in VPOSR's LOF bit with the documented polarity ("0 = short
frame"), and carry NTSC's long/short LINE alternation as the free-running
flop node004D's four-field pattern requires — while leaving every LACE =
0 behaviour, and therefore every frozen suite's LACE = 0 expectation,
exactly as it is.

## Scope

IN: `am_timing_t` state for the LACE input, the field flop and the line
flop; the field length as base + LOF; the line length from the flop; the
input path from the chipset's BPLCON0 to the clock (through the bus's
per-CCK entry, D3); VPOSR bit 15 from the flop (I-6's literal retired);
reset; the claim corrections owed to the R0427 suite (hires_playfield.asm
now takes both arms) and to the R0409 suite's VPOSW message; the HAL
size assertion; the ADR annotations in ADR-0013/0025/0026/0027/0037/0039.

## Exclusions

VPOSW/VHPOSW (still unclaimed — no consumer); the half-line VSYNC offset
and any physical output (Platform Output milestone); ECS (BEAMCON0,
VTOTAL, LOL readback, HCENTER); light pen; genlock; the Copper (no change
— its per-field restart already exists); the blitter (field-blind,
node0069); bare-metal validation (host-side release, none).

## Constraints

**Validated behaviour that changes (§7.7, §34.8 — its own line, per
Francesco's ratification note):** `tests/machine/test_denise_playfield.c`
carries genuine ASSERTION rewrites, not comment corrections — the "LOF
= 0, PERMANENTLY" assertion becomes field-aware, and the BPL1PT and
640-pixel shape oracles of node02CD's hires listing become
field-dependent, because the listing sets LACE and both of its arms
now execute. The assertions' own "until the interlace release" wording
mitigates the change and does not erase it. Every other frozen-suite
touch (four suites) is a comment or message correction under LACE = 0.

§7.3, §6.4, §7.2, §6.5: the clock changes in the two functions that own
the line and frame lengths and in reset/init; one call added to the bus's
per-CCK entry; one accessor added to the chipset; the VPOSR composition
reads the flop; nothing else refactored. Determinism (three u8 scalars).
Invariance: every pre-R0431 suite green, and unmodified except the
claim corrections ADR-0040 D6 names file by file (five suites; no
assertion moves under LACE = 0 — *Gate 2 attempt 1, B-5* widened the
list from two suites to four and added two comment-only sites; *attempt
2, B-1* added the sprite suite, which runs the interlaced listing too).

## Expected behaviour

With LACE = 0 (reset): fields of 312 (PAL) / 262 (NTSC) lines, LOF = 0,
NTSC line lengths as before — bit-for-bit the R0430 machine. With LACE
written 1: the field in progress completes; the next is long (313/263,
LOF = 1), the one after short (LOF = 0), alternating; VPOSR read after
VERTB shows the new field's LOF; on NTSC the four-field ending-line
pattern of node004D appears verbatim and 4 fields take exactly 238,875
colour clocks; hires_playfield.asm loads BPL1PTH with $20000 on long
fields and $20050 on short ones and its picture shifts by one bitplane
line between fields. With LACE written 0 again: the field in progress
completes; every following field is short with LOF = 0.

## Completion criteria

Gate 0 record (complete); ADR proposed, reviewed, ratified; Gate 3 within
bounds; Gate 4 on the four-field pattern, the PAL alternation, LOF, the
listing's two arms, LACE = 0 invariance; Gate 5 freeze closing I-6.

## Machine configuration baseline (Manifest §10.2)

Unchanged (PAL A500 profile; NTSC exercised on the bench as every timing
suite already does).

## Gate plan

- **Gate 0 (2026-09-04, complete):** `docs/research_gate0.md`.
- **Gate 1 (2026-09-04, complete):** ADR-0040 drafted.
- **Gate 2 (2026-09-04, in progress):** attempt 1 blind Opus — FAIL
  with bounded remediation (B-1 ADR-0015 D4 amended unnamed; B-2
  ADR-0013's "explicit line-count interface, never a hidden flag" not
  confronted — answered with `am_timing_field_is_long`; B-3 a
  paraphrase inside a "verbatim" block; B-4 the model statement wrong,
  the rule-13 deviation now recorded; B-5 D6's bounds and sweep terms
  incomplete; C-1–C-13), all applied; the mechanism D1–D4 verified
  correct. Attempt 2 blind Opus — FAIL with bounded remediation (B-1
  the sprite suite's copy of the listing; B-2 ADR-0025 Decision 1's
  "313 unreachable" clause; B-3 the sweep terms could not reach
  312/262 — CC-21's reasoning and the POT counter's 263-line wrap, the
  latter now convention C-IL6; C-1–C-11), all applied; attempt 1's
  items verified closed one by one. Attempt 3, targeted blind Opus on
  C-IL6 alone — FAIL for the item (the wrap is sourced in node0186 and
  ratified in ADR-0033: not a convention, not new; the `test_ports.c`
  "263" hits mis-dispositioned), remedy applied (C-IL6 dropped,
  ADR-0033 named, consequence re-worded); attempt 2's thirteen other
  items verified closed at HEAD; the reviewer's standing statement:
  with the item remedied, ADR-0040 stands at PASS WITH CONDITIONS.
  **ADR-0040 RATIFIED WITH CONDITIONS by Francesco, 2026-09-04
  (`PROMPT_1_Ratify_ADR0040.md`): C-R1 obligation 11 (the frozen R0375
  measurement, bare-metal, his execution), C-R2 step (0)
  publish-on-change (verified property by property in D3; comparison
  against the clock's own `lace`, no shadow); his §4 observations
  applied to the ADR (H-9 named in obligation 6, two sweep gaps, the
  NTSC per-field total, the status decision) and owed at Gate 5 (the
  clean text and `docs/adr_history.md`).**
- **Gate 3:** Opus, on a release branch, within ADR-0040 D6's bounds.
- **Gate 4:** independent re-run of full `verify`; report in
  `tests/host/validation_report.md`.
- **Gate 3 (2026-09-04, complete):** Opus on
  `release/r0431-interlace-timing`: specification, the 109-check suite
  (ten groups, one per obligation 1–10), the implementation within D6's
  bounds, the ADR annotations, the 1,039-hit sweep; deviations D-1
  (`mmu.h`), D-2 (five sweep-found sites), D-3 (state files to Gate 5);
  every listed mutation caught after two suite gaps were closed. Notes:
  `docs/gate3_implementation_notes.md`.
- **Gate 4 (2026-09-04, complete):** independent verify 28,205 / 0;
  obligations 1–10 mapped; bounds audited; obligation 11 handed off
  with the R0375 commands (host context: 0.884× Debug, 4.446× Release
  on the development host). Report: `tests/host/validation_report.md`.
- **Gate 5 (2026-09-04):** FROZEN. Merged to main (dd550d6). The clean
  ratified text of ADR-0040; `docs/adr_history.md`; state files: I-6
  closed, H-1 re-worded in both, the R0427 LOF row closed, C-IL1–C-IL5
  rowed, the POT consequence and the obligation-11 hand-off rowed, §3d
  row opened, ledger row, opener. The Custom Chipset milestone's chipset
  work is complete.
