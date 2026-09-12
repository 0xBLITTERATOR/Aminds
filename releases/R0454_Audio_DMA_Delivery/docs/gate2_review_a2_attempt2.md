# R0454 — Gate 2 Architecture Review: ADR-0056 Amendment A2, attempt 2 (revision 2, blind)

**Model and effort, as configured (No Magic, §7.2; rule 14).** Opus 5
(`claude-opus-5`), the `gate-architecture-review` subagent at its frontmatter
default (`model: opus`). This is not the Machine Timing design phase (closed
2026-08-24), so no Fable override applies. Settings read, not assumed:
- the repository's `.claude/settings.json`: a `permissions` block only, with no
  model and no `effortLevel` key;
- the user-level `~/.claude/settings.json`: `"model": "claude-fable-5-1[1m]"`,
  with no `effortLevel` key. The frontmatter's `model: opus` governs this
  subagent.

Max effort is not configured, and this review does not claim it. No fallback
was observed.

**Scope.** "Amendment A2 (R0454, PROPOSED 2026-09-11, revision 2)",
`docs/adr/0056-audio-dma-delivery.md:929-1192`, and its status line (`:3`), on
`main` at `3ea2255a`. Revision 4, A1 and ADR-0027 A1 are read as context.
- **Blindness.** Attempt 1 was read as the record revision 2 answers. The new
  A2.2(1) was reviewed from the evidence, not from attempt 1.
- **`main` moved during the review** to `dd91174d` (2026-09-11 19:50): ADR-0027
  A1 was **RATIFIED**. ADR-0056 is byte-identical between the two commits.
  C-3 uses the ratification.

**Evidence read.**
- ADR-0056 in full.
- `gate4_target_boot3.md`/`boot4.md` and both raw captures.
- R0456 boot 1's polled capture.
- On `c5a39504`: `am_pwm_dma_rpi4.c`, `am_audio_rpi4.c/.h` and the host unit.
- On `c67917b8`: `guest.c` (`guest_run_kickstart`) and `main.c`
  (`print_d8_line`, `gov_arm_instrument`, `ks_on_start`/`ks_on_status`, the
  R-PO +pacing block). The chain and audio sources are md5-identical to
  `c5a39504`.
- R0449's release document on `main`, and `246fe66c`.
- ADR-0027 A1 and R0458's `research_gate0.md`.
- ADR-0051 `:38-50` and ADR-0054 A1 `:443-460`.
- The state file (current position, the register rows, the ledger).
- R0447's release document (boot 10), and BCM2711 §11.1 (PL011).
- The Manifest: §§6.4, 7.2, 7.3, 11.1 and 28.3.

**Executed.** The unit at `c5a39504` (1,205 checks, 0 failures). A scratch
harness on that unit's own simulated engine and the shipped chain (Appendix).

---

## Verdict (a recommendation for Francesco, not a gate-pass)

**FAIL: one BLOCKING finding (B-1), a §6.4 citation defect. The new design is
ENDORSED on the evidence.**

- **A2.2(1) (R-a) is sound and meets its pre-declared reading.**
  - The run end at the t = 60 s status keeps D8's ratified window.
  - The snapshot includes `STA`, and nothing is re-armed.
  - R0449's status figures stay cumulative from the prime.
  - On a Kickstart-like schedule the specified in-run line is clean at all 20
    field phases, with and without G3-F1-length waits (Appendix C).
- **The budget's algebra is D8.4's, and exact at its boundary** (Appendix B).
  Its premise is misstated (C-1): "6" is not the fresh count at an arbitrary
  print instant.
  - The clean scale reads `min_fresh_segments=5`. From 5, the ADR's own
    P = 18.5 ms makes a late link.
  - On Kickstart the premise holds by boot 3's own snapshots. The ADR does not
    make that argument, and A2.5 turns the bound into a rule for "any stage".
- **A2.3's host case, as written, would fail its own assertion** (C-2): a
  stall of 7 × S + 1 gives no hold.
- **A2.2(2) and (3) are endorsed.** A2.3's composition is decided by ADR-0027
  A1's ratification. Its other branch is underspecified and should go (C-3).

**Re-attempt.** Revision 3 applies B-1 and C-1 to C-3. It can be verified
mechanically, with no new host run unless C-1 is repaired by moving the print
point. **Do not build the A2 images until the text passes.**

---

## 1. What is genuinely new

