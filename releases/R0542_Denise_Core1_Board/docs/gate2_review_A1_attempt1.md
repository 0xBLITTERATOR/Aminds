# R0542 - ADR-0081 Amendment A1 (rev 1) - Gate 2 Architecture Review, attempt 1 (blind)

**Model in force: Opus** (Opus 5.5, `claude-opus-5-5`). This follows R0542 Gate 0's rule-13 escalation and Francesco's **"Q6 Opus"**, and it is `gate-architecture-review`'s frontmatter default.
- Configured effort: **high** (`~/.claude/settings.json`: `modelSettings."claude-opus-5-5".effortLevel = "high"`). The repository's `.claude/settings.json` holds only `permissions` and pins no model.
- The Machine Timing design-phase override is closed (CLAUDE.md) and does not apply.
- No fallback was observed.

**This is a recommendation for Francesco's approval, not a gate-pass** (Manifest, Human and AI Collaboration; Roadmap section 3).

**Blind.** I judged against the ratified ADRs, the Manifest, the code at `5ad55fd4` and the board captures. I formed the view on points 1-5 from the code and the captures first. Only after that did I read the author's prototype outputs, and then I reproduced the ones that carry weight.

**Reviewed** (worktree `/home/francesco/projects/aminds-r0542-a1`, branch `r0542-a1` at `5ad55fd4`; paths relative to `releases/R0542_Denise_Core1_Board/` unless they start with `docs/adr/`, `src/`, `tests/` or `tools/`; cited `file:line`):
- `docs/adr_0081_A1.md` (A1, PROPOSED rev 1);
- `specs/denise_core1_board.md` section 10 (lines 401-448);
- `docs/a1_domande.md` (Italian);
- `docs/prototype/a1_*`.

**Binding inputs read:**
- ADR-0079, ADR-0080 and ADR-0081 (RATIFIED), with emphasis on these sections:
  - ADR-0079: D2.6 (f) Part 1 (`docs/adr/0079...:168`), BL-1 (`:39`, `:119`), D11 (b) (`:322`), A-Q1 (xxii) "256" (`:380`, `:407`);
  - ADR-0080: D2.5/D6, D4.1-D4.6, D9 (`:162-177`), D10.1-D10.6, D11 (`:197-210`), D14 (`:261`, `:269`);
  - ADR-0081: D3.1 (`:59-62`), D6, D13, D14 (`:157-171`), D17.
- The register rows R-Q3-RETURN, R-QUEUE-WAIT-READING and R-FW-VALIDITY (`COMPONENTS_ON_CORES_MILESTONE_STATE.md:255`, `:256`, `:287`).
- Manifest v2.1 §4.4, §6.4, §6.5, §7.3, §14.2-14.4, §15.6, §16.2-16.3, §17.3 and §17.8.
- The R0542 Release Document.
- The five sitting (b) captures, `logs/r0542_{1_h,2_h,3_w,3bis_w,4_w}.log`, and `logs/r0542_sitting_b_rule.out`.

## What I ran

Nothing in the repository was edited, committed, pushed or tagged; `git status` was clean before and after. Nothing touched the board. No ROM, ADF or firmware bytes were copied, printed or written: the host harness reads the Kickstart ROM and the diskette in place, as the release's own tests do. Nothing is left running. The scratch area `/home/francesco/projects/r0542-a1-g2-scratch/` (a local clone at `5ad55fd4`, outside the repository, plus build directories) was **deleted** afterwards.

1. **Citation scripts.** All three print ALL QUOTATIONS PRESENT:
   - `verify_quotes.sh`: 139 checks.
   - `verify_quotes_gate1.sh`: 306 checks.
   - `verify_quotes_a1.sh`: 106 checks.
2. **The patch applies cleanly.** `docs/prototype/a1_hold_depth.patch` applies to the clone with zero fuzz.
3. **Structure checks on the patched clone.** The clone has git history, so CS7 can run.
   - `tests/check_cores_structure.sh`: **CS1-CS10 all PASS, CS7 included**.
   - `off_preprocessed_identity.sh --objects`: CS7 PASS, and **7.2 (b) the host objects of `src/machine` equal `09558f1d`'s**.
   - `tests/check_component_observation.sh`: **19 PASS, exit 0**, rows (1)-(17) and (7c).
