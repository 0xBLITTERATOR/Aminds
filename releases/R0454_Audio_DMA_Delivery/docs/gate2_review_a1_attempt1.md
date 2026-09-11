# R0454 — Gate 2 Architecture Review: ADR-0056 Amendment A1, attempt 1 (blind)

**Model and effort, as configured (No Magic, §7.2; rule 14's
no-silent-escalation discipline).** Opus 5 (`claude-opus-5`), the
`gate-architecture-review` subagent at its frontmatter default
(`model: opus`). This is not the Machine Timing design phase (closed
2026-08-24), so no Fable override applies. Settings read, not assumed:
- this repository's `.claude/settings.json`: a `permissions` block only, with
  no model and no `effortLevel` key;
- the user-level `~/.claude/settings.json`: `"model": "claude-fable-5-1[1m]"`
  and no `effortLevel` key. The frontmatter's `model: opus` takes precedence
  for this subagent.

Max effort is therefore not enforced by configuration, and it is not claimed
here. No fallback was observed in this invocation.

**Scope.** One amendment: `docs/adr/0056-audio-dma-delivery.md:683-769`,
"Amendment A1 (R0454, PROPOSED 2026-09-11)", and the status line that names
it (`:3`). The rest of ADR-0056 is RATIFIED and is read as context, not
re-litigated. Where A1 touches ratified text it does not list, that is
reported.

**Blindness.** This review was written without reading any other review of
A1; none exists. Attempts 1–3 of ADR-0056's own Gate 2 were read as context
only. Attempt 3's N-1 is the origin of the ratified rule 1.

**Evidence base actually read.**
- The Manifest: §§6.4, 7.2, 7.3, 7.5, 11.1, 14.2–14.4, 15.6, 16.2–16.3 and
  28.3.
- ADR-0056 in full.
- ADR-0054's D3 Amendment A1 and its Gate 2 review
  (`releases/R0446_Denise_Deferred_Quiet_Run/docs/gate2_amendment_a1_review.md`),
  for the precedent A1 cites.
- `gate2_review_attempt3.md` (N-1, N-2).
- `HISTORICAL_BOOT_MILESTONE_STATE.md` (§1, rows 240–258, 328).
- The session run sheet
  (`releases/R0456_Presentation_Coherency/tests/target/session_run_sheet_2026-09-11.md`).
- On branch `release/r0454-audio-dma-delivery` at `2ff51412`, extracted with
  `git archive` into a scratch directory, since deleted:
  - `docs/gate3_notes.md` (F1–F4, J1–J21);
  - `docs/gate4_host_result.md`;
  - `src/hal/rpi4/am_pwm_dma_rpi4.c/.h`;
  - `src/hal/rpi4/am_audio_rpi4.c` (`dma_produce`, `dma_fill`, `rs_take`,
    the `lap_ticks` derivation);
  - `tests/host/test_pwm_dma_chain.c` and `mutate_pwm_dma_chain.py`.

---

## Verdict (a recommendation for Francesco, not a gate-pass)

**FAIL: one BLOCKING citation defect (B-1). The technical decision is
ENDORSED.**

- **The ratified rule 1 does false-trip on D4's legitimate paths.** This
  review reproduced both paths from the branch.
- **The amended rule is safe.** This review proves it (§2.2) and confirms it
  on 522 randomised runs across four interleaving profiles, 99 of them with a
  live re-init: zero rule-1 trips, and a measured healthy margin of one full
  lap. Every one of five mutants of the new logic is killed.
- **Genuine stalls in a re-linked hold are still detected.** This includes
  the late-entry path, which the unit does not yet test, and a later hold
  that is not re-fetched.
- **B-1.** A1 cites "the R0446 precedent for an amendment of a ratified ADR
  found at Gate 3". R0446's amendment was raised at that release's
  **Gate 4**, under D5's failure branch. Under Francesco's ruling of
  2026-09-06, a citation that does not carry its claim is blocking
  regardless of weight, and the repair is one clause.
- **Six conditions (C-1–C-6)** correct a misstated cost, state the premises
  the safety rests on, and complete the acceptance plan. That plan does not
  mention that the unit, compiled against the diff as written, **fails
  T8(b)**, nor how to read a rule-1 fallback in the session already prepared.
- **Seven minors.**

**Re-attempt.** With B-1 repaired and C-1–C-6 applied, a mechanical
verification pass is enough (R0440's precedent, as ADR-0056's own status
line uses). No re-review of the decision is needed.

---

## 1. What is genuinely new

A1 introduces no new CPU state, no new component and no new boundary. What
is new is **the origin of one watchdog rule's clock**, and with it one piece
of chain state per hold (`seen[]`, `t_seen[]`).

