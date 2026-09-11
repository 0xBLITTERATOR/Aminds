# R0451 — The autovectored interrupt acknowledge as an E-synchronized cycle (repays H-6)

**Status: SHIPPED 2026-09-11 (Gate 5).**
- ADR-0024 A1 was ratified the same day.
- Gate 4 (host): `verify` 171/171; ten code mutants killed; item 13 PASS;
  Kickstart 1.3 item 14 PASS (`docs/gate4_result.md`).
- The branch `release/r0451-iack-esync-gate3` was merged `--no-ff` into
  `main`.
- The amendment's Gate 2 history is in `docs/adr_history.md`.
- Register: H-6 and X-C7 DISCHARGED.

**Earlier current status (2026-09-11, R0455):**
- **ADR-0024 Amendment A1 was RATIFIED by Francesco on 2026-09-11**
  ("Ratifico P0 sì alle correzioni").
- Gate 3 is done on branch `release/r0451-iack-esync-gate3` (`44a03eff`).
- The Gate 4 evidence is collected (`docs/evidence/gate4/` on that
  branch): `verify` green; A1.5 item 14 PASS (the hand at frame 394 and the
  frame hashes equal to the base's).
- Next: `docs/gate3_notes.md`, `docs/gate4_result.md`, then Gate 5.

The status history below is kept as written.

**Status:** Gate 0 COMPLETE 2026-09-10 (`docs/research_gate0.md` F-IA1…F-IA9, `docs/blast_radius.md`: one frozen suite's 9 assertions move, no golden, Kickstart 1.3 pixel-identical). **Gate 1: ADR-0024 Amendment A1 PROPOSED** (the acknowledge as one CPU-space ESYNC word cycle through a new memory entry point; C-IA1 placement at the entry's start; HYP-VPA1 numbered; revision 1 kept X-C7 CONVENTION and named nine assertions — both superseded by revision 2, below). **Gate 2 attempt 1 (blind Opus, `docs/gate2_review_attempt1.md`): FAIL, bounded — mechanism, D5 correction, 40 + L, entry-point layering and no-new-ADR endorsed; B-1 (Manifest §11.2 cited for the frozen-artifact rule; it is §36.2 + §24.2) and C-1…C-8, M-1…M-7 and M-9 applied in Amendment A1 revision 2 (2026-09-11), M-8 (optional image crops) DECLINED: the casualty set is 14 assertions (13 in R0353's live suite, 1 in R0326's), X-C7 published EXACT and discharged, C-IA1 restated as H-2 applied to the entry, HYP-VPA1's impact phase-dependent, the bus-discipline guard extended, Amends list, Future implications, acceptance tests. **Gate 2 attempt 2 (`docs/gate2_review_attempt2.md`): FAIL, bounded, design endorsed — B-1…B-3 (citation repairs: two shifted self-citations, the Gate 0 disposition labels regenerated, F-IA3's Table 9-19 count), C-1…C-6 and M-1…M-13 ALL APPLIED in revision 3 (2026-09-11); Kickstart 1.3 re-measured on main 633cf84e (hand identical, P0 display frame 394 = base). Five decisions for Francesco (A1.6). **Gate 2 attempt 3 (`docs/gate2_review_attempt3.md`): FAIL, bounded, design endorsed — B-1/B-2 (a finding label, R0326's freeze commit), C-1…C-5, M-1…M-6 ALL APPLIED in revision 4 (2026-09-11). **Gate 2 attempt 4 (`docs/gate2_review_attempt4.md`): PASS WITH CONDITIONS, no blocker; C-1…C-3 and M-1…M-6 ALL APPLIED in revision 5 (2026-09-11), incl. the paired placement measurement committed (`docs/evidence/kickstart/ks_iack_pair.c`, `rev4_pair_main_9a9afc00.out`); the reviewer's verification (§11) added V-1 (the minimax rule named), applied in revision 6. **RATIFIED by Francesco 2026-09-11 ("Ratifico P0 sì alle correzioni") — all five A1.6 decisions. Gate 3 (Opus) next.** Model policy (Gate 0, rule 10): Gate 2 and Gate 3 on Opus. *Opened:* OPENED 2026-09-10 — Gate 0 IN PROGRESS. Opened late: its
recorded trigger ("opens after R0449's Gate 1") fired when R0449's Gate 1
closed, and Francesco's standing instruction is to open the next release
autonomously after a ratification; the session omitted it at the
2026-09-10 ratification and opened it when Francesco asked why. Runs in
parallel with R0450/R0449's Gate 3 (it touches the CPU's interrupt-entry
path only; they touch the blitter, the CIA sense lines and the HAL).
**Milestone:** Historical Boot. **Design owners:** ADR-0024 D5 (the
disclosed deviation and its named resolution: "a dedicated release makes
the entry's IACK cycle ESYNC, reusing this mechanism unchanged"),
ADR-0015 (X-C7 = MC68000 User's Manual Table 8-14's 44(5/3) — corrected from "PRM", Gate 0 F-IA4 —, X-P16 — no acknowledge
cycle modelled), ADR-0013. **Model policy:** decided at this Gate 0's
dependency analysis. **Ground truth:** MC68000 User's Manual Appendix B
(the autovectored IACK "completes a normal M6800 read cycle", F-ES6,
Figure B-6), the User's Manual's Table 8-14 (§8.12, p. 8-11 — corrected from "the PRM's", F-IA4).

## Objective

The model performs the autovectored interrupt acknowledge as an
E-synchronized (M6800-style, VPA-terminated) read cycle through ADR-0024's
existing ESYNC mechanism, instead of X-C7's printed constant, which
assumes a four-clock acknowledge — removing the one-sided 3..7.5 CCK
shortfall on every interrupt entry (H-6).

## What Gate 0 must establish

1. The sources, under the protocol: Appendix B's IACK cycle (Figure B-6,
   the VPA path, the E-phase dependence), Table 8-14's 44(5/3) and its
   four-clock-acknowledge footnote, ADR-0024's ESYNC anchor rule, and how
   the entry's remaining clocks (the stacking, the vector fetch) are
   composed around the acknowledge.
2. **The blast radius, measured, not argued:** a scratch implementation
   run against `verify` — which suites, goldens and frozen guests change
   (their CCK counts, interrupt latencies, any bit-exact golden that
   records an interrupt's timing), by how much, and whether each change is
   the expected sign and size (every entry longer by +6..+15 clocks on hardware, +3..+7 CCK of E wait in the model plus at most one slot-parity CCK — corrected from "6..19", F-IA3;
   depending on E phase). ADR-0024 D5 kept the constant precisely because
   every timing suite since R0353 rests on X-C7; this release overturns a
   ratified convention and must show what moves.
3. Whether any golden must be REGENERATED (a decision this project does
   not take lightly — it would need Francesco's explicit approval as part
   of the ADR), or whether the changes are confined to suites that assert
   ranges.
4. The dependency analysis: new architecture or a reuse of ADR-0024's
   mechanism (the ADR's own words say reuse); the model policy.

## Gate plan

- Gate 0: `docs/research_gate0.md` and `docs/blast_radius.md`.
- Gate 1: an amendment to ADR-0024 (D5 re-decided; X-C7 retired or
  re-based) or a new ADR, per Gate 0.
- Gate 2: blind Opus (a ratified convention is overturned).
- Gate 3–5 per the Gate Model Policy; host-only unless Gate 0 finds a
  target-visible effect.