4. **ON preprocessing identity.** For every `src/machine/*.c`, the base and the patched text with `AM_DEN_DEPTH` undefined preprocess identically (`gcc -E -P`) under `-DAM_CORES`, under `-DAM_CORES -DAM_CORES_SWITCH`, and under `-DAM_CORES -DAM_CORES_CHECK`. With `-DAM_DEN_DEPTH=32` exactly two lines differ: the `am_bus_den_start` argument (`256u` becomes `32`) and `am_bus_cores_start`'s equality.
5. **The host proof, reproduced** (built from the patched clone, Release, the real `smp_den_worker.S`, `a1_proof_harness.c` as the test body, *State of the Art* in place):
   - **R4** (depth 32, hold, board constants, 3,100 fields): `digest=f232220dc1d176b8 chain=4e4ed76c63849126`, identical to the author's serial run. `fqw=75785 ww=3100 wws=2751`. `holds=77404 by_full=75732 by_quiet=1672 by_max=0`. The author recorded `fqw=65282`: the count varies from run to run, and the digest does not.
   - **Depth 256 with the hold** (600 fields): `fqw=0`, `holds=724`, all `by_quiet`. The digest equals the 600-field serial run's (`864769302f48e187`).
   - **Depth 32, neutral body** (600 fields): the same digest, `fqw=61`. At depth 32 even an undelayed host worker fills the queue.
   - **Stress, depth 32, hold, no delay at all** (`FW_DELAY_MOD=1`, 3,100 fields): the same digest. `fqw=1617`, `holds=1697` (`by_full` 1,617, `by_quiet` 80).
6. **Core 0's line inside long steps, measured on the host** (a timing copy of the harness, depth 256, 3,100 fields):
   - **Cores schedule, neutral worker:** all lines 14,963 ns per line (every step, including those that close no line); steps of 58 lines or more 15,168 ns per line, **ratio 1.01**.
   - **Serial schedule:** 19,162 against 20,042 ns per line, **ratio 1.05**.
7. **Step census to 6,000 fields** (`a1_steplen.c`, unmodified). The maximum stays **199**: one step of 199, one of 184, one of 181, none of 229 or more. Beyond field 3,100, steps of 8-15 lines (32 of them) and seven steps of 57 lines appear.
8. **The captures.**
   - Every W boot ends with `fqw=0`: boot 3 (`mw=588161`), boot 3bis (`ww=3004 wws=3002 mw=588011`) and boot 4 (`wws=3003`).
   - Boot 3 is DAMAGED at field 1068 (a UART garble, `r0542_cmp_3_w.out`).
   - The `[BH]` streams of 3bis and 4 equal boot 1's over 3,150 lines.
   - `max_step_cck` per 5 s window, boot 3: 32547, 32566, 32891, 32521, 16450, 16446, 104, 239, 40909, 45210, 19403, 19391. So long steps (72-199 lines) occur in 10 of the 12 windows before the last status line (frame 3,004).

## 1. What is genuinely new

1. **A machine parameter that a test image varies.** The record queue's *working* depth (`bus->den_n`) becomes a compile-time choice, `AM_DEN_DEPTH`, separate from the array (`AM_DEN_POOL` = 256). The depth stands in for Francesco's ratified "256" (ADR-0079 A-Q1 (xxii)) in one image.
2. **The first core-1 wait conditioned on core 0's progress.** The hold spins on `pub` while core 0 may be spinning on `replayed_serial`. The ratified waits do not do this: core 1 idles only when `replayed_serial == pub`, and the ratified delay is unconditional. The hold therefore creates a wait-for cycle, and only time breaks it whenever core 0 is in any wait other than `fq`.
3. **The first C-level read of `am_cores_t` and of `replayed_serial` by a worker wrapper**, a HAL unit on core 1: `c->P.pub`, `c->den`, `c->pool_n`, `c->den->replayed_serial`.
4. **The first board execution of the full-queue wait**, at depth 32.

**ADR question (§7.5).** No new ADR *number* is needed. A1 is itself the ADR-level record, in the project's amendment form (precedents: ADR-0023 A1, ADR-0068 A1, ADR-0072 A1/A2), and that form is correct for a change confined to the forced-wait image. Items 2 and 3 above are ratified-principle crossings that the amendment must name; they are conditions C2 and C3.

## 2. The seven attack points

### Point 1 - Does A1 still do what D3 (b) asked?

**In substance, yes; in letter, no; and it says so.** D3 (b) asked for a hold "once per field ... long enough to fill the queue".

