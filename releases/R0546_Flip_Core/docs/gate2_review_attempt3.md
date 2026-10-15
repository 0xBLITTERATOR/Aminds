# R0546 Flip Core - Gate 2 Architecture Review, attempt 3 (blind)

**Model in force: Opus** (Opus 5.5, `claude-opus-5-5`). Francesco's Q10 set it ("Q10 sì, ADR-0084, Opus"), and Gate 0 decided the rule-13 escalation once (`R0546_Flip_Core.md:23`). It is also the frontmatter default of `gate-architecture-review`. Configured effort: **high** (`~/.claude/settings.json`: `modelSettings."claude-opus-5-5".effortLevel = "high"`). The repository's `.claude/settings.json` sets neither a model nor an effort. The Machine Timing override is closed (CLAUDE.md) and does not apply. I observed no fallback.

**This is a recommendation for Francesco's approval, not a gate-pass** (Manifest, *Human and AI Collaboration*; Roadmap section 3).

**How "blind" was kept.** I read attempt 2's findings first, because judging whether they are resolved is part of the task. I then formed my reading of revision 3 from the sources, the code and my own runs and probes. Only after that did I read the prototype README's conclusions, the Release Document's "Gate 1 revision 3" section and the ADR's revision log. I did not treat the author's self-assessment as evidence.

**What was reviewed:** `main` at `eb7d6052`. Citation forms:
- `adr:n` is `docs/adr_0084.md` (rev 3);
- `spec:n` is `specs/flip_core.md`;
- `it:n` is `docs/a_q1_domande.md`;
- `rd:n` is `R0546_Flip_Core.md`;
- `proto/<file>:n` is a file in `docs/prototype/`.

Francesco's answers are normative and are not re-argued: "R0546: Q1 a; Q2 a; Q3 a; Q4 una release; Q5 sì; Q6 sì, foto; Q7 a; Q8 a; Q9 sì; Q10 sì, ADR-0084, Opus." Under Q4 the release is not split.

**What it was judged against:**
- Manifest v2.1 §4.4, §6.3-6.5, §7.2, §7.3, §7.5, §14.2-14.4, §15.6, §16.2-16.3, §17.2-17.3, §17.8, §28.3;
- ADR-0072 (Context 12, D6, Q4, Q7), ADR-0073 S5, ADR-0075 D5, ADR-0079 D2.3 and D3, ADR-0081 D2.4, D4 and D6.2, ADR-0082 D1, D3 and D11.4, ADR-0083 D1.7, D1.9, D2 and A4 (b);
- `src/hal/rpi4/`: `main.c` (R0510-B at `:1100-1225`, `gov_present_gated` `:1280-1297`, call sites `:1382, 1929-1943, 2034, 2314`), `am_fb_rpi4.c` (the mailbox transport `:95-121, 186-217` and the grant `:420-505`), `config.txt`, `CMakeLists.txt`;
- R0544's `build_hash_images.sh`;
- R0510's sitting reading and the state file's R0510 row.

Nothing in the repository was edited except this file. Nothing was committed or pushed. No ROM, ADF or firmware byte was used, and the board was not touched. The scratch tree `/home/francesco/projects/r0546-g2c-scratch/` was deleted, and nothing is left running.

## What I ran

| what | result |
|---|---|
| `docs/sources/verify_quotes.sh` | **ALL QUOTATIONS PRESENT (159 checks)** |
| `docs/sources/verify_quotes_gate1.sh` | **ALL QUOTATIONS PRESENT (275 checks)**. A grep shows that a passage exists, not that it carries the claim. I checked the claims that matter separately: ADR-0072 Context 12 is now cited correctly. |
| **P1, the explorer**: `run_matrix.sh` rebuilt from `p1_explore.c` in scratch, 3 jobs, 5 min 40 s | **all 46 outputs byte-identical** to `p1_out/*.out`. That covers 11 safe exhaustive runs, 5 unsafe, 14 mutant runs and 16 random runs. The bound forces reuse (6,297,521 of 7,303,876 states at N = 5, two stages). |
| **P1b, the timed model**: `p1_timed.py all` | **identical** to `p1_timed.out` |
| **P1c, the threads test**: `run_threads.sh` | the script now creates its output directory and runs. Safe configurations: 0 violations. Revision 2's hold under two stages: 3,158 (README: 2,974). Release at the reply: 4,425 and 5,709. ThreadSanitizer: 0. The runs are random, and the results match in kind. |
| **P4, the reading null model**: `p4_reading_null.py 200000` | **identical** to `p4_reading_null.out` |
| **P3, the worker scans**: `git archive 923f8588` (`git diff 923f8588 eb7d6052 -- src include tools third_party tests` is empty), the wiring patch, the five `smp_flip_*` files, `aarch64-none-elf-gcc` 15.2, `-DAMINDS_SMP=ON -DAMINDS_SMP_CORES=ON -DAMINDS_FLIP_CORE=ON` | builds clean. **F1-F8 and F10 PASS, and the 15 mutants each fail their own rule alone**, identical to `p3_flip_scan.out`. Frame `sub sp, sp, #0x280` = **640 bytes**. `fw_mbox` (0x90) is at `0x714bc0` and `fw_hist` (0xc80) at `0x714c50`. `check_den_worker.sh` passes on the image that holds both workers, and its `--selftest` passes. |
| **Reviewer probe 1** (`fage` against the beat): publications every 19,967 us (+ 0.5-2.5 ms delay, + jitter 0/2/6 ms), targets every 20,000 us, newest wins, the maximum of `fage` per 5 s window after `t` = 30 s | **the maximum `fage` reaches 20,032-20,043 us.** **19-25 of 46 windows have a maximum above 19,800 us.** `fage max + 200 us <= 20 ms` fails in 19-25 windows, and `fage max + 2,000 us <= 20 ms` fails in 25-35. (B1) |
| **Reviewer probe 2** (Phase A under O2 with a landing spread): D9.6-D9.7's reading rule applied to 20 steps. The firmware processes each post uniformly within [issue, issue + spread]. A photograph straddles a panel/camera update with probability q (0.3 / 0.7). | **the latch is not located** in 2-3 % (spread 100 us), 5-8 % (300 us), 11-17 % (600 us), 19-28 % (1 ms) and 31-41 % (1.8 ms) of sittings. A chance `band` (O4) appears in 0-4 %. With the latch phase held fixed, as it is in the repeat: **P(S5 after the one extra sitting) about 4 %, 8 % and 13 % at 0.3, 0.6 and 1 ms.** (B2) |