- **Ratified rule 1 (D7, `:393-397`).** It measures wall time **since the
  link's `dsb`**.
- **D4's bound (`:269-272`).** It bounds the engine's dwell **in the hold**
  after the link is visible.
- **Where they differ.** The two coincide only when the engine is already
  in the hold at the link.
- **How the conflict arose.** Attempt 3's N-1 chose "from the completion of
  step 2's `dsb sy`" while reasoning about that case only. The executable
  model's oracle counts hold pairs from visibility, which is D4's quantity
  and not rule 1's, so it could not see the gap.
- **What A1 does.** It moves rule 1's origin to an **observation** of the
  engine in the hold. That makes the rule measure the quantity D4 bounds.
- **The lesson.** A watchdog's clock must start from the event its bound is
  counted from.

---

## 2. What was verified, and how

### 2.1 The conflict, reproduced (item 1)

The unit was built from the branch as shipped, with
`cc -std=c17 -Wall -Wextra -Werror -O2 -Isrc/hal/rpi4 -Iinclude` on Debian
arm64 with gcc 14.2.0: **1,128 checks, 0 failures**, "ALL CHECKS PASSED", 19
known-conflict trips.

- **T5 (path 1):** 18 trips, all at S = 256, all classified. 243 runs, of
  which 18 were truncated; 4,126,619 fresh pairs.
- **T5c (path 2):** `stall-rule-1-hold` **128 words (1.15 ms) after the
  link's dsb**, with D8 clean: `late_links` 0, `min_fresh` 1, no hold
  episode, oracle clean.
- **The code (`am_pwm_dma_rpi4.c:434`):**
  `if (ch->linked[hi] && now - ch->t_link[hi] > 3u * ch->lap_ticks)`. It is
  the ratified rule, verbatim.

**Both paths are legitimate D4 behaviour.**
- **Path 1** is D4's second race bullet (`:261-265`): the engine holds
  `C_tail` with `NEXTCONBK = H_tail`, fetches the re-linked `H_tail`, plays
  that lap, and goes on to `C_k`.
- **Path 2** is the same case, reached from depth 1. The engine crossed into
  `C_tail` after the call's one `CONBLK_AD` read, so D8's `dma_late_links`
  definition (`:446-449`) correctly does not count it.

**The consequence is as A1.1 states:** a sticky fallback (`:386-388`), and
D8.2 failed by `dma_stalls` = 1.

### 2.2 The amended rule is safe: a proof, not only a campaign (item 2)

**Notation.**
- L is one hold lap: 32 words, 16 × 974 / 54 MHz = 288.6 µs. The code
  derives it exactly (`am_audio_rpi4.c:297-299`, 15,584 ticks at 54 MHz).
- For one generation of a re-linked hold H:
  - *v* is the link's visibility in DRAM, and *t*_link is the timer read
    after the link's `dsb`, so *v* ≤ *t*_link;
  - *e* is the engine's entry into H, meaning its fetch of H from another
    CB;
  - *leave* is its fetch of the next CB.
- The **sighting call Y** reads the position at *r*_Y (the engine is in H),
  then `t_seen`, so *r*_Y ≤ `t_seen`.
- A **judging call Z** reads `now` before its position read *r*_Z, so
  `now`_Z ≤ *r*_Z.

**Premises, each with its code site.**
- **P1 (D4, ratified).**
  - If *e* < *v* (the engine was in H at visibility, or fetched it just
    before), then *leave* ≤ *v* + 2L.
  - If *e* ≥ *v*, the fetch at *e* reads the new link, so *leave* ≤ *e* + L.
  - Hence *leave* ≤ max(*v* + 2L, *e* + L).
- **P2 (sighting after the link).**
  - Within a call the watchdog (`:407-449`) runs before the appends
    (`:472-495`).
  - The diff resets `seen` at the link.
  - So Y is a call strictly after the link's call: *r*_Y > *t*_link ≥ *v*.
  - And *r*_Y ≥ *e*, since the engine is seen in H.
- **P3 (generations).**
  - `linked[h]` goes from 0 to 1 at exactly one place (`:364`), where the
    diff also resets `seen[h]`.
  - A slot is refilled only once the engine has been observed past it (D4's
    free rule, `:477`).
  - So a sighting always belongs to the current generation, and the engine
    never re-enters a generation it has left.
- **P4 (arithmetic).**
  - The timer is monotonic, and the producer is not re-entrant: `dma_fill`
    and `rs_take` are pure computation, with no hook, UART or mailbox call.
  - So `now`_Z > `t_seen`, and the unsigned subtraction cannot wrap.

