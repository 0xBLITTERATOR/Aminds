# R0488 — Gate 2 blind review of ADR-0058 Amendment A2

Independent reviewers (Opus, read-only, adversarial), one fresh reviewer per
attempt, on successive revisions of the amendment — revision 1 at attempt 1,
revision N at attempt N; every finding re-verified by the session at the
source before being applied. *(This preamble said "on revision 1" until
2026-09-23; attempt 18's B-2 read it as a stale record. Attempt 17's C-1
concerned `amends_sweep.md`'s preamble, which was updated then.)*

## Attempt 1 — verdict FAIL (26 citations checked; the host measurement independently rebuilt and reproduced)

### Blocking, both confirmed and applied

| id | finding | verified against | repair |
|---|---|---|---|
| B-1 | A2.D3 ("write to both buffers") makes every laced field write the half on screen — **ADR-0052 A1.1 (RATIFIED): "during a paced run NOTHING WRITES THE HALF ON SCREEN"**; the rejection of alternative (i) for tearing was self-contradictory; the flip becomes ceremonial; a zero-copy alternative that keeps A1.1 — flip once per field pair — was absent | `0052` A1.1; `main.c:1026–1033`; `am_fb_rpi4.c:729–751` | A2.D3 rewritten as **two options, both exact, Francesco's choice**, (b) recommended; the Amends list names A1.1 under (a) only |
| B-2 | node0045 cited as "(BPLCON0)" and quoted without "in BPLCON0" — it is the VPOSR/VPOSW summary; LOF is VPOSR's bit, the auto-toggle control is BPLCON0's LACE | `ahrm_full/node0045.html` | corrected; node0022 named as BPLCON0's row |

### Conditions, all applied

C-1 node02CD is hires, `BPL1MOD = 80`; $50 is one hires line — corrected.
C-2 no Gate 0 record and an incomplete sweep — `gate0_research.md` written
with every hit dispositioned; node005C, node0069, node015F, node004D added.
C-3 F-IP1 decomposed: leg 1 SOURCED (node0074/005C/0069), leg 2 INFERRED
from node02CD with its premise stated (the VPOSR read names the field about
to be drawn); **the reviewer's host discriminator reproduced by the session**
— the first run inverted it by latching `lof` at `on_frame` (after the wrap
toggles the flop), the corrected instrument reads 76,608 vs 116,790, ratio
1.52, F-IP1's weave the smoother. C-4 A2.D2's guarantee restated (the
44-line margin, the flop read after the wrap) and ADR-0044 D1's named
`on_frame` extension declined explicitly. C-5 the Amends list built from a
sweep (D3, D5, D6.3; ADR-0044 D1/D5; ADR-0052 D6 C4; A1.1 under (a); the two
in-place comments). C-6 D6.3 and D6 C4 close at the freeze, not now.
C-7 C-IP1 and F-IP1 given owners; R-VID1 updated. C-8 the capture committed
(`host_capture_frames_2236_2247.txt`).

### Minors, all applied

M-1 the dumper's "two back" line printed 0 before it had two frames — now
says so. M-2 the LACE 0→1 transition stated per half. M-3 D6.3's wording
("takes one field") recorded as corrected, not as standing. M-4 the state
file's D6.3 quote trimmed to the ADR's words. M-5 the short-grant guard
specified (`top + parity < height` under LACE).

## Attempt 2 — verdict FAIL (on revision 2; 48 citations checked; the measurement rebuilt and reproduced byte-for-byte)

### Blocking, all confirmed and applied

| id | finding | verified against | repair |
|---|---|---|---|
| B-1 | option (b) was not exact at its call site: "after the short field" is not derivable from the boundary's NEW-field `lof` without inversion; `gov_present_and_track` also carries the once-per-field elastic audio sample; (b) had no cost line | `main.c:1026–1033`, A2.D2 | (b) stated in full: flip when `lace` and the new field's `lof == 1`, no toggle otherwise; the audio controller ungated; both options costed |
| B-2 | "square pixels" asserted under LACE where a lores pixel becomes two columns by one row; D2 not amended | this ADR's D2, D3 | D2 amended by A2.D1 and listed |
| B-3 | the Gate 0 record claimed every hit dispositioned and carried 15 of 50 | `GATE0_RESEARCH_PROTOCOL.md` A-ii; the corpus re-swept | all 50 listed with a disposition; node018A's "frame under display" sentence and node0083 taken up |

### Conditions and minors, all applied

C-1 the Amends list completed from a sweep: `am_fb_rpi4.h:45–47`,
`am_fb_rpi4.c:580–582/:639`, the R-PO sinks `main.c:355/:437` (stated to
keep the progressive mapping, LACE clear), ADR-0044 `:300`, ADR-0049 `:63`.
C-2 D4 named as amended, both options' store counts given. C-3 the
acceptance carries the weave-energy criterion (a parity inversion combs, it
does not swap halves). C-4/C-5 the state file and release document say
"committed" and 2236–2247. C-6 node018A's adjacent sentence dispositioned
(it supplies leg 2's premise) and "what the corpus does not state" narrowed
to node0069's "which field is offset". M-1 node0074's title. M-2 746 nodes.
M-3 line anchors corrected. M-4 (a) loses A1.1's invariant and tearing
freedom, not R0456's guarantee. M-5 the (a) transition stated per half.
M-6 C-IP2 declared for the boundary `lace` read. M-7 ADR-0052 D6 C4's
"odd rows" reconciled in place (1-based lines vs 0-based rows). M-8 the
capture now prints BPLCON0 at the latch.

## Attempt 3 — verdict FAIL (on revision 3; 63 citations checked; the capture rebuilt and reproduced byte-for-byte; the Gate 0 sweep matched exactly)

### Blocking, all confirmed and applied

| id | finding | verified against | repair |
|---|---|---|---|
| B-1 | "the longest step measured on the demo is 243 CCK" — a figure no artefact carries (it was a reviewer's private probe, copied) | the repository | replaced by the board's recorded `max_step_cck` (143–268 on the demo, 392 across a commit; state file `:215`) |
| B-2 | option (b)'s second clause was not `lace`-qualified: read literally, a progressive guest would never flip (C-IL3 forces `lof` to 0 at every wrap) | `am_timing.c:195` | the rule restated in three `lace`-qualified cases |
| B-3 | "this ADR's D5" cited for a "progressive" sentence D5 (scanline treatment) does not carry; the sentence is D6.3's and ADR-0044 D5's | ADR-0058 D5/D6.3; ADR-0044 D5 | corrected in the Amends list and A2.D1 |

### Conditions and minors, all applied

C-1 the acceptance energy is computed on the MAPPED buffer, in 12-bit units
(raw ×17), so an inverted parity fails it. C-2 LACE 1→0 under (b): one field
of comb, stated. C-3 option (a)'s downside names the cached mapping and
G4T-F1's stale/streak class. C-4 `main.c:2156–2163` added to the in-place
list, its premise re-derived. C-5 the recommendation weighs rank 1 first.
M-1 node02CD quoted contiguously. M-2 `am_display_sink.h:62–66`. M-3 the
LACE 0→1 boundary's flip stated. M-4 the single-buffer fallback under (b).

## Attempt 4 — verdict FAIL (on revision 4; 65 citations checked; the capture rebuilt and reproduced)

### Blocking, both confirmed and applied

| id | finding | verified against | repair |
|---|---|---|---|
| B-1 | the step bound cited the state file's row `:215`, which carries no `max_step_cck`; 143 and 392 appeared nowhere committed — the figures came from captures pasted in chat, not in the repository | a repository sweep | the status lines the session cites transcribed verbatim into `releases/R0484_Denise_Serializer_Step/docs/board_sitting_2026-09-22/` (excerpts, labelled as such; the full captures are Francesco's) and cited from there; the G3-F1 300-line step named and given residual R-IP1 |
| B-2 | the acceptance's number (76,608) was the changed-region figure while the criterion said "over the window's rows" (76,644 / 116,952) | the instrument re-run | the instrument prints both; the criterion states both with the region each belongs to |

### Conditions and minors, all applied

C-1 the host "corroboration" is a model↔demo self-consistency check: the
capture now counts the demo's VPOSR reads — exactly one per field — and
the text says what the figure can and cannot show. C-2 the wide-step case
registered as R-IP1 with owner and trigger. C-3 "presentation counters" →
the `flip_resp` / `flip_yoff` read-backs. C-4 the single-buffer fallback
under (b) shows eviction-order rows during the gated field — stated.
M-1 the release document's stale sentence. M-2 the undefined [C] marker
removed. M-3 "byte-identical" qualified to steady state. M-4 node018A's
sentence attributed as the amendment's reading. M-5 `am_fb_rpi4.h:45–49`.

## Attempt 5 — verdict FAIL (on revision 5; 67 citations checked; the capture rebuilt and reproduced byte-for-byte)

### Blocking, both confirmed and applied

| id | finding | verified against | repair |
|---|---|---|---|
| B-1 | the board acceptance named `flip_resp`/`flip_yoff` "printed at the end of the run" — printed only by the R-PO stage, compiled out of the Kickstart image (the R0454 run-sheet lesson: written against the code) | `main.c:3032–3062, 3341–3344`; the three captures | the board clause restated: the eye, the demo, the existing status fields; no read-backs |
| B-2 | F-IP1's trigger was the energy criterion, which A2.2's own recast says cannot fire for it (the demo's half-picture follows the model's LOF) | A2.2; the capture | the criterion validates `fb_on_line`'s wiring only; F-IP1's trigger is a hardware capture or a VPOSR-blind program |

### Conditions and minors, all applied

C-1 the acceptance rows stated as the pairs (0,1)…(509,510), as the
instrument computes them. C-2 C-IP2's exposure is one step, up to R-IP1's
class. C-3 D7 and the Future-implications line added to the Amends. C-4
R0461's frozen host test (`test_display_window.c:100–111`) named as an
older release's assertion amended in place. C-5 R-IP1's trigger carried
into the live register. M-1 covered by C-3. M-2 the trigger constant
derived (44 × 227). M-3 the 496,002 start-up count explained.

## Attempt 6 — verdict FAIL (on revision 6; 60 citations checked; the capture rebuilt and reproduced byte-for-byte; the Gate 0 sweep set-identical)

### Blocking, confirmed and applied

| id | finding | verified against | repair |
|---|---|---|---|
| B-1 | this ADR's own Consequences — "1.16× the writes", "one-to-two vertically" — falsified under LACE and absent from the Amends; the declared sweep terms could not reach them | `0058:371–374` | both added; the sweep's terms widened (`1.16`, `one-to-two`, `two columns by two rows`, `square`) |

### Conditions and minors, all applied

C-1 the R0461 test cited at its assertion (`:112–115`) with the comments
named separately. C-2 the release document's Gates 3–5 plan now follows
option (b) as recommended and names (a)'s store as the alternative. C-3
node018A's sentence placed where it is (a light-pen resolution list, two
paragraphs below the bit). C-4 the spelling check credited with what it
binds (naming, not arithmetic); the R-PO guests shown never to set LACE; D4's
board reading declared not re-owed with the reason. M-1 ADR-0044 D5's
annotation named. M-2 covered by C-4. M-3 A1.1 quoted without added
capitals.

## Attempt 7 — verdict FAIL (on revision 7; 58 citations checked; the capture rebuilt and reproduced byte-for-byte; the Gate 0 sweep set-identical)

### Blocking, both confirmed and applied

| id | finding | verified against | repair |
|---|---|---|---|
| B-1 | D6.7 ("those now double … twice as many rows", `0058:305–309`) falsified under LACE and absent from the Amends; none of the nine sweep terms reaches it | `0058:305–309`; the sweep re-run with `double`, `twice`, `one by two`, `312`, which also surfaced this ADR's header Amends of A1.6 (`:19–21`) and A1.6's own 2026-09-12 annotation (`0052:580–584`) | the sweep terms widened and recorded as such; D6.7, the header line and the A1.6 annotation added to the Amends; A2.D1 states the rule (under LACE a tear's row extent equals its line extent) |
| B-2 | the release document (`:25`) and the Gate 0 record (`:9`) still called the host figure a corroboration, which A2.2 / A2.4 withdrew | both files at the cited lines | both reworded to the self-consistency reading with the reason (the demo reads VPOSR once per field) |

### Conditions and minors, all applied

C-1 D3's hires clause ("one by two") amended to one by one under LACE, in
A2.D1 and in the Amends. C-2 D4b's "1.16×" (§7.3 weighing 2) added to the
Amends with the (a)/(b) figures. C-3 the R-PO replica residual's trigger
recorded as FIRED in the live register with its disposition and the
residual left open; its stale line numbers corrected to `:355`/`:437`.
C-4 C-IP1's, C-IP2's and F-IP1's triggers carried into R-VID1 (C-IP1's,
which the ADR did not state, added to A2.4 as well). M-1 the "latency the
monitor also has" claim withdrawn as unsourced; the latency attributed to
the presentation and C-IL1. M-2 A2.D5 split into a CTest clause (i) and an
instrument clause (ii) that takes the ROM and ADF as `argv` (R0462's
`ks_disk_run.c` precedent). M-3 D4's "312 lines" premise restated as the
LACE-clear case (the long field is 313 lines, its extra line outside the
window).

## Attempt 8 — verdict FAIL (on revision 8; 99 citations checked; the capture rebuilt and reproduced byte-for-byte; the Gate 0 sweep set-identical)

### Blocking, both confirmed and applied

| id | finding | verified against | repair |
|---|---|---|---|
| B-1 | `am_timing.c:94` cited for the long field's 313 lines is a standard range check; the claim lives in `frame_line_count` (`:63–81`) — a citation that does not carry its claim (§6.4), introduced by attempt 7's own M-3 repair | `am_timing.c:63–81`, `:94`; `am_timing.h:113` | citation corrected |
| B-2 | ADR-0052 D2's 2026-09-12 annotation "vertically doubled" (`0052:58–60`), one of the four ADR-0052 items this ADR's header amends, falsified under LACE and skipped by the Amends | `0052:58–60`; `0058:17` | added to the Amends; annotated in place at Gate 3 |

### Conditions and minors, all applied

C-1 the revision number reconciled across the ADR header, the release
document and R-VID1 (revision 9). C-2 the release plan rewritten to A2.D5's
two clauses. C-3 C-IP1's register trigger now carries the 25 Hz disjunct
and the (b) consequence, as A2.4 states them. C-4 `am_fb_rpi4.h:35` added
beside `:45–49`. C-5 D3 `:172`'s "312 lines in every field" added. **C-6 —
the structural finding — answered with `docs/amends_sweep.md`: the sweep's
scope (live text; frozen release documents excluded by rule), its terms,
its method and every hit's disposition (AMENDED / UNAFFECTED / HISTORY /
GATE 3 / NOT RELEVANT), including the broad-term hits outside the
display-relevant files; the Amends list now cites it.** M-1 the 300-line
figure marked as this amendment's conversion, with A1.6's 300/600-row
statements cited; the stale register row corrected. M-2 `am_display_sink.h`
range corrected to `:60–63`. M-3 clause (ii)'s source placed in this
release's `tests/host/`. M-4 ADR-0044 `:69–74` named beside `:300`.

