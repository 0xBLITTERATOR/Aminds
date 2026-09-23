# R0493 — Gate 2 blind review of the parallelism candidates

Independent reviewers (Opus, read-only, adversarial), one fresh reviewer
per attempt, revision N at attempt N; every finding re-verified by the
session at the source before being applied; every repair grepped for in
the analysis, the release document and the state file before the next
attempt (DTP-9). The brief tells the reviewer R0454 is FROZEN and MERGED.

## Attempt 1 — verdict FAIL (on revision 1; 6 blocking, 9 conditions, 7 minor)

### Blocking, all confirmed and applied in revision 2

| id | finding | verified against | repair |
|---|---|---|---|
| B-1 | "823 ms per 1,000 frames" — the host window is 250 frames; the per-blit figure was 4× too small (0.96 → 3.9 µs host, 5 → 20 µs board) | R0485 `:302`; R0484 `:38`; the evaluation `:12–13` | recomputed throughout; the margin argument rebuilt |
| B-2 | "A/B/C/D slots" and a 100–250 µs blit — the heavy blits write A and D only (`:319`); 28.7 steps × 13.32 CCK = 382 clocks ≈ 108 µs; the first read ≈ 11 µs in | R0490 `:319`, `:610`; R0487 `:242` | corrected; the surviving argument is partial materialisation (the first read needs BZERO only) |
| B-3 | the item-2 counterexample assumed 3,255 re-hand-offs a frame; the measured minimum distance 2,897 > a 382-clock blit puts every such write before the run is armed; the rate INTO a pending range is unrecorded | R0490 `:504`, `:1013–1015` | restated as an unmade measurement for H |
| B-4 | the presentation worker classed C on "would read them where they are" — ADR-0037 C3 borrows the Representation for one line (64 µs) and names the queue/copy discipline a Platform Output ADR's; that is §15's D; F had it as conditional | `0037:491–498`; `am_chipset.h:2853–2859`; R0492 §2.4 | reclassed D; the slack corrected to 64 µs for the draw; the queue in the cost model |
| B-5 | R0490 `:1006–1007` cited for the fill's inlining — it is `:1009–1011` | R0490 | corrected in the analysis and the release document |
| B-6 | audio's 1.3 points tagged [M] — R0490 says "I for the split" | R0490 `:756`, `:790–791` | [I], an upper bound |

### Conditions, all applied

C-1 the D-word landing stays on Core 0 — subtracted from the useful work
[E for the split]. C-2 ADR-0048's R0440 regression (+fb 115 vs 117/118)
cited as the presentation candidate's strongest counterexample and its
cache/memory term. C-3 "six and four orders of magnitude" struck. C-4 the
per-sample figure recomputed (≤ 0.039 µs host); the E verdict rests on the
total mass. C-5 the L1 residency's transfer tagged [I]. C-6 the
Representation's size (`units` × 4 bytes ≈ 3.6 KB), not the framebuffer
row. C-7 the worst case stated beside the expected case. C-8 Sec. 10
dispositioned (satisfied in kind; the grain the ADR's to confirm). C-9 the
governor's deadline stays on Core 0; the movable part of the 12 stated as
less than 12.

### Minor, all applied

M-1 26.8 % is the stolen-slot bound; the grant cadence one per 6.11. M-2
E5 is R0485's. M-3 "one Class D" → two (Denise beyond the line the third,
not recommended). M-4 T3's 310 / 305 by phase. M-5 the 106 named. M-6
R0490 does not establish exactness under every blit shape. M-7 E4's kinds.

Revision 2 committed for attempt 2.

## Attempt 2 — verdict FAIL (on revision 2; 3 blocking, 6 conditions, 9 minor; attempt-1 repairs confirmed, arithmetic reproduced)

### Blocking, all confirmed and applied in revision 3

