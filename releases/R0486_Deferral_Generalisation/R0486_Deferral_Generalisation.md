# R0486 — Research Release B: what ADR-0054 demonstrated, and what of it is Denise's

**OPENED 2026-09-22**, the second release of the Deterministic Temporal
Parallelism research track, on R0485's freeze. **Research only. No `src/`
change** (the one instrument built for §4 lives in this release's `tools/` as a
patch and a harness, applied to a scratch copy; the tree carries no counter).
Owner: the research track.

## Objective (one, bounded)

Reconstruct exactly what made ADR-0054's deferral possible and exact, and
separate — per the brief's §5 — what it demonstrated in general, what is
specific to Denise, what belongs to the implementation, and what may be
intrinsic to the Amiga temporal model; answer R0485's Q-B1 and Q-B2.

## Scope and exclusions

**In:** ADR-0054 D1–D6 and its Gate 0/4/5 records; R0439 (the falsified
per-clock cousin); R0485's inventory; one measurement of how often Denise's
frontier moves on real software. **Out:** any other participant's analysis
(C, D); the HAL (E); any classification (G); any performance projection.

## Research questions

- **RQ1** What, precisely, did D1 rely on to be exact, and D2 to be fast?
- **RQ2** Which of those properties name Denise, and which do not?
- **RQ3** How often does Denise's frontier actually move on real software?
- **RQ4** Q-B1: is the slack Denise's? Q-B2: who else has a one-door input?

## Evidence sources

`docs/adr/0054-denise-deferred-quiet-run.md` (D1, D2, D5, D6, Context);
`releases/R0446_Denise_Deferred_Quiet_Run/docs/research_gate0.md` (F-DD1…F-DD8),
`docs/gate4_result.md`, `docs/gate4_amendment_a1_result.md`,
`tests/host/amendment_a1_timing_raw.txt`, `docs/gate5_reading.md`;
`research/Denise_Cost/findings.md` at `65aea0a6`;
`releases/R0439_Denise_Out_Of_Window_Fast_Path/R0439_…md`; R0485's artifact;
this release's `tools/` measurement (host, MEASURED).

## Acceptance criteria

- **A1** Every item of the brief's §5 list has one answer with a source.
- **A2** Every property is placed in exactly one of the four classes, with
  the reason it belongs there.
- **A3** Q-B1 and Q-B2 are answered from the record, or handed on with the
  exact gap named.
- **A4** The frontier-rate measurement states its instrument, its workload
  and its class, and the instrument is preserved.
- **A5** A blind review finds no citation that fails to carry its claim
  (§6.4), after the session's own citation pass (DTP-3).

## Validation method

A1–A4 by reading; A5 by blind review (`docs/gate2_blind_review.md`), every
finding re-verified at the source before being applied.

## Result

`docs/adr0054_generalisation.md`. In one line each:

- **B1** [D; the host figures M, host; the cross-session step I; the board
  figure M, board] ADR-0054
  demonstrated five general properties (P1–P5); its host gain rests on one
  Denise-specific fact (S3), and **within one measured run three quarters of
  it is the run fill — an implementation form** (+1.05 % → +4.75 %); **the
  deferral alone was measured on the host at a same-core loss** (1.4 %
  busy_real, 2.3 % busy, the research session; the board's +5.19 % was never
  decomposed) — its product is a *history*,
  which is what a worker would consume, and on the same core only the quiet
  run earned its price back.
- **B2** Denise's deferrability rests on two facts of the Amiga's
  architecture — the pixel pipeline is register-fed (it reads no chip RAM)
  and has a single, rarely-read back-channel (CLXDAT; the chip's JOYxDAT is
  outside the pipeline; the POT registers are Paula's) — and no other
  participant shares both. **The slack's existence is historical; its
  line-sized unit is ADR-0037 D5's choice**, not the Amiga's.
- **B3** On the demo Denise's frontier moves once per line (~314 flushes per
  frame, mean run 224.6 of the 226 deferrable clocks; input writes reach the
  flush site 2.0 and 7.1 times per frame, every one finding a pending run);
  on the Kickstart screen 418 per frame (106 input-write flushes, mean run
  168.7). The history object is a line, or most of one. [M, host]
- **B4** The track's next questions are not "defer others through Denise's
  mechanism as written" but (i) is there a representation under which a
  memory-fed participant's inputs become events (for G to classify), and
  (ii) does a line-sized history — the size ADR-0037 D5 chose — published
  ~314 times a field pay for a core boundary on the A72 (G–H).

## Unresolved questions (handed on)

To D: S1–S3 and T3 tested per participant, with the frontier rate measured;
the 106 writes per frame on the Kickstart screen with the writer identified.
To C: the CPU's register file as a closed input set against memory as an
open one. To G/H: the rendezvous budget of a line-sized history.

## Architectural consequences

None yet. B1's finding — deferral alone loses on the same core — is the
datum every later "just defer it" proposal must be measured against.

## Status — FROZEN 2026-09-22

Citation pass by the session done before review (DTP-3). Gate 2 blind review:
attempt 1 FAIL (2 B / 9 C / 3 M — the 99.6 % figure misused for the run
length; F-DD1's pipeline scope dropped), attempt 2 FAIL (3 B / 9 C / 6 M —
the gain attributed "entirely" to the per-run predicate when A1's record puts
three quarters of it in the run FILL; POTx called Denise's; flush counts
called write counts), all verified and applied — revision 3 (`docs/
gate2_blind_review.md`), attempt 3 FAIL (1 B / 7 C / 4 M — the slack's
line-sized unit called historical when ADR-0037 D5 chose it; two timing
conventions mixed; §5 untagged), attempt 4 FAIL (3 B / 6 C / 5 M — V13 is
the amendment's own form; the predicate/fill split was a cross-session
subtraction tagged [M]; the AHRM corpus IS on this machine and node0060 is
now read directly), attempt 5 FAIL (1 B / 2 C / 2 M — R0418's record
cited for two rows it does not carry; the four-plane window mis-set by one
window, re-measured on 7000–9000; §7.16/§7.17 dispositioned) — revision 6.
Attempt 6 FAIL (1 B / 2 C / 4 M — the four-plane window's provenance
overstated: it is a session-chosen eight of twelve `$4000` windows) —
revision 7; **attempt 7 PASS WITH CONDITIONS (0 B / 2 C / 3 M)**, applied —
revision 8. **A1–A5 hold; the artifact is frozen.**

Twelve blocking findings across six attempts, none surviving: a figure
misused, a scope dropped, a gain misattributed to the wrong mechanism, a
register given to the wrong chip, counts of one kind called counts of
another, a convention unlabelled, the slack's size called historical, a
variant misnamed, a cross-session subtraction tagged measured, a false
statement about what was on this machine, a record cited for rows it does
not carry, a window's provenance overstated. Each was a claim written past
what its source says; the review found every one. The track keeps DTP-3 and
adds: **a figure is quoted with its convention and its run, or not at all.**