## Attempt 9 — verdict FAIL (on revision 9; 113 citations checked; the capture rebuilt and reproduced byte-for-byte; the AHRM sweep re-run, no node missed)

### Blocking, confirmed and applied

| id | finding | verified against | repair |
|---|---|---|---|
| B-1 | A2.D3's rank-2 sentence "(b) changes no ratified rule" is false: (b) amends ADR-0052 D2's "one mailbox message per field" (`:73`), A1's per-field clean (`:329–330`) and A1.3(ii)'s "150 µs per field" (`:442`); the Amends carried only (a)'s A1.1; the sweep had read `:73`'s first clause only | `0052:73`, `:329–330`, `:442`; D4's clean row | (b)'s ADR-0052 amendments stated in A2.D3 as a cadence; listed in the Amends symmetrically with (a); the rank-2 comparison re-derived — both amend ADR-0052, (a) an invariant, (b) a rate, and rank 2 prefers the change that keeps every invariant; D4's clean row noted; R-VID1 and the release document say the same |

### Conditions and minors, all applied

C-1 the R0461 test's second row-mapping assertion (`:107–108`, row 511)
added to the Amends and the sweep. C-2 `gov_present_and_track`'s header
(`main.c:1022–1024`) and ADR-0056 A3.5's anchor (`:1083`) added to the
in-place list. M-1 the sweep's filtered count corrected to 114, the six
spurious hex `x2` hits dispositioned. M-2 the four ranges corrected
(`0044:69–74`, `0052:580–584`, `:225–235`, `am_display_sink.h:60–64`). M-3
`am_fb_rpi4.h:35–36`. The sweep record gained a closing section on what a
term sweep cannot find and the artefacts read end to end instead, which
surfaced `am_fb_rpi4.c:641–644` (the short-line zeroing of `row2`).