- **The letter cannot be done.** At 256 no hold fills the queue (point 2).
- **"Once per field" cannot be literal either.** Two thirds of the fields have no step longer than 7 lines (`a1_steplen.out`; reproduced).
- **A1 keeps D3 (b)'s intent** (`fqw > 0` on the board) **and its form** (a hold). To make the hold able to work, it adds a change to the machine's configuration in W.

**What the W pair proves changes**, and A1's English says it plainly (`docs/adr_0081_A1.md:29`, D18.4):
- the pair proves the full-queue wait's mechanism, its stop and its output equality **at depth 32**;
- it proves nothing at the shipped 256;
- at 256 the wait **cannot trigger on these titles at all**.

The change is consistent with ADR-0079 D11 (b)'s stated purpose for the pair, "to show the stream does not depend on the schedule" (`docs/adr/0079...:322`). A smaller depth is more schedule, not less.

It is a change to a constant Francesco set by his own answer ("A-Q1: sì a tutti i gruppi, 256"). A1-Q1 (iv) and A1-Q2 put it to him, and the English is plain. The Italian page is not plain enough: see **C4**.

### Point 2 - Is "a hold alone cannot fill 256" correct?

**Yes, verified in the code and on the board.**

- **The fill condition.** At `bus_den_open` the full-queue wait runs iff `den_serial + 1 - den_n > replayed_serial` (`src/machine/am_bus.c:1262-1263`). That holds iff `pub - replayed_serial >= den_n`, because `pub == den_serial` just after the hand-over.
- **The lag at a step's start is at most 1.** At the end of every successful step that closed `k >= 1` lines, the merge waits for `S + k - 2` (`src/machine/am_machine.c:327-330`, `:396-399`). In a wrapping step the wrap wait goes on to `den_serial - 1 = pub` (`am_bus.c:1806-1810`). A step that closes nothing changes nothing, and a failed step is outside a conforming run.
- **Hence the occupancy bound.** Occupancy is at most 1 plus the lines the current step has closed. To fill 256 a step must close 255 lines.
- **The title's steps are shorter.**
  - Host: the longest step is 199 lines over 3,100 fields (`a1_steplen.out`), and still 199 over 6,000 (what I ran, item 7).
  - Board: `max_step_cck=45210` gives 199.2 lines in the W boots.
  - The ratified full-length peak is 229 (ADR-0079 Context 6).
- **Every path.** The Paula guard fails the step and never waits. The reset's second `bus_den_open` follows `drain-reset`. `wrap_pending` across a failed step only arises in a failed run.

**A hold at 256 is therefore impossible on *State of the Art*,** whatever core 1 does. ADR-0080 D6.2 and D11 (5) already said that `fq` never runs on the three titles (`docs/adr/0080...:112`, `:197`, checklist row (5) `:207`). ADR-0081 D13.2's "so `fq` ... must run thousands of times" contradicted them. So did ADR-0080 D14's own description of the pair (`:261`), see C5.

### Point 3 - epsilon = 0 and determinism

**Sound.**

- **Output.** Output is independent of `den_n` by construction: the OFF machine runs with `den_n` = 2, and `den_n` is hash-excluded (`src/machine/am_machine.c:1161`). Every pool access is indexed `% bus->den_n` or `% pool_n`; I grepped every `den_recs` use. The ring bound (ADR-0080 D4.6) holds with N = 32 a fortiori.
- **Host.** R4 and the no-delay stress give the serial digest and chain (item 5).
- **Board.** Boots 3bis and 4 of the *old* W equal H's stream, which is evidence that the delay does not perturb the stream.
- **Byte identity.** `AM_DEN_DEPTH` cannot reach a default image: `am_cores.h` is empty under OFF and no OFF unit includes it, and CS7 plus the object identity hold (item 3). C, H and K preprocess identically when the macro is undefined (item 4), so their machine code is unchanged. The W image's other code is unchanged except the two immediates and the wrapper (item 4).
- One hazard remains, a define larger than the array: **C7**.

### Point 4 - Liveness and Delta

**No deadlock is possible.** Core 0 stores `pub` only in `bus_den_hand_over` (at a close) and at start, so `pub` is constant while any core-0 wait is active. A hold therefore ends:
- for `fq`: at core 1's next poll by exit (a), since `p - r >= pool_n` is exactly core 0's `fq` condition and core 1 alone advances `replayed_serial` in W (no S class: `CORES_K` is refused with `FORCE_WAIT`);
- for `merge`, `wrap`, `drain-reset`, `drain-sink`, `quiesce` (both sites) and `am_machine_cores_stop`: at most 10,800 ticks after the last publication, by exit (b).

