# R0486 — Gate 2 blind review of the artifact

Independent reviewers (Opus, read-only, adversarial), a fresh one per
attempt, on successive revisions of `adr0054_generalisation.md`; every
finding re-verified by the session at the source before being applied.

## Attempt 1 — verdict FAIL (48 citations checked)

### Blocking, both confirmed and applied

| id | finding | verified against | repair |
|---|---|---|---|
| B-1 | T3 used §4's "99.6 % of clocks replayed" as the share of whole-line runs; that column is 226/227 on every workload (the `hpos == 0` clock is never deferred) | the artifact's own table | T3 restated on the run counts: 310 of 312 lines per frame are one run |
| B-2 | S2/S4 said Denise has ONE CPU-readable output; F-DD1 scopes that to the *pixel pipeline* and names JOY0DAT/JOY1DAT/POTx as Denise-column, CPU-readable registers outside it | `research_gate0.md` F-DD1; `am_chipset.h:505–520`; `am_chipset.c:1184–1196` | S2, S4 and Q-B1 rewritten with the pipeline scope; the exceptions named |

### Conditions and measurement notes, all confirmed and applied

M-1 "none did either way" was not observable: the per-site counter sat inside
the non-empty guard — a second counter outside it was added, the demo
re-measured: **0.0 CLXDAT-read flush calls per frame**. M-2 the 0.5–1.4 %
comparator bias is DERIVED from board figures, not measured — reclassed.
M-3 the deferral/quiet-run decomposition exists only on the host; the board's
+5.19 % is undecomposed — B1 and §2 say so, with classes. C-1 §3.3's [C] tag
had no lines — I3/I4's lines cited, the class corrected. C-2 Q-B2's
enumeration completed (interrupts, beam counters — both fail S2). C-3 B4's
flat "no" narrowed to Denise's mechanism as written, T1 left open. C-4 P5's
real-guest half attributed to R0481/R0484. C-5 the three workload labels
sourced; the Kickstart-screen label marked [I]. C-6 "D6 forbids" replaced by
this release's own no-`src/` rule. C-7 "of 227" → "of the 226 deferrable".
C-8 E2 has two couplings. C-9 the DTP-3 sentence scoped to repository
citations; node0060 declared second-hand.

### Verified clean by attempt 1

The five flush-site identities against the code's own "FLUSH SITE n OF 5"
labels; the harness arithmetic to the digit; S1 (no storage access in the
`den_*` range); every figure (+7.0/+8.1/+43, +4.63, 28,141.0/29,681.5,
94.81 %, 119→125, 194.0→218.2, −1.4/−2.3, 37–42 %, 49, 64, 12 bytes, 10+38,
check 17); the brief's §5 list complete.

## Attempt 2 — verdict FAIL (on revision 2; a fresh reviewer; 61 citations checked)

### Blocking, all confirmed and applied

| id | finding | verified against | repair |
|---|---|---|---|
| B-1 | §2 said the gain came "entirely" from the per-run predicate. The record: the D3 form (per-run predicate, per-period emit) measured **+1.05 %**; the run FILL (`den_emit_run`, D3 Amendment A1) took it to **+4.77 / +4.63 %** — "essentially the whole gap" | ADR-0054 A1 "Why" (`0054:315–320`), `gate4_result.md:11,115`, `gate4_amendment_a1_result.md:24–25,128` | §1's collapse row, §2, B1 restated with both steps; **I6, the run fill**, added to §3.3 as the largest measured lever |
| B-2 | POTx called Denise-column registers; the cited header labels POT0DAT/POT1DAT/POTGOR/POTGO **Paula** | `am_chipset.h:516–519` | S2/S4 corrected to JOYxDAT/JOYTEST only; F-DD1's loose phrase noted |
| B-3 | the per-site counts were flushes of non-empty runs, reported as "writes"; the call counter existed and was quoted for CLXDAT alone | `tools/flush_counters.patch:46–47`, `run_flush.c` | the table carries both (calls in brackets); the Kickstart window re-measured with the call counter (106.0 calls = 106.0 flushes); T3 and the 106 sentence restated |