A2 changes no delivery mechanism (D1–D7), no model state and no HAL boundary. It
introduces:
1. **A declared run end for a stage that never ends.** The Kickstart window is
   [prime, t = 60 s].
2. **A normative budget for in-run prints,** P + W ≤ 23.1 ms, entered as a
   register row.
3. **A new instrument pair and a replaced criterion,** `rs_step_min5`/`max5`
   and "never at a clamp from 5 s".
4. **`ring_short` demoted** from binding to reported.

## 2. A2.2(1), the new design

### 2.1 The run end: sound and fully specified

- `run_end()` → `am_audio_rpi4_window_snapshot` (`am_audio_rpi4.c:631-656` at
  `c5a39504`) captures every D8 counter, `final_fill`, and a read-and-clear of
  `STA`.
- With no in-run snapshot, the only `STA` clears are at stage start
  (`ks_on_start`) and at the prime (`window_open`). So `STA(end)` covers
  [prime, 60 s], and D8's PWM-flags paragraph is read as ratified.
- **R0449's figures.** The status line reads `g_audio.fifo_empty_drains` and
  `max_drain_gap` live (`main.c:691-712` at `c67917b8`). Nothing resets them
  after the prime, so they stay cumulative, and acceptance 7 is read as
  amended in `246fe66c`.
- **After t = 60 s.** The D8 block (≈ 555 characters, ≈ 48 ms) starves the
  chain outside the window: an R1 hold, silent on Kickstart. It cannot move
  acceptance 7's later lines, because a starvation hold keeps the FIFO fed
  (boot 3: 3 holds with `fifo_empty_seen=0`). The ratio of the next window
  absorbs the print, as every A1 window did (`ratio=100`, `03:116-128`).
  Disclose this (m-8).

### 2.2 The budget

| item | check | verdict |
|---|---|---|
| (6 − 1) × 4.6175 = 23.09 ms | S = 256 at 55,441.5 pairs/s | arithmetic exact |
| "D8.4 rearranged" | the engine enters the tail after r + (f − 1) × S pairs; from f = 6 with r → 0 and the ring stranded (< S), clean at 5 × S − 8 and a late link at 5 × S + 8 (Appendix B) | **exact at its boundary** |
| ring content ignored | the UART TX spin and the mailbox wait call the producer (D7), so whole segments in the ring are appended during a print; 7 × S + 1 from the unit's steady state leaves `min_fresh` 1 (Appendix A2) | **conservative for P**; correctly absent for W (no calls) |
| "6 is D3's steady-state count" | the chain holds up to N − 1 = 7 ahead (`am_pwm_dma_rpi4.c:489-510` at `c5a39504`). In the throttle wait nothing is produced, so the count dips each field: `min_fresh_segments` 6 on R-PO (`04:155`), **5 on the clean scale** (`03:98`, `04:98`). From 5, P = 18.5 ms gives a late link and `min_fresh` 0 (Appendix B, last line) | **premise misstated** (C-1) |
| status phase | frames 500, 751, 1001, … (`03:116-128`; R0456 boot 1 `:103-115`) advance 250.4 fields per 5 s, so each status lands 0.4 field later. A 60 s run samples the field's worst phase | worst case is reached |
| the Kickstart premise | boot 3's whole queue at three status instants 0.4 field apart: 2,264 / 2,191 / 2,262 (`03:119,125,131`). This is a within-field swing of about 120 pairs or less, so ≥ 6 ahead at every instant; protection ≥ (2,191 − 511)/55,441.5 ≈ 30 ms | **holds on Kickstart** (not argued in A2) |
| P ≈ 18.5 ms | the status line is 184–187 characters, plus CR LF, plus the guest's closing CR LF (`guest.c`, the `"\n"` after `on_status`): 190 on the wire, **16.5 ms**. The TX FIFO is 32 entries (BCM2711 §11.1, "Separate 32x8 transmit … FIFO"), so the machine stands still for about 158 of them. 1,846 µs is the flip's worst drain gap in R0447 boot 10 (`R0447_Audio_Rate_Match.md:134-137`), not a measured health-query time | **conservative by up to 2.8 ms**; the mailbox term is an assumption |
| W | with R0458: 248 CCK longest step (R0458 `research_gate0.md:52,378`); the producer gap is 41–85 µs on the scale and R-PO | sound |