The hold takes no lock and sits outside `am_cores_worker_step`, so `lock` and Delta_lock are untouched and P2 holds. P3 holds, because the worker re-reads `pub` throughout the hold and replays after it. There is no S->P or P->S drain in W.

**Delta cannot be tripped by a legal hold.** The delay a hold adds to any core-0 wait is at most:
- the quiet (200 us) plus one delay (87 us) plus one replay (67 us at the p99 bin edge), about 354 us, for the non-`fq` waits;
- one delay plus one replay for `fq`.

Delta = 100 ms, so the margin is about 280 times. The 5 ms cap binds only while core 0 is publishing, and then no core-0 wait is active. A1's "19 times" is a safe lower bound with a misattributed derivation (**N1**). R-Q3-RETURN **does not fire**: no FATAL has occurred, and trigger (c) is satisfied because the hold's progress source can be stated (core 0's publications, or else the counter).

**But the liveness argument has changed in kind, and A1 under-states it: see C3.**

### Point 5 - The trigger, its exits, and the prediction

**The prediction "`fqw > 0` on both boots" is well founded. A1's stated reason for it is wrong (C1).**

**The hold can fire zero times** if the lag never reaches 8, that is, if core 0's line inside long steps is not sufficiently faster than core 1's cycle. Lag after L lines of a long step is about `1 + L (1 - rho)`, with `rho = t_line(core 0) / t_cycle(core 1)`. With trigger 8 and depth 32, a step of S lines fills iff `rho <= 1 - 7 / (S - 24)` [computed]:

| step length S (lines) | largest rho that still fills |
|---|---|
| 58 | 0.79 |
| 66 | 0.83 |
| 85 | 0.89 |
| 138 | 0.94 |
| 199 | 0.96 |

**The board evidence comes from the sitting's own W counters** [computed from `r0542_3_w.log`]:
- wall time is (60.08 + 14.74) s over 3,004 fields;
- core 0's merge and wrap waits total `mwt + wwt` = 23.37 s;
- so core 0 is busy at most 54.8 us a line, and core 1's cycle is 79.7 us;
- **rho <= 0.69 on average.** This agrees with ADR-0079's `T_P` of about 81.3 k cycles = 54 us.

**The host evidence.** Core 0's line inside long steps is 1.01 to 1.05 times its average line (item 6) [measured, host].

**The consequence.** `fqw > 0` needs one fill in the first 3,004 fields. Steps of 135-145 lines (about 240 in 3,100 fields), and the 181- and 199-line steps, tolerate rho up to about 0.94. Even with **no delay at all**, the host hold filled the queue (item 5).

### Point 6 - The rule script, the sitting length and A1-Q3

- **The token is sound.** Requiring ` cores-depth=32` on a W capture, and refusing it elsewhere, is right. It is appended in the same CMake `if` as the define, so it holds by construction, and the `check_cores_options.sh` change checks it. `board_compare.sh:284` extracts the id after `board-hash=on id=`, so the token must stay before `board-hash=on`, as D21.2 places it (N9).
- **The second reader is not named** (C6).
- **The length.** About 25.3-26 ms a field gives about 80 s for 3,100 lines plus the boot. The stop rule of 3,100 lines or 205 s needs no change.
- **A1-Q3 is a non-question** (N3).

### Point 7 - A1-Q1's list, the Amends table, and §6.4

Not exhaustive: see **C5**, **C6** and **C8**. Citation slips: **N4**, **N5** and **N6**.

## 3. Findings

No BLOCKING finding. Eight CONDITIONS, each to be applied in A1's next revision, before the Italian page is shown to Francesco. Thirteen NOTES.

### C1 - The hold does not remove the dependence on the core-0/core-1 ratio; the text says it does (CONDITION)

**Where:**
- `docs/adr_0081_A1.md:20` (Context 4, last sentence): "The hold removes the dependence on that unmeasured ratio."
- `:40` (D19.3): "if core 1 were faster it would never lag and nothing would need holding". That is backwards: if core 1 were faster, the lag never reaches 8, the hold never fires and `fqw` = 0, which is exactly the case a hold would be for.
- `:149` (A1-Q2 (a)): "`fqw > 0` does not depend on how fast core 0's lines are".
- Italian `docs/a1_domande.md:20` ("che funziona comunque") and `:27` ("non dipende da quanto è veloce il core 0").

**Evidence:**
- The trigger requires lag >= 8 (`a1_hold_depth.patch`, `fw_hold`; spec `:408`).
- My host stress shows the hold firing in only part of the long steps when core 1 is fast (item 5).
- The thresholds and the board's rho <= 0.69 are in point 5.

**Required:**
1. **State the condition quantitatively** (`rho <= 1 - 7 / (S - 24)`) and give the board evidence for meeting it: rho <= 0.69 from the sitting's own counters, and the host's long-step lines at 1.01-1.05 times the average line.
2. **Re-present A1-Q2 (a) against (b) honestly.** Both depend on rho:
   - (a) tolerates rho up to about 0.79 (58-line steps) and 0.94 (135-145-line steps);
   - (b), the delay alone at depth 32, fills a step of S lines only if `rho <= 1 - 31 / S`, about 0.78 for the 143-line steps;
   - (a) is still the better choice, for that wider margin.
3. **Optionally, lower the trigger to 3 or 4.** Two-line steps cannot reach lag 4. The 286 steps of 3-7 lines would then each cost at most a 200 us unproductive hold, about 57 ms in 3,100 fields. Trigger 4 widens the 58-line tolerance to rho <= 0.90. If adopted, re-run R4.

### C2 - The hold's reads of `am_cores_t` from a HAL unit amend two ratified sentences, unlisted (CONDITION)

**Where:** the hold reads `c->P.pub`, `c->den`, `c->pool_n` and `c->den->replayed_serial` in `smp_den_worker_main_fw.c` (`a1_hold_depth.patch`; `docs/adr_0081_A1.md:35-37`, `:43`). Two ratified sentences stand against this:
- **ADR-0080 D4.2 as amended by ADR-0081 row 32** (`docs/adr/0080...:90`): "reads are `src/machine`'s, **the assembly worker's monitor (D12)**, and one HAL read of `pub` ... by the cores stage ... It is **the single read of `am_cores_t` outside `src/machine`** and the worker".
- **ADR-0081 D3.1** (`docs/adr/0081...:59`): the wrapper calls ..., "in forced-wait images a `CNTPCT_EL0` read, **and nothing else**"; and `:62`: "forced-wait ... neutral plus the delay of D13".

A1 discloses the reads but treats them as harmless:
- D21.3 (`:57`): "no `m->` path, call or pin changes";
- D23 (`:71`): it does not change "ADR-0080 for any other image".

Neither ratified sentence is in the Amends table. **The precedent is exact:** attempt 2's **CB** ("The stage reads `am_cores_t`, which ADR-0080 D4.2 reserves to `src/machine`; this is unlisted"), which became row 32 and part of A-Q2 (a). Francesco accepted A-Q2 (a) **knowingly as a change of the kind he refused at R0532 Q2b**.

**Not a redesign.** The reads are core 1's, of cells whose ratified reader set includes core 1 (ADR-0080 D3.1 table, `:61-62`). They are acquire loads, write nothing, and fall within ADR-0080 D3.1's "its inputs are `pub`, the pool, Denise".

**Required:** two Amends rows (ADR-0080 D4.2 as amended; ADR-0081 D3.1), an A1-Q1 item, and one Italian sentence saying that the W kernel's C code now reads two cross-core cells of the machine directly.

### C3 - The hold makes W's liveness rest on a timer; three ratified texts say "never by a timer", unlisted (CONDITION)

**Where:**
- ADR-0079 D2.6 (f) Part 1 (`docs/adr/0079...:168`): "Logical liveness ... It is shown by an argument and by a **predicate, never by a timer**".
- ADR-0080 D11 Part 1 (`docs/adr/0080...:197`): "logical liveness, by predicate, never by timer".
- ADR-0080 D9's "Acyclic" paragraph (`:175`), and its predicate paragraph (`:177`): "the worker's only waits are `pub`-idle ... and the lock ... it never waits for core 0".

A1 D19.5 (`docs/adr_0081_A1.md:42`) admits the cycle but misstates how it is broken: "broken by its three exits, the third of which is time". **Two of the three exits are time** (quiet and cap). **For every core-0 wait other than `fq`**, exit (a) cannot fire, so **only time** releases core 1. Amends row A1-8 (`:108`) amends D9's list of waits only.

**Required:**
1. Name ADR-0079 D2.6 (f) Part 1, ADR-0080 D9 (Acyclic and P-paragraph) and ADR-0080 D11 Part 1 as amended **for the W image** (or as annotated with a stated exception).
2. State the operative bound: a legal hold adds at most quiet + delay + replay (about 354 us) to a non-`fq` core-0 wait, and about delay + replay to `fq`.
3. State why the shipped schedule's liveness proof is untouched: the hold is a HAL wrapper in W only, and the AM_CORES_CHECK predicates are unchanged.
4. State why R-Q3-RETURN does not fire (point 4).
5. List it in A1-Q1, and say it in one Italian sentence: "in W, if core 0 waits for core 1 while core 1 is held, what frees them is a clock (200 us), not a logical condition; it is bounded and only in the test image".

### C4 - The Italian page does not say plainly what the W pair will and will not prove, or that 256 is his number (CONDITION)

**Where:** `docs/a1_domande.md:9-12` and `:26-27`. The page says that at 256 "non ci possono mai essere più di circa 200 righe", and that W will use 32 places. It never says three things:
- **(i)** that 256 is the depth Francesco himself ratified (ADR-0079 A-Q1, "256");
- **(ii)** that the W pair then proves the full-queue wait **at 32 places only**, and that **the image that will ship (256) will never execute the full-queue wait on these titles**, so the shipped configuration's wait keeps no board evidence (R-FQ-BOARD);
- **(iii)** what R-FQ-BOARD is.

**Required:** one paragraph in the Italian page covering (i)-(iii). Also add **the default flip (R-CORES-DEFAULT) to R-FQ-BOARD's trigger** (`docs/adr_0081_A1.md:119`): the flip is the decision at which "the shipped wait has board evidence only at depth 32" matters.

### C5 - The Amends table: inconsistent classifications, and missing rows (CONDITION)

**Inconsistent:**
- ADR-0080 D4.1: the header (`:11`) says *amends*, the D18 heading (`:24`) *annotates*, row A1-6 (`:107`) *amends*.
- ADR-0080 D6.2: the header *amends*, the D18 heading and row A1-7 (`:108`) *annotate*.
- ADR-0079 D2.4: the D18 heading *annotates*, A1-6 *amends*.
- A1-9 (`:110`) *annotates* ADR-0080 D14, whose parenthetical describes the pair's design ("a fixed-LFSR delay before each replay ... so that core 1 is the slower side and `fq` and `ww` run thousands of times", `docs/adr/0080...:261`). A1-2 *amends* the identical claim in ADR-0081 D13.2. Classify both alike: amend the parenthetical, and state that the rule is unchanged.
- A1-6 should name **ADR-0079 A-Q1 (xxii) "256"**, Francesco's own answer.

**Missing rows:**
- C2's two rows and C3's rows.
- ADR-0080 D4.6, "Let `N = AM_DEN_POOL`" (`:96`): annotate that N is the working depth.
- ADR-0080 D11 (5) and checklist row (5), "`fqw` counter reads 0 on the three titles" (`:197`, `:207`), together with ADR-0079 D2.6 (f) (5): not met in W, by design. Cite **ADR-0079 BL-1**, "liveness must not depend on a depth" (`docs/adr/0079...:39`, `:119`). It is the strongest argument that depth 32 is safe, and A1 does not use it.
- ADR-0081 D14's "read and reported" list gains `fqt` and `fqt / fqw` (D22.4, `:66`).

### C6 - A1-Q1 is not exhaustive (CONDITION)

Beyond C2, C3 and C5, these additions are made, or are needed, and are not listed:
1. **The second reader.** `tests/host/cores_sitting_rule_b2.sh` (it parses `cores-fw=on` at `:48`) must also require ` cores-depth=32`. ADR-0081 D14's common rules require "the verdict by a committed script ... re-run by a second reader". The primary script's `--selftest` and a mutant need the "old W image" refusal too. D21.2 (`:56`) names only `cores_sitting_rule.py b` and the grammar checker.
2. **The host build for depth 32.** D21.4 (`:58`) needs a machine library compiled `-DAM_DEN_DEPTH=32`. That is a new `-D` set beside the five CS10 pins (`tests/check_cores_structure.sh:221-246`). The text should also say which library `test_den_worker_asm` links: "its forced-wait body ... at the W depth" moves its neutral and K cases too, unless a separate target is made.
3. **Spec 10.4's handling of D2 "ripeti"** (`specs/denise_core1_board.md:423`: "the H boots are not repeated unless Francesco says so (his D2 'ripeti' is read at the sitting's report, not here)"). That is a run-sheet decision about his answer. See C8 (b).
4. **The prototype's override knobs:** whether `#ifndef FW_DELAY_MOD`, `FW_HOLD_*` and `FW_NOHOLD` stay in the image's source.
5. **C7's assert**, if adopted.