## Attempt 10 — verdict FAIL (on revision 10; 141 citations checked; the capture rebuilt and reproduced byte-for-byte; the AHRM and repository sweeps re-run and matched)

### Blocking, confirmed and applied

| id | finding | verified against | repair |
|---|---|---|---|
| B-1 | option (b)'s cadence class had no term family in the sweep, so three more per-field statements were undispositioned: ADR-0052 A1.1 "18 calls per field" (`:384–385`), its shipped quotation `am_fb_rpi4.c:142`, and `am_fb_rpi4.c:616–617` "toggles back_parity each field … composed off-screen" (false under either option, and marked UNAFFECTED inside a range the record claimed read end to end) | each line; the sweep's term list | a cadence family added to the sweep (36 hits, each dispositioned); the three sites in the Amends; `:616–617` re-derived at Gate 3 under either option |

### Conditions and minors, all applied

C-1 the sweep's D7 rows un-swapped: `:318–322` (`double_buffered == 0`)
is the fallback branch A2.D3 (b) extends; `:330` is the bands stage,
UNAFFECTED (COLOR00 only, never LACE). C-2 ADR-0056 C-AD1's estimate
(`:352–355`, ≈ 22 ms A/V offset) added to the Amends: about two fields for
laced content under (b), disclosed and not re-tuned, with a Historical
Validation trigger. M-1 `main.c:1023–1025`, the last clause named. M-2 the
release document's Status paragraph reconciled. M-3 the sweep record's
header dated across revisions 9–11. M-4 the `:641–644` Gate 3 instruction
given per option.