### Conditions and minors, all applied

C-1/C-2 "one-clock deadline for every output" corrected: each other
participant has *at least one* such output, while the E cycle (5), the sample
(64) and DSKSYN (112) are coarser. C-3 §7.14's observer is the CPU at its
boundary. C-4 Q-B2's bold answer narrowed to the DMA engines. C-5 T3's
premise/conclusion aligned (2.0 → 310 lines; 6.9 → 305). C-6 P1 restated as
flush-**or-log**-on-input. C-7 the four-plane range's source stated honestly
(the session's output, not R0484's record). C-8 the quiet-share cause
withdrawn. C-9 "Class D" removed — classification is G's. M-1 the unused [C]
class dropped. M-2 0.0 stated as a bound (< 0.05/frame). M-3 314, not 312.
M-4 the brief's §15 wording not misquoted. M-5 the patch pinned to its base
commit in `tools/README`. M-6 the three ADRs in the produced-row distributed.

## Attempt 3 — verdict FAIL (on revision 3; a fresh reviewer; 84 citations checked)

### Blocking, confirmed and applied

| id | finding | verified against | repair |
|---|---|---|---|
| B-1 | §5 called the slack "historical, not an Aminds choice" while defining it with "an exit that leaves the machine per line" — the per-line publication is **ADR-0037 D5 option (b), decided at Gate 2** ("why a line and not a frame"); the real Denise's video exit is continuous; §3.3 I1 already listed the line bound as implementation | `0037:467, 500–508` | Q-B1 split: the slack's EXISTENCE is historical (S2/S4), its SIZE is D5's; B2, B4 and the rendezvous sentence carry the split |

### Conditions and minors, all applied