**Host result (Appendix C/D).** The model is calibrated: `min_fresh` is 6 at
R-PO-like speed and 5 at scale-like speed. The specified line is:
- clean at every phase for v ≤ 3;
- at the worst phase, clean up to 29.7 ms (v 1.15), 23.0 ms (v 2), 19.1 ms
  (v 3) and 18.6 ms (v 4);
- not clean at 2/20 phases at v = 4 and 3/20 at v = 5, with P = 18.5 ms.

The claimed "about 4.5 ms of margin" holds for v ≤ 2. Boot 3's snapshots put
Kickstart well inside that range.

### 2.3 G3-F1 and the no-R0458 branch

- Without R0458, P + W = 18.5 + 11.4 = 29.9 ms > 23.1 ms, so suppression in
  the Copper phase is necessary by arithmetic.
- The model places a Copper-held step at the start of a field, so it never
  co-locates one with a low-queue print, and it does not demonstrate the
  failure. That limit is stated, not hidden.
- The branch is moot since `dd91174d` (C-3).

## 3. A2.2(2) and (3)

- **`ring_short`.** Retiring the clause is sound.
  - D8.2 (holds, late links) and D8.4 (`min_fresh` ≥ 1) bind the audible
    consequence, and the counter counts calls (`am_pwm_dma_rpi4.c:489-498`).
  - Alternative (c)'s new ground is correct: the clean scale's
    `min_fresh_segments=5` is `queued` = N − 3.
  - "About 520 to 1" is per second of window. The raw counts are 126:1 (m-1).
- **`rs_step_min5`/`max5`.** Well defined:
  - counted in `am_audio_rpi4_elastic_field` (once per field);
  - 250 fields from `window_open` (the prime, itself in Amiga time);
  - `none` when empty.
  - The windows are non-empty: scale [6, 10] s, R-PO [6, 38] s, Kickstart
    [6, 60] s.
  - Reset them in `reset_counters` too, as every sibling is (m-5).
- **The clamps** 65,536 ± 1,311 = **64,225 / 66,847**, as in the code
  (`am_audio_rpi4.c:787-792`, `.h:79`).
  - A2.2(3) presents the criterion honestly as new and pre-declared.
  - Binding on the scale and R-PO but reported on Kickstart is consistent with
    D8.5: the replaced ±2 % clause could not fail on any stage.
  - Under R0458 the band's ratified reason for Kickstart (the Copper phase,
    `:496-499`) is gone. State the ground that remains: the in-run prints'
    dips every 5 s (m-6).
- **The R-PO clamp hypothesis** is located correctly: `main.c:1674-1682` at
  `c67917b8` resets counters, not the ring, and the paced line reads
  `ring_dropped=280` (`04:146`). G4T-A2 states it as fact (m-4).

## 4. A2.3

- **Composition.** "Carry R0458 if ratified" follows the target-configuration
  rule and the order R0458 → R0449 → R0456 → R0454. Ratification is now given
  (`dd91174d`, "Ratifico tutto").
  - "Carry" must name code, not a ratification: R0458's Gate 3, host-verified,
    at a stated commit (C-3).
- **Boot 3's first window as evidence of G3-F1 tolerance** (`min_fresh` 3 at
  10.2 ms, 0 holds, 0 late links, 0 errors; `03:111-113`). The evidence is
  honest and graded correctly: "no longer a requirement". But "before any
  print" is inexact: an LED line (59 characters, 5.1 ms) printed at frame 107,
  inside the window, in the Copper phase (`03:109`). The window stayed clean,
  which is itself evidence for the budget (m-2).
- **"Every printed item re-read, D8.6 included"** is A1.3's "otherwise
  re-read" branch. It is consistent with ratified A1.3, and "Not amended" says
  so.

## 5. Priority order (§7.3), boundaries, ADR

- **Historical Fidelity.** R-a removes the 24–32 ms R1 hold every 5 s. What
  remains is an 18.5 ms machine stop every 5 s, caught up by the governor,
  with the chain never reaching a hold on Kickstart's evidence.
- **Architectural Correctness.** There is one window semantic for all stages.
  The one defect is a bound stated beyond its premise (C-1).
- **Maintainability and Reproducibility.** Improved. The integration diff is
  committed (m-7 of attempt 1).
- **Boundaries.**
  - §14.2–14.4, §15.6 and §16.2 are untouched: the change is HAL and stage
    glue only.
  - §16.3: J11's shared fields remain, but with no in-run re-arm they no longer
    change R0449's figures.