## Attempt 11 — verdict FAIL (on revision 11; 124 citations checked; the capture rebuilt and reproduced byte-for-byte; both sweep families re-run — the row-mapping family reproduces at 114, the cadence family at 35)

### Blocking, all three confirmed and applied

| id | finding | verified against | repair |
|---|---|---|---|
| B-1 | the ADR-0056 C-AD1 consequence was stated backwards: C-AD1's offset is audio latency − video latency (41.6 − 20 ≈ 22 ms), so a 40 ms picture latency for the long field CLOSES the offset (≈ 2 ms) and leaves the short field's at ≈ 22 ms — asymmetric within the pair, not "roughly doubled"; the wrong statement stood in the ADR, the sweep and R-VID1 | `0056:349–356` | corrected in all three; the rank-1 weighing carries it; the inversion recorded in the ADR |
| B-2 | a class neither family reaches — statements that anchor the controller's sample to the flip's ORDER or WORK CONTENT: ADR-0056 A3.1 `:1415–1418` ("after the field's compute and its flip", straddling a line break), its shipped comment `am_audio_rs_window.h:26–29`, state rows `:111`/`:113` (`:113` had been marked UNAFFECTED on a rate-only reason); under (b) the gated field has no flip or clean, so the sampled lead alternates within the pair by ≈ 150–600 µs → ≈ 5–20 `rs_step` units at 25 Hz | the lines; `0056:1429` (35.5 units/ms); `0052:442`, `:174–178` | a third family added and swept; the consequence disclosed and quantified in the Amends and the rank-1 weighing, with R-AUD1's owed instrument as its trigger |
| B-3 | ADR-0052 M1's "beats at 10 Hz (two refreshes, some for one)" is the progressive figure; under (b) laced content at 25 Hz is 2.4 refreshes, a 5 Hz beat — a cadence in Hz, invisible to the per-field terms | `0052:83–88` | in the Amends; the Hz terms in the third family |