**Claim.** A healthy engine is never in H at a judging read with
`now`_Z − `t_seen` > 3L.

**Proof.**
1. By P1 and P2: *leave* ≤ max(*v* + 2L, *e* + L) ≤ *r*_Y + 2L ≤
   `t_seen` + 2L.
2. A trip needs *r*_Z ≥ `now`_Z > `t_seen` + 3L > *leave*.
3. By P3 the engine cannot be back in H at *r*_Z. ∎

**The margin is one full lap (288.6 µs).**

**Corollary: A1 only removes trips.**
- `t_seen` ≥ *t*_link, so `now` − `t_seen` ≤ `now` − *t*_link.
- On the same engine trajectory, every amended trip is a ratified trip at
  the same call.

**The sub-cases the brief named.**
- **Sampling jitter.** Both in-call skews shorten the judged interval and
  never lengthen it:
  - `now` is read before the position read;
  - `t_seen` is read after it.

  The skews therefore cost sensitivity, never safety.
- **A late first sighting (a long producer gap).** The proof takes *r*_Y
  arbitrary. A late sighting of a healthy engine can only follow a late
  entry, and that is bounded by *e* + L.
- **A pass through H between two calls, never sighted.**
  - `seen` stays 0 for that generation, and nothing is judged.
  - The next generation starts from `seen` = 0 (P3).
  - Measured: 670,307 unsighted passes in A1-c, with zero trips.
- **Rule 2.**
  - The branches are disjoint: a segment runs rule 2, a hold runs rule 1.
  - A1 touches neither rule 2's state nor its branch.
  - One pre-existing observation about rule 2's own origin is m-6.
- **The re-fetch self-test (D7 stage 2).** A1.2 is correct that it is
  unaffected:
  - `H_init` is occupied at the link (armed on it, self-linked, nothing else
    reachable), so *e* < *v* and "from the dsb" is exact;
  - its busy-wait tests the position before the time, so a late start
    cannot false-fail;
  - after it passes, the engine never returns to `H_init`, so rule 1 on hold
    index 0 is moot.

**Measured (review variant A1-c; Appendix A).**
- The largest *leave* − `t_seen` for a healthy engine: **64 words (2L)**.
- The largest `now` − `t_seen` judged while the engine was still in H: **61
  words**. The threshold is 96.
- Split by case:
  - late entry: the largest dwell after entry is **32 words (L)**, as A1.2's
    second bullet says;
  - in the hold at visibility: the largest dwell after visibility is **64
    words (2L)**, D4's bound, exact.

### 2.3 Genuine stalls in a re-linked hold are still detected (item 3)

**The bound, derived.** Take an engine stuck in H from time *s* (*s* = *e*,
or the link if it is already in H).
- **The sighting:** the first call after max(*t*_link, *s*), at most one
  call interval G₁ later.
- **The trip:** the first call with `now` > `t_seen` + 3L, at most one
  interval G₂ after that.
- **So the detection time is ≤ max(*t*_link, *s*) + G₁ + 3L + G₂.**

**Compared with the ratified rule.**
- **In the hold at the link:** ratified ≤ *t*_link + 3L + G, so A1 adds at
  most one call interval, as A1.2 says.
- **On the late-entry path:** A1 trips 3L + G after the sighting. The
  ratified rule would "trip" at the first sighting, which is exactly the
  false trip, so "at most one producer-call interval later" does not
  describe this path (C-1).

**Measured, deterministic.**
- **Case A1-a** (Appendix B): N = 8, S = 256, a late link with the engine 10
  words into `C_tail`, the engine frozen 5 words into the re-linked hold,
  calls every 8 words.

  | no-call gap after the freeze (words) | link → entry | entry → sighting | sighting → trip | link → trip |
  |---|---|---|---|---|
  | 0 | 502 | 5 | 104 | 611 (5.5 ms) |
  | 8 | 502 | 13 | 104 | 619 |
  | 97 | 502 | 102 | 104 | 708 |
  | 500 | 502 | 505 | 104 | 1,111 |
  | 4,000 | 502 | 4,005 | 104 | 4,611 |

  Sighting → trip is always 3L + one call (8 words): the bound, attained.
- **T8(b)** (the engine in the hold at the link): link → sighting 8,
  sighting → trip 101, link → trip 109 words.
- **Case A1-b** (Appendix B): `H_init`'s self-test passes, then a later tail
  hold is **not re-fetched** after its re-link, so the engine loops in it
  playing R1. It is caught (`STALL_HOLD`). This is the silicon surprise
  D8.9 reads, arising on a hold other than the one the self-test exercises.

**What the extra delay sounds like.**
- A frozen engine: the FIFO empties and the PWM gaps (RPTL = 0, alternative
  (L)).