## 1. What is genuinely new (unchanged since attempt 1)

Gate 0's escalation is not re-litigated. The new architecture is:
- a second C worker on a secondary core, whose rules F1-F10 are the inverse of W1-W9;
- a peripheral (the property mailbox) that changes owner at run time;
- a lock-free single-producer/single-consumer publication protocol in the HAL;
- presentation scheduled from a prediction anchored by an undocumented firmware tag;
- the cut at the field marker inside `on_frame`;
- photographs of the screen used as evidence that sets numbers.

Revision 3 adds:
- a hold that is **independent of the outcome** (reply + 2P + m);
- a buffer count taken **from the firmware's grant** ({5, 6});
- a **periodic** calibration picture (Phase A) beside a statistical one (Phase B).

**No new CPU state**: F1 forbids every `msr`, and `DAIF` stays all 1.

## 2. Against the Priority Order (§7.3, v2.1; scanline determinism above it)

- **Scanline determinism (§4.4): untouched.** Core 2 reads a buffer index and the counter and writes a display offset. Core 0's cut reads `back` and the two log words ADR-0072 D6 permits. No process waits on the cells (D14.3, D15.4). I agree.
- **Historical Fidelity:**
  - Whole frames, one field per frame, are what the tube showed.
  - The cost is latency and cadence. Revision 3 misstates both:
    - the latency's maximum and average (B1);
    - the cadence cost of a grant of five (C2).
- **Architectural Correctness:**
  - The mechanism is sound and has now been reproduced three times: one owner per cell, one mailbox owner, presentation from published state, and a hold safe under one- and two-stage pipelines.
  - The defects are in the **decision rules around it**:
    - the latency check (B1);
    - the latch locator (B2);
    - the fallback (C1);
    - the outcome table's precedence (C3).
- **Performance:**
  - A third core spins (R-FLIP-POWER).
  - The health reading that watches it can go stale without any rule noticing (C4).
- **Maintainability:**
  - One hold mode now, which is a real simplification.
  - But the sitting machinery outlives its purpose (section 8).
- **Reproducibility:** the Oracle at ε = 0 is unaffected by construction (D15.3). The prototype is reproducible byte for byte.
- **Development Convenience** plays no role.

## 3. Boundaries touched

- **§14.2 Layer Responsibility:** HAL only. There is one new reader site of `field_lace`/`field_lof` (`ks_cut`), under ADR-0072 Q7 as Francesco reopened it (D6, D16.1).
- **§14.3 No Leakage:**
  - F9 polices includes and F10 polices data addresses. F10 now allow-lists `{fw_mbox, fw_hist}`, and both are reproduced.
  - F10 does not police the **alignment** of the DMA buffer (N1).
- **§14.4 HAL boundaries:** a new HAL component in `src/hal/rpi4/`. The mailbox's ownership moves inside the HAL. The claimed fallback to core 0's flip contradicts the ownership rule (C1).
- **§15.6 State Ownership:**
  - Sound, with one unnamed exception: `back`'s initial value is written by **core 0** (SPEC 3.3), while D4.2 names core 2 as its only writer.
  - Core 2 has no specified way to learn the on-screen index (N2).
- **§16.2 Component Isolation:** F1-F10 and the unchanged Denise scan, reproduced.
- **§16.3 No Hidden Coupling:**
  - The hold's coupling to the firmware's pipeline depth is now stated (AR1, AR2, R-FLIP-HOLD).
  - The coupling of F5's throttle reading to core 2's health query is not stated (C4).
- **§17.3:** the cells are not a synchronisation point (D14.3). Correct.

## 4. Does it need an ADR (§7.5)?

**Yes, ADR-0084.** The reasons of attempts 1 and 2 stand:
- a placement (ADR-0079 D1.5);
- amendments of ADR-0074 D8.1-D8.2 and ADR-0075 D5 (row 3a);
- annotations of ADR-0079 D3 W1;
- the reopening of ADR-0072 Q7;
- the formal amendment of ADR-0072 Q4 (ADR-0083 A3 (a)).

The five §7.5 parts are present.

**Alternatives** 13-17, 19 and 20 are *previous revisions of this draft*, not design alternatives. They belong in the revision log (section 8).

**Amends rows:**
- 3a (ADR-0075 D5), 9 (CD7) and 11 (ADR-0083 D1.7) are now named. This resolves attempt 2's C6 and C8.
- One rule is still bent without a row: ADR-0079 D2.3's "one writer" for `back`'s initial value (N2).

## 5. Attempt 2's findings, one by one