- **§28.3.** Carried in R0454 correctly. The instrument and the integration
  code are R0454's own. Only the no-R0458 suppression would change R0449's
  runner output (C-3).
- **No new ADR** (§7.5). A2 amends ratified D8/D9 text inside its own open
  release, as A1 and ADR-0054 A1 did.

## 6. Findings

### BLOCKING

**B-1 — A2.4(d) attributes to ADR-0051 and ADR-0054 A1 a rule neither
carries (§6.4).**
- **Where:** `docs/adr/0056-audio-dma-delivery.md:1164-1169`: "The project's
  precedent admits a one-time, recorded exception to a pre-declared condition
  only when its cause is fully identified and a re-measurement is impractical
  (ADR-0051, …; ADR-0054 A1's re-based host floor)."
- **What the sources say:**
  - **ADR-0051 `:38-50`** granted its exception because the lever is
    bit-identical, provable and measurable on the host, and "the target
    confirmation is still owed". The re-measurement was practical and planned,
    which contradicts "only when … impractical".
  - **ADR-0054 A1 `:443-460`** states the rule in its own words: "A
    pre-declared numeric condition may not be passed through silently; it may
    be excepted once, recorded and motivated (the R0443/ADR-0051 precedent)."
    Its motive is that the structural intent was met.
  - **The state file's RULING 2026-09-06** (the "RTF-3 closure is GATED" row):
    an exception when the trigger is not a structural deficit, then a
    pre-declared rule with no further exceptions.
  - The conjunction "fully identified and … impractical" occurs in none of
    them.
- **The process.** Attempt 1's C-9 asked for this passage "in the record's own
  terms". Revision 2 reports C-9 applied, but it added locators to documents
  that do not carry the claim.
- **Blocking regardless of consequence** (Francesco, 2026-09-06). The outcome
  (no exception) is right.
- **Repair.** Restate the rule in the record's terms, with its locators. Give
  A2's own reason as a choice: boot 3's trigger is a diagnostic artefact that
  an exception might cover, but A2 corrects the instrument and re-reads in one
  sitting; that re-read is the pre-declared rule, with no further exception.

### CONDITIONS

**C-1 — The budget's premise, and the register row built on it.**
- **Where:** `:1049-1058`, `:1178-1182`; D3 `:220`.
- **The problem.**
  - "6" is the count at a call that leaves six. Where the throttle wait's
    production gap dips the chain it is not the count at a print's start: the
    clean scale reads 5, and from 5 P = 18.5 ms fails (§2.2; Appendix B–D).
  - A2.5 makes 23.1 ms a bound for "any stage", and its trigger "D8 counters
    non-zero" is always true (`ring_short`).
- **Repair.**
  - State the premise: ≥ 6 fresh ahead at the print's start, equivalently a
    whole queue ≥ 1,791 pairs at that instant.
  - State its Kickstart evidence: boot 3's status-instant snapshots, with a
    protection of ≈ 30 ms. State the margin from that evidence, or label
    4.5 ms as the floor-based figure.
  - Restate the row as P + W ≤ (f₀ − 1) × 4.6175 ms, where f₀ is the stage's
    fresh count at the print instant (5 on the scale gives 18.5 ms; its 2.6 ms
    per-second lines fit). Trigger on `dma_hold_episodes` or
    `dma_late_links` > 0, or `min_fresh_segments` = 0.
  - Annotate D3's "*f* ≥ 6 from the first append" with the scale's reading and
    its cause, and add it to Amends.
  - In P: credit or disclose the 32-entry TX FIFO (BCM2711 §11.1), and label
    the ≤ 1.85 ms health query an assumption.

**C-2 — A2.3's host case would fail its own assertion, and does not test the
boundary.**
- **Where:** `:1125-1132`.
- **Executed** (Appendix A):
  - from the unit's steady state (7 ahead, ring 512), 5 × S leaves `min_fresh`
    3;
  - **7 × S + 1 gives no hold** (0/0, `min_fresh` 1);
  - a hold needs a stall longer than the whole queue (9 × S + 300: holds 1,
    late 2).
- **Repair.**
  - **Case 1** from the premise's boundary state (6 ahead, the current segment
    within one call of its end, the ring < S): clean at 5 × S minus one call's
    slack, and a late link at 5 × S plus it.
  - **Case 2:** a stall "longer than the whole queue at its start (chain plus
    ring)" gives a hold.