| id | finding | verified against | repair |
|---|---|---|---|
| B-1 | audio's "≤ 1.3 points deferrable" is the `aud_*` mass outside `aud_tick`; the fetch runs inside `aud_tick` (`aud_service`, `am_chipset.c:5748`) and R0490 bounds the split only as "the larger part" stays — deferrable < 4.7 [I]; the E verdict rested on it | R0490 `:755–757`, `:790–792`; `host_profile_after_r0484.md:21`, `:37` | bound restated; cross-core reclassed D, ranked last, conditional on a host split |
| B-2 | the item-2 argument set 4-plane's 2,897-clock minimum against HEAVY's 382-clock blit; 4-plane's blit extent is not in the record; heavy has no cpu → blt row at all | R0490 `:237–252`, `:504`, `:610`, `:929` | restated: unmeasured on heavy (below threshold), unbounded on 4-plane |
| B-3 | "0.87× at R-PERF1's sitting" — R-PERF1 is the Workbench 1.15–1.26×; the demo's 0.87 → 0.95 is the R0481 sitting | state file `:205–206`; R0485 `:299–300` | corrected |

### Conditions, all applied

C-1 the 8–10 points stated as the bound BEFORE the landing. C-2 the
earliest observer worst case: one poll interval ≈ 1.7 µs after BLTSIZE
(R-PERF3's loop; R0487 `:242`), 11 µs the average; prefix-wise
compute-or-adopt stated. C-3 "≈ 50×" replaced by the derivation. C-4 three
Class D classifications, two worker candidates. C-5 §0 carries the worst
case. C-6 the R0492 state row's "one Class C" qualified per F's own §2.3.

### Minor, all applied

M-1 R0487 §5.2 `:236–242`. M-2 `:790–792`. M-3 ADR-0037 D5 paraphrased,
not quoted. M-4 §0's figures tagged [I]; F-D3 cited for "ten a blit"
only. M-5 the L2/DRAM sharing restated per R0491. M-6 the 1.4 % is
bookkeeping plus replay. M-7 "the A words", item 7 added. M-8 the Reads
list gained ADR-0054 D1 and ADR-0056 C-AD1. M-9 the 256 window lines; the
hand-off band 8–40 µs.

Revision 3 committed for attempt 3.

## Attempt 3 — verdict FAIL (on revision 3; 2 blocking, 5 conditions, 7 minor; attempt-2 repairs confirmed, arithmetic reproduced)

### Blocking, both confirmed and applied in revision 4

| id | finding | verified against | repair |
|---|---|---|---|
| B-1 | "three Class D classifications" — the document makes four (audio's cross-core form was reclassed to D at attempt 2 and not counted) | the document's own §2.1–2.4, §4 | four: three worker candidates, one representation question; mirrored in §0's count and §4 — NOT in §0's "both D candidates" nor the §16 table (attempt 4 B-3) |
| B-2 | the worst case "≈ 0.2 %" was baselined on the B form while the expected case was baselined on today's Core 0; the flush set's tests (≈ 1–2 points [E]) are paid whether or not the worker delivers | the document's own cost model; brief `:509` | both cases named against the same baseline: a loss of ≈ 1–2 points plus the hand-offs |

### Conditions, all applied

C-1 audio's per-sample figure given as an upper bound only (no lower
bound exists). C-2 "one poll interval" → one granted CPU bus cycle
(≈ 6 clocks); the measured poll interval ≈ 69 clocks. C-3 8.8–9.8 → "≈ 9–10".
C-4 the flush-item counts per item (R0490 `:768–777`). C-5 the source
half of item 2 is not separable from the RAW rows.

### Minor, all applied

M-1 state file `:208` in the Reads. M-2 the release document's `:790–791`
→ `:790–792`, `:756` dropped. M-3 the lower bound attaches to the HAL's
total share. M-4 the 106 attribution tagged [I]; 0.98–1.01×. M-5 §0's
blit figures tagged. M-6 1,106.6 derived. M-7 the hand-off band's floor
0.04.

Revision 4 committed for attempt 4.

## Attempt 4 — verdict FAIL (on revision 4; 3 blocking, 5 conditions, 5 minor; arithmetic reproduced)

### Blocking, all confirmed and applied in revision 5

| id | finding | verified against | repair |
|---|---|---|---|
| B-1 | "the soonest a read can be granted" — 6.11 clocks is the phase's MEAN grant cadence; no minimum inter-grant distance exists in the record, and the 68000's bus cycle is 2 CCK | R0487 `:242`, `:248` | restated as a mean-derived bound [D]; the true worst case shorter and unrecorded |
| B-2 | "< 4.7" bounds fetch and volume only: the mix (`am_chipset_audio_output`) is outside `aud_*` and never ran in the profile — `run_guest_perf.c` attaches no audio sink, `am_bus.c:220–221` gates the tap | R0490 `:757–758`; `am_bus.c:220–221`; `run_guest_perf.c` | the bound scoped in §1 and §2.2; the mix stated unmeasured — §0 and §4 were missed (attempt 5 B-2) |
| B-3 | §0's "both D candidates", the §16 table's form 2/3 rows and §4's "twice … no for everything else" had not followed audio's reclass to D | the document | all three worker candidates named; audio's pipeline form stated |

### Conditions, all applied

C-1 the 69-clock spacing is the frame average [D]; inside a busy blit
≈ 41 clocks a poll [D]. C-2 the per-sample comparison made on the board
side (3.5–17× the round trip; an upper bound only). C-3 board projections
tagged [E]. C-4 99 round trips ≈ 0.02–0.1 %; the ≈ 0.04–0.2 % carried as
each transfer priced as a round trip. C-5 `aud_service`'s inlining stated
as [I] (one static call site, no profile row).

### Minor, all applied

M-1 §0 accounts for all seven forms. M-2 "D5's own rationale". M-3 R0487
`:428–480`. M-4 R0491 §3.2, `am_chipset.h`, ADR-0041, ADR-0054 D1 in both
lists. M-5 0.14–0.3 µs.

Revision 5 committed for attempt 5.

## Attempt 5 — verdict FAIL (on revision 5; 2 blocking, 4 conditions, 6 minor; arithmetic reproduced)

### Blocking, both confirmed and applied in revision 6

| id | finding | verified against | repair |
|---|---|---|---|
| B-1 | form 7's "none inside" — the document prices machine-side independent work (the blitter's ≈ 10 % of a core, audio's share) | the document | the reason restated: no more than one worker's worth in total |
| B-2 | audio's < 4.7 unscoped in §0 and §4 (scoped in §1/§2.2 — the attempt-4 repair reached two of four mirrors) | R0490 `:757–758` | scoped everywhere |

### Conditions, all applied

C-1 ADR-0048's DRAM traffic "rises rather than falls", not "doubled".
C-2 form 1's "too small" → bounded only above, part unmeasured. C-3 [E,
through the proxy] on every board projection. C-4 "not shown to pay".