- A non-re-fetching engine: R1's hold.
- Either way the fallback follows, and it discards up to 36.9 ms of queue
  anyway (D7). `max_producer_gap_us` bounds G, and D8.3's bar is 27.7 ms.
  The cost is small, but it must be stated, not understated (C-1).

### 2.4 The diff applied; the unit's campaigns (item 4)

`gate3_notes.md` F2's diff was applied verbatim to a scratch copy. It adds
two struct fields, one reset and four lines in the watchdog, and it compiles
with `-Werror`.

**The shipped unit, unmodified, against the amended TU: 1,163 checks, 1
FAILURE.**
- **T5:** 243/243 complete, **6,232,150** fresh pairs (A1.3: "6.2 M"), 0
  trips.
- **T5b:** 24 runs, 0 trips.
- **T5c:** "no trip: the engine played C_6, one lap of the re-linked H_6,
  then C_7".
- **T6:** 40 runs.
- **T11:** 30/30 re-initialised.
- **NC1–NC5:** each still bites.
- **T8(b) FAILS:** "rule 1 tripped 109 words after the link's dsb (want just
  over 3 laps = 96)". Its window (`test_pwm_dma_chain.c:1300, 1311-1313`) is
  timed from `t_link`. A1.3 reports "109 words after the link, three laps
  after the sighting" and "0 trips anywhere", but not that the check fails
  (C-3a).

**The review variant (Appendix A): 2,955 checks, 0 failures.** It changes
four things:
- the known-conflict classifier becomes "no trip is ever acceptable";
- T8(b) is re-based on `t_seen`;
- probes are added;
- cases A1-a–A1-d are added.

The campaigns:
- **A1-c:** N ∈ {2, 3, 8} × S ∈ {1, 16, 64, 256} × three profiles (the
  unit's calm and wild, plus a jitter profile with jumps of up to 60 words
  at one in three port calls). 414 runs, 99 with a live re-init, including
  S = 64 and 256, where T11 is today limited to S ≤ 16. **0 rule-1 trips, 0
  failing.**
- **A1-d:** unphysical jitter, with up to 400 words of engine motion
  **inside one register read**. 108 runs, **0 rule-1 trips**. Two rule-2
  trips occurred, analysed in m-6.

### 2.5 Mutants of the new logic (kill evidence for C-3d)

| mutant | killed by |
|---|---|
| Ma: `t_seen` = the caller's `now`, read **before** the position | false trips: 4 in the unit's own T5, 20 in A1-c |
| Mb: `seen` not reset at the link (a stale origin across generations) | 878 FAIL lines (N = 2 wrap, first) |
| Mc: the sighting call judges (the F4 underflow) | 871 FAIL lines |
| Md: threshold at 2 laps (the margin removed) | **only** T8(b)'s and A1-a's timing windows (69 and 72 words); the healthy campaigns do not reach it |
| Me: threshold at 400 laps (detection effectively removed) | T8(b): "rule 1 did not trip" |

**Md is the informative one.** The 1-lap margin is proven analytically
(§2.2), not approached by the random schedules: the largest judged value was
61 words. So it must be guarded by the timing windows.

### 2.6 Citations and completeness (item 5)

| A1's claim | source | carries it? |
|---|---|---|
| Ratified rule 1, quoted (`:699-701`) | ADR `:393-397` | **yes** |
| D4's bound, ≤ two laps in the hold after visibility | ADR `:269-272` | **yes** |
| "D4's own second bullet" | ADR `:261-265` | **yes** |
| Path 2 "not a late link by D8's definition" | ADR `:446-449`; T5c | **yes** (reproduced) |
| Sticky fallback; D8.2 | ADR `:386-388`, `:472-474` | **yes** |
| T5 18 trips; T5c 1.15 ms, D8 clean | the unit on the branch | **yes** (reproduced) |
| A1.3: T5 6.2 M pairs; T5c; T8 "still trips"; T11 30 | the diff applied | **yes**, with T8(b)'s check failing (C-3a) |
| (c): "Rule 2 applies only inside a segment (N-2)" | attempt 3 `:168-198`; ADR `:398-405` | **yes** |
| Manifest §11.1: code keeps the ratified rule | Manifest `:1278-1292`, "Existing code never overrides approved specifications" | **yes** |
| "**the R0446 precedent** for an amendment of a ratified ADR **found at Gate 3**" (`:686-688`) | ADR-0054 `:307-331` ("Why. **Gate 4** measured the D3 form … D5's failure branch put the choice to Francesco"); R0446's A1 review; commits `998bd09c` → `fe7b12d0` → `d2c6e640` → `02afc81d` | **NO: B-1.** The procedure is carried: amended mid-release, blind Gate 2, ratification, a Gate 3 addendum, the code unchanged until ratification. "Found at Gate 3" is not: R0446's was a Gate 4 finding. |