### Conditions and minors, all applied

C-1 the repository-root live documents added to the scope; the latency
ANNEX `:62` ("Tight double: +0–20 ms") amended to +0–40 ms for laced
content under (b). C-2 `0058:270`, `:17–18` and `0052:63` named in the
Amends, as the record's own AMENDED definition requires. M-1 the release
document's `:60–64`. M-2 the closing section's `:1023–1025`. M-3 the
cadence count corrected to 35 with the two end-to-end finds named. M-4
D7's stale `main.c:1072` corrected in place to `:2618` with the reason.
M-5 D3 `:158–162`'s black-fill rationale added to the Amends.

## Attempt 12 — verdict FAIL (on revision 12; 118 citations checked; the capture rebuilt and reproduced byte-for-byte; families 1 and 2 reproduced at 114 / 35, family 3 at 14 against a stated 12)

### Blocking, confirmed and applied

| id | finding | verified against | repair |
|---|---|---|---|
| B-1 | the Gate 3 annotation for `am_audio_rs_window.h:26–29` was false: an earlier sample raises raw `fill` by 55.44 pairs/ms AND the lead by the same Δt, so `q_dl = fill − lead·55.44` is invariant — the missing work IS the late-sampling term with the opposite sign; the alternation shows in raw `fill`/`rs_step` only, and A3.5's `q_dl_dmax5` zones (39 / 46 pairs) are unperturbed | `am_audio_rpi4.c:777–789`, `am_audio_rs_window.h:20–35`, `main.c:1080–1090` | the A3.1 item rewritten with the controller's arithmetic; the zones stated unperturbed; state rows `:111`/`:113` named for annotation |

