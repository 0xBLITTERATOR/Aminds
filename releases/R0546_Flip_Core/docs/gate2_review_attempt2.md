# R0546 Flip Core - Gate 2 Architecture Review, attempt 2 (blind)

**Model in force: Opus** (Opus 5.5, `claude-opus-5-5`). Francesco's Q10 set it ("Q10 sì, ADR-0084, Opus"), Gate 0's rule-13 escalation decided it once (`R0546_Flip_Core.md:23`), and it is the frontmatter default of `gate-architecture-review`. Configured effort: **high**. `~/.claude/settings.json` sets `modelSettings."claude-opus-5-5".effortLevel = "high"`, and the repository's `.claude/settings.json` has no model key and no effort key. The Machine Timing design-phase override is closed (CLAUDE.md) and does not apply. I observed no fallback.

**This is a recommendation for Francesco's approval, not a gate-pass** (Manifest, *Human and AI Collaboration*; Roadmap section 3).

**Blind.** I read attempt 1's findings first, because judging their resolution is part of the task. I then formed my reading of revision 2 from the sources, the code and my own runs, before reading the prototype README's conclusions and the Release Document's "Gate 1 revision 2" summary. The author's self-assessment (ADR revision log, SPEC 14) was read last. I did not take it as evidence.

**Reviewed** at `main` `830e0e0e`. Citation forms:
- `adr:n` for `docs/adr_0084.md` (rev 2);
- `spec:n` for `specs/flip_core.md`;
- `it:n` for `docs/a_q1_domande.md`;
- `rd:n` for `R0546_Flip_Core.md`;
- `g0:n` for `docs/gate0_research.md`;
- `proto/<file>:n` for `docs/prototype/`.

Francesco's answers are normative and are not re-argued: "R0546: Q1 a; Q2 a; Q3 a; Q4 una release; Q5 sì; Q6 sì, foto; Q7 a; Q8 a; Q9 sì; Q10 sì, ADR-0084, Opus."