**Completeness.**
- **Amends** (`:694-695`) lists D7's rule 1 only. A1 also falsifies one
  ratified sentence: D7 `:403-405`, "rule 1 catches a stall **as soon as an
  append links the hold**". No ratified passage is annotated in place, which
  the cited precedent did six times (C-5).
- **Alternatives:** three. (b) is under-credited (m-1).
- **Acceptance:** incomplete (C-3, C-4).
- **The register row** `HISTORICAL_BOOT_MILESTONE_STATE.md:251` **exists**,
  owned by R0454, blocking Gate 5, with a concrete trigger chain. It repeats
  A1.3's "identifies it" (C-4).
- **The §28.3 disposition:** unstated (C-6).

---

## 3. Priority order (§7.3) and boundaries

**Priority order.**
- **Historical Fidelity.** A false trip turns the rest of the boot polled.
  That brings back the Copper-phase clicks R0454 exists to cure, the ones
  Francesco heard in R0449's session. A1 removes the false trip without
  losing detection, so fidelity favours A1 over (a).
- **Architectural Correctness.** The rule now measures what D4 bounds: the
  dwell in the hold, from an observation of the engine. A1 is correct where
  the ratified rule is not.
- **Maintainability.**
  - A1's rule carries no S. Alternative (b)'s constant would have to follow
    any change to C-AD1's geometry.
  - The price is two arrays and a two-branch test.
  - The premises P2–P4 must be written down, or a later edit will break
    them silently; Mb and Mc show how easily (C-2).
- **Reproducibility.** The host unit is deterministic, and the new cases
  are deterministic.
- **Performance.**
  - One extra timer read, on the first sighting of a re-linked hold only.
  - The new branch runs only when a call finds the engine in a re-linked
    hold, which happens after a late link or on path 2, and then once per
    hold.
  - In steady state every link lands before `C_tail` is fetched, the engine
    never enters a hold, and the branch is idle.
- **Development Convenience.** Not engaged.

**Boundaries.**
- **Layer Responsibility (§14.2), No Leakage (§14.3), HAL boundaries
  (§14.4):**
  - the change is confined to `src/hal/rpi4/am_pwm_dma_rpi4.c/.h` (ADR-0008);
  - no `src/machine`, `include/` or model state is touched;
  - it is Platform Output only, like ADR-0056.
- **State Ownership (§15.6):** `seen[]` and `t_seen[]` belong to
  `am_pwm_dma_chain_t`, written only by the producer's service call. There
  is one owner and one writer.
- **Component Isolation (§16.2) and No Hidden Coupling (§16.3):**
  - the rule reads only the chain's own state and the port;
  - it adds no dependency on the audio driver's ring, the controller or the
    D8 window.

**None of these boundaries is modified.**

---

## 4. Does A1 need a new ADR (§7.5)?

**No.** A1 changes one rule inside a decision ADR-0056 already owns (D7).
- **Problem:** A1.1.
- **Alternatives:** A1.4.
- **Chosen solution:** A1.2.
- **Consequences:** A1.2's cost and A1.3.
- **Future implications:** none beyond D7's.

§7.5's five elements are all present as an amendment section. That is the
form R0446 set for ADR-0054 D3, ratified and shipped. A separate ADR would
split one decision across two records.

---

## 5. Findings

### BLOCKING

**B-1 — The R0446 precedent is misdescribed** (`docs/adr/0056-audio-dma-delivery.md:686-688`).
- **The text:** "This follows the R0446 precedent for an amendment of a
  ratified ADR **found at Gate 3**".
- **The record:** ADR-0054 D3 Amendment A1 was raised at R0446's **Gate 4**.
  D5's failure branch put the choice to Francesco (ADR-0054 `:307-331`;
  `releases/R0446_Denise_Deferred_Quiet_Run/docs/gate2_amendment_a1_review.md`).
- **Classification:** blocking under §6.4, per Francesco's 2026-09-06 ruling
  ("a citation … misattributed as saying something it does not"), regardless
  of weight. The procedural precedent the sentence relies on is real and
  verified.
- **Repair:** "This follows the R0446 precedent (ADR-0054 D3 Amendment A1,
  raised at that release's Gate 4 under D5's failure branch) for amending a
  ratified ADR inside its own open release: blind Gate 2, then Francesco's
  ratification, then a Gate 3 addendum, the code keeping the ratified form
  meanwhile (Manifest §11.1)."

### CONDITIONS