C-1 the "three times / three quarters" ratios mixed baselines — restated in
one convention (≈ 2.5 points predicate net of the deferral's cost, 3.4 the
fill, of 4.4). C-2 +4.77 and +4.63 / 4.43 and +1.05 labelled by convention wherever quoted,
per `gate4_amendment_a1_result.md:125–138` *(attempt 4 corrected this note:
V13 is the amendment's own form, not a prototype variant)*.
C-3 §5 tagged throughout. C-4 the worker sentences tagged [H]. C-5 the POTx
chip-column claim cited to R0418's ground-truth record (node003A P(E),
node0060's column letters), F-DD1's loose phrase no longer the route.
C-6 "hard to bound" attached to the bias, not the budget. C-7 P3's A72
sentence reclassed [I]. M-1 the window figure cited for the two-plane phase.
M-2 −1.4/−2.3 named per guest. M-3 §17, not §15, assigns G. M-4 row 4's label
made evidential ([I], identical figures).

## Attempt 4 — verdict FAIL (on revision 4; a fresh reviewer; 92 citations checked; §4 independently RE-MEASURED and reproduced to the digit)

### Blocking, all confirmed and applied

| id | finding | verified against | repair |
|---|---|---|---|
| B-1 | "+4.77 % is the prototype variant V13" — V13 IS the amendment's form (`den_emit_run`, indexed stores, `den_flush` 1,688 B); the prototype read +4.49 % in the same job | `amendment_a1_timing_raw.txt:40–43`, `gate4_amendment_a1_result.md:113–116`, `0054:334–339` | corrected in §1 and in attempt 3's note |
| B-2 | the "two measured steps" (−1.4 → +1.05 → +4.77) subtracted across two sessions and two trees; no run measures a per-run predicate without the fill against a deferral-alone arm; the research branch's §10 form was predicate AND fill (+7.0 %) | `git show 65aea0a6:research/Denise_Cost/findings.md` §9–§10, `gate4_result.md:115,117` | §2 rebuilt on the one within-run decomposition (D3 form +1.05 vs fill arm +4.75: the fill 3.70 of 4.75); the cross-session step tagged [I]; I6 and B1 restated |
| B-3 | "the corpus not being on this machine" — the ADCD 2.1 rendering is in the session's scratch directory | `ahrm_full/node0060.html` | node0060's rows read directly and quoted; the false premise withdrawn |

### Conditions and minors, all applied

C-1 the 3.4 + 2.5 ≠ 4.4 sentence removed with the cross-session split.
C-2 I6 cites the same-run 3.70 points and the A1 record's "four points
below". C-3 +7.0 % labelled wall-time (+7.55 % speed). C-4 the "one-clock
deadline" universal scoped to chip participants; the IPL and input named.
C-5 Q-B2's enumeration completed with the slot grid (§7.4) and input (§7.15).
C-6 the comparator bias reclassed [E]. M-1 the "any participant" sentence
re-attached to the existence half. M-2 the review header generalised.
M-3 row 4's calls stated (106.0). M-4 B2 restored to "reads no chip RAM" with
the landing. M-5 D1's couplings (a) and (b) distinguished.

## Attempt 5 — verdict FAIL (on revision 5; a fresh reviewer; ≈105 citations checked; §4 re-measured independently again, all rows reproduced)

### Blocking, confirmed and applied

| id | finding | verified against | repair |
|---|---|---|---|
| B-1 | the nine node0060 rows were said to be "also what R0418's record records"; that record carries the seven controller-port selects and neither CLXDAT nor DENISEID | `research_ports_ground_truth.md` (whole file) | the clause scoped to the seven port rows |

### Conditions and minors, all applied

C-1 the four-plane window was 7250–9250, which blends one two-plane window
(`run_guest_perf` prints `$4000` for 6000–9000): re-measured by the session
on **7000–9000** — 319.0 runs/frame, input write 7.1 [7.1], quiet **79.1 %**,
mean run 221.1; the earlier figures kept in the row as the superseded
reading. C-2 R0485 §7.16 and §7.17 dispositioned in §5 (the coupling itself;
the machine's exits, not a computing participant). M-1 the README names the
nine sources and the two exclusions. M-2 "earlier job" corrected: the last
job of `amendment_a1_timing_raw.txt`; the 9-round samples are in
`gate4_amendment_a1_timing_raw.txt`.

## Attempt 6 — verdict FAIL (on revision 6; a fresh reviewer; 118 citations checked; §4 rebuilt and re-measured a third time, all rows exact)

### Blocking, confirmed and applied

| id | finding | verified against | repair |
|---|---|---|---|
| B-1 | the four-plane row claimed 7000–9000 to be "the eight windows that print `$4000`"; the tool prints `$4000` for twelve consecutive windows (6000–9000) plus two early ones, and R0484 records no range | `run_guest_perf` output at HEAD | the label states what it is: a session-chosen eight of the twelve, sized to R0484's "8 windows" |

### Conditions and minors, all applied

C-1 R0418's line range corrected to `:110–113,175–177` (POTGO at 113/177).
C-2 S2's Q-B1 parenthesis given the existence/size split. M-1 B1's tag
carries the board figure's class. M-2 "310 and 305 of 312" stated as a
lower bound. M-3 `gate4_result.md`, the raw timing file and the research
branch's `findings.md` added to both source lists. M-4 Q-B2's predicate is
"reads no chip RAM", not "registers only".

## Attempt 7 — verdict PASS WITH CONDITIONS (on revision 7; a fresh reviewer; ≈135 citations checked; every §4 row re-measured a fourth time and the `bplcon0` window census repeated at HEAD)

No blocking finding. C-1 §7.2 was the one R0485 entry §5 never named —
dispositioned (the chip-RAM path itself). C-2 T3 over-read §4: the line
bound is by construction (I1), so §4 measures fragmentation within a line,
not the unit — restated, with the Kickstart counter-shape named. M-1 DSKSYN's
112 CCK is an input cadence, its deadline one clock — corrected. M-2 R0418's
`:114` added for the `*` column. M-3 §2's lead tag carries [M, host] for the
figures.

**Revision 8 is frozen.**