**Judged against:**
- Manifest v2.1 §4.4, §6.3-6.5, §7.2, §7.3, §7.5, §14.2-14.4, §15.6, §16.2-16.3, §17.2-17.3, §17.8, §28.3;
- ADR-0072 (Context 12, D6, D8, Q4, Q7, Alternatives 13, C-PRES-2WRAP), ADR-0073, ADR-0074 D8, ADR-0075 D5, ADR-0079 to ADR-0083 (ADR-0081 A1, ADR-0082 D1/D3/D11, ADR-0083 D1.7, D1.9, D2, A4 (b));
- `src/hal/rpi4/` at HEAD: `main.c` (R0510-B's code `:1105-1225`, call sites `:1382, 1929-1943, 2034, 2314`), `am_fb_rpi4.c` (`fb_clean_lines :166-184`), `CMakeLists.txt` (`:50` `-Wall -Wextra -Werror`, `:279-283` the computed cores default, refusals `:608-641`, board-hash identity `:816-831`);
- `tools/build_identity.cmake`;
- R0544's frozen tools (`build_hash_images.sh`, `speedup_reading.py :285-310`);
- R0543's `default_identity.sh`, R0541's `offbuild_identity.sh`;
- R0510's sitting reading (`releases/R0510_Present_At_Vblank/docs/board_sitting_2026-10-02/reading.md`).

Nothing in the repository was edited except this file. Nothing was committed or pushed. No ROM, ADF or firmware byte was used, and the board was not touched. The scratch tree `/home/francesco/projects/r0546-g2b-scratch/` was deleted, and nothing is left running.

## What I ran

**The quotation verifiers.**
- `docs/sources/verify_quotes.sh`: **ALL QUOTATIONS PRESENT (159 checks)**.
- `docs/sources/verify_quotes_gate1.sh`: **ALL QUOTATIONS PRESENT (180 checks)**.
- A grep proves that a quotation exists, not that it carries the claim. One does not (C1): `verify_quotes_gate1.sh:96` checks ADR-0072 Context 12's "1,074 ... wrap-spanning" sentence, which the model uses for a claim that sentence denies.

**P1, the stateful explorer.** Rebuilt and re-run in full (`run_matrix.sh`, 3 jobs, 2 min 32 s). Every output is **byte-identical** to the committed `p1_out/*.out`:
- 12 exhaustive configurations;
- 12 exhaustive mutant runs;
- 13 random runs.

**Two sensitivity probes of my own:**
- **Invariant M4 compiled out** (a scratch copy). M4 is a check on core 2's local `busy`, close to the mutation itself. Without it, `MUT_HOLD_ISSUE` (48,995 violating runs), `MUT_REL_EARLY` (35,364) and H0 under a latched offset (65,055) are each still found exhaustively at N = 5, 6 x 5. They are found by **M1**, the tear itself.
- **A new mutant, `MUT_NO_BUSY`** (core 2 never sets the taken buffer's busy bit). It is found exhaustively at N = 4 and N = 5, by M4 and, with M4 off, by M1 (467,945 runs).
- Conclusion: the bound forces reuse, and the explorer's sensitivity is real.

**P1b, the timed model.** `p1_timed.py all` re-run: **identical** to `p1_timed.out`. Three variants of my own:
- Without the "wrap bursts" (C1). N = 4 under O1/H0 drops **0** fields at every publication jitter from 0 to 12 ms, against 171 with them.
- With jitter up to 12 ms.
- With a **two-stage latch** (the switch at the second frame boundary after processing) and a hold of 2P + m (B2).

**P1c, the threads test.**
- `run_threads.sh` fails as committed, because it does not create its output directory. After `mkdir` it runs.
- Results match in kind. The safe configurations show 0 violations; H0/latched shows 450 and 405 violations (the README records 429 and 401; the runs are random). ThreadSanitizer reports 0 warnings.

**P2, the mailbox callers.** `p2_mbox_owner.py` on HEAD: **identical** output.

**P3, the worker scan.**
- I rebuilt the prototype image: `git archive 17e97ae9`, the wiring patch, the five `smp_flip_*` files, `aarch64-none-elf-gcc` 15.2.
- F1-F8 and F10 PASS, and the 15 selftest mutants each fail their own rule alone.
- `check_den_worker.sh` passes on the image that holds both workers.

**Reads.** R0510-B's code and call sites. R0544's H recipe and the `--shipped-commit` path. `git diff --stat f4a805f8 62c53946 -- src include tools third_party reference` is **empty**, so R0544's unchanged recipe passes its own check at the base commit (A-Q5 (b)).

## 1. What is genuinely new (attempt 1, section 1, stands)

Gate 0's escalation is not re-litigated. The new surface is unchanged in kind:
- a second C worker on a secondary core, whose rules (F1-F10) are the inverse of W1-W9;
- a peripheral (the property mailbox) that changes owner at run time;
- a lock-free single-producer/single-consumer publication protocol in the HAL;
- presentation scheduled from a prediction anchored by an undocumented firmware tag;
- the cut at the field marker inside `on_frame`;
- photographs of the screen as evidence that sets safety numbers.

Revision 2 adds two things:
- **rule F10**, an address allow-list;
- **a reply-anchored hold whose safety rests on a firmware assumption**, AR. B2 shows that AR is larger than the text states.

**No new CPU state.** F1 forbids every `msr`, and `DAIF` stays all 1.

## 2. Against the Priority Order (§7.3, v2.1; scanline determinism above it)

- **Scanline determinism (§4.4): untouched.** Core 2 reads an index and the counter and writes a display offset. Core 0's cut reads `back` and the two log words ADR-0072 D6 permits. D14.3 now states §17.3's reading of the cells: no process waits on them, and nothing published there reaches the machine. I agree.
- **Historical Fidelity:**
  - Whole frames at the vertical blank are closer to the tube.
  - The cost is a latency Francesco accepted (Q5) and a cadence cost he has not yet been shown concretely (C2). The finale he named strobes whole frames every field by design (R0510 reading). A repeat followed by a drop there is a visible flash, which bears directly on fidelity.
- **Architectural Correctness:**
  - The shape is right: one owner per cell and for the mailbox, presentation beside the machine from published state.
  - The hold's safety argument is incomplete (B2).
  - The sitting that decides the hold cannot decide its best case (B1).
- **Performance:**
  - A third core spins (R-FLIP-POWER).
  - A throttle event on an F boot is currently treated as an invalid boot, not a finding (C5).
- **Maintainability:**
  - A second rule set, the fourth declared-hunk layer, and two hold modes. One of the modes buys nothing once five buffers are granted (section 8).
- **Reproducibility:** the Oracle at ε = 0 is unaffected by construction (D15.3).
- **Development Convenience** plays no role.

## 3. Boundaries touched

- **§14.2 Layer Responsibility:** HAL only. `ks_cut` reads `field_lace` and `field_lof` under the reading Francesco ratified at ADR-0072 Q7 item 7. That is one new reader site, declared (D16.1).
- **§14.3 No Leakage:** the worker's unit includes no machine header and no HAL header (F9). F10 now polices data addresses. Its allow-list contradicts the specified instrument (C9).
- **§14.4 HAL boundaries:** a new HAL component inside `src/hal/rpi4/`. The mailbox's ownership moves inside the HAL.
- **§15.6 State Ownership:** sound. Every cell has one writer, and the mailbox has one owner after `fc_start`. The descriptor fill (C2 of attempt 1) is fixed and pinned by an F8 mutant.
- **§16.2 Component Isolation:** F1-F10 and the unchanged Denise scan, both reproduced (P3).
- **§16.3 No Hidden Coupling:**
  - The hold's safety couples to an undocumented firmware pipeline depth (B2). This is the one coupling not stated.
  - The `AM_CORES_FLIP*` name couples to the frozen views. That coupling is disclosed.
  - The computed default couples to the refusal list. That coupling is handled (D8.5); N3 covers a wording gap.
- **§17.3:** the cells are not a synchronisation point. This is stated (D14.3).

## 4. Does it need an ADR (§7.5)?

**Yes, ADR-0084.** Attempt 1's reasons stand:
- a placement, as ADR-0079 D1.5 requires;
- amendments of ADR-0074 D8.1-D8.2 and ADR-0079 D3 W1;
- the reopening of ADR-0072 Q7;
- the formal amendment of ADR-0072 Q4 that ADR-0083 A3 (a) places here.

The ADR has the five §7.5 parts, and its 17 alternatives are real. Two of them do not hold as written:
- **Alternative 3** ("three buffers ... not an option") and **D4.1** rest on a model parameter that misreads ADR-0072 Context 12 (C1).
- **D4.5 and Alternative 13-14** call H1 "safe under any application model". It is not, for a two-stage pipeline (B2).

Two ratified texts are changed without an Amends row:
- ADR-0075 D5's spacing rule is extended (C8);
- ADR-0083 D1.7 is replaced in both A-Q5 branches (C6).

## 5. Attempt 1's findings, one by one

| finding | verdict | evidence / residue |
|---|---|---|
| **B1** hold makes four behave as three; model used another hold; unstated round-trip bound; N = 4 reverses Q7 (a) | **Resolved in substance, with two new defects** | One definition, reply-anchored, released at expiry (`adr:64-68`; header `fc2_hold`/`fc2_release_due`; the explorer and the worker share it). The round-trip bound is gone by construction. The count {4, 5} is disclosed to him as a change of Q7's "3 or 4" (`it:46`). **New:** the safety claim assumes a first-latch pipeline that nobody can observe (**B2**); the count rule rests on a misattributed parameter (**C1**). The threads test still uses a vsync-counted hold (N6). |
| **B2** cadence clauses fail on publication jitter | **Resolved for the rule; (i) not done** | F1 and F4 no longer judge cadence. A-Q4 offers (a), (b) and (c), and the instrument counts `fph`. Attempt 1's B2 (i), measuring the publication phase before the policy is set, was neither done nor declined. It matters more now that his eye is the cadence judge at the strobing finale (**C2**). |
| **B3** physics table misread | **Partly resolved** | O1-O4 are enumerated correctly in physics, Phase II gives O2 an observable, and U comes from the fit. **But the reading rule makes O2 undecidable in Phase I** (**B1**). |
| **C1** explorer vacuous | **Resolved** | Reproduced byte for byte. Reuse in 88 % of visited states at N = 5. Mutants found exhaustively, and found by the tear invariant M1 alone (my probe). Claims restated. Hash compaction is not said (N5). |
| **C2** descriptor fill order | **Resolved** | `adr:25`, `spec:104`; the F8 mutant is reproduced. |
| **C3** CEA/800 us thresholds; sticky claim; basis table | **Mostly resolved** | Display figures gone, stickiness dropped, a basis table exists. Residue in **C7**: b_min's basis, the re-anchor thresholds, the 2,300 us flag, defaults inside ranges. |
| **C4** J not computable | **Resolved in form; formula wrong** | Exact extremes and per-step windows are printed. J and the AR check use the `frt` *spread* where the `frt` *maximum* is needed (**C3**). |
| **C5** photographs: exposure, rolling shutter | **Partly resolved** | Three-on-one-row rule and the video option. The physics behind the moving seam is the panel's progressive update as much as the camera, and it defeats the rule in O2 (**B1**). |
| **C6** dormant-code deletion | **Resolved in decision; spec does not compile** | Kept; ` vs: off` unchanged; OFF identity claimed. Wrapping only the call sites leaves static `vs_poll` unused under `-Werror` (**C10**). |
| **C7** computed default, freeze proofs | **Resolved in substance** | D8.5's formula covers H, W, K, bench. "Computed ON" is ambiguous (N3). The frozen identity rows that change meaning at the freeze are not enumerated (N4). |
| **C8** SotA cut at 180; outcome table; A-Q2; wording | **Mostly resolved** | 260 s (the end page is at t = 255, frame 12,770, consistent with R0510's reading). A-Q2 withdrawn. "Apart from the tearing" and "ask, never map" added. **The table has gaps** (**C5**). |
| **C9** R0544's tools; H recipe as an amendment | **Resolved for the tools; the D1.7 naming moved, not resolved** | `speedup_reading.py` is untouched, and the H recipe is A-Q5. Omitting `--shipped-commit` replaces ADR-0083 D1.7 in both branches, unnamed. The (b) byte comparison's image name does not match (**C6**). |
| **C10** T-CUT values | **Resolved** | 1,074, and the chain compared at N = 2 only (`spec:144-145`). |
| **C11** Q4 text; E-PRES-FULL in-clock | **Resolved** | `adr:214-215`. |
| **C12** A-Q1 omissions | **Not resolved** | CD7 and ADR-0082's annotations are still absent, and new additions are missing (**C8**). |
| **C13** health round trip | **Resolved** | `hrt` is printed in calibration on the product schedule (`adr:55, 116`). |
| N1 H build id | resolved | name mismatch, C6 |
| N2 calibration recipe | resolved | |
| N3 seqlock, `stat` spacing | resolved in form | spacing extension unnamed, C8 |
| N4 data addresses | resolved (F10) | contradicts SPEC 4.2.5, C9 |
| N5 `FATAL` naming | resolved | |
| N6 `mix` meaning | resolved | |
| N7 latency per branch | **not resolved** | `fage` excludes the wait for the latch (C4) |
| N8 `tail` modulo 2^32 | resolved | |
| N9 R-ORACLE-MINUTE sentence | resolved | |
| N10 20 phases | resolved | |
| N11 page count | carried | as Gate 0 carries it |
| N12 first re-anchor | resolved in form | S3's basis, C7 |

## 6. Findings

### BLOCKING

**B1 - Sitting (a) cannot decide its best outcome. In O2, Phase I photographs carry a moving seam in nearly every exposure, so the reading rule makes the steps `unreadable`, VA1 fails, and the sitting repeats without bound. Read the other way, chance agreement stops the release.** (`adr:117-120` D9.2-D9.5, `adr:124` VA1-VA3, `adr:128` S2, `adr:140-145` D11 O1/O2 rows; `spec:166`, `spec:170`, `spec:174-178`; `it:32, 74`)

*The physics.*
- Phase I alternates two complementary buffers every frame (D9.2).
- A display panel is rewritten progressively, top to bottom, over about a frame. At any instant it shows frame *k* above the current scan row and frame *k-1* below it. A phone's rolling shutter adds its own skew; D9.5 names that half of the effect, [unverified] for his phone.
- So a photograph with an exposure shorter than a frame shows, in **every** outcome, a seam at the row being rewritten at that instant: a random row per photograph.
- In O1 the flip's seam stands at one row and the rule isolates it. That is correct.
- In O2 the moving seam is **the only seam**.

*What the rule then does.*
- **(a) Unreadable.** D9.5 makes a step's seam "the row at which at least three photographs agree" and calls a step with "no row on which three agree and no unanimous 'no seam'" `unreadable`. An O2 step meets that description: every photograph shows a seam, each at a different row.
  - All 20 Phase I steps are unreadable, and VA1 ("at most two of the 40 steps unreadable") fails.
  - "A sitting that fails these is repeated" carries no bound.
  - Readability is known only after the session reads the photographs, so "one repeat of each" is a second boot that no run sheet plans.
- **(b) False seam.** If the session instead records such a step as `none`, three random seams can agree by chance. With three photographs, P(range ≤ a) = 3a² − 2a³. That is about 0.3 % per step if "agree within ρ" means a range of ρ = 16 rows of 512, or about 1.1 % if it means 2ρ; the rule does not say which. Over 20 steps the chance is about 6-20 %, and more photographs per step raise it.
  - One such step means "not O2" (O2 needs every step `none`), not O1 (it needs 12 seams), not O3 (it needs 10): O4, **S5, STOP**.
  - The outcome the ADR calls "the best, never a stop" then stops the release.
- **(c) Phase II's O2 test excludes `mixed`.** At the edges of the "A" run, a latch within the landing jitter of a post makes A and B frames alternate irregularly. The photographs then show a moving seam, recorded as `mixed`. O2 requires "no band, no `mixed`" at every readable step, so a jittery firmware turns O2 into O4.
- **(d) O1's Phase II check uses the nominal gap.** It requires a band of "2 ms x |*sigma*| within ρ". The band's height is the *actual* spacing of the two applications. SPEC 9.2 prints that spacing and flags a delayed second post (> 2,300 us), and the rule ignores it. A band partly in the blank is also truncated, which the rule ignores. A slow reply turns O1 into O4.
- **(e) One row per photograph.** The CSV schema `step,photo,class[,row]` (`spec:174`) holds one row per photograph. In O1 every photograph carries two seams.
- **(f) VA3 and S2 overlap.** VA3 makes a failed anchor an *invalid sitting, repeated*. S2 makes a refused tag a *stop*. Validity is checked first, so S2's tag clause can never fire, and a firmware that refuses the tag repeats the sitting for ever.

*Why it is blocking.* The task's own requirement, and SPEC 14 (3), is that O1-O4 and the latch locator be decidable at sitting (a). As written, the outcome Gate 0's own evidence makes plausible is not decidable. Under O2, R0510's stationary top band on *State of the Art* is explained by T2, the stale top rows of ADR-0072 Context 12 (G0 2.4). It is the same class of defect as attempt 1's B3, reintroduced through the reading rule.

*Required fix (Gate 1):*
- Make **Phase II** the discriminator of O1, O2 and O3. Its content is steady from frame to frame in O2, and steady bands appear in O1 and O3, so it is robust to moving seams. Use Phase I only for O1's fit.
- Define a Phase I `none` as "no row on which three photographs agree", and state the false-agreement probability the rule accepts. For example, require agreement in two independent photo series, or require the agreeing steps to fit the line.
- Make **video** the primary instrument for Phase I. In a video the flip's seam is still while the scan seam rolls at the 30/50 beat. A-Q3 already offers it; a recommendation of (b) for Phase I is the honest one.
- Define "agree within ρ" as a range.
- Tolerate `mixed` at the edges of the A-run.
- Use the printed actual spacing, and only fully visible bands, in O1's Phase II check.
- Let the CSV hold several seams per photograph.
- Resolve VA3 against S2: a refused tag is S2, not invalidity.
- Bound repeats: an invalid sitting is repeated once, and then the release returns to Francesco.
- Correct D9.5's physics: the moving seam is the panel's update as well as the camera's.

**B2 - "H1 is safe under any application model, for any round trip" is not true. The argument also assumes that the switch happens at the *first* frame boundary after the reply. AR does not name that assumption, sitting (a) cannot observe it, and the ADR's own O3 example contradicts it.** (`adr:64-68` D4.5, `adr:72-77` D4.8, `adr:250-252` Alternatives 13-15, `adr:294` R-FLIP-HOLD; `it:11`, `it:46` (xiv); `proto/README.md:11` table D)

*The defect.*
- **(a) The argument.** D4.5's argument runs: "when the reply returns the firmware has processed the request ... Then the display switched away from X ... at the first latch at or after it, and that latch is at most one period after the reply."
  - The second sentence is a second assumption: one pipeline stage between "processed" and the hardware.
  - D11 itself names a firmware that defers the offset "to the firmware's own interrupt" (`adr:136`).
  - If that interrupt is the vertical blank and the register it writes is itself latched at the following frame boundary, the switch comes up to **two** periods after processing.
- **(b) Indistinguishable at sitting (a).** Every observable of sitting (a) is a phase modulo one period: Phase I's seam and Phase II's A-run. A two-stage pipeline produces exactly O2's signatures, shifted by a whole period, so it reads as O2. Nothing distinguishes it, and the AR check of D9.5 runs only in O1.
- **(c) The reviewer's model.** I took `p1_timed.py` with a two-stage latch (switch at the second latch after processing), worst-case processing, round trips 0.2-4 ms, N = 5:
  - **H1: 17,938 unsafe releases** (a buffer released while still shown or about to be shown);
  - a hold of 2P + m: 0 unsafe releases, but it costs a buffer. At N = 5 it drops 584 of 12,800 fields under the ordinary first-latch O2; at N = 6 it drops none.
- **(d) Consequence.** Core 0 draws into the buffer still on the screen for up to a period: the tear the release exists to remove, created by it. Sitting (b) would catch it through his statement, so it is not shipped silently. But the record tells Francesco H1 is "sicuro sempre" (`it:46`). The explorer's "for any" (D4.8) is true only of the modelled pipeline, whose latch is one stage and atomic with the tick.

*Required fix (Gate 1):*
- Name the assumption (AR2: "the display switches at the first frame boundary after the reply"), grade it [unverified, unobservable at sitting (a)], and add it to R-FLIP-HOLD.
- Restate D4.5, D4.8, Alternatives 13-15, A-Q1 (xiv) and the Italian page accordingly.
- Choose, justify, and put to Francesco:
  - **(i) accept and disclose:** a violation shows as a tear at sitting (b), which is STOP with a finding;
  - **(ii) a hold of 2P + m,** with the count bounds widened to six if the grant allows (step 0 would test y = 2,560), which is a change to his Q7 range;
  - **(iii) an observable with an absolute time reference,** for example a short video in which a board-side marker toggles at the post. Any such marker must be a sourced peripheral; Q3 (a) excludes display registers.
- The explorer's statement of what it does not model (`adr:77`) should name the pipeline depth.

### CONDITIONS (to be met in the revision, before A-Q1 goes to Francesco)

**C1 - The buffer-count rule and the drop figures rest on a parameter that misreads ADR-0072 Context 12.** (`adr:60` D4.1, `adr:160-161` D11 N and budget rows, `adr:252` Alternative 15; `spec:95` T-TIMED; `proto/p1_timed.py:46-48`; `proto/README.md:11`; `it:11`)

*The misreading.*
- D4.1 attributes the residual drops to "the machine's bursts: a step that spans two field wraps delivers two markers at once", and D11's rule runs the model with "the wrap bursts of ADR-0072 Context 12, 8.4 % of fields".
- `p1_timed.py` moves 8.4 % of cuts to 1 us before the next.
- Context 12 says the opposite: the 1,074 steps "go on to deliver window rows of the new field", and "**no step crosses two wraps** on any of the three". C-PRES-2WRAP is "none on the three titles".

*What it changes.* Without the bursts, my re-run gives N = 4 under O1/H0 **0** dropped fields at publication jitter of 0, 2, 6 and 12 ms (with bursts: 171-232).
- The rule would pick **4** in O1, not "5 in both models".
- The Italian page's "0,1 campi su 100" with five and "da 1 a 12" with four rest on the error.
- T-TIMED would enshrine it ("`cdrop` of PROTO table E reproduced to the figure").

*Discretion.* The `cdrop` budget's range [0.1 %, 2 %] decides between 4 and 5 in O1. That is discretion, not a rule.

*Required fix:*
- Simplest: **N = the largest count the grant allows in {4, 5}.** D4.1 says the cost is "memory ... and the longer boot clean, no more". This is a rule under Q7 (a), and the pseudo-model and the budget leave the decision.
- Otherwise re-run the model with a sourced burst model (for example the governor's catch-up, measured) and fix the budget.
- Correct D4.1, Alternatives 3 and 15, the README, T-TIMED and the Italian page either way.

**C2 - The publication phase is assumed where it can be measured. Under A-Q4 (b), his eye at the strobing finale becomes the cadence judge, and he is not told so.** (`adr:69` D4.6, `adr:160` "assumptions the sitting cannot measure", `adr:184` F4, `adr:187` F7, `adr:314` A-Q4; `it:86-89`)

*Why the assumption matters.*
- The cadence cost and the count rule depend on where publications fall against the targets (`fph`).
- R0510's reading puts *State of the Art*'s tear "near the top ... at the same scan position every field" (t = 155-190), which suggests publications close to the vertical blank. If they are phase-locked there, newest-wins with millisecond jitter repeats and drops far more often than the beat model's 3-5 %.
- The finale "alternates whole frames every field by design" (R0510 reading), so each repeat-then-drop pair is a visible flash in a scene he must judge. Under (b), F7's "otherwise as usual: no" is a STOP.

*What the claim overlooks.* D11 says the publication parameters are "assumptions the sitting cannot measure". Part A's Kickstart flip image (commit A4: cells, buffers, cut at the old point) exists before sitting (a). One boot of *State of the Art* to 260 s at sitting (a), with N = 5, H1 and any *phi*, measures `fph`, `cdrop`, `fdrop` and `frep`. Nothing is judged, as R0540 did. This was attempt 1's B2 (i), neither adopted nor declined.

*Required fix:*
- Add the measurement boot to sitting (a), or state why not.
- In A-Q4, tell him plainly that the finale will show any repeat/drop pair, and that under (b) his "not as usual" stops the release.

**C3 - J and the AR check use the round trip's spread where its maximum is needed.** (`adr:120` AR check, `adr:148` *J_instr*)
- The application lies anywhere in [issue, reply]. Its spread is bounded by `fskew` max − min **plus `frt` max**, not plus `frt` max − min.
- A firmware with a constant round trip but a variable processing point inside it lands with a spread up to `frt` max while `frt`'s spread is near 0.
- Two consequences:
  - the AR check (photo spread against `fskew`+`frt` spreads) fires **S5 falsely**;
  - *J* is under-estimated, so *b* is over-estimated. *J_photo* from three photographs per step under-samples 600 flips and does not rescue it.
- **Fix:** *J_instr* = (`fskew` max − min) + `frt` max, and the same bound in the AR check. Then the AR check can detect only an application after the reply by a variable amount; say so.

**C4 - D13 says the instrument measures the latency, and in O2 it does not. No rule handles a latency above Q5's bound.** (`adr:209` D13, `adr:100` `fage`; `spec:109` `fage = t_issue - slot_t`)
- `fage` is publication to issue. In O2 the wait from issue to the latch, up to a period, is invisible to it.
- In O2 with the latch not located, *phi* = 0 can land posts just after the latch. The latency then approaches two periods, above Q5's "at most one (20 ms)" that he accepted.
- Nothing in F1-F7 or the outcome table reads it.
- **Fix:** state the latency bound per branch from sitting (a)'s locator; say that `fage` is a lower bound in O2; and add an outcome ("latency above Q5's bound in this branch": to Francesco).

**C5 - The outcome table of D12.4 still leaves combinations without an outcome, and one validity rule hides a failure the release can cause.** (`adr:188-201`; `spec:221`, `spec:225`, `spec:229`)
- **(a) Per-title statements.** `statement.txt` has three tearing keys (one per title) and the table one column. Give the aggregation, for example the worst title decides.
- **(b) An uncovered row.** "F1-F3/F6 fail without a WARNING" with "gone" and "not usual" is covered by no row.
- **(c) F5's outcomes are undefined.** "F5 failing" (STOP) against "F5 at tier 2" (PARTIAL) is not defined against ADR-0082's outcomes. Map tier 3, undetermined and V-invalid explicitly.
- **(d) Throttling.** `throttled` ≠ 0 makes a boot "invalid, repeated" (SPEC 11.3). F5 requires `throttled` 0, and R-FLIP-POWER's trigger is exactly "any throttled above 0 on an F boot". A third spinning core is a heat source the release adds, so on F boots a throttle event must be a **finding** (STOP), not an endless repeat. It can stay invalid on S and H boots.
- **(e) The speedup reading.** Its verdict (UNAMBIGUOUS, AMBIGUOUS exit 4) has no stated effect on R0546's row. Say that it does not change R0546's outcome and is the milestone's acceptance reading, or say what it changes.

**C6 - ADR-0083 D1.7 is replaced in both A-Q5 branches, unnamed. A-Q5 (b)'s byte proof compares images with different embedded names.** (`adr:203` D12.5, `adr:279` Amends row 11, `adr:316` A-Q5; `spec:202`, `spec:251`; `it:96-103`)

*D1.7.*
- D1.7, ratified today, is "C is the shipped machine: `git diff f4a805f8 <commit> -- src include tools third_party reference` is empty". D1.9 repeats the reading on the final image "by the same rule (D1-D3 unchanged)".
- Running `speedup_reading.py` without `--shipped-commit` and substituting a declared-list check changes D1.7 for the C' arm **whatever A-Q5 answers**.
- A-Q5 and the Italian page say "the speedup reading needs neither". Amends row 11 lists D1.7 only under (a).
- **Fix:** an Amends row "ADR-0083 D1.7 read for the repeat as: the machine diff empty, the HAL files declared, and C' is the shipped machine by D8.5's freeze byte-proof", named on the Italian page.

*The H comparison under (b).*
- SPEC 11.1 names R0546's H build `r0546-bench-h`. The H images the boots use come from R0544's recipe and are named `r0544-bench-h`.
- The name is embedded (`grep -qaF "${n}" "${img}"`), and so is each title's `disk=` string. `cmp` after normalising only the 40-hex id fails.
- **Fix:** build at `<commit>` with R0544's name and the same disk per title, and require both ids clean (no `-dirty`).

**C7 - §6.4, basis: the stop threshold of S3 and several thresholds still have no basis, and the "defaults inside ranges" are discretion.** (`adr:83` D5.3, `adr:129` S3, `adr:153-174` D11; `spec:110`, `spec:170`, `spec:175`)
- **(a) b_min.** *b_min* = 160 us comes from "*n_1* would fall below 100 fields", and the clamp's lower bound of 100 has no basis. Neither has the rule that drift may use "a quarter of *b*".
  - This makes S3 **stricter than the stop Q4 approved** ("no offset can land every flip in the blanking").
  - Re-anchoring more often, at the cost of occasional skipped flips, lowers the floor, and sitting (a) measures the real drift (`fanc`).
  - Derive *b_min* from measured `fanc` and the cost of a re-anchor, or justify 100.
- **(b) Thresholds with no basis.** Each must enter D11's table with a basis, or go:
  - the re-anchor at *T_k* + 2 ms and "at least 4 ms to its next target" (`spec:110`);
  - Phase II's 2,300 us flag, which has no stated consequence (`spec:170`);
  - the fit's search range *sigma* ∈ [5, 60] rows/ms, which decides O1 against O4 (`spec:175`).
- **(c) `fstall`.** The basis "ten times the longest legitimate gap (... about five fields)" gives 50, not 100. The gap estimate itself looks high: a re-anchor blocks about one period.
- **(d) Defaults inside ranges.** ρ, *m*, the `cdrop` budget, `fstall` and the health period each have a range and a default but no rule for leaving the default. D11 says "a rule, not discretion". Either make the defaults binding or give rules. ρ in particular must be fixed **before** sitting (a)'s photographs are read.

**C8 - A-Q1 still omits additions** (section 7 lists them). The ones that change a ratified decision of his:
- **CD7's deny term and exemptions, and Amends row 9.** These annotate ADR-0082 D1.6, D2, D3 and D11.4 (`adr:277`). Attempt 1 named CD7; it is still absent, and row 9 is not in (xlv)'s list.
- **The extension of ADR-0075 D5's spacing rule** to a multi-line cell (`adr:61`). It has no Amends row.
- **The D1.7 substitution** (C6).

**C9 - F10's allow-list contradicts the specified instrument. The prototype's stack and F10 results are of a worker without it.** (`adr:45` F10, `adr:27` D1.4; `spec:112` 4.2.5)
- SPEC 4.2.5 puts the `fskew`/`frt` histogram (300 bins) and the `fph` histogram (200 bins) in "a fixed array in the unit's `.bss`". F10 allows only `fw_mbox`.
- On the stack, the 500 bins (about 2 KB at 4 bytes) break the 2,048-byte bound.
- The prototype worker (`proto/smp_flip_worker_main.c`) has no window statistics, re-anchors or health query. Its 192-byte frame and its F10 pass do not describe the specified unit.
- **Fix:** put the histograms in `stat`, reached through the argument pointer, or allow-list named unit-local `.bss` symbols in F10. Then restate D1.4's figure as unmeasured.

**C10 - D8.6's "only the call sites under `#ifndef AM_CORES_FLIP`" does not compile, and one of the wrappers is redundant.** (`adr:112` D8.6, `adr:54` D3.4; `spec:123` M3; `main.c:1181, 1382, 2314, 1929-1937`; `CMakeLists.txt:50`)
- `vs_poll` is `static` and has exactly two callers (`:1382` in `gov_field_at`, `:2314` in `ks_drain`). With both under `#ifndef AM_CORES_FLIP`, a flip image has an unused static function.
- The board build uses `-Wall -Wextra -Werror`, so the image fails to build. This is R-PLAIN-WERROR's own lesson, and the reason `vs_status` carries `__attribute__((unused))` (`:1212-1213`).
- `vs_calibrate`'s call is already inside `#ifdef AMINDS_VSYNC_ALIGN` (`:1929`), which the flip core refuses. Its `#ifndef` adds nothing, and `fc_start` belongs in the `#else` branch (`g_vs.calibrated = 0`).
- **Fix:**
  - wrap the definitions of `vs_poll` and `vs_flip_now` in the same `#ifndef`, so that OFF images are untouched, or mark them `unused`, which also needs the OFF identity proven;
  - drop the redundant wrapper, and make M3 read the effective preprocessor view.

### NOTES

- **N1** SPEC 4.2.2 says "check the echoed y" and gives no action on a mismatch. The firmware wiki says the response "may be the previous offset or 0". On a mismatch X stays on the screen, so neither holding nor releasing it is safe. Define it: X stays S, the taken buffer is released, a counter, and one `WARNING`, which the sitting rule makes a STOP.
- **N2** SPEC 3.3 assumes buffer 0 on the screen at `fc_start`. `gov_prime` already reasons from `last_flip_parity` (`main.c:1235`). Take the on-screen index from the driver.
- **N3** "AMINDS_FLIP_CORE is computed ON iff AMINDS_SMP_CORES is computed ON" is ambiguous. It could mean the shipped-configuration predicate `_aminds_cores_default` or the option's effective value. Under the latter, `-DAMINDS_SMP_CORES=ON -DAMINDS_VSYNC_PROBE=ON` gives a flip image, because `VSYNC_PROBE` is excluded from the cores default but neither refused nor in D8.5's list. State which.
- **N4** The freeze changes the meaning of frozen identity rows. Examples: R0543's `default_identity.sh` `ks-default`, `ks-explicit-ON` and `base-ks-ON` ("C is what R0542 built as C"), and R0542's recipe's C. ADR-0082 D11.4 handled R0541's `ks` row by typing it. Enumerate the rows and annotate them. The proof "default image = sat F image byte for byte" also needs the same image name and disk on both sides.
- **N5** The explorer's exhaustiveness is modulo 64-bit hash collisions (hash compaction): about 6e-7 at 4.8 M states. Say "exhaustive up to hash compaction".
- **N6** The threads test holds for `vr + 2` vsyncs (`proto/p1_threads.c:57`), a vsync-counted rule. That is a fourth definition beside the header's, the explorer's and the worker's. Align it or say so. `run_threads.sh` does not `mkdir` its output directory.
- **N7** O2-unlocated's *b* = 1.5 ms is not a measured budget, so *L_late* and F3 derived from it are sanity bounds. Label them so.
- **N8** The "A" run's adjacency must wrap: steps 21 and 40 are adjacent in phase.
- **N9** D10's S5 omits D11's H_guard trigger ("if 2 x `hrt` maximum exceeds 12 ms: S5").
- **N10** D16.2 and SPEC 12.3 allow an edit of the boot-image check's `.bss` rule, which lives in `tools/`. SPEC 12.1 and 12.4 require `git diff -- tools` to be empty. Settle which.
- **N11** D7.1 prints `fage=<mean>/<max>`, while SPEC 4.2.5 computes only maxima.
- **N12** D4.7: state that the publication's release store follows `fb_clean_lines`' terminal `dsb sy` (`am_fb_rpi4.c:183`). The explorer does not model the clean's ordering.
- **N13** The Italian page's (xxxii) lists `AMINDS_VSYNC_PROBE` among R0510-B's options (`it:54`). D8.6 does not, and G0 4.9 calls it "a probe" that stays.
- **N14** The Release Document's Gates table still says "if Q2 is yes" and "R16-R19" (`rd:33`). Q2 is answered, and the ADR says R16-R18.
- **N15** The `MUT_BUSY_LATE` equivalence is right (I agree with attempt 1 and revision 2). It also covers the hardware fact that a store-release does not order the later mailbox MMIO write after it. Say so: it is the real reason the order is "defensive".

## 7. A-Q1's completeness: what it still omits

Checked against `adr:308` and `it:42-60`. Omitted or misframed:

1. CD7's deny term (`AMINDS_FLIP_CAL`) and exemptions (`AMINDS_FLIP_CORE`, `AMINDS_FLIP_CUT`) (D8.5); and **Amends row 9** (annotations of ADR-0082 D1.6, D2, D3, D11.4), missing from (xlv)'s list.
2. The **extension of ADR-0075 D5** to a multi-line cell (D4.2). It is an amendment of a ratified rule, with no Amends row.
3. The **replacement of ADR-0083 D1.7's check** for the C' arm (D12.5). (xl) lists it as an addition, not as a change to his ratified D1.7.
4. **`AMINDS_FLIP_CAL_CENTER_US`** (SPEC 9.5), a fourth option. D8.1 and (xxviii) say "three options".
5. The re-anchor's *T_k* + 2 ms and the "at least 4 ms" condition (SPEC 4.2.3).
6. Phase II's 2,300 us spacing flag (SPEC 9.2).
7. The fit's search range *sigma* ∈ [5, 60] rows/ms and its grid (SPEC 9.3).
8. The ` flip: torn` token and the seqlock's retry bound (D7.2).
9. The teardown time-out's printed line (D15.2), which is in no grammar list.
10. **S1's acceptance of a grant of exactly four** (D10, D11). Under H1 in O2 the model drops 6-9 % of fields at N = 4, and the release proceeds with "the cost printed". That is a visible cost accepted without a stop, and he should see it.
11. "Agree within ρ" and the binding status of the in-range defaults (C7 (d)).
12. Misframed: the hold's "sicuro sempre" (B2); the drop figures (C1); `VSYNC_PROBE` named as R0510-B's option (N13).

## 8. Smallest Correct Change (§6.5) and the ADR's size

D1-D17 over about 340 lines against Q10's "short (D1-D11)". The header says so, and so does the Italian page.

**Most of the size is owed:**
- the two sittings and their rules (Q4, Q6);
- the cut (Q2 (a));
- R0544's acceptance folded in (ADR-0083 A4 (b));
- the formal ADR-0072 Q4 amendment (A3 (a));
- the hold.

**Splitting the release** would reverse Q4 ("una release"). I do not recommend it.

**Two simplifications are smaller *and* more correct. I recommend them with C1 and B2:**
- **N = the largest count granted in {4, 5}** (C1). It removes the pseudo-model rule, the `cdrop` budget and their A-Q1 burden.
- **H1 only, or H0 only when the grant forces N = 4 and O1 is established.**
  - H0's only benefit is one buffer, and it disappears once five are granted.
  - Its cost is a second hold mode, an AR-dependent safety path, its own explorer configurations, and a misread O1 turning into a tear.
  - D11's hold row and D9.5's AR check then matter only in that narrow case.

The A-Q4 (a) and (c) branches written into D12.7 are conditional text. They can stay as the record of what each answer would change.

## 9. The ten points asked

1. **H0/H1 and {4, 5} under Q7 (a):**
   - One definition, reply-anchored: sound, and reproduced.
   - The count range is disclosed as a change of Q7's "3 or 4" (`it:46`).
   - H1's safety claim is overstated (B2).
   - The count rule rests on a misread source and leaves discretion (C1).
2. **O1-O4 and the latch locator:**
   - The physics enumeration is right. The locator is decidable in O2 because its content is steady.
   - The outcome rule is not decidable in O2 through Phase I (B1). Phase II's O2 and O1 tests are fragile (B1 (c), (d)).
3. **S1-S5 and VA1-VA3:**
   - S2's tag clause is dead under VA3 (B1 (f)).
   - VA1 has no repeat bound (B1 (a)).
   - S3's floor has no basis and is stricter than Q4's stop (C7).
   - S5 omits H_guard's trigger (N9).
4. **The explorer:**
   - M1-M5 are right. The bound forces reuse in 88 % of visited states.
   - Mutants are found by the tear invariant itself, with M4 off.
   - `MUT_BUSY_LATE` is equivalent (N15).
   - It is exhaustive up to hash compaction (N5).
5. **Flip-OFF identity and the `#ifndef` wrapping:**
   - The identity holds by construction if the definitions are wrapped too.
   - As written, the flip image does not build (C10).
   - H's embedded name must match (C6).
6. **Computed default:**
   - Correct for H, W, K and bench.
   - The wording is ambiguous for `VSYNC_PROBE` (N3).
   - The frozen identity rows at the freeze are not enumerated (N4).
7. **A-Q4 (b)'s instrument:**
   - `fph`, `fdrop`, `frep`, `cdrop` and `fskip` are well chosen.
   - The judgment moves to his eye at the strobing finale, untold.
   - The publication phase is measurable before sitting (b) (C2).
8. **A-Q5 (b)'s H procedure against ADR-0083 D1.7 and D2.4:**
   - Sound in kind. The recipe passes unchanged at `62c53946` (the diff is empty, verified), and a normalised byte proof is stronger than a source diff.
   - The image name must match, and the D1.7 substitution for the speedup reading must be named (C6).
9. **The sitting (b) outcome table:** gaps and the throttle-validity trap (C5).
10. **The run sheets' burden:**
    - Sitting (b) is in line with R0543's: eight images, about 30 minutes, the statement after boot 3.
    - Sitting (a) asks a non-developer for about 100 photographs in a 6.5-minute loop (three in each 12-s step, two in each 6-s step) while tracking step numbers, with fast shutter as an instruction a phone often does not obey.
    - Readability is known only afterwards, so a VA1 repeat means a further sitting.
    - Video per phase is lighter and more robust (B1). With B1's fix, recommend it for Phase I.

## 10. §6.4 on thresholds and citations

**Citations:**
- All 339 quotation checks pass.
- One citation does not carry its claim: ADR-0072 Context 12 cited for "two markers at once" (C1).
- The *sigma* ≈ 26.7 "expected" value (`adr:149`) is still 512/19.2, the CEA mode's geometry. It is used as no threshold. Label its provenance.

**Thresholds:**
- With a basis: the anchor window; the stack bound, declared a margin; H_guard's factor; *L_late*/F3 (derived); *n_1* (derived); the teardown wait; the three-photograph rule; the 12/20 and 10/20 counts.
- Without a basis, or with a wrong one: *b_min* and the 100-field clamp; the re-anchor's 2 ms/4 ms; the 2,300 us flag; the *sigma* search range; the `fstall` arithmetic (C7).
- Model parameters presented as unmeasurable that are measurable (C2).
- *m* is honestly [unverified], but the hold's real exposure is the pipeline depth (B2).
- The throttle bits' stickiness: correctly withdrawn.

## 11. The Gate 0 record against the two families

- Unchanged since attempt 1's reading. Family A: the sweep is reproducible, and the not-read list carries reasons. Family B: the tag is graded hypothesis-grade.
- One Gate 0 observation should have carried into revision 2's weighting. G0 2.4 makes *State of the Art*'s top band explainable by T2, consistent with a latched offset (O2). That raises O2's prior and makes B1 the likely path, not a corner.
- A-iv's page count stays [unverified] (N11 of attempt 1).

## 12. What goes back, and to which Gate

- **To Gate 1** (ADR-0084 revision 3, the SPEC, the prototype, the Italian page): B1, B2, C1-C10, and whichever notes the revision takes.
- **To Francesco, with A-Q1** (new or changed questions):
  - B2's choice: disclose, a 2P + m hold with up to six buffers, or an observable;
  - C2's measurement boot, and A-Q4 restated with the finale's strobe;
  - A-Q3 restated with video recommended for Phase I (B1);
  - A-Q5 with the D1.7 substitution named (C6).
- **Nothing returns to Gate 0.** Q1-Q10, the mechanism (a flip worker on core 2, no display register, no GIC), the escalation and the scope stand.

---

## Verdict: **FAIL** (recommendation for Francesco's approval, not a gate-pass)

**Two BLOCKING findings:**
- **B1.** Sitting (a) cannot decide its best outcome. Phase I alternates complementary frames, so a progressively rewritten panel (and a rolling shutter) puts a moving seam in nearly every photograph. In O2 that is the only seam, so steps are `unreadable`, VA1 fails, and the sitting repeats without bound. Read as `none`, a 6-20 % chance of three photographs agreeing stops the release under S5. Phase II's O2 test excludes `mixed` at the run's edges, O1's band test ignores the printed spacing, S2 is dead under VA3, and repeats have no bound.
- **B2.** H1 is called safe "under any application model, for any round trip". It also assumes that the switch happens at the first frame boundary after the reply, which AR does not name and sitting (a) cannot observe. The ADR's own "deferred to the firmware's interrupt" gives a two-stage pipeline indistinguishable from O2, under which H1 releases a shown buffer (the reviewer's model: 17,938 unsafe events; 2P + m is safe and needs a sixth buffer). Francesco is told "sicuro sempre".

**Before attempt 3:** revision 3 resolves B1-B2 and meets C1-C10. The Italian page is corrected where it misinforms (the hold, the drop figures, A-Q4's finale), and the new questions of section 12 go to him with A-Q1.

**Sound, and to be kept** (verified by re-running, not by reading the record):
- the stateful explorer, reproduced byte for byte, whose mutants are found by the tear invariant alone;
- the reply-anchored hold as one definition in header, explorer and worker;
- the descriptor fill before the release, with the reloading wait (F8 mutant reproduced);
- F1-F10 and the unchanged Denise scan on an image holding both;
- the single-owner mailbox (P2 reproduced) with its guard;
- R0510-B's dormant code kept;
- ` vs: off` unchanged outside flip images;
- R0544's tools untouched and the H byte-proof (A-Q5 (b)), with its name fixed;
- the cadence recorded and the question put to him;
- *State of the Art* to 260 s;
- the outcome table's structure;
- the Q4 text amendment;
- ε = 0 by construction.

The fixes are much smaller than attempt 1's: one reading rule, one stated assumption with a choice for him, and one simplification.