**C-1 — The detection cost is misstated for the late-entry path** (A1.2, `:734-738`).
- **The text:** "three laps after the first sighting, instead of three laps
  after the link, which is at most one producer-call interval later". That
  is true only for an engine already in the hold at the link.
- **The late-entry path:** the first sighting can be up to one segment
  (4.6 ms) plus one call after the link. Measured: link → trip 611 words
  (5.5 ms) against 96.
- **Repair.** State the bound:
  - a stall is detected at the first call more than three laps after the
    first sighting;
  - the first sighting is at most one call interval after the later of the
    link and the engine's entry;
  - so the worst case is **3 laps + 2 call intervals from max(link,
    entry)**.
- Say what the interval sounds like: a FIFO gap for a frozen engine, R1's
  hold for one that does not re-fetch. Name the instrument that bounds G
  (`max_producer_gap_us`, D8.3).

**C-2 — The safety argument's bound, margin and premises** (A1.2, `:726-733`).
- **The bound.**
  - "A healthy engine never exceeds three laps from a sighting" understates
    the result.
  - The bound is **two laps after the first sighting**. The third lap is
    the margin.
- **The margin.** The ratified text gave the margin's purpose ("the clean's
  latency and call sampling"), and the new origin now absorbs both. A1 must
  say what the lap now covers:
  - the engine's CB-fetch latency;
  - a lap slowed by bus contention;
  - any hardware reordering of the timer read (m-5).
- **The premises** P2–P4 of §2.2, with their sites:
  - the watchdog runs before the appends;
  - `seen` is reset exactly where `linked` rises;
  - a slot is freed only past the engine;
  - the timer is monotonic and the producer is not re-entrant.
- **The corollary:** A1 only removes trips.

Mb and Mc show that each premise is one edit from a false trip.

**C-3 — A1.3's acceptance is incomplete** (`:752-755`).
- **(a) T8(b).** The unit compiled against the diff as written **fails
  T8(b)**, whose window is timed from `t_link`
  (`test_pwm_dma_chain.c:1300, 1311-1313`).
  - Require T8(b) re-based on `t_seen`: more than 96 words, and at most 96
    plus one call's slack.
  - Correct "0 trips anywhere" to disclose that failure.
- **(b) A late-entry stall case.** Add a deterministic genuine-stall case on
  the late-entry path (Appendix B, A1-a). That is the path whose timing
  changes most, and no case covers it today: T8(b) covers only an engine
  already in the hold at the link.
- **(c) A later hold not re-fetched.** Add the case Appendix B's A1-b gives.
- **(d) The mutation set.**
  - Re-anchor M7: its anchor, the ratified rule line, disappears, and
    `mutate_pwm_dma_chain.py` stops with `[ERROR] … anchor found 0x`.
  - Add Ma, Mb, Mc and Md from §2.5, with the ratified origin required to
    fail the zero-trip assertion.
- **(e) T11.** Lift its S ≤ 16 restriction (`:1438`), whose stated reason is
  the known conflict.

**C-4 — Reading a rule-1 fallback, and what carries over** (A1.3 `:756-757`; register row `HISTORICAL_BOOT_MILESTONE_STATE.md:251`).
- **The text:** "a `fallback=stall-rule-1-hold` line … identifies this
  conflict".
- **The problem:** a genuine stall in a re-linked hold prints the same line,
  with the same reason word, so the line cannot tell the two apart.