### C7 - `AM_DEN_DEPTH` has no range guard (CONDITION)

`am_bus_den_start` checks only `n_recs < 2u` (`src/machine/am_bus.c`, in `am_bus_den_start`). A build that defined `AM_DEN_DEPTH` above 256 would round-robin past `den_rec[AM_DEN_POOL]` and silently overwrite the machine. The macro is new and build-settable, and §7.2 rules out such silent behaviour.

**Required:** `_Static_assert(AM_DEN_DEPTH >= 2u && AM_DEN_DEPTH <= AM_DEN_POOL, ...)` beside the define in `include/aminds/am_cores.h`. It sits under `AM_CORES`, so the default images are unaffected, and the ring relation of D4.6 follows from it. Write the define as `32u` (N7).

### C8 - Evidence and traceability (CONDITION)

**(a) Boot 3bis is not cited.** Boot 3 was DAMAGED at field 1068 (`logs/r0542_cmp_3_w.out`) and was repeated as `logs/r0542_3bis_w.log` (`fqw=0 ww=3004 wws=3002 mw=588011`). That capture stands for boot 3. A1 cites only `r0542_3_w.log` and `r0542_4_w.log` (`docs/adr_0081_A1.md:12`, `:17`; `verify_quotes_a1.sh`). Cite 3bis and add it to `verify_quotes_a1.sh`.