### Minor, all applied

M-1 896–939. M-2 audio's pipeline in form 2's cell. M-3 §0's headline
splits the presentation work from the Amiga temporal model. M-4 the
first NON-ZERO word's timing stated against F-D3 and `:510–513`. M-5 the
state row's per-blit divisor names the 250 frames. M-6 R0491 §3.2/B1/B2
in the release document's Gate 0 list.

Revision 6 committed for attempt 6.

## Attempt 6 — verdict FAIL (on revision 6; 2 blocking, 2 conditions, 5 minor; arithmetic reproduced)

### Blocking, both confirmed and applied in revision 7

| id | finding | verified against | repair |
|---|---|---|---|
| B-1 | "doubled DRAM traffic" survived in §1's cache/memory cell, tagged [M, board] — ADR-0048 says "rises rather than falls", "analysis, not measured" | `0048:26–30` | quoted; the tag split (numbers [M], cause [E]) |
| B-2 | the hand-off's "the two D candidates" — the third recurrence of the uncounted reclass; audio's candidate had no §12 obligation handed to H | the document | restated; audio's pipeline handed to H behind its measurement |

### Conditions, both applied

C-1 form 7's "not enough to occupy a second and a third core"
contradicted §0's two workers — restated as volume, not occupancy. C-2
audio's precondition is a host split AND a profiled run with a sink
attached (a `tools/research/` change) — in all four mirrors.