**C-3 — The composition is decided; drop the other branch, and name what is
carried.**
- **Where:** `:1059-1061`, `:1098-1113`, `:1120-1121`.
- **The problem.**
  - ADR-0027 A1 is RATIFIED (`dd91174d`).
  - The no-R0458 branch leaves unspecified whether a suppressed status still
    resets `max_step_cck`, `mark_*` and `next_status` (`guest.c` status block).
  - It changes what R0449's acceptance 5 reads ("the status lines' ratio 100"
    for [0, 10] s), and it would change R0449's runner output inside R0454
    (§28.3, undispositioned).
- **Repair.**
  - Record the ratification, and delete the branch and its Gate 3 item.
  - State the R0458 code the images carry (its Gate 3 commit, host `verify`
    green), and what happens if it is not ready when the images are built.

### MINOR

- **m-1** (`:1009`). "About 520 to 1" is per second of window. The raw counts
  are 4,907,546 / 38,808 ≈ 126:1.
- **m-2** (`:993`, `:1052`, `:1108`). The LED transition lines are in-run
  prints: 59 characters, 5.1 ms, one inside boot 3's first window. Name them
  as within budget, and correct "precedes the first print" and "before any
  print".
- **m-3** (`:1054` against `:995`). 190 characters on the wire is 16.5 ms, not
  16.6.
- **m-4** (`:1011-1012`). "The R-PO paced run starts over-full" is stated as
  fact. G4T-A3 (`:1025-1029`) rightly calls it a hypothesis.
- **m-5** (`:1086`). Reset `rs_step_min5`/`max5` and their field count in
  `am_audio_rpi4_reset_counters` as well as at the prime.
- **m-6** (`:1093`). Give the Kickstart report-only ground under R0458 (the
  Copper-phase reason of D8.5 no longer applies).
- **m-7** (`:1061`). Boot 3's `max_step_cck` is 93 already in the window
  closing at t = 15 s, so the Copper phase ends before t = 10 s. Moot if C-3
  deletes the branch.
- **m-8** (`:1037-1041`). Disclose the post-run D8 block's silent R1 hold, and
  why acceptance 7's later lines cannot see it (§2.1).

## 7. Does anything send the release backward?

No. R0454's scope, D1–D7, A1 and R-a stand. Revision 3 is textual.

## 8. Francesco's decisions

1. **Nothing to ratify on this attempt.** It fails on one citation defect; the
   design is endorsed.
2. **At revision 3,** ratify A2 with R-a: a declared run end at t = 60 s and
   in-run prints under a stated, evidenced budget.
3. **No choice remains on composition.** His ratification of ADR-0027 A1
   decided it: the images carry R0458.

---

## Appendix — the host reproduction

**Built from** `release/r0454-audio-dma-delivery` at `c5a39504`, extracted with
`git archive` into this session's scratchpad directory `g2a2rev2/` and deleted
afterwards. Nothing was committed.
- **Sanity check:** the shipped unit reads 1,205 checks and 0 failures.

**The harness.**
- It `#include`s `tests/host/test_pwm_dma_chain.c` (the shipped
  `am_pwm_dma_rpi4.c`, the unit's simulated DRAM, engine and oracle) and
  replaces `main`.
- One time unit is one PWM word, 1/110,883 s, and S = 256.
- The control points advance the engine only until the chain is RUNNING (the
  self-tests busy-wait on it). After that the engine moves only by explicit
  `advance()`, so wall time is deterministic. Evictions stay on.
- **The governor.** The machine computes at speed *v* (a producer call every 4
  words; the tap at 55,441.5 × 65,511/65,536 samples per Amiga second into a
  4,096-sample ring). At each 20 ms field boundary the ratified law runs
  (`err × 41 / 64`, clamped at ±1,311, input = ring + `am_pwm_dma_queued_pairs`).
  Then a throttle wait until wall time reaches Amiga time, with a call every
  word and no production.
- **The stage.** It is primed at 1 s (`am_pwm_dma_counters_reset`). An in-run
  print is P ms of calls with no production, at 5 s × *k* + phase × 20 ms. The
  counters are read at the t = 60 s status.
- **G3-F1.** One step per field in [2, 7) s: 11.4 ms of wall time with no
  call, delivering 19.24 ms of audio at its end.

**A — A2.3's case as written (the unit's steady state: 8 words and 4 pairs per call):**
```
A1 5xS,        ring 512: start ahead=7 rem=128 (whole 2432 pairs, 43.9 ms); stall 1280 pairs (23.09 ms): holds=0 late=0 min_fresh=3
A2 7xS+1,      ring 512: start ahead=7 rem=127 (whole 2431, 43.8 ms); stall 1793 pairs (32.34 ms): holds=0 late=0 min_fresh=1
A4 > queue,    ring 512: start ahead=7 rem=127 (whole 2431, 43.8 ms); stall 2604 pairs (46.97 ms): holds=1 late=2 min_fresh=0
```
(A3, with the ring capped below one segment, starved before the stall and is
not a valid case. It was discarded.)