- **Why it matters now:** the prepared session's boots 3 and 4 run the
  ratified rule (the run sheet; `gate4_host_result.md`, "Both images carry
  D7 rule 1 as ratified").
- **Repair: pre-declare the disposition.**
  - A rule-1 fallback on a pre-A1 image **voids that boot's DMA reading**:
    neither a pass, nor excused as F2.
  - The reading is re-taken on an A1 build.
- **State what carries over** from a clean pre-A1 reading to the A1 build,
  and why:
  - D8.1–5, 7, 9 and 10 carry over:
    - by the corollary (§2.2), a run the ratified rule did not trip is a
      run the amended rule would not trip;
    - the only other difference is one timer read on a first sighting;
  - D8.6 (R-PO capacity) is a property of a specific image. Integration
    after R0449 and R0456 re-builds it anyway, so name how the Gate 5 image
    inherits it.
- Correct "identifies" in both places.

**C-5 — In-place annotations, and the addendum's full scope** (`:393-397`, `:403-405`, `:694-695`).
- **Annotate in place,** following the precedent A1 cites:
  - D7 rule 1;
  - the rule-2 sentence "rule 1 catches a stall as soon as an append links
    the hold", which A1 makes false, and which should also be added to
    **Amends**.
- **Name in the Gate 3 addendum's scope the parts the diff omits:**
  - the stale origin comments at `am_pwm_dma_rpi4.c:319-320` ("the
    completion of that dsb is watchdog rule 1's origin") and `:426-429`;
  - comments on the two new fields in `am_pwm_dma_rpi4.h`;
  - `am_pwm_dma_chain_bind` initialising `seen[]` and `t_seen[]` (`:187-190`
    initialises every sibling). This is harmless today, since `seen` is only
    read while `linked` is 1, but "status cleared" should be true.

**C-6 — State the §28.3 disposition** (A1 header).
- A1 changes a specification and requires new acceptance tests, two of
  §28.3's criteria.
- It is carried in R0454 because the mechanism it corrects is R0454's own,
  unfrozen and unvalidated: no validated behaviour changes.
- ADR-0056 states this for its own ADR-0052 amendment. A1 should say it in
  one line.

### MINOR

- **m-1 — Alternative (b) is under-credited** (`:763-765`, "with no gain
  over A1.2").
  - (b)'s worst case (≈ 5.5 ms from the link) is fixed and independent of G,
    and (b) adds no state.
  - A1.2's advantages are real but different: it carries no geometry
    constant, and it detects faster when calls are frequent.
  - State the trade.
- **m-2 — "silently turn the rest of the boot polled"** (`:716-717`).
  `main.c` prints the recorded reason at every stage (D7). Say "visible only
  in the log".
- **m-3 — Where the evidence lives** (`:690-692`). Say that both
  `gate3_notes.md` and the unit exist only on the branch at `2ff51412`, not
  on `main`. ADR-0056 takes this care for ADR-0048's branch-only driver
  (`:58-61`).
- **m-4 — "≈ 15-line diff"** (`:752`; register row). The change is seven
  lines; the block shown is 14 with context.
- **m-5 — "Timed after that call's `CONBLK_AD` read" is program order.**
  - No source stored in the repository establishes that a `CNTPCT_EL0` read
    is ordered, in hardware, after an earlier Device load.
  - Safety does not depend on it: a skew of at most the loads in flight is
    orders of magnitude below the one-lap margin.
  - Say so, rather than imply a hardware ordering. The same holds for F1's
    fix.
- **m-6 — Rule 2's own origin: pre-existing, outside A1, needs an owner.**
  - `r2_since` is the caller's `now`, read **before** the position reads
    (`:415-423`). That is the order F1 corrected for the self-tests and A1
    adopts for rule 1.
  - Its (`CONBLK_AD`, `TXFR_LEN`) pair is also read non-atomically.
  - Under A1-d's unphysical jitter these combined into rule-2 false trips.
    The traced one:
    - call 1 read (`C_1`, 112 bytes) with its origin 218 words before the
      read;
    - call 2 read `C_1`'s address, then `H_1`'s 112-byte remainder after
      crossing;
    - judged 227 words against the 222-word threshold, where only 32 words
      really separated the reads.
  - **On the board** the skew is sub-µs against 2 ms, so this is not a
    target defect.
  - **Register it:** owner R0454; trigger any `stall-rule-2-segment` on the
    target, or any change that puts work between the producer's timer read
    and the watchdog's reads.
  - Aligning rule 2's origin is a D7 change, and Francesco's to open
    (decision 3).
- **m-7 — Ratified D7 `:402-405`, pre-existing:** "There the output is
  already R1's hold".
  - This is true of a starving engine looping in a self-linked hold.
  - It is false of a **stalled** one: no writes, so the FIFO empties and the
    PWM gaps (RPTL = 0, alternative (L)).
  - C-5 annotates this paragraph anyway. Correct it there.

---

## 6. Does anything send the release backward?

- **Gate 0 (scope): no.** A1 is inside R0454's objective (C-6 states why).
- **Gate 1 (specification): yes, but only through this amendment.**
  - ADR-0056 D7 is R0454's specification, and A1 is the specification
    change.
  - The implementation must not move before ratification (§11.1), and it
    has not: the branch carries the ratified rule.
- **Gate 5: stays blocked** on the register row, as recorded.

---

## 7. Francesco's decisions

1. **Ratify A1** once B-1 and C-1–C-6 are applied and a mechanical
   verification pass confirms them.
   - What it buys: no false stall on D4's own recovery paths, so no silent
     slide to polled audio for the rest of a boot.
   - What it costs: a genuine stall in a re-linked hold is detected up to
     one call interval later when the engine was already there, and up to
     3 laps + 2 call intervals after a late entry.
   - Detection is never lost (§2.3).
2. **The prepared session** (the run sheet: boots 3 and 4 carry the
   ratified rule).
   - **Recommended: run it as prepared,** under C-4's pre-declared rule (a
     rule-1 fallback voids that boot's DMA reading).
   - Why:
     - in the regime D8 requires the rule did not trip (T5b: 0 of 24);
     - a clean reading carries over by the corollary;
     - holding R0456's boots 1–2 for A1 would spend the scarcest resource
       for nothing.
   - The alternative is to restage boots 3 and 4 on an A1 build first. That
     is cleaner, but it needs ratification and the addendum before the
     sitting.
3. **m-6 (optional).**
   - Recommended: record rule 2's origin order as a residual with its owner
     and trigger (Smallest Correct Change).
   - Or ask for it to be aligned with A1's order in the same addendum. That
     would be a D7 rule-2 change, to be added to A1's text and reviewed with
     it.

---

## Appendix A — the review's scratch variant (reproduction)

**The files.**
- Base: `git archive 2ff51412`.
- `am_pwm_dma_rpi4.c/.h`: `gate3_notes.md` F2's diff, verbatim, plus a
  no-op probe macro (`A1_PROBE_JUDGE`) in the rule-1 condition, used only by
  the variant to record `now − t_seen`.
- The unit: the shipped `test_pwm_dma_chain.c` with five changes:
  1. `trip_is_known_conflict()` returns 0, so any trip in a healthy
     schedule fails;
  2. T8(b)'s window is re-based on `t_seen[hold]`;
  3. engine-side probes record, when the engine leaves a re-linked hold,
     *leave* − `t_seen` (only when `t_seen` ≥ `t_link`; see the note
     below), and *leave* − max(*v*, *e*) split by case;
  4. cases A1-a, A1-b, A1-c and A1-d are added;
  5. rule-2 trips are tallied separately in A1-d only.

**The probe note.** In the simulation, `pt->now()` advances the engine.
That happens between the diff's `seen = 1` and the `t_seen` assignment, so a
first probe read a stale `t_seen` and printed a 2.2 M-word "dwell". This is
a probe artefact: the chain reads `t_seen` only in a later call. It was
corrected before any figure above was taken.

**The build:** `cc -std=c17 -Wall -Wextra -Werror -O2 -I<amended>/src/hal/rpi4 -Iinclude`,
then run the binary. Results: §§2.4–2.5.

**The mutants** were built by string replacement on the amended TU, one
binary each. The scratch directory has been deleted; this appendix and
Appendix B are the record.

## Appendix B — the deterministic cases, for the addendum (C-3b, C-3c)

```c
/* Park a deterministic engine (N=8, S=256, prefilled), then make a LATE link
 * while the engine is `words_in` words into the tail's segment C_6. */
static uint32_t a1_late_link(uint32_t words_in)
{
    simcfg_t still = { 0u, 0u, 0u, 0u, 0u, 1 };
    uint32_t i;

    setup(AM_PWM_DMA_NSEG, 256u, &CFG_CALM);
    CHECK(am_pwm_dma_chain_arm(&g_ch) == 0, "arm");
    TS.avail = 7u * 256u;
    TS.prefill = 1;
    produce_call();
    am_pwm_dma_counters_reset(&g_ch);
    C = still;
    for (i = 0u; i < 20000u
         && !(E.cur_idx == AM_PWM_DMA_CB_C(6) && E.len == 2048u - 4u * words_in); i++) {
        advance(1u);
    }
    TS.avail = 256u;
    produce_call();                                   /* late link: engine in C_tail */
    CHECK(g_ch.cnt.late_links == 1u && g_ch.linked[hold_index(6)], "late link not made");
    return hold_index(6);
}

/* A1-a: a genuine stall after a LATE entry, with no-call gaps before the
 * first sighting. Expect STALL_HOLD, sighting->trip in (96, 96 + 8]. */
static const uint32_t gaps[] = { 0u, 8u, 97u, 500u, 4000u };
/* for each gap: hn = a1_late_link(10); advance until E.cur_idx == H(6);
 * advance(5); F.frozen = 1; advance(gap); then produce_call() every 8 words
 * until FAILED; CHECK reason == STALL_HOLD and
 * t_trip - g_ch.t_seen[hn] > 96 && <= 104. */

/* A1-b: the re-fetch premise failing on a LATER hold. */
setup(AM_PWM_DMA_NSEG, 4u, &CFG_CALM);
start_and_starve(AM_PWM_DMA_NSEG, 4u);                /* self-test passed on H_init */
F.no_refetch = 1;
g_quiet = 1;                                          /* the oracle sees D4 broken: that is the fault */
TS.avail = 4u;
produce_call();                                       /* links the hold the engine loops in */
/* produce_call() every 5 words, up to 400 calls; then CHECK FAILED with
 * reason STALL_HOLD. */
```