### Minor, all applied

M-1 the 382-clock product tagged [D]. M-2 "A and D only" tagged [I]. M-3
F-D7 runs to `:985`. M-4 the 4-plane window cited (`:196`). M-5 the
blitter's FILL-mode remark separated from R0486's fill argument.

Revision 7 committed for attempt 7.

## Attempt 7 — verdict FAIL (on revision 7; 1 blocking, 3 conditions, 6 minor; attempt-6 repairs confirmed in every mirror; arithmetic reproduced)

### Blocking, confirmed and applied in revision 8

| id | finding | verified against | repair |
|---|---|---|---|
| B-1 | §0 stated ADR-0048's cause ("on a synchronous per-line cache drain … and DRAM traffic that rose") as fact; the ADR marks it "analysis, not measured" — §1 and §2.4 already hedged it | `0048:26–30` | §0 hedged and tagged [E] |

### Conditions, all applied

C-1 `den_flush` IS isolated (0.19 s / 1.3 %, `host_profile_after_r0484.md:55`);
what is unseparated is its per-invocation share — §2.3 and §4 restated.
C-2 "two slots a word" derived from `:610` with R0487 `:242`, not carried
by `:610`. C-3 the RAW table `:241–252` and the WAR table `:258–270` both
cited.

### Minor, all applied

M-1 F-D7 runs to `:989`. M-2 the re-hand-off priced as one round trip,
0.04–0.2 µs. M-3 3.5–18×. M-4 each candidate's further conditions named
in §0. M-5 §0's per-blit and per-word figures tagged. M-6 R0492's
hand-off phrase "the one Class C candidate" (`:387`) disposed of as F's
loose prose, corrected by F's §2.3.

Revision 8 committed for attempt 8.

## Attempt 8 — verdict PASS WITH CONDITIONS (on revision 8; nothing blocking; 2 conditions, 5 minor; all attempt-7 repairs confirmed in every mirror; arithmetic reproduced)

| id | finding | verified against | repair (revision 9) |
|---|---|---|---|
| C-1 | the ≈ 5.2 host→board proxy is the pre-R0481 evaluation's; the post-R0484 pair (823 ms host per 250 frames vs ≈ 5,050 ms board at ratio ≈ 0.99) gives ≈ 6.1 — the board figures understated ≈ 18 % | `2026-09-21_performance_evaluation.md:20–27`; `capture3_demo.txt:3`; state file `:212` | the proxy carried as 5.2–6.1; per blit 20–24 µs, ≈ 10–12 % of a core, audio 0.7–0.85 µs, 3.5–21× |
| C-2 | the WAR direction that bears on an already-fetched source range is blt → X (R0490's own "source half"), none on heavy — the sentence looked for cpu → blt in the WAR table | R0490 `:503–508`, `:585` | the three halves stated: D-range unrecorded; not-yet-fetched inseparable from RAW; already-fetched none on heavy |
| M-1 | "third Class D" vs "second worker candidate" | §0 | ordinal clarified |
| M-2 | the obtained-slot SEQUENCE is not knowable at BLTSIZE — the COUNT per word is (`:556–557`) | R0490 | corrected; F-D4's independence stated |
| M-3 | the hand-offs' 0.2 subtracted as host points without its unit; the Denise analogue's 2.3 % `busy` omitted | R0486 `:54–55` | both stated |
| M-4 | the 3.9 µs host figure tagged [I] in the analysis, [E] in the mirrors — it is [D]; the board conversion [E] | brief §19 | [D] host / [E] board in all three |
| M-5 | `am_chipset.h:2852` opens the borrowed-pointer sentence | the header | `:2852–2859` |

Revision 9 is the frozen text. Eight attempts; seven FAIL; the eighth
PASS WITH CONDITIONS, applied.