**(b) The D1-D3 questions are not recorded.** The questions Francesco answered with "R0542 seduta b: D1 a, D2 ripeti, D3 b." exist nowhere in the repository; grep finds only the answer string. A1 interprets D3 (b) and defers D2. Record the three questions verbatim in the Release Document, as Q1-Q6 are, and make the run sheet implement D2 as decided.

### NOTES

- **N1** (`:47`, D20.1). The derivation "hold's bound plus one delay plus one replay: 5.2 ms ... margin 19 times" misattributes the bound. In `fq`, exit (a) fires at the next poll. For the other waits the operative figure is the quiet (point 4), so the margin is about 280 times. Keep 19 as a floor if wished, with the right reason.
- **N2** (`:50`, D20.4). "a finding there is a finding about the wait, not about the hold" presumes the attribution. The stall record cannot tell the two apart. Keep the R-Q3-RETURN routing (ADR-0081 D14), and make attribution part of the finding.
- **N3** (`:151`, A1-Q3). The ratified ADR-0081 D14.6 (`docs/adr/0081...:170`) already applies `n >= 3,000` to sitting (b)'s captures, so A1-Q3 asks nothing open. Recast it as a statement, or say that (b) would relax a ratified rule. Its "78-95 s" (`:144`, `:151`, spec `:423`, Italian `:32`) is derived nowhere; D22.3 says 78-80 s with a 124 s ceiling.
- **N4** (`:18`). "on the host over 6,000 fields (`a1_steplen.out` ...)": the file covers 3,100 fields. The claim is true (I ran 6,000: maximum 199). Attach that run or reword. Beyond field 3,100, steps of 8-15 and 57 lines appear. That does not matter for the counters, which are read at frame 3,004, but R-W-STEPS should say it.
- **N5** (`a1_checks.out`). It prints "10 rule(s) checked, 1 failed" without the failing line, and D21.3 says it was CS7. Reproduced with history: CS1-CS10 all PASS. Record the line.
- **N6** (`:17`). 1,251,232,613 / 3,004 = **416,522** ticks, not 416,512.
- **N7** (`:27`, spec `:415`). Define `AM_DEN_DEPTH` image-wide rather than "on the machine sources", so that one image does not hold two values of one macro. Use `32u`.
- **N8** (`:119`). R-W-STEPS's owner, "whoever proposes it", is not an owner.
- **N9.** If D2 repeats H on the `63fee210` images, the H and W captures carry different build ids. `board_compare.sh:287` refuses a mismatched exporter id, so two exporter builds are needed. The run sheet should say so.
- **N10.** R-QUEUE-WAIT-READING's trigger is "a full-queue wait on any title" (`COMPONENTS_ON_CORES_MILESTONE_STATE.md:256`). Say explicitly that W's induced waits do not fire it: ADR-0081 D14 scopes the re-opening to H, and ADR-0080 D14 always intended `fq` to run in W. A1-14 (`:115`) implies this without stating it.
- **N11.** The only way to give the shipped depth board evidence is an input with a step of at least 255 lines: R0522's run B ROM, 585 lines, already used on the host. Name it as R-FQ-BOARD's closure route.
- **N12.** `g_fw_pprev` (new) and `g_fw_lfsr` are unaligned statics of core 1 that may share a cache line with core-0 data. This affects performance only, but ADR-0081 D9.2 aligned the K image's equivalents.
- **N13.** Cite ADR-0079 D11 (b)'s purpose for the pair (point 1). It supports D18.4.

