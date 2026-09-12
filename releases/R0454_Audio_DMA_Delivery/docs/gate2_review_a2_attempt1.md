# R0454 — Gate 2 Architecture Review: ADR-0056 Amendment A2, attempt 1 (blind)

**Model and effort, as configured (No Magic, §7.2; rule 14).** Opus 5
(`claude-opus-5`), the `gate-architecture-review` subagent at its frontmatter
default (`model: opus`). This is not the Machine Timing design phase (closed
2026-08-24), so no Fable override applies. Settings read, not assumed:
- this repository's `.claude/settings.json`: a `permissions` block only, with
  no model and no `effortLevel` key;
- the user-level `~/.claude/settings.json`: `"model": "claude-fable-5-1[1m]"`,
  with no `effortLevel` key. The frontmatter's `model: opus` takes precedence
  for this subagent.

Max effort is not enforced by configuration, and this review does not claim
it. No fallback was observed in this invocation.

**Scope.** `docs/adr/0056-audio-dma-delivery.md:929-1079` ("Amendment A2
(R0454, PROPOSED 2026-09-11)") and the status line at `:3`, on `main` at
`f5fb2c71`. Revision 4 and A1 are RATIFIED. They are read as context and not
re-litigated. Where A2 touches ratified text it does not list, this review
says so.

**Blindness.** No other review of A2 exists. This one was written without
reading one.

**Evidence actually read.**
- The Manifest: §§6.4, 7.2, 7.3, 7.5, 11.1, 14.2-14.4, 15.6, 16.2-16.3 and
  28.3.
- ADR-0056 in full.
- `gate4_target_boot3.md` and `gate4_target_boot4.md`, and both raw captures
  (`tests/target/03-…ks_target.log`, `04-…rpo_target.log`).
- R0456 boot 1's raw capture (`releases/R0456_Presentation_Coherency/tests/target/01-R0456_boot1_ks_target.log`),
  for the polled comparison.
- On `release/r0454-audio-dma-delivery` at `c5a39504`:
  - `am_pwm_dma_rpi4.c`, `am_audio_rpi4.c/.h` and `main.c`;
  - `docs/gate3_notes.md` (J7, J9, J11 and the integration notes);
  - `docs/gate3_addendum_a1.md`;
  - the host unit `tests/host/test_pwm_dma_chain.c`.
- The scratch merge `c67917b8`: `main.c` (`ks_on_start`, `ks_on_status`,
  `gov_arm_instrument`, `print_d8_line`, the R-PO +pacing block) and
  `guest.c` (`guest_run_kickstart`'s status block).
- R0449's release document, both at `e263ef84` and on `main`. Acceptance 7
  was amended on `main` (`246fe66c`), and that amended text is the one in
  force.
- `HISTORICAL_BOOT_MILESTONE_STATE.md`: current position, the polled-delivery
  row, the G3-F1 row, the RTF-3 row with its 2026-09-06 ruling, and the R0449
  and R0454 ledger rows.
- ADR-0051's one-time exception, for the condition-trigger discipline as the
  repository records it.
- **Concurrent with this review,** `main` moved to `0321e84d`. None of the
  files A2 cites changed, except the state file's R0458 lines (`:78-80`,
  ledger), which C-10 uses.

---

## Verdict (a recommendation for Francesco, not a gate-pass)

**FAIL: one BLOCKING finding (B-1), which is technical, not a citation
defect.** The diagnosis is **ENDORSED**. A2.2(2) is endorsed in substance.
A2.2(3) is endorsed with repairs.

- **G4T-A1-A3 are correctly diagnosed.** This review reproduced every figure
  from the raw captures (§2.1). Only one reading fits boot 3's counters: each
  64 ms status print runs the chain dry once. Neither G3-F1 nor a delivery
  defect fits them.
- **B-1: A2.2(1) does not do what it says.** It re-arms the window at the end
  of the prints. At that moment the engine is still in the print's
  starvation hold: the chain runs dry 24-32 ms before the prints end.
  - The shipped counters are built to count a hold that is already in
    progress when a window opens (`am_pwm_dma_counters_reset`,
    `am_pwm_dma_rpi4.c:148-151`: "over-reporting, never hiding").
  - The first append of the recovery is a late link, and it takes
    `min_fresh_segments` to 0.
  - Executed on the shipped chain code and the branch's simulated engine:
    the window opened after a 64 ms print reads `holds=1 late=2 min_fresh=0`
    (Appendix A).
  - **Prediction:** on an image built as A2 specifies, every Kickstart window
    after the first fails D8.2 and D8.4 again, for the same cause A2
    diagnoses. The re-read sitting A2.3 plans would be spent on a known
    failure. Under the condition-trigger discipline, no second re-cut would
    then be available.
- **Ten conditions and eight minors.** Among them:
  - whatever re-arm survives erases the print interval's error-class
    evidence (C-1);
  - the extent of the Kickstart reading is undeclared (C-2);
  - the R0449 acceptance-7 restatement is not "the same condition", and
    R0449 is not frozen (C-3);
  - A2.4(c) rejects on a false premise (C-4);
  - the clamp value is wrong, and the from-5 s pair is empty on Kickstart
    windows (C-5);
  - D8.6's carry-over contradicts ratified A1.3 (C-6);
  - D9's residual trigger fired and is not dispositioned (C-7);
  - the re-read image's composition relative to R0458 is undeclared (C-10).

**Re-attempt.** A2 needs a revision 2 with B-1 repaired (§5, repair R-a
recommended) and C-1-C-10 applied. The replacement for A2.2(1) is a new
design, so the next attempt must be a full blind review of it, with a
host-executed check of its window mechanics. The rest can be verified
mechanically. **No target image should be built for A2 until then.**

---

## 1. What is genuinely new

A2 is confined to D8, the instrument and its reading rule. It changes no
delivery mechanism (D1-D7), no model state and no HAL boundary. It introduces:

1. **A second window semantic for a run that never ends.** The Kickstart
   window restarts at each status instead of running [prime, run end].
2. **A redefined counter, demoted from binding.** `ring_short` counts only
   when two or more slots are free, and it is reported, not read as pass or
   fail.
3. **A new instrument pair and a replaced criterion.** `rs_step_min5`/`max5`
   are added, and D8.5's ±2 % clause becomes "never at the clamp from 5 s".

## 2. What was verified, and how

### 2.1 The diagnosis, reproduced from the raw captures (A2.1)

| claim in A2.1 | raw capture | verdict |
|---|---|---|
| holds 0→1→2→3, late links 0→1→4→7 at t=5/10/15/20 s | `03-…ks_target.log:111,117,123,129` | exact |
| `min_fresh` 3 at t=5 s, then 0 | same lines | exact |
| t=5 s snapshot clean and before the first print | `:110-114`; the only earlier in-stage print is one LED line (`:109`) | exact |
| 739 characters per status block | `:116-121` counts 739, including 6 LF; `uart0_puts` adds a CR per LF (`uart0.c:139-141`), so **745 on the wire, 64.7 ms** | figure correct in substance (m-1) |
| queue 41.6 ms | the snapshots read `final_fill` 1,791 / 2,264 / 2,191 / 2,262, which is 32.3 / 40.8 / 39.5 / 40.8 ms | the chain runs dry **24-32 ms before each print ends** |
| `ring_short` 4,907,546 / 4,981,949 / 38,808 | `03:99`, `04:99`, `04:156` | exact |
| `rs_step` 65,442-65,754 (scale), 65,418-66,847 (R-PO) | `03:99`, `04:156` | exact |
| polled image "about 230 characters (20 ms)", counter "stays flat" | `01-R0456_boot1_ks_target.log:102-121`: **188-189 characters + CRLF, about 16.5 ms**; `fifo_empty_drains` **142 → 214 in [5, 10] s** (G3-F1), flat from t=10 s | imprecise (m-2) |

**Why the print mechanism is the only reading that fits the counters:**
- **The arithmetic makes it certain.** The machine stands still for about
  64 ms (`guest.c:833-851` at `c67917b8`: `run_end()`, then the status line,
  then `on_status`). The queue holds at most 41 ms. So there is one dry-out
  per print.
- **One episode per print is exact by construction.** An episode is keyed by
  the tail hold's `seq` (J7; `am_pwm_dma_rpi4.c:454-465`). One dry-out is
  therefore exactly one episode.
- **G3-F1 is excluded where it could confound.** The windows [10, 15] and
  [15, 20] print `max_step_cck=93` (`:122`, `:128`), so they contain no
  Copper-held step, yet each adds one episode. In [5, 10], the only window
  with G3-F1 steps (`max_step_cck=68185`), exactly one episode was counted. A
  separate G3-F1 starvation would be a second tail `seq`, and a second
  count.
- **A delivery defect is excluded.**
  - D7 would have fallen back on any error, stall or failed re-fetch. Every
    line reads 0/0/0 and `fallback=none`.
  - `fifo_empty_seen=0` and `PWM_STA(end)=0x600` (no GAPO) show that the
    engine **looped in a hold**. A stalled engine would have emptied the FIFO
    (A1's own correction, `:412-418`).
- **The late-link steps (+1, +3, +3) are the recovery appends** after each
  dry-out.

### 2.2 A2.2(1) re-arms inside the print's starvation (B-1)

At the end of `ks_on_status` (A2.3, `:1034-1035`), the chain has been in
`H_tail` for 24-32 ms, and the ring is empty because the machine has not
stepped. Here is what happens next, in the shipped code:
1. **`window_open` → `am_pwm_dma_counters_reset`** sets `ep_seq` to
   `0xFFFFFFFF` (`am_pwm_dma_rpi4.c:151`). Its comment states the intent: "A
   hold in progress at the window's start is counted if it is seen inside the
   window".
2. **The next producer call** is the guest's closing `"\n"` (`guest.c:853`)
   or the first `DRAIN_EVERY`. It finds the engine in the self-linked tail
   hold, so `dma_hold_episodes` becomes 1 (`:462`) and `min_fresh` becomes 0
   (`:469`).
3. **The machine resumes**, and the governor catches up the print time.
   `guest.c:856-859` says so: the print time "is charged to the next window,
   whose governor catches it up".
4. **The first append's tail is the engine's hold**, so
   `dma_late_links` becomes 1 or more (`:500-507`).

**Executed (Appendix A).** The run uses the shipped
`am_pwm_dma_rpi4.c` at `c5a39504` and the unit's own simulated engine:
- window 1, clean: `holds=0 late=0 min_fresh=6`;
- after a 64 ms print and `counters_reset`: `holds=1 late=2 min_fresh=0`;
- the same with a 17 ms print and no re-arm: `holds=0 late=0 min_fresh=3`.

**A §7.3 point the repair must respect.** The dry-out is not an instrument
artefact. The counters counted a **real** starvation correctly: a 24-32 ms
R1 hold every 5 s, silent here only because Paula is silent. A2.2(1) would
measure around it, and A2.5 registers it as a residual. Historical Fidelity
and Architectural Correctness rank above Development Convenience, the only
thing the verbose in-run prints serve. That favours removing the stall in
the stage that causes it (R-a in §5).

### 2.3 What a status-boundary re-arm hides (C-1)

`window_open` (`am_audio_rpi4.c:615-629`) resets:
- `dma_errors`, `dma_stalls` and `dma_fallbacks` (through `counters_reset`);
- `fifo_empty_drains`, which is also R0449's printed field (J11);
- `max_drain_gap`;
- and it **reads and discards `PWM_STA`** (`:620`, `(void)`).

At a status boundary, therefore:
- **The print interval's BERR/WERR/RERR/GAPO are lost.** The snapshot's own
  read-and-clear (`:653`) happens before the prints, so no reading ever sees
  them.
- **A FIFO-empty event during the prints is never counted.**
- **A fallback during the prints disappears from the window's counters.** It
  stays visible only as `path=polled` and `fallback=<reason>` on the delivery
  line (J9), and D8.2 as written reads counters, not that line.

The UART TX wait is a producer call site by design (D7, R0453). Errors in
it are delivery errors.

### 2.4 G4T-A2 and A2.2(2)

- **The diagnosis is right.** The ratified clause counts a design-normal
  state, so no correct run can meet "does not increase".
- **The mechanism sentence is incomplete** (`:974-976`). `ring_short`
  counts **calls**. The scale reads about 545,000 per second of window
  (4,907,546 over about 9 s) and R-PO +pacing about 1,050 per second (38,808
  over about 37 s). Both runs are paced, so the stated steady-state mechanism
  cannot explain a ratio of about 520. Call density in the throttle wait and
  the queue's operating point do: the R-PO paced run starts over-full after
  the capacity run.
- **The definition matches the code.**
  - Free slots = N − 1 − `queued` (`am_pwm_dma_rpi4.c`: `queued_ahead`,
    `:82-85`; the slot rule, `:493-495`).
  - So "two or more free" means `queued` ≤ N − 3 = 5, one segment below D3's
    steady-state low of six.
- **Its claimed meaning is not established.** The clean scale reached
  `queued` = 5 (`min_fresh_segments=5`, `03:98`, `04:98`). The new counter
  can therefore read above zero on a clean run. It is a depth report, not
  proof of "production fell behind" (C-4).
- **Retiring the clause as binding is safe.** D8.2 (holds and late links = 0)
  and D8.4 (`min_fresh` ≥ 1) bind the audible consequence, and the new
  counter is diagnostic. This is a correction of a structurally unmeetable
  criterion, made before a re-read. It is not an excuse of boots 3-4. A2
  keeps boots 3-4's D8.5 as not passed, which is the right posture.
- **A2.4(c)'s ground is false.** A Copper-held step **fills** the ring. The
  model produces inside the step (ADR-0056 alternative (A), `:602-603`: "the
  model produces inside the step"). It is the **chain** that starves,
  because no producer call runs. After such a step the ring is full, so the
  new `ring_short` would not count G3-F1 at all.

### 2.5 G4T-A3 and A2.2(3)

- **The diagnosis is right.** "Within ±2 % (its reach)" can only be met: the
  clamp is the reach. Strictly, 1,311/65,536 = 2.0004 % (`am_audio_rpi4.h:79`),
  so "(its reach)" is what makes the clause vacuous (m-5).
- **The replacement is a tightening**, and its from-5 s origin is D8.5's own,
  pre-existing band origin. The discipline allows a criterion to be replaced
  with its reason before a new reading. But A2 calls it "a readable
  statement of" the old clause, and it is a new criterion (C-5).
- **The clamp value is wrong.** The lower clamp is 65,536 − 1,311 =
  **64,225** (`am_audio_rpi4.c:787-792`), not 64,226 (`:1022`).
- **The from-5 s pair is empty on every Kickstart window A2.2(1) defines.**
  A window lasts 5 s of Amiga time, less the caught-up print time in wall
  time (`guest.c:856-859`). A pair taken on the generic timer from 5 s after
  `window_open` therefore never opens. The clamp clause, if it applies on
  Kickstart, is **vacuous there**, and on the day R0457 froze to fix exactly
  that pattern.
- **The R-PO since-prime maximum of 66,847 has an identifiable cause.** That
  cause is a hypothesis, not evidence:
  - `am_audio_rpi4_reset_counters` does not reset the ring between the
    capacity run and the paced run (`main.c:1674-1682` at `c67917b8`);
  - the paced line reads `ring_dropped=280` (`04:146`).

  A2 should name it, so that the from-5 s origin is not read as chosen to
  skip an unexplained event.

### 2.6 Carry-over, acceptance, register, §28.3

- **D8.1, D8.3, D8.9 and D8.10 carry over soundly.** A2 changes no delivery
  code, and D8.3's 11,420 µs spans the Copper phase cumulatively.
- **D8.2 and D8.4 on the scale and R-PO carry over.** Their windows and code
  are unchanged. But the A2 images print them again, and those prints must be
  read too (m-6).
- **D8.6 does not carry over** under ratified A1.3 (`:898-903`): the Gate 5
  image inherits D8.6 only if its diff is A1's plus "integration edits
  outside the paced path". A2's diff is **on** the paced path: the append
  loop's `ring_short` branch runs millions of times per scale run, and
  `elastic_field` gains a timer read per field. A2 lists neither this
  conflict nor A1.3 among its amended passages (C-6).
- **The register is incomplete.** D9's residual "Waits longer than D3's
  interval" (`:559-562`) has the trigger "`dma_hold_episodes` or
  `dma_late_links` > 0 after the prime on any paced run". It **fired** on
  boot 3. A2.5 opens a near-duplicate row without recording the firing. No
  row exists for G4T-A1-A3 themselves, with owner R0454 and the re-read as
  trigger (C-7).
- **Passages touched but not listed** (`:940-943`):
  - D8's window paragraph (`:444-452`);
  - D8's PWM-flags paragraph (`:478-480`);
  - D8.3 as read on Kickstart;
  - A1.3's inheritance rule (`:898-903`);
  - D9's residual (`:559-562`);
  - outside the ADR, R0449's acceptance 7 note "`max_drain_gap_us` is
    informational (a running maximum since the stage start)"
    (`R0449_Kickstart_Cold_Start.md:229-230`), which A2.2(1)'s re-arm makes
    false through J11's shared fields (C-3, C-8).
- **§28.3.** Carrying A2 in R0454 is sound: the instrument is R0454's own,
  unfrozen and unvalidated, as with A1. A2.2(1) also changes the meaning of
  **R0449's** printed status figures and restates R0449's acceptance, and
  that cross-release effect is not dispositioned (C-3). Under R-a it
  disappears.

### 2.7 Citations and locators

Every locator A2 adds exists. Each carries its claim in substance:
- `gate4_target_boot3/4.md`;
- D8's `ring_short` definition, quoted verbatim;
- "does not increase after the prime", verbatim;
- "from 5 s after the prime", verbatim;
- "sampled at the run's end before any print", verbatim (`:475-476`);
- D8.4's 3.6;
- §11.1 and §28.3.

**No citation defect of the blocking class was found.** Three quotation-form
defects are recorded below. Each located source carries the claim, but not
the quoted words. They are held at CONDITION for that reason, stated here so
that the classification is visible:
1. R0449's acceptance 7 (`:1001-1002`). The source reads "does **not
   increase between the t=15 s status line and the last status line** (≥
   t=60 s)". The paraphrase drops the ≥ t=60 s bound that A2's "same
   condition" relies on (C-3).
2. "the controller settles within its reach" (`:1022-1023`), a composite of
   D8.5 (`:492-494`).
3. A2.4(d)'s "only when the cause is fully identified" (`:1062-1063`) is
   attributed to Francesco with no locator. The repository's record says
   something else: a one-time, recorded, motivated exception when the
   trigger is not a structural deficit, followed by a pre-declared rule with
   no further exceptions (`HISTORICAL_BOOT_MILESTONE_STATE.md:249`, "RULING
   2026-09-06"; ADR-0051 `:38-50`). The phrase occurs nowhere else in the
   repository (C-9).

## 3. Priority order (§7.3) and boundaries

- **Historical Fidelity.** No model effect. The prints' 24-32 ms R1 hold
  would be audible on any sounding stage. R-a removes it, while A2.2(1) only
  stops measuring it.
- **Architectural Correctness.** A2.2(1) fails to exclude the event it
  targets (B-1), and it opens an unobserved interval every 5 s (C-1). R-a
  keeps D8's ratified window.
- **Maintainability.** A2.2(1) gives one stage its own window semantic. R-a
  keeps one semantic for all stages.
- **Reproducibility.** The A1 images' source `c67917b8` is on no branch
  (m-7). Per-window readings would depend on print timing.
- **Performance and Convenience.** Negligible, and Convenience is the only
  gain of the verbose in-run prints.

**Boundaries.**
- §14.2-14.4, §15.6 and §16.2 are not touched: the change is HAL-only, and
  the counters stay owned by the audio device and the chain, through their
  own API.
- **§16.3 (No Hidden Coupling) is touched.** J11 shares `fifo_empty_drains`
  and `max_drain_gap` between R0449's status line and D8, so a D8 re-arm
  silently changes R0449's printed figures. A2 must declare this (C-3), or
  avoid it (R-a).

## 4. Does A2 need a new ADR (§7.5)?

No. Everything A2 changes is ratified ADR-0056 D8 text, and it creates no
new boundary. An amendment inside the open release is the correct vehicle.
This follows A1 and R0446's ADR-0054 A1, both raised at their own releases'
Gate 3 or 4.

## 5. Findings

### BLOCKING

**B-1 — A2.2(1)'s re-arm opens each window inside the print's starvation,
so every later Kickstart window fails D8.2 and D8.4 by construction.**

- **Where:** `docs/adr/0056-audio-dma-delivery.md:993-1006` and `:1034-1035`.
- **Evidence:** §2.2 and Appendix A.
- **Repair.** Choose one, state it as A2 revision 2, and add to Gate 3 a host
  case built on the unit's engine: a production stall longer than the queue,
  the chosen window mechanics, then recovery, asserting the pre-declared
  outcome. That case would have caught B-1.
  - **(R-a, recommended) Keep D8's ratified window on Kickstart, and fix the
    stage.**
    - Declare the Kickstart run end as the **t = 60 s status** (R0449
      acceptance 5's extent).
    - Snapshot there, and print the D8 lines once, after it.
    - Bound every in-run print by a derived budget:
      print time + the longest measured wait (11.4 ms) ≤ *f* × 4.6175 ms −
      one segment (D8.4's margin).
      - From *f* = 6 this gives about 11.7 ms, about 130 characters, where the
        status line alone is about 16.5 ms.
      - Alternatively, suppress in-run prints during the Copper phase
        (about 2-7 s; `max_step_cck` = 93 from t=15 s).
    - This is A2.4(a) reframed. Its rejection ground (`:1051-1053`, "leaves
      the window's definition wrong for any stage that prints") does not
      hold: only Kickstart prints inside a run, and the scale and R-PO print
      after their snapshots.
    - The whole run is observed, the Copper phase included. The ratified
      criterion is unchanged, and R0449's acceptance 7 and status figures
      stay cumulative.
  - **(R-b) Re-arm only after recovery,** as a re-prime 1 s of Amiga time
    after each status's prints (D8's own prime).
    - The error-class observations stay cumulative from the stage prime
      (C-1).
    - Disclosed cost: 1 s in every 5 unobserved, including 5-6 s of the
      Copper phase.
  - **Not recommended:** opening the window when the chain has recovered.
    That conditions the window on the quantity being measured.

### CONDITIONS

**C-1 — The error-class evidence of the print interval must not be erased**
(applies to any re-arm that survives B-1).
- **Where:** `:995-997`; `am_audio_rpi4.c:615-629` (`:620` discards
  `STA`).
- **Repair.**
  - D8.2 reads `fallback=none` and `path=dma` on every delivery line,
    whatever the window counters say.
  - `dma_errors`, `dma_stalls`, `dma_fallbacks` and `fifo_empty_seen` stay
    cumulative from the stage prime.
  - The `STA` value read at a status-boundary re-arm is kept, OR-ed into the
    next reading, or printed, never discarded.

**C-2 — The Kickstart reading's extent and window labels are undeclared.**
- **Where:** `:998-1000`, `:1038-1040`.
- **The problem.** "Every window from the t = 10 s line on" is ambiguous. If
  windows are labelled by the line that opens them, [5, 10] s is not read,
  and that is the window holding the end of the Copper phase. No end is
  declared. Boot 3's capture stops at t=20 s.
- **Repair.** Name the windows by their closing line. Read all of them
  through the t = 60 s line. Require the re-read's capture to reach at least
  t = 60 s.

**C-3 — R0449 acceptance 7: the restatement is not the same condition, and
R0449 is not frozen.**
- **Where:** `:1001-1003`, `:1073-1075`.
- **The problem.**
  - A per-window "0 from the t=15 s line on" either includes [10, 15] s,
    which is stricter, or excludes the print intervals, which is looser. It
    also drops "(≥ t=60 s)".
  - "The frozen R0449 acceptance 7" is wrong. R0449's Gate 5 is pending (state
    file `:74-75`, `:341`), and its acceptance was amended once, before any
    reading (`246fe66c`).
  - The J11 coupling makes R0449's `max_drain_gap_us` note false.
- **Repair.** Quote verbatim. State the exact relation, or under R-a drop the
  restatement, because nothing changes. Replace "frozen" with "pre-declared
  at Gate 1, amended 2026-09-11 before any reading". List the R0449
  status-line effect as blast radius, with its §28.3 disposition.

**C-4 — `ring_short`: the rejection of alternative (c) rests on a false
premise, and the new meaning is overstated.**
- **Where:** `:1056-1059`, `:1011-1012`, `:974-976`.
- **Repair.**
  - Replace (c)'s ground. G3-F1 starves the chain, not the ring (§2.4). The
    real ground is that clean runs reach two free slots (the scale's
    `min_fresh_segments=5`) and D8.2/D8.4 already bind the audible
    consequence.
  - Describe the new counter as a depth report that can read above zero on a
    clean scale.
  - Say that it counts calls, which explains the roughly 520× gap between
    stages.
  - Define it by `queued_ahead` ≤ N − 3, evaluated at the loop's break,
    after the call's appends.

**C-5 — The `rs_step` clause: wrong value, a vacuous window on Kickstart,
and an overstated label.**
- **Where:** `:1016-1023`.
- **Repair.**
  - Correct the lower clamp to **64,225**.
  - Declare on which stages the clamp clause binds. On Kickstart, state
    that it is not read, or give a readable form. An empty pair must print
    `none` and must never pass silently.
  - Call the clause a new pre-declared criterion that replaces a vacuous
    one.
  - Name the R-PO since-prime clamp's candidate cause (§2.5), as a
    hypothesis.
  - State why the from-5 s origin is on the generic timer while the prime is
    in Amiga time.

**C-6 — D8.6's carry-over contradicts ratified A1.3.**
- **Where:** `:1042-1045` against `:898-903`.
- **Repair.** Read D8.6 on `kernel8-r0454a2-rpo.img`, which the planned
  sitting runs anyway and which is the shipping configuration. Otherwise
  amend A1.3's inheritance rule explicitly and list it.

**C-7 — The register.**
- **Where:** `:1066-1072`; D9 `:559-562`.
- **Repair.**
  - Record that D9's "Waits longer than D3's interval" trigger fired on
    boot 3 (holds 3, late links 7 after the prime). Make A2.5's row its
    disposition, not a parallel row.
  - Add a row for G4T-A1-A3 (owner R0454, blocking Gate 5; trigger: the A2
    re-read).
  - Give each owner and trigger in the live register's form.

**C-8 — The amended-passages list is incomplete.**
- **Where:** `:940-943`.
- **Repair.** Add D8's window paragraph (`:444-452`), the PWM-flags
  paragraph (`:478-480`), D8.3 on Kickstart, A1.3 (`:898-903`, if C-6 goes
  that way) and D9's residual (`:559-562`). List the R0449 document passage
  as outside blast radius (C-3).

**C-9 — Quotation form (§2.7).**
- **Where:** `:1001-1002`, `:1022-1023`, `:1062-1063`.
- **Repair.**
  - Quote verbatim, or drop the quotation marks.
  - Locate A2.4(d)'s discipline to `HISTORICAL_BOOT_MILESTONE_STATE.md:249`
    and ADR-0051 `:38-50`, in the record's own terms.
  - Add the rule's second half: the A2 re-read is the pre-declared rule, and
    no further exception is admitted on it.

**C-10 — The re-read image's model composition relative to R0458 is
undeclared.** This arose on `main` after `f5fb2c71`.
- **Where:** `:1038-1045`; state file `:78-80` and the R0458 ledger row.
- **The problem.**
  - R0458's ADR-0027 A1 (PROPOSED) removes the Copper-held steps. Its
    demonstration's longest step is 248 CCK, and the hand appears at f212.
  - R0449's freeze now waits for R0458, and R0454 integrates after R0449.
  - A Kickstart image that carries it no longer contains G3-F1, the wait
    R0454 was built to carry. D8.3 ("through Kickstart's Copper phase") and
    D8.4's derivation would then read nothing on Kickstart.
- **Repair.**
  - Pre-declare the A2 Kickstart image's composition, with or without
    R0458.
  - If it carries R0458, state that D8.3 and D8.4 under G3-F1 rest on
    boot 3's reading, and why that reading carries over.
  - Derive R-a's print budget from the longest wait of the model the image
    actually carries.

### MINOR

- **m-1** (`:954-956`). 739 characters are 745 on the wire (CR per LF),
  64.7 ms. The stall is that figure less the UART TX FIFO's tail, plus one
  mailbox round-trip for the health query.
- **m-2** (`:964-966`). The polled status is about 190 characters (about
  16.5 ms), not about 230 (20 ms). Its counter is flat from t = 10 s: it rose
  142 → 214 in [5, 10] s. The same two statements recur in
  `gate4_target_boot3.md:37` and `:64-66`, which contradict each other.
- **m-3** (`:961-962`). A count is an integer: the derivation's 3.6 predicts
  3 or more, and the t=5 s window's own longest wait (10,189 µs) gives 3.8.
- **m-4** (`:1033`). `print_d8_line` hard-codes the label "D8 [prime, run
  end]" (`main.c:490`). Under any per-window reading the label is wrong, and
  it belongs in the Gate 3 scope.
- **m-5** (`:987-989`). The clamp is 2.0004 %: "(its reach)", not the
  numeral, is what makes the ratified clause vacuous.
- **m-6** (`:1042-1045`). State that every item the A2 images print again is
  read on them. A failure there is a failure: no selective carry-over.
- **m-7.** The A1 images' source `c67917b8` is on no branch
  (`git branch -a --contains` is empty) and can be pruned. Tag the A2 image
  source locally, or commit the integration diff under `docs/`.
- **m-8** (`:1038-1045`). Put D8.7 (the sides, by ear) on the same run sheet
  as the re-read, under the scarcest-resource rule.

## 6. Does anything send the release backward?

- **Not to Gate 0 or Gate 1.** R0454's scope and ADR-0056 D1-D7 stand.
- **A2 goes back to revision 2** before any image is built for it. B-1 would
  otherwise spend a target sitting on a predicted failure.
- **The Kickstart integration with R0449 is where the fix lands** under R-a.
  It already lives in R0454's integration notes, so no separate release is
  needed.

## 7. Francesco's decisions

1. **Nothing to ratify on this attempt.** A2 revision 1 is not recommended
   for ratification.
2. **At revision 2's ratification, the one real choice is B-1's repair:**
   - **(R-a, recommended) Keep the ratified window, and bound the Kickstart
     stage's in-run prints.** The criterion is unchanged, the whole run is
     observed, and the 24-32 ms hold every 5 s disappears.
   - **(R-b) A re-prime 1 s after each status.** Development stays more
     convenient, but 20 % of the run goes unobserved, including part of the
     Copper phase.
3. **No one-time exception is asked for** (A2.4(d) rejected, agreed). The
   A2 re-read should be recorded as the pre-declared rule, with no further
   exception on it.

---

## Appendix A — the review's scratch reproduction (B-1)

**Built from:** `release/r0454-audio-dma-delivery` at `c5a39504`, extracted
by `git archive` into the session scratchpad and deleted afterwards. Nothing
was committed.

**The harness.**
- It `#include`s the branch's `tests/host/test_pwm_dma_chain.c`: the shipped
  `am_pwm_dma_rpi4.c` and its adversarial simulated engine, with `CFG_CALM`.
- Its `main` is replaced.
- Configuration: N = 8, S = 256.
- It arms the chain, then prefills seven segments with 512 pairs left in the
  ring.
- **Steady state:** 8 words advanced and 8 pairs offered per call, with the
  ring beyond the chain capped at 512 pairs (the controller's role).
- **The prime:** `am_pwm_dma_counters_reset`.
- **A "print":** calls continue every 8 words, as in the UART TX spin, with no
  pairs offered, for `PRINT_MS` × 111 words.
- **Optionally, A2.2(1)'s re-arm:** `am_pwm_dma_counters_reset` again.
- **Then recovery:** 600 calls at 12 pairs per call (the governor's
  catch-up), then steady state.

**Output** (the second window's counters):

```
window 1 (steady, no print): holds=0 late=0 min_fresh=6 ring_short=0 stalls=0 errors=0
print 17 ms rearm=0: holds=0 late=0 min_fresh=3 ring_short=257 stalls=0 errors=0 viol=0
print 30 ms rearm=1: holds=0 late=2 min_fresh=0 ring_short=239 stalls=0 errors=0 viol=0
print 40 ms rearm=1: holds=1 late=2 min_fresh=0 ring_short=247 stalls=0 errors=0 viol=0
print 64 ms rearm=1: holds=1 late=2 min_fresh=0 ring_short=247 stalls=0 errors=0 viol=0
print 64 ms rearm=0: holds=1 late=2 min_fresh=0 ring_short=1049 stalls=0 errors=0 viol=0
```

**Reading.**
- With a print longer than the queue, the window re-armed after it reads
  exactly what boot 3's windows read: one episode, late links, and
  `min_fresh` = 0. The re-arm changes only `ring_short`.
- A print well inside the queue leaves the window clean.
- The simulated engine also advances at every port call. Its time scale is
  therefore faster than the nominal 111 words per ms: in the simulation, the
  chain empties before 30 ms. The **ordering** of the result is what
  transfers to the target, not its millisecond thresholds. On the target the
  budget is derived from D3 and D8.4 (B-1, R-a).
- There were no protocol violations, no stalls and no errors in any run.