**B — the premise at its boundary** (the current segment ≤ 2 pairs from its end, the ring 255 stranded):
```
ahead=6; stall 1272 pairs (22.94 ms): holds=0 late=0 min_fresh=1
ahead=6; stall 1288 pairs (23.23 ms): holds=0 late=1 min_fresh=0
ahead=5; stall 1016 pairs (18.33 ms): holds=0 late=0 min_fresh=1
ahead=5; stall 1032 pairs (18.61 ms): holds=0 late=1 min_fresh=0
ahead=5; stall 1025 pairs (18.49 ms): holds=0 late=1 min_fresh=0   <- the ADR's P from five ahead
```

**Calibration** (no in-run print, no G3-F1, [prime, 20 s]):
- `min_fresh` is 6 at *v* = 1.15, 1.3 and 1.6 (R-PO reads 6);
- 5 at 2.0 and 2.5 (the scale reads 5);
- 4 at 3.0–5.0.
- No hold or late link at any speed.

**C — the Kickstart-like schedule, t = 60 s run end, 20 status phases each**
(the clean count; the worst `min_fresh`; the most holds and late links):

| v | R0458 carried, line 18.5 ms from t = 5 s | no R0458, G3-F1, line from t = 15 s | no R0458, G3-F1, line from t = 5 s | no R0458, no in-run print | A1 images' 64.7 ms block |
|---|---|---|---|---|---|
| 1.15 | 20/20, 3, 0/0 | 20/20, 3, 0/0 | 20/20, 1, 0/0 | 20/20, 3, 0/0 | 0/20, 0, 11/57 |
| 1.30 | 20/20, 2, 0/0 | 20/20, 2, 0/0 | 20/20, 1, 0/0 | 20/20, 3, 0/0 | 0/20, 0, 11/44 |
| 1.60 | 20/20, 2, 0/0 | 20/20, 2, 0/0 | 20/20, 2, 0/0 | 20/20, 3, 0/0 | 0/20, 0, 11/33 |
| 2.00 | 20/20, 1, 0/0 | 20/20, 1, 0/0 | 20/20, 1, 0/0 | 20/20, 3, 0/0 | 0/20, 0, 11/22 |
| 2.50 | 20/20, 1, 0/0 | 20/20, 1, 0/0 | 20/20, 1, 0/0 | 20/20, 3, 0/0 | 0/20, 0, 11/22 |
| 3.00 | 20/20, 1, 0/0 | 20/20, 1, 0/0 | 20/20, 1, 0/0 | 20/20, 3, 0/0 | 0/20, 0, 11/22 |
| 4.00 | 18/20, 0, 0/1 | — | — | — | — |
| 5.00 | 17/20, 0, 0/6 | — | — | — | — |

- The A1 column reproduces boot 3: one hold per print, and late links.
- The v = 4 row with P credited for the TX FIFO (15.3 ms): 20/20, `min_fresh`
  1.
- No run showed a stall, an error, a fallback or an oracle violation.

**D — the longest in-run print clean at every one of 20 phases** (R0458
carried; bisection on a 20 s run with prints at 5, 10 and 15 s):
- v 1.15: 29.7 ms
- v 1.3: 27.8 ms
- v 1.6: 24.6 ms
- v 2.0: 23.0 ms
- v 2.5: 22.3 ms
- v 3.0: 19.1 ms
- v 3.5: 18.9 ms
- v 4.0: 18.6 ms
- v 5.0: 18.1 ms

**Limits, stated.**
- The engine has no FIFO, so `fifo_empty_seen` is not modelled.
- *v* is the model's parameter, not a Kickstart measurement. Kickstart's range
  is inferred from boot 3's snapshots (§2.2).
- The G3-F1 placement is not adversarial (§2.3).
- As attempt 1 noted, the unit's time scale is its own. The ordering and the
  boundary transfer to the target; the millisecond figures follow from 1 word
  = 1/110,883 s.