### Conditions and minors, all applied

C-1 state rows `:111`/`:113` now named in the Amends. C-2 the Future-
implications line `:384–385` given its row in the record. C-3 a fourth
class — derived aggregates of an amended figure — the ANNEX's sums
(`:66–68`, `:71–72`) amended for laced content under (b). C-4
`am_fb_rpi4.c:600–602`, D3 `:158–162`'s shipped twin, in the Gate 3 list.
C-5 family 3's count corrected to 14, its five unlisted hits dispositioned,
its two reading finds marked. M-1 `0056:351–355`. M-2 `0056:1416–1418`.
M-3 5–21 units. M-4 `:641–644` in the ADR's Gate 3 list. M-5 `main.c:333–336`
attributed to `nullfill_on_line`. M-6 the Consequences row's line numbers.

## Attempt 13 — verdict FAIL (on revision 13; 188 citations checked; the capture rebuilt and reproduced byte-for-byte; the three families reproduced at 114 / 35 / 14; the AHRM sweep at 50)

### Blocking, confirmed and applied

| id | finding | verified against | repair |
|---|---|---|---|
| B-1 | A2.D4's LACE 1→0 transient said the comb is against "the short field of the pair before it"; traced through the flip (`main.c:1026–1032`) the presented half holds L(n+1) against S(n−1) — the pair before LAST — as the Amends already said | the flip's present/toggle order and (b)'s three cases | the clause corrected with the trace and the inversion recorded |

### Conditions and minors, all applied

C-1 the record's ADR-0058 rows re-based after revision 12's insertion
(`:332`, `:340`, `:391`, `:375–376`) with the lag noted. C-2 the eleven
undispositioned cadence-family ledger rows listed NOT RELEVANT, each read.
M-1 `q_dl`'s second-order motion bounded (≈ ±0.35 pairs) rather than an
unqualified zero. M-2 the ANNEX aggregate stated in both rounding
conventions. M-3 the release document's 36 → 35. M-4 `0052:88`. M-5 the
demo's heaviest-phase ratio (98) named as the board reading that measures
the per-line `lace` test on the progressive path. M-6 the record's header
dated to revision 14; state `:113` no longer called A2's own row.

## Attempt 14 — verdict FAIL (on revision 14; ≈ 210 citations checked; the capture rebuilt and reproduced byte-for-byte; the three families reproduced at 114 / 35 / 14; the AHRM sweep at 50)

### Blocking, both confirmed and applied

| id | finding | verified against | repair |
|---|---|---|---|
| B-1 | "the R-PO stage cannot see it (it measures the replicas)" was false: the stage's `busy+output`, `+pacing(capacity)` and `paced` runs draw through `&g_fb_sink` = the shipped `fb_on_line` (`main.c:3261/3269/3289`, `:3252–3254` "this is the RTF-3 reading"), so the per-line `lace` test runs on the R-PO workload and D4's capacity / RTF-3 bars are re-owed in form; "A2.D1 applies to the Kickstart image's sink alone" was false too | `main.c:3047`, `:3069`, `:3230`, `:3252–3289`; `am_fb_rpi4.c:659–662` | the Amends and A2.D5 rewritten: the bars re-owed, read in one extra boot of the stage image in the same sitting, expectation unchanged within ±1, any drop attributed; the release document and R-VID1 carry it |
| B-2 | a fifth class — the ANNEX's budget/objective stated as an allocation OF the amended table (`ANNEX:130–136`, `:113–115`, `ANNEX_Reactivity_Mechanisms.md:23–26`) — dispositioned UNAFFECTED by a class statement that its own words falsify | both ANNEXes | added to the Amends and the record: the +25 ms cap exceeded at the top of the range and the +10 ms stretch out of reach for laced content under (b); non-normative, annotated with the exception |

### Conditions and minors, all applied