| finding | verdict | evidence / residue |
|---|---|---|
| **B1** sitting (a) undecidable in O2 (moving seam; unreadable steps; chance agreement; Phase II's `mixed`; nominal spacing; one row per photograph; VA3 against S2; no repeat bound) | **Resolved as stated; a new defect of the same class remains** | Phase A is periodic, so the moving seam is gone (my analysis agrees, `adr:118`). P4 computes Phase B's chance and is reproduced. The other items are resolved as stated: "agree" is a range; there is a list of seams per photograph; the printed spacing is used; S2 is reachable; there is one extra sitting. **However, at the run's edge steps the picture is not periodic, and the locator's run-length rule ignores this: B2 (new).** |
| **B2** H1 not safe under a two-stage pipeline | **Resolved** | AR2 is named, the hold is reply + 2P + m with one definition, and the explorer models one and two stages. I reproduced 0 violations safe and 23,461 / 478,869 / 862,479 unsafe. A-Q6 puts the choice to him, and "sicuro sempre" is withdrawn. N18 offers a simpler statement. |
| **C1** wrap-burst premise; count rule | **Resolved**, with a new cost misstatement | No bursts; N = the largest granted in {5, 6}. **The N = 5 cost is quoted as `cdrop` only (C2).** |
| **C2** measure the publication phase; A-Q4 with the finale | **Resolved** | The measurement boot is added (D9.8) and A-Q4 is restated. The residue is N7, N9 and N10. |
| **C3** *J* uses `frt` max | **Resolved** | `adr:161`. Its consequence for O1 is not stated (N3). |
| **C4** latency per branch; `fage` a lower bound; unlocated latch | **Resolved in form; the check is unsatisfiable** | B1 (new). |
| **C5** outcome table | **Mostly resolved** | (a) the worst title decides; (b) the rows are ordered; (d) a throttle event on an F boot is a STOP; (e) the speedup verdict is reported. **Residue: V-rule failures are classified both hard and invalid; row 5 contradicts F2's "not a STOP" (C3).** |
| **C6** ADR-0083 D1.7 named; H under one name | **Resolved** | Amends row 11 and `spec:208` are correct. The recipe's `-DAMINDS_IMAGE_NAME` makes the same-name build possible. |
| **C7** thresholds | **Mostly resolved** | *b_min*, the clamp, the 2,300 us flag and the ranges are gone; sigma's range has a basis; `fstall` is 50 with arithmetic. **Residue (N5):** "a quarter of *b*" (named in C7 (a)) still has no basis, and neither do the 20 us floor of *L_late*, *delta*'s + 1 ms, *e_fit*'s factor of two, and the re-anchor multipliers 4 and 12. |
| **C8** A-Q1 omissions | **The named ones are resolved; new omissions** | CD7, row 3a and D1.7 are listed. The new omissions are in section 7. |
| **C9** `fw_hist`; F10; the stack | **Resolved** | Reproduced: 640 bytes, F10 PASS, 3,200 bytes in `.bss`. The residue is N1. |
| **C10** `#ifndef` around the definitions | **Resolved in the ADR; the SPEC still says the old text** | `adr:112` is right. **`spec:37` ("their call sites only") and `spec:263` ("three call sites"; "Untouched") contradict it (C5).** I checked identity by construction: there is no `__LINE__`, `__FILE__` or `__DATE__` in `src/hal/rpi4`, and no `-g` in the board flags. So added `#ifndef` lines do not move OFF bytes. |
| N1 echo | resolved | R0447's log shows `yoff=313` echoed for a non-zero request (`releases/R0447_Audio_Rate_Match/tests/target/04-R0447_target.log:9`), which supports echo = request. Cite it. |
| N2 on-screen buffer | **partly resolved** | Core 0 reads it from the driver, but no `ctl` field carries it to core 2 (N2). |
| N3 predicate | resolved | `adr:111`. |
| N4 identity rows | resolved | `adr:242`. |
| N5 hash compaction | resolved | 4.9 x 10^-6 [computed, agrees]. |
| N6 threads hold, `mkdir` | resolved | reproduced |
| N7 O2 budget a sanity bound | resolved | |
| N8 wrapping adjacency | resolved | |
| N9 S2 names H_guard | resolved | |
| N10 `tools/` | resolved | |
| N11 `fage` mean/max | resolved | |
| N12 `dsb sy` | resolved | `am_fb_rpi4.c:183` |
| N13 `VSYNC_PROBE` | resolved | |
| N14 Release Document | **mostly** | `rd:33` is fixed. `rd:14` still says "if Q2 is yes" (N16). |
| N15 `MUT_BUSY_LATE` | resolved | `adr:75` |

## 6. Findings

### BLOCKING

**B1 - The latency check of F2 cannot be met, so sitting (b) cannot PASS. It is also built on a wrong latency model.** (`adr:196` F2, `adr:209` row 7, `adr:221` D13, `adr:100` `fage`; `spec:109`, `spec:229`; `it:57` (xlviii))

*The arithmetic.*
- F2 requires, in every 5 s window, "`fage` max + *w* at most 20 ms", where *w* is `frt` max in O1 and *g* = *J* + 1.5 ms in O2.
- `fage` is publication to issue. With newest-wins and the beat (19,967 us against 20,000 us, which the ADR itself states, `adr:331`), a publication that arrives just after core 2's look at target *T_k* waits until *T_{k+1}*. Its `fage` is therefore about P plus the issue skew.
- My probe gives a maximum `fage` of **20,032-20,043 us**, with 19-25 of 46 windows above 19,800 us. **`fage` max alone already exceeds 20 ms in about half the windows, before *w* is added.**
- F2 fails in every capture. Row 7 makes that a PARTIAL. **Row 9 (PASS) is unreachable by construction.**

*The model behind it is wrong in two ways.*
1. **The maximum.** The extra latency against today's immediate flip is bounded by P + *w*, not by P.
   - In O1 it is the wait to the next target plus the application delay, so up to P + `frt`.
   - Q5's "at most one (20 ms)" was an approximation that the ADR turned into a hard check.
2. **The average in O2.** Under a latched offset, today's immediate flip *also* waits for the latch.
   - With *phi* placed *g* before the latch, the flip core shows a field at the same latch as today unless the publication falls within *g* of the latch. In that case it shows it one period later.
   - The extra latency in O2 is therefore about *g* (a few ms) on average and P at most. D13's "on average half a period (10 ms) later" is O1's figure.
   - The Italian page repeats the 10 ms (`it:12`, A-Q1 (xlviii)).

*Why it is blocking.* The declared pass rule (Q6's structure, "dichiarata prima") cannot produce a pass. A Gate 3 built to this rule would reach sitting (b) and report PARTIAL whatever the picture showed. This is the same class as attempt 2's B1: a declared rule that cannot decide its best case.

*Required fix (Gate 1):*
- Restate D13 per branch:
  - O1: average about P/2, maximum P + `frt` max;
  - O2: average about *g*, maximum about P (relative to today);
  - say plainly that the maximum slightly exceeds Q5's "20 ms" (question F-1).
- Replace F2's latency clause with something the schedule can meet. Either:
  - (i) **record it, do not judge it**: print `fage` mean and max per window and per title, with the branch's *w*; or
  - (ii) a schedule check that does not depend on the beat: `fage` max <= P + *L_late* (core 2 never misses a target with a publication waiting).
- Remove "the latency check failing" from row 7, or re-express it as (ii).
- Correct `it:12` and (xlviii).

**B2 - The O2 latch locator ignores the landing jitter. The best outcome then stops with a probability of several percent, and the one extra sitting cannot rescue it, because the repeat sees the same physics.** (`adr:126` O2, `adr:154` O2 row, `adr:164` locator, `adr:137` and `adr:144` D10/S5, `adr:188` counts, `adr:269` "needs no statistics"; `spec:177`)

*The physics.*
- In Phase A under O2 a frame shows A if and only if the latch falls between the processing of the A post and the processing of the B post.
- The processing instant varies within [issue, reply] from frame to frame. This is exactly C3's model, which revision 3 adopted for *J*.
- At a step whose post lands within that spread of the latch, consecutive frames alternate A and B irregularly. **The picture is then not periodic.** The panel and the camera make their moving seam again, and the ADR's claim that a photograph "shows the same picture whatever its exposure ... or timing" (`adr:118`) fails at exactly those steps.

*What the rule does with it.*
- **(a) The run shrinks.** The latch is "located iff the A steps form one run of *r* or *r* + 1 consecutive steps" (`adr:164`; *r* = 2 for the nominal 2 ms).
  - The two boundaries of the A window are exactly *r* ms apart, which is commensurate with the 1 ms grid. So whenever one A step lies within the spread of a boundary, the pure-A run is *r* - 1 = 1 step.
  - The latch is then unlocated. That triggers the one extra sitting and then S5 (`adr:144`).
  - The repeat has the same latch phase against the tag anchor, so it fails again with the same probability.
- **(b) A chance `band`.** At such a step two of three photographs may each carry a moving seam within 32 rows of each other and of the same type. The step then reads `band`, and O2 requires "no `band` at any step", so the result is O4 and S5 with no repeat.

*The reviewer's probe* (rules as written, spread uniform, q the chance that a photograph straddles an update):

| landing spread | P(unlocated) | P(O4: chance `band` or stray `mixed`) | P(S5 after the repeat), latch phase fixed |
|---|---|---|---|
| 100 us | 2-3 % | 0-0.1 % | - |
| 300 us | 5-8 % | 0.1-0.6 % | about 4 % |
| 600 us | 11-17 % | 0.3-1.4 % | about 8 % |
| 1,000 us | 19-28 % | 0.5-2.6 % | about 13 % |
| 1,800 us | 31-41 % | 3-11 % | - |

The landing spread is unknown: `frt` alone has never been measured (G0 section 8, item 6). The ADR calls O2 "the best outcome, never a stop" (`adr:154`), and the state file's R0510 evidence makes O2 a strong prior (the stationary band). P4 computes the chances for Phase B and for an accidental O1 line, but **not for this path**.

*It is also a stop the product does not need.*
- After revision 3's own B2 fix the hold does not depend on the outcome.
- In O2 *phi* affects **latency only**: tearing is cured at any *phi*. A latch known to within 2-3 ms instead of 1 ms costs at most about 2 ms of average latency.
- So "unlocated" has no correctness consequence that justifies a stop.

*Required fix (Gate 1):*
- At a step adjacent to an A step, classify any non-whole result (`band` or `mixed`) as `mixed`. Let `band` refute O2 only away from the A run.
- Locate the latch from the **A region**: the A steps plus their adjacent `mixed` steps, of length 1 to *r* + 2.
- Place *phi* before the region's earliest possible latch, with the region's uncertainty added to the margin. Restate *g* and the latency accordingly (B1).
- Keep S5 only for "no A step and no `mixed` step at all" (a firmware that never shows A), which is a genuine O4.
- Compute the residual chances of this path as P4 does for Phase B, and state them in D9.7 and on the Italian page.
- Withdraw "needs no statistics" (`adr:269`) and the "whatever its timing" claim for the edge steps.

### CONDITIONS (to be met in the revision, before A-Q1 goes to Francesco)

**C1 - The "fallback to the immediate flip" cannot exist in a flip image. A refusal after the start freezes the picture, and the shipped image would inherit that.** (`adr:61` D4.1, `adr:82` D5.2, `adr:83` D5.3, `adr:52-55` D3.2-D3.5; `spec:108`, `spec:123` M3; `am_fb_rpi4.c:452-459`)
- D4.1 (grant below five), D5.2 (anchor refused) and D5.3 (three bad re-anchors) all say the image "falls back to the immediate flip" or "runs on today's immediate flip with two buffers". This is contradicted on two counts:
  - **M3 requires** that in the flip image's preprocessor view "the flip ... [is] called from no function reachable from `ks_field` ..." So `am_fb_rpi4_flip` is not on core 0's run path at all.
  - **After `fc_start`, `g_fb_mbox_closed` = 1**, so any core-0 mailbox call prints `WARNING flip-mbox` and returns.
- What would actually happen:
  - after an anchor or re-anchor refusal, **core 2 stops and the picture freezes** while the machine and the audio run on;
  - after a grant below five, either core 0 has no flip path (if `fc_start` still runs) or an unspecified one.
- **After the freeze this is a field failure mode of the shipped default**: three re-anchors in a row outside [19.5, 20.5] ms freeze the picture for the rest of the session.
- Separately: if the firmware refuses the 3,072-row **allocation** itself (`am_fb_rpi4_init` returns 2 when both attempts fail), there is no framebuffer at all. Today's request is 1,024 rows. Nothing re-requests.
- *Required fix:*
  - specify the real behaviour per case:
    - before `fc_start`, a grant below five (or a refused allocation) re-requests 1,024 rows and runs the OFF path's immediate flip, which then must remain compiled and reachable, guarded by a run-time word, with M3 restated to match;
    - after `fc_start`, a refused re-anchor keeps flipping on the last good period and prints `WARNING flip-anchor` (in O2 a stale period costs latency, not tearing), rather than stopping core 2. Alternatively, a second, specified and proven hand-back of the mailbox;
  - add the residue to R-FLIP-FIRMWARE.

**C2 - The cost of a grant of five is understated by about half. A grant of five makes a PARTIAL the likely outcome, and Francesco is not told.** (`adr:61` D4.1, `adr:277` Consequences, `adr:331` A-Q4, `adr:335` A-Q6; `it:12`, `it:87`, `it:113`; `proto/p1_timed.out:13, 30-31, 39-40`)
- The ADR and the Italian page quote N = 5 as "drop 421-945 (3.3-7.4 %)" and "3-7 % more" than six. That is `cdrop` alone.
- A field dropped at the cut leaves core 2 nothing new at the next target, so it is paired with a repeat. Table C (the beat, O1/O2, N = 5) gives `cdrop` 692 + `fdrop` 185 + `frep` 856 = **1,733 of 12,800 fields (13.5 %)**, against **439 (3.4 %)** at N = 6.
- Table B at a phase-locked publication gives **500 drops and 501 repeats in 2,000 periods (25 % each)** at N = 5. The beat lingers about 0.6 s per millisecond of phase, so such stretches recur every 12 s.
- On the strobing finale each pair is a flash. Row 8 (stutter seen: PARTIAL) is then the expected outcome at N = 5.
- *Required fix:* quote the N = 5 figures as `cdrop` + `fdrop` + `frep` in D4.1, Consequences, A-Q4, A-Q6 and the Italian page. State that a grant of five probably ends in row 8. Put question F-3 to him.

**C3 - The outcome table still classifies the same failure two ways.** (`adr:203` row 1, `adr:212`, `adr:196` F2, `adr:207` row 5; `spec:229`, `spec:237`)
- Row 1 makes "F5 failing (R0543's validity rules V1-V4, V6-V8 ...)" a **hard STOP, never repeated**.
- The closing paragraph makes "capture damage, a wrong diskette" an **invalid boot, repeated**. These are V1 (complete to the stop) and V6 (equal `disk=`) failures.
- R0543's own sitting repeated a wrong-disk pair as invalid (state file, R0543 row). Under row 1 it would have been a STOP.
- F2 says the latency check's failure "is a PARTIAL ... not a STOP". Yet row 5 ("an instrument failure (F1-F3, F6) and tearing not gone: STOP") catches it first whenever tearing is "less".
- `firmware_same: no` (`spec:237`) maps to no row. A firmware change voids sitting (a)'s numbers (R-FLIP-FIRMWARE).
- *Required fix:*
  - one precedence sentence: V-rule failures caused by capture damage, the wrong diskette, or a throttle event on S/H are invalid; every other V-rule failure is hard;
  - state F2's class against row 5, or remove the clause per B1;
  - map `firmware_same: no` (invalid, and R-FLIP-FIRMWARE's trigger);
  - bound the repeats of invalid boots at (b), as (a) is bounded.

**C4 - The throttle reading that F5 and R-FLIP-POWER rely on can go stale silently.** (`adr:56` D3.6, `adr:199` F5, `adr:313` R-FLIP-POWER; `proto/smp_flip_worker_main.c:197-204`)
- In flip images `throttled=` comes from core 2's health query, which runs only between targets when the next one is more than H_guard away.
- If the query fails or never finds a window, the cell keeps its last values (the prototype updates `tread` only on success), and `hage_ms` grows.
- No rule reads `hage_ms`. F5's "`throttled` = 0 on every F boot", which revision 3 promoted to a hard STOP, then reads a stale zero.
- *Required fix:* F5 (and FG4) require `hage_ms` <= 2 x the health period in every window after `t` = 30 s. A stale reading makes the boot's throttle reading **undetermined**, mapped to a row. The SPEC's worker publishes a failure count.

**C5 - The SPEC still carries revision 2's text where the ADR changed. Gate 3 works from the SPEC.** (Manifest 11.1: the ADR wins, but the conflict must not reach Gate 3)
- `spec:37`: "R0510-B's dormant functions (their call sites only, under `#ifndef AM_CORES_FLIP`)". `spec:263`: "Untouched ... its three call sites". Both contradict D8.6 (the definitions are wrapped; there are two call sites).
- `spec:20` (A2) says "the three options"; there are four.
- `spec:255` says "rows for refusals 14-20"; there are 21.
- `spec:214` and `spec:267` (13.11) run `check_den_worker.sh` and "W1-W9" on the **calibration** ELF. That image has no Denise worker (`AMINDS_SMP_CORES` is refused with `AMINDS_FLIP_CAL`), and `check_den_worker.sh` has no kind for it. The F7 census "must equal ADR-0081 D4 rule 7's list" also differs there (no `dw_loop` `ldaxr`).
- The prototype's Phase B steps are 10 s (`proto/smp_flip_worker_main.c:228`); the ADR says 12. Its B post is timed from the target, not from the A issue (`:238`). It is shape-only, but the SPEC must not cite it as "carrying all of it" (`spec:106`).
- *Required fix:* make the SPEC agree with the ADR on each point. Define the calibration ELF's scan set (F1-F10 and an exclusive census of its own).

**C6 - A-Q1 and the Italian page omit or misstate things he is asked to ratify** (section 7 lists them). The ones that bear on a decision of his:
- the latency (B1);
- the cost of five (C2);
- the Phase B residue at *v* below one half, and the ambiguity path's likely S5 (N20). The Italian page gives only the comforting figures (`it:11`);
- the fallback behaviour (C1);
- `back`'s initial writer (N2).

### NOTES

- **N1** `fw_mbox` is `aligned(16)`, 144 bytes (`proto/smp_flip_worker_main.c:25`). Core 2's `dc civac` covers whole 64-byte lines, and other cores write concurrently. If another core's object shares a line, a clean of that core's dirty copy can overwrite the VideoCore's reply in RAM.
  - In the scratch link `fw_mbox` happens to start on a line boundary right after `g_smp_stack` (`0x714bc0`) and ends in `fw_hist`'s line (core 2 only). That is luck of layout.
  - Require `aligned(64)` and a size that is a multiple of 64, and check it in F10 or with a `_Static_assert`.
  - Core 0's `g_mbox` has the same alignment, but no other core writes near it during its calls.
- **N2**
  - SPEC 3.3 has **core 0** write `back` = pack(0, 1 << s0) before `ctl.start`. That is necessary (otherwise core 0's first cut could pick the shown buffer during the 240 ms anchor), but it is an unnamed exception to "one writer" (D4.2, ADR-0079 D2.3).
  - `ctl` has no field for s0, and the prototype hardcodes `cur = 0` and `busy = 1` (`:173-175`).
  - Name the initialisation exception (writes before the release-store of `start` only), and give core 2 s0 (a `ctl.shown` field, or one acquire load of `back` after `start`).
- **N3** In O1, *J* >= `frt` max (C3's correct formula), and *U* = 20,000 - 512,000/sigma is about 0.8 ms if the 512 rows are scaled to the 720p50 height. So **O1 proceeds only if `frt` max is below about 0.8 ms**. `frt` alone has never been measured (the 1,846 us figure is clean plus mailbox).
  - Also, a landing spread above ρ/sigma (about 0.6 ms) defeats the 90 % fit and reads O4/S5 instead of S3: a mislabelled stop.
  - Say both in D11, so that an O1 stop is expected and named correctly.
- **N4** "At least 24 edges" makes O1 undecidable for sigma above about 42 rows/ms (*U* >= 8 ms: half the edges in the blank), which lies inside the searched [25.6, 60]. Express the count relative to the edges the fitted line predicts visible.
- **N5** §6.4 residue (C7's): "a quarter of *b*" for the drift (`adr:83`; F3 allows `fanc` up to *b*/2, so this is inconsistent); *L_late*'s floor of 20 us (`adr:178`); *delta*'s + 1 ms; *e_fit*'s "twice the standard error"; the re-anchor schedule *n_1*, 4 *n_1*, 12 *n_1*. Each needs a basis or a [proposal] grade with a reason.
- **N6** `fskip`'s long-run cost is 1/(12 *n_1*), and *n_1* >= 1 has no floor. A small-*b* O1 (say *b* = 20 us, *d* = 0.4 us a field) gives *n_1* = 12, and then a repeat every 144 fields. With *n_1* = 1 it is 8 % of the fields. No rule reads it, and S3 fires only at *b* <= 0. State the cost, or tie a floor to a stated cadence budget.
- **N7** VA1 makes the measurement boot's capture a validity condition of the calibration (`adr:135`). An M-boot failure, which would be a Part A bug, consumes the one extra sitting. Decouple it: an M failure is a Gate 3 finding, and M is re-run, for example at the start of sitting (b).
- **N8** The M and calibration images need `H_guard`, *L_late*, *delta* and *n_1* before annotation A-1. The SPEC gives placeholders for *delta* (2 ms) and *n_1* (100) only (`spec:110`, `spec:127`). State all of them.
- **N9** "The figures go into A-Q4's evidence" (`adr:130`): A-Q4 is answered with A-Q1, before the measurement exists. Write "into run sheet (b)".
- **N10** The finale's repeat/drop fraction in the M boot (`spec:194`) depends on the beat's phase and on *phi* (0 there, calibrated at (b)), so the F boot's finale can differ. Print the whole-run rate beside it and say why they may differ.
- **N11** In Phase A, say whether the B post counts as a "target" for `H_guard`. If not, the 1 s health query can delay B and change one frame a second. That is harmless to the step rule but non-periodic, contrary to `adr:118`.
- **N12** *r* is "the printed median spacing in whole milliseconds": give the rounding rule.
- **N13** `am_fb_rpi4_init` falls back to the *requested* virtual height when the firmware's readback is 0 (`am_fb_rpi4.c:505-506`). With 3,072 requested, that would assume six buffers ungranted. Require a non-zero readback for N.
- **N14** The product computes N at run time from the grant, while A-1 sets "N from the grant" by step 0's echoes. If step 0 shows y = 2,560 not honoured despite the grant, the product would still use six and hit `fmis`. Compile A-1's N as an upper bound.
- **N15** The teardown does not reopen core 0's mailbox. A later mailbox call on core 0 prints `WARNING flip-mbox` (FG6 expects it). Sittings end by power-off, so state that this is the intended behaviour.
- **N16** `rd:14` still says "if Q2 is yes".
- **N17** P4's Phase A union bound (10^-14 to 10^-33) answers a question that cannot arise: no physical null produces 24 random edges. The real Phase A risks are B2's (O2) and N3's (O1, power). Replace it with those.
- **N18** AR1 and AR2 can be stated as one condition: "the display has switched away from X by *t_reply* + 2P". That condition covers the case of a reply before the processing with the processing at the next vsync and one latch. It is the only fact the hold uses, and it simplifies R-FLIP-HOLD.
- **N19** The Alternatives list mixes design alternatives with superseded revisions (13-17, 19, 20). Move the latter to the revision log (section 8).
- **N20** Phase B's residue is stated only as "*v* = 0.5: 6 % read as O2" (`adr:127`). At *v* = 0.5 the dominant result is *ambiguous* (about 62 %). The repeat then leads to S5 with about (0.62)^2, roughly 38 %. Say so, and put the residue on the Italian page.

## 7. A-Q1's completeness: what it still omits or misframes

Checked against `adr:325` and `it:41-59`:

1. **The latency maximum** (P + *w*, above "20 ms") and **O2's average** (about *g*, not 10 ms) (B1). (xlviii) and section 0 say 10 ms.
2. **The O2 locator's failure path** and its probability (B2). It is new, and absent.
3. **The N = 5 cost as `cdrop` + `fdrop` + `frep`** (C2). (xiii) and A-Q6 (b) say "3-7 %".
4. **The fallback behaviour** on a refusal, before and after `fc_start`, and the shipped image's frozen-picture mode (C1). (xiii) says "si rifiuta" with no consequence.
5. **`back`'s initial value written by core 0**: an exception to ADR-0079 D2.3 (N2).
6. **`hage_ms` as a condition of F5's throttle reading** (C4, once added).
7. **VA1's inclusion of the measurement boot** (N7). (xli) lists VA1 without it.
8. **The re-anchor schedule (*n_1*, 4 *n_1*, 12 *n_1*) and its `fskip` cost** (N6). (xx) gives *n_1* only.
9. ***L_late*'s 20 us floor** (N5).
10. **The Phase B residue** (*v* < 0.5) and the ambiguity's likely S5 (N20). The Italian page has none of it.
11. **The calibration ELF's scan set** (C5).
12. Misframed: section 0 item 1 (`it:11`) presents Phase B's 1.5 x 10^-5 and Phase A's 10^-13 as "the probability of a false result". The probable errors are the ambiguity (0.35-12 %), the residue (N20) and B2's path.

## 8. Smallest Correct Change (§6.5) and the ADR's size

**The size.** About 124 KB (`wc -c` 124,854), against Q10's "short (D1-D11)". The header discloses this (`adr:7`). For comparison, ratified ADRs of this milestone run 98-231 KB (ADR-0075 98 KB, ADR-0079 156 KB, ADR-0081 231 KB). **Size alone is not the defect. What the size is spent on is.**

**What is owed, and should stay** (roughly 65-75 KB):
- the worker and F1-F10;
- the mailbox ownership;
- the cells, hold and proofs (D4);
- the schedule;
- the cut and its Q7 reopening;
- the instrument;
- options, refusals, the computed default and the freeze proofs (D8, D16);
- sitting (b) with R0544's folded acceptance (D12);
- the ADR-0072 Q4 amendment;
- liveness and ε = 0;
- the Amends table, the Register and A-Q1.

**What is not justified by correctness, with concrete removals that keep it:**

| # | removal | why correctness survives | size (approx.) |
|---|---|---|---|
| R1 | **Phase B** (D9.2 second bullet, D9.5's tap protocol, D9.7's O3 cluster rule, P4's Phase B, the ambiguity repeat, A-Q3's options (b)/(c), most of R-FLIP-CAMERA) | Since the hold is outcome-independent, Phase B only lets O3 stop at (a) instead of at (b). In O3 the product is safe (the switch is within one period: inside the hold), and F7 "as before / less" stops it at (b). The cost is one sitting (b), only in O3. **It changes where O3 is caught, so it is question F-2.** | ~8-10 KB + SPEC 9.3 part + 40 photographs |
| R2 | **The exact latch locator and "unlocated: S5"** | In O2, *phi* is latency only (B2). A robust *phi* from the A region is correct and simpler. | ~1.5 KB, and B2's fix shrinks |
| R3 | **The derived latency clause of F2 and D13's per-branch formula** | Record mean and max (B1 (i)). The schedule check (ii) is one line. | ~1 KB |
| R4 | **P4's Phase A union bound** (N17) | It answers no physical question. | ~1 KB |
| R5 | **The refinement sitting (a2), `AMINDS_FLIP_CAL_CENTER_US`, refusal (21), SPEC 9.5, commit A6** | With *U* about 0.8 ms and *J* >= `frt` max (N3), the window "(*U* - *J*)/2 > 0 but *e_fit* brings *b* <= 0" is very narrow. Without it, S3 (Q4's stop) fires slightly earlier in that window. The cost is a marginal O1 that might have proceeded. I offer it; I do not require it. | ~2 KB + one option |
| R6 | **Review-response narrative inside the decisions** (66 parenthetical citations of G2a/G2b, "revision 2 said X" sentences) and **Alternatives 13-17, 19, 20** | A decision record states the decision. The history is in git (`107155c8`, `830e0e0e`) and in the revision log. | ~12-15 KB |
| R7 | **The "Size, said once" paragraph and duplicated basis prose** between D11's table and D9.7 | No content is lost. | ~2 KB |

With R1-R7 the ADR falls to about 90 KB. **More important than the bytes:**
- R1-R3 remove three of the four rule clusters in which this review and attempt 2 found blocking defects;
- every one of them sits in the machinery around the mechanism, not in the mechanism.

**Splitting the release** would reverse Q4 ("una release"). I do not recommend it.

## 9. The points asked, answered briefly

1. **Phase A's static picture.** It is periodic wherever the two posts land clear of the latch (and in O1 always). **It is not periodic at the A run's edge steps under O2** (B2) or under a queueing firmware. A queueing firmware would read O4 and stop, which is a correct stop, but it should be named in D9.2. **The line fit is decidable** for a landing spread below about ρ/sigma and sigma below about 42 rows/ms. Above those it is not (N3, N4), and the stops are mislabelled, not wrong.
2. **Phase B, ρ, the null model and the residue.** ρ is fixed before reading. "Agree" is a range. P4 is reproduced, and its arithmetic is right *for its model*. The model assumes point-like seams at uniform rows. A real moving seam is a gradient whose position depends on exposure and readout, and the rule does not say how a gradient becomes a "row" ([unverified], R-FLIP-CAMERA). The residue below *v* = 0.5 is stated, but incompletely (N20). Errors there cost sittings, not safety, which is why R1 is open.
3. **Hold reply + 2P + 1 ms, and {5, 6}.** It is safe under one and two stages (reproduced). A grant of five costs about 13.5 % of fields in repeat/drop pairs, not 3-7 % (C2). **Below five:** S1 at (a), as written. At run time the specified fallback cannot exist (C1).
4. **AR1/AR2 and A-Q6.** Named, graded and registered. A-Q6 is honest about (a), apart from the N = 5 figure in (b) (C2). N18 suggests a single condition.
5. **The measurement boot.** Sound as a measurement. Coupled to validity (N7). Its placeholders are unstated (N8). Its finale figure depends on phase (N10).
6. **The outcome rows.** Ordered and mostly complete. The same failures are classified hard and invalid (C3). The latency row can never be avoided (B1).
7. **A-Q5's H-image procedure.** Sound. The same name and diskette are possible through the recipe's `-DAMINDS_IMAGE_NAME`/`-DAMINDS_DISK_IMAGE`. The 40-hex normalisation is the only embedded difference (no date in the image). D1.7 is named.
8. **`fw_hist`, F10, the stack.** Reproduced: 640 bytes, `fw_hist` 3,200 bytes in `.bss`, F10 PASS with 15 mutants. `fw_mbox`'s alignment is unchecked (N1).
9. **`#ifndef` placement and flip-OFF identity.** Correct in the ADR. Identity holds by construction (no `__LINE__`/`__DATE__`, no `-g`). The SPEC still has the old text (C5).
10. **A-Q1's completeness.** Section 7: 12 items.

## 10. §6.4 on thresholds and citations

**Citations:**
- All 434 quotation checks pass.
- ADR-0072 Context 12 is now cited for what it says.
- R0510's reading is cited for the finale frames and the end page, and verified.
- *Missing citation:* the echo = request evidence (R0447's `yoff=313`), which supports D3.4's premise.

**Thresholds with a basis:**
- the anchor window (a gate);
- `fstall` 50 (arithmetic shown);
- the teardown wait;
- the stack bound (declared a margin);
- sigma's lower bound (derived);
- ρ (a reading convention, fixed before capture);
- Phase B's counts (P4, conditional on its model);
- H_guard's factor (declared a margin);
- *m* (honestly [unverified]).

**Without a basis or with a wrong one:**
- the latency bound as a hard check (B1);
- "*r* or *r* + 1" (B2: it ignores jitter);
- the N = 5 cost (C2: the wrong counter);
- "a quarter of *b*", *L_late*'s 20 us, *delta*'s + 1 ms, *e_fit*'s factor of two, the re-anchor multipliers (N5);
- "24 edges" at high sigma (N4).

## 11. Convergence: is this design converging?

**Plainly: the mechanism has converged; the decision machinery around it has not, and there is a structural reason.**

**The evidence.**
- Attempt 1's blocking findings were the hold, a cadence rule and the physics table.
- Attempt 2's were the reading rule (undecidable in O2) and the hold (unsafe under two stages).
- Attempt 3's are a latency clause that cannot be met and a locator that is undecidable under jitter.
- Every blocking finding since attempt 2 lies in a **derived rule**: a reading procedure or a pass clause whose inputs are physical quantities nobody has measured (the landing spread, `frt`, the beat's phase, the panel and the camera).
- Meanwhile the worker, the cells, the hold, the mailbox ownership and the F-rules have been reproduced byte for byte in two consecutive reviews and need nothing.

**The structural reason.**
- The design must declare every rule before capture, which Q7 (a) rightly requires.
- It also lets sitting (a)'s photographs drive many product numbers (*phi*, *b*, *L_late*, the F3 bound, *n_1*, the latency check) and several stops.
- Each rule must therefore be robust to unmeasured physics. Each revision repairs the failing rule by adding counts, branches and computed chances, and each addition brings new edge cases.
- Revision 3's own B2 fix (an outcome-independent hold) removed most of the reason the outcome mattered. After it, the outcome decides only:
  - *phi*: tearing in O1, latency only in O2;
  - whether to stop early.
- The machinery nonetheless stayed and grew (103 KB to 124 KB).

**What Francesco should hear.**
- The remaining defects are fixable by a revision. **But a revision 4 that patches B1 and B2 in place will very likely give attempt 4 a new edge case in what is left.**
- Convergence comes from **subtraction**:
  - sitting (a) decides only O1 against "latched", from Phase A, with Q4's S3 in O1;
  - in latched outcomes *phi* is chosen robustly (latency only), and sitting (b) catches a fixed-position tear;
  - latency and cadence are recorded, not judged by derived clauses, except where he explicitly asks for a judgment.
- The evidence on record makes the latched case likely (R0510's stationary band; G0 2.4), and in that case the cure is the hold and the buffer count, which are already correct.
- In O1 the release very probably stops on *J* > *U* anyway (N3), which is Q4's stop.
- Done this way, revision 4 should be shorter than revision 3 and present fewer rules that can fail.

## 12. What goes back, and to which Gate

- **To Gate 1** (ADR-0084 revision 4, the SPEC, the prototype, the Italian page): B1, B2, C1-C6, and whichever notes the revision takes. Section 8's R1-R7 are recommended, R1 subject to his answer to F-2.
- **Nothing returns to Gate 0.** Q1-Q10, the mechanism (a flip worker on core 2, no display register, no GIC), the escalation and the scope stand.

## Questions Francesco must answer (with A-Q1, after a passing Gate 2; the existing A-Q3 to A-Q6 stand, reworded per C2 and C6)

- **F-1 - The picture's delay (Q5 restated).**
  - You accepted "on average 10 ms, at most 20 ms". The true figures are:
    - if the firmware applies the offset at once: on average about 10 ms, at most about 20 ms plus the mailbox round trip (a fraction of a millisecond to about 2 ms);
    - if it applies it at the vertical blank: on average only a few milliseconds, at most about 20 ms.
  - Options:
    - (a) accept "about one period" and **record** the delay without judging it;
    - (b) judge only that the flip core never misses a vertical blank with a picture waiting (a schedule check);
    - (c) judge the average against a bound he names.
  - **Recommendation: (a), with (b) as the instrument's own check.**
- **F-2 - Where a fixed-position tear is caught.**
  - (a) As drafted: four extra calibration steps of ten hand-tapped photographs each (Phase B), so that sitting (a) stops if the tear is at a fixed row. This costs about 40 photographs and an extra sitting when the reading is ambiguous (up to 12 %), and carries an unmeasured residue.
  - (b) Drop Phase B. A fixed-position tear is then caught by your statement at sitting (b). This costs one sitting (b), and only if that case occurs. The product is safe either way, because the hold covers it.
  - **Recommendation: (b).** It is the smaller and more robust rule, and it changes no answer of yours (Q6's photographs remain, in Phase A).
- **F-3 - A grant of exactly five buffers.**
  - (a) Proceed. About 13 % of fields fall in repeat/drop pairs (model), visible as flashes in the dancers' finale, so the likely outcome of sitting (b) is PARTIAL by your own "scatti" key.
  - (b) Stop at sitting (a) (S1 below six), because the cure would cost visible stutter.
  - **Recommendation: (a).** The measurement boot shows you the real figure before sitting (b), and you can veto there. (b) is the answer if you already know you would not accept visible stutter.

---

## Verdict: **FAIL** (recommendation for Francesco's approval, not a gate-pass)

**Two BLOCKING findings:**
- **B1.** F2's latency check, "`fage` max + *w* <= 20 ms in every window", cannot be met. Under newest-wins and the beat, `fage` alone reaches about P (the reviewer's probe gives 20.03-20.04 ms, with about half the windows above 19.8 ms). Every F capture therefore lands in row 7 (PARTIAL), and **no PASS is reachable**. D13's latency model is also wrong: in O2 the average extra delay is about *g*, not 10 ms, and the maximum is P + *w*, not P.
- **B2.** The O2 latch locator demands an A run of exactly *r* or *r* + 1 steps. The landing jitter that C3's own model admits shrinks the run at the edge steps, where the picture is not periodic, and can also produce chance `band` readings. The best outcome then stops: the probe gives unlocated or O4 in 5-41 % of sittings and **S5 after the repeat in about 4-13 %**. The latch's location affects only latency, so the stop is unneeded.

**Before attempt 4:** revision 4 resolves B1 and B2 and meets C1-C6. The Italian page is corrected where it misinforms (the delay, the cost of five, the residue). Questions F-1 to F-3 go to him with A-Q1.

**Sound, and to be kept** (verified by re-running, not by reading the record):
- the stateful explorer, reproduced byte for byte over 46 runs, including the two-stage pipeline and seven mutants;
- the hold of reply + 2P + m as one definition in the header, the explorer, the threads test and the worker;
- the {5, 6} grant rule as a rule;
- the single-owner mailbox and its guard;
- F1-F10 on an instrument-complete worker (640-byte frame, `fw_hist` in `.bss`, 15 mutants each failing alone);
- the Denise scan unchanged on an image with both workers;
- the periodic Phase A as the O1 discriminator;
- the descriptor fill before the release;
- R0510-B's dormant code kept, with its definitions wrapped (OFF identity by construction);
- the computed default's predicate;
- the identity rows enumerated;
- A-Q5 (b) with one name and clean identities;
- ADR-0083 D1.7 named;
- the measurement boot;
- *State of the Art* to 260 s;
- ε = 0 by construction.