## 4. Priority order (§7.3) and boundaries

**Scanline determinism** (above the order) is untouched: timing only, with the digest equal on the host and the stream equal on the board under the old W. **Historical Fidelity:** none is involved, since this is an instrument image. **Architectural Correctness:**
- the depth is a hash-excluded schedule parameter behind a default-preserving macro, which is clean;
- the hold is HAL-side, which is right for a test kernel, but it crosses two ratified lines (C2, C3) that must be named.

**Performance:** W slows by about 0.4-0.6 ms a field; no shipped or default image changes. **Maintainability:** one macro (C7) and one inline function. **Reproducibility:** the LFSR sequence is fixed, and the stream is not claimed to repeat (as ratified).

**Boundaries:**
- **§14.2, Layer Responsibility:** the HAL wrapper reads machine cells (C2).
- **§14.3, No Leakage:** `src/machine` gains no HAL knowledge.
- **§14.4, HAL boundaries:** W9 rules 1, 4, 6, 7 and 9 hold. `aminds/*.h` is allowed (`tests/den_worker_scan.py:302-305`), the loads are `ldar`, and no call is added.
- **§15.6, State Ownership:** every writer is unchanged, and core 1 reads only cells it is a ratified reader of.
- **§16.2, Component Isolation:** Denise is untouched.
- **§16.3, No Hidden Coupling:** the hold couples core 1's pace to core 0's publication. That is explicit, and acceptable once C3 states it.