C-1 the malformed ANNEX sentence repaired; both rounding conventions
stated; the Gate 3 annotation writes the exact-division figure. M-1 the
record's rank-1 row cited by heading, not by a line number that moves.
M-2 the cadence table's `:216` exception stated. M-3 `main.c:1083–1084`.

## Attempt 15 — verdict FAIL (on revision 15; ≈ 270 citations checked; the capture rebuilt and reproduced byte-for-byte; the three families reproduced at 114 / 35 / 14; the Gate 0 table's 50 nodes each dispositioned — the reviewer's copy of the corpus was not on its path, disclosed)

### Blocking, both confirmed and applied

| id | finding | verified against | repair |
|---|---|---|---|
| B-1 | this ADR's own ratified header `:26–29` ("the R-PO stage does not draw through the shipped sink") repeats the claim attempt 14 disproved — over-broad when ratified (five readings through `&g_fb_sink` since R0444); undispositioned; the register's replica row `:102` carries the same premise | `main.c:3106/3108/3261/3269/3289`, `:2595–2596`; `git log -S r_busyout` | in the Amends (corrected in place at Gate 3 with the note); the record; the register row corrected |
| B-2 | A2.D2's "once per field" boundary read exists only on the governed paths; `guest_measure_busy` (`+fb`, `+fb+audio`, `busy+output` — the RTF-3 reading) and the bands stage have no `on_field`, so the sink's field state there was an unstated premise | `guest.h:26–29` vs `:44–48`; the five draws | A2.D2 now enumerates the five paths and rules that `am_fb_rpi4_init` sets `lace = 0` / parity 0 explicitly, so a path without `set_field` draws doubled as today |

### Conditions and minors, all applied

C-1 the five `&g_fb_sink` draws enumerated (`+fb`, `+fb+audio` added). C-2
the fabricated "ANNEX's own rounding" figure withdrawn; the exact-division
figure alone, with the reason. C-3 the `lace` test's placement decided in
the ADR: one test per line at the top of `fb_on_line`, two loop bodies,
never a per-pixel predicate — which is what licenses 256 tests a field and
the ±1 expectation. M-1 the reading-find accounting updated.

## Attempt 16 — verdict FAIL (on revision 16; ≈ 150 citations checked; the capture rebuilt and reproduced byte-for-byte; the three families reproduced at 114 / 35 / 14; the AHRM sweep at 50 with `grep -a`)

### Blocking, both confirmed and applied

| id | finding | verified against | repair |
|---|---|---|---|
| B-1 | A2.D2 said "five shipped draw paths" over a list of seven | every `&g_fb_sink` draw in `main.c` | seven draw paths stated |
| B-2 | under (b) the gated thing is the flip, and two flip paths that never draw — `guest_play_scale` (`:2915`) and `guest_play_music` (`:2993`), through `gov_field_paced` — were stated nowhere (premise true: their guests write no BPLCON0) | the five installs of the governor's field function; `tests/execution/busy.c:195`, `busy_real.c:186` | A2.D2 re-classified by GOVERNOR: five flip paths receive the boundary read and `set_field`, four bare paths take the init state; a sixth class in the record |

### Conditions and minors, all applied

C-1 the "since R0444" span split: `+fb`/`+fb+audio` since `a2f5d0d0`
(2026-09-06), the other three since `de32e155`. C-2 the resets cited where
they are (`am_fb_rpi4.c:368`, `:371`). M-1 the placement decision names
both storing loops. M-2 the one in-place note made at drafting
(`0052:232–235`, PROPOSED) acknowledged as such.

## Attempt 17 — verdict FAIL (on revision 17; ≈ 215 citations checked; the capture rebuilt and reproduced byte-for-byte; the three families reproduced at 114 / 35 / 14; the AHRM sweep at 50)

### Blocking, both confirmed and applied

| id | finding | verified against | repair |
|---|---|---|---|
| B-1 | one gloss (the black-fill comment) covered three sites `am_fb_rpi4.c:557–559`, `:580–582`, `:600–602`, fitting the third only — a misattributed citation (Francesco's 2026-09-06 ruling) introduced at revision 13 | the three comments | three entries, each with its own text and repair |
| B-2 | a seventh class, TEAR-FREENESS: ADR-0052's ratified statements that double buffering removes tearing (`0052:65–66`, `:81`, `:85–86`, `:146–147`) are false under option (a) with LACE — A2.D3 (a) concedes the substance but the Amends named only A1.1; family 1 matched two of the lines and the filter lacked `tear`/`draw`/`scan-out`; the `:56–75` end-to-end read had them and did not disposition them | the four lines | in the Amends under (a); in the record; R-VID1's (a) description carries them |

### Condition and minor, applied

C-1 the record's preamble dated across every revision. M-1 one spelling of
the black-fill loop (`:642–645`).

## Attempt 18 — verdict FAIL (on revision 18; ≈ 235 citations checked; the capture rebuilt and reproduced byte-for-byte; the three families reproduced at 114 / 35 / 14; the AHRM sweep at 50)

### Blocking, confirmed and applied

| id | finding | verified against | repair |
|---|---|---|---|
| B-1 | `am_fb_rpi4.h:91–94` ("the governor toggles it each field and the flip presents the other half"), the header twin of `am_fb_rpi4.c:616–617`, unlisted: "each field" wraps across `:92–93`, so the line-based cadence grep missed it, and the header was not on the end-to-end read list | the header; a two-line-window re-run of the cadence family | in the Amends beside its `.c` twin; the header added to the end-to-end list |
| B-2 | this log's own preamble said "on revision 1 of the amendment" — stale; the reviewer read attempt 17's C-1 (which concerned `amends_sweep.md`'s preamble, applied then) as this file's | the log's `:3–5` | the preamble rewritten; the misreading noted there |

### Conditions and minor, applied

C-1 under (a) only, A1.6's two triggers ("a streak reappearing", "a tear
observed at the frame boundary", `0052:569–573`, `:590–592`, register
`:105`/`:106`) re-worded at Gate 3 to the LACE-clear display. C-2 state
`:241` dispositioned HISTORY. M-1 "five" ADR-0052 header items.

## Attempt 19 — verdict FAIL (on revision 19; ≈ 265 citations checked; the capture rebuilt and reproduced byte-for-byte; families 2 and 3 at 35 / 14, family 1 at 112 by the literal regex; the AHRM sweep at 50)

### Blocking, both confirmed and applied

| id | finding | verified against | repair |
|---|---|---|---|
| B-1 | this ADR's D4 `:207–211` restates the header's over-broad R-PO premise ("its two sinks are replicas … any drawing configuration — `+fbeff`, `+lut`, `+lut+audio`"); reached by nothing — the ADR's own body was not on the end-to-end list | `0058:201–211`; the five `&g_fb_sink` draws | in the Amends beside `:26–29`; the body read whole and its R-PO statements enumerated |
| B-2 | option (a) said nothing about the single-buffer fallback, where "both halves" has no referent and a literal `+ height·pitch` writes past the allocation | `am_fb_rpi4.c:471`, `:621–624`, `:492`; D7 `:318–322` | (a) now states one store into the one buffer on that branch, the flip a no-op, one field of comb at LACE transitions; D7's fallback gains it under (a) too |

### Conditions and minors, all applied

C-1 the wrapped run's count corrected to 22 (four `src/machine/` hits, NOT
RELEVANT). C-2 an (a)-side residual R-IP2 with owner and trigger, in A2.4
and R-VID1. C-3 `am_fb_rpi4.h:142–143` "present the field" amended under
(b) — the flip's unit. M-1 `:241` named as the Gate 4 first-sitting row.
M-2 family 1's count qualified by the `x2`/`×2` spelling. M-3 `0052:579`,
`:582`.

## Attempt 20 — verdict PASS WITH CONDITIONS (on revision 20; ≈ 320 citations checked; the capture rebuilt and reproduced byte-for-byte; families 2 and 3 at 35 / 14, the wrapped run at 22, the AHRM sweep at 50; ADR-0058's body read whole — no eighth class found)

### Condition, applied

C-1 the Amends' "D7's fallback branch (A2.D3 (b))" attributed the site to
(b) alone after revision 20 made it an (a) site too; now under both options,
in the Amends and the record.

### Minors, applied

M-1 `:241` no longer called a Gate 3 row. M-2 R-IP2 in A2.4's closing
enumeration. M-3 family 1's three counts restated from the reviewer's
re-run (113 literal / 108 regex / 115 union) with the inversion admitted.
M-4 `0049:139` dispositioned. M-5 option (a)'s "one field later" → the
flip that next presents that half, two boundaries later. M-6 D4's replica
list completed with `+fbeff+audio`.

**Gate 2 closed at revision 21.** The amendment goes to Francesco with the
one choice that is his: A2.D3 (a) or (b), (b) recommended.