**Scope.** Nothing here sends the release back to Gate 0. A1 correctly returns D3 (b)'s impossibility to Francesco as A1-Q2. Gate 1's specification section 10 needs C1, C6, C7 and C8 (b).

## Verdict: **PASS WITH CONDITIONS** (a recommendation for Francesco's approval, not a gate-pass)

**Conditions C1-C8**, to be applied in A1 revision 2 before `docs/a1_domande.md` is shown to Francesco:
- **C1**: correct the ratio claim, re-present A1-Q2 (a) against (b) honestly, optionally lower the trigger.
- **C2**: list the hold's HAL reads of `am_cores_t` as amendments of ADR-0080 D4.2 (as amended) and ADR-0081 D3.1.
- **C3**: name and list the timer-broken wait-for cycle against ADR-0079 D2.6 (f) Part 1 and ADR-0080 D9 and D11.
- **C4**: say plainly in Italian what the pair proves and does not prove at the shipped 256, and that 256 is his number; add the default flip to R-FQ-BOARD.
- **C5**: make the Amends classifications consistent, and add the missing rows.
- **C6**: complete A1-Q1 (the second reader, the depth-32 host build, D2's handling, the knobs).
- **C7**: add a range `_Static_assert` on `AM_DEN_DEPTH`.
- **C8**: cite boot 3bis, and record the D1-D3 questions verbatim.

**Status of the stop and of the design:**
- **R-Q3-RETURN does not fire.**
- The design is sound: the necessity argument is correct, epsilon = 0 holds, there is no deadlock, the Delta margin is about 280 times, and the default, C, H and K images are untouched.
- The prediction `fqw > 0` and `wws > 0` on both new W boots is well founded on the sitting's own counters.

A third blind Gate 2 is not needed if the conditions are applied as text and the assert is added. If C1's trigger is changed, the author re-runs R4 and records it.
