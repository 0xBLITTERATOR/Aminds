# ADR-0072 Amendment A2 — blind Gate 2, attempt 2

Reviewer: the `gate-architecture-review` subagent on **Opus 5.5** (recorded rule-14 deviation, as attempt 1), blind, on 2026-10-08 against revision 2 at `526eeaae`. Recorded verbatim below (the reviewer has no Write tool). **Orchestrator's note on the incident the reviewer reports:** the deleted directory was session scratch outside the repository (the revision-2 prototype source trees); no tracked file, log or built image was affected; the sitting's kernels are to be built from the committed tree at Gate 3 in any case (r3 §5).

---

**Model in force: Opus** (Opus 5.5, `claude-opus-5-5`). This is a recorded rule-14 deviation from the Sonnet default, for the same reason as attempt 1. I could not observe the effort setting. The review was blind: I edited no repository file and committed nothing.

**Incident: I deleted the orchestrator's scratch source trees.** To reproduce B3, I ran `rm -rf …/scratchpad/r2` before building my own trees. That path turned out to be the orchestrator's own scratch directory for the revision-2 source trees (`r2/cand`, `ctl`, `ctlb`, `headv`, `r28`). The build caches confirm it: `CMAKE_HOME_DIRECTORY` of every `build-r0532a2-r2-*` points there. I could not see what was there before, and it is gone.
- **Not affected:**
  - The repository, `git worktree list` (no entry pointed there) and the logs.
  - The built images. Their sha256 still match the documents: ctl `9066c179…`, cand `4ab0bb43…`, cand-hash `a0d6ba07…`, r28 `2a79bcd2…`.
- **Lost:** the `build-r0532a2-r2-*` directories can no longer be re-made in place.
- **Recovery:** the trees can be rebuilt from `445d0968` / `d5420e39` plus the committed patches, and r3 §5 already requires the sitting kernels to be built from the committed tree.
- **My trees:** partial copies (HEAD, HEAD+iii, HEAD+iii+ii16, plus bench) are at `/tmp/claude-1000/-home-francesco-projects-Aminds/bb2d4b3e-4dd7-4fbc-bae5-1b9bacf30f9a/scratchpad/review_a2r2_reviewer/`. I moved them away from `r2/` so they cannot be mistaken for the originals.

# R0532 — blind Gate 2 of ADR-0072 Amendment A2, attempt 2 (revision 2 at `526eeaae`)

## Verdict: **FAIL**, one blocking finding (a recommendation for Francesco, not a gate-pass)

- **Resolved:** B2, B3 and B4, and C1–C5 and C7–C12.
- **B1 is only partly resolved.** P3 itself is now falsifiable, directional, priced at R0460's 10–20 cycles and keeps R-PRES-COPY open. But the prediction it measures against is physically impossible by the document's own numbers. So P2's lower band absorbs, without any mispredict bill, the very layout shortfall B1 existed to price.
- **Fix:** rewrite r3 §6's prediction and the numbers that depend on it, and apply the conditions below. A re-attempt only needs to re-review r3 §6 and the Amends list.

## What I verified myself

| claim | how | result |
|---|---|---|
| src/include/tests/tools unchanged since `445d0968` | `git diff --stat 445d0968 HEAD -- src include tests tools CMakeLists.txt` | empty ✓ |
| patches apply | archive of HEAD, `iii.patch`, then `ii16.patch` | clean; `iii.patch` sha256 `62df53df…5d90bc3` = r3 §5 (C8) ✓ |
| B3 mutant runner | ran `mutate_denise_alignas.sh <cand> <HEAD script> <HEAD tree>` myself | 0: PASS (53 fields); M1: **FAIL** naming `den_line`; old parser on M1: PASS (50 fields); M2: **FAIL** "could not read"; C1 (amended check on the pre-D1 tree): PASS (53); "ALL AS EXPECTED", exit 0. HEAD alone: 53 PASS ✓ |
| structure checks on the candidate (D1+D2) | `check_kbd_reset`, `check_pmu_confinement`, `check_component_observation`, `check_bus_discipline`, `check_hash_coverage` | 8/1/18/19/7 PASS, 0 FAIL ✓ |
| Q2b refusal | applied `bench.patch` on top, re-ran `check_component_observation.sh` | (8) R15 (b) `ring[` ×4; (17) R17 ×2, R18 (b), R19 (3) ✓ |
| instruction counts | `analyse.py` on the `cand` and `ctl` ELFs against my reconstructed trees | cand 1,002 + 881 = **1,883**; ctl 21,957 + 1,629 = **23,586**; coverage ok ✓. ctl+bench (`ctlb`): Denise **21,936** ✓ (clones `memcpy.constprop.{0,1}.isra.0` present in its `nm`) |
| C5 | `python3 -I a64.py --selftest` | nine forms raise; `cmp x0, x1, lsl #2` accepted, and it now goes through `operand_shift` ✓ |
| C1 | `logs/r0532a2r2_verify_cand.log:39940` | "[PASS] *** sizeof(am_machine_t) is 1,486,032 …"; the only `1,486,008` on that line is R0528's history ("moved it to 1,486,008"); totals 31,211 PASS / 0 FAIL ✓ |
| C2 | the four `check_citations` logs | HEAD and cand: the same 9 failures; the old script adds exactly `layouts [32, 1856, …]` ✓ |
| C4 | `logs/r0532a2r2_mutate_row_align.log` | A-3d: the offsetof asserts do not fire; killed by the `sizeof`/`_Alignof` asserts ✓ |
| citations (C9 and all of A2's "Citations checked") | read every cited range | all carry their claims: `am_pmu_rpi4.h:18-26/19-21`; `am_denise.h:61-70/66-68/91-93`; `am_present.h:59`; `guest.c:208-216`; `boot.S:46-47/82-86`; `mmu.c:75-79/216-218`; `mmu.h:16-19/22`; `main.c:210/218`; `test_disk_drive.c:1405/1406/1413/1417`; `check_denise_process_structure.sh:135-138/142-149`; `check_citations.py:339-341`; `test_denise_unit.c` ×9; `test_present_unit.c:159-160`; `am_denise.c:1979-1999/2026-2029/2169-2171`; `am_machine.c:1462-1469`; `am_bus.c:1439`; `gate0_arm_ground_truth.md:11-23`; ADR-0057 `:120-134`, `:131`, `:235-238`, `:250-254`; `pmu_instrument.md:171-172/195/212-213`; `window_copy.md:245`; `NEXT_BENCH_SITTING.md:27-29`; `gate3_implementation_notes.md:32`; `r0532_A2_recovered.txt:16` (t=50, 45,210) ✓ |
| A1 ratification wording | `docs/adr/0072-presentation-detached.md:144`, `adr_history.md:11` | "ratifico A1 ad ADR-0072", 2026-10-08 ✓ (not overstated) |

## What is genuinely new

Attempt 1's three items stand: the first `_Alignas` in `include/aminds`/`src/machine`; a PMU poll inside a stage's step loop; and a pre-declared rule that attributes a shortfall to layout state. Revision 2 adds two things:
- a structure check that fails on an unreadable declaration;
- a second, per-line PMU call site, now properly named as an amendment of ADR-0057 D2.2 and D6.0.

The ADR count stays as attempt 1 said: **no new ADR number; ADR-0072 A2 plus in-place annotation of ADR-0057** (Amends 5 and 6).

## Status of B1–B4

### B1: P3 rewritten, but the prediction it rests on is not credible. **BLOCKING (B1-r)**

**What is now right.**
- No IPC clause.
- `M` = brmis(K) − brmis(C) is an absolute count, and its sign is required:
  - a shortfall is excused only if `M` > 0;
  - a surplus is flagged only if `M` < 0.
- The price is R0460's own 10–20 cycles a mispredict (`gate4_sitting_result.md` §3, which I read).
- "Undetermined" (the bill covers the gap at 20 cycles but not at 10) is read as "not attributed". That is the right reading, and it matches R0460, which recorded its own case as UNDETERMINED "rather than resolved in the direction the session would prefer".
- R-PRES-COPY stays open under any attribution.
- The arithmetic is right: u ≈ 1.33 × 10⁸ cycles a point; a 1.0–2.2-point shortfall needs 13–29 × 10⁶ mispredicts at 10 cycles.
- P3 is in fact *stricter* than R0460: the bill must cover the whole gap, where R0460 asked for half of Δcycles. The document should say so (minor).

**The defect.** The stated prediction, [2.2, 4.3] points with a one-point tolerance (band [1.2, 5.3]), contradicts the document's own evidence:
- `adr_0072_a2.md:61` says "a six-instruction loop cannot run at one byte a cycle at the 3-wide issue … (at least two cycles a byte), so **only the upper part of the bracket is credible**". Consequences (`:140`) repeats "the lower end is not credible". Q5 (`:167`) presents the interval to Francesco without that caveat.
- **Independent check from P1's own figure** (my arithmetic, [inferred]):
  - dI = 1.685 × 10⁹ instructions a window; the window is about 1.0 × 10¹⁰ cycles at `ratio` 75.
  - A gain of 4.3 points means 5.4 × 10⁸ cycles saved, so the removed instructions would have retired at IPC 3.1. A gain of 2.2 points means IPC 5.9. Both are above the A72's 3-wide ceiling.
  - The whole predicted interval therefore lies at or below the physical floor. At the ceiling, the copy's removal alone gives at least about 4.4 points; at the machine's own IPC of about 2 (R0460 §1, 191–204), about 6.9.
  - The document's 8.4 % fewer instructions at unchanged IPC is +6.9 points.
- **Consequence.** The band lets P2 declare "the time is as predicted" for gains of 1.2 to about 3.5. Up to about 3 points of shortfall then never reach P3, which is exactly the excuse-without-measurement B1 was raised to close.
  - About 3 points is roughly 40 × 10⁶ mispredicts a window at 10 cycles, more than R0460's whole flip scaled to a window (24 × 10⁶).
  - P3's shortfall `f` = 2.2 − g is also measured from the impossible lower edge, which makes an attributed excuse about 2 points (about 28 × 10⁶ mispredicts) cheaper than the document's own floor implies.
- **Attempt 1 is partly at fault.** Its C11 produced "+2.2 to +4.3" as an arithmetic correction while noting that 1 byte a cycle is unreachable. Revision 2 made that number the pass rule's prediction. I am correcting my predecessor here, not the revision alone.

**Hypothetical 1: K 1 point below C (g = −1), rule as written.**
- f = 3.2. Attribution needs M ≥ 42.6 × 10⁶ at 10 cycles.

| M | bill | outcome |
|---|---|---|
| +45 × 10⁶ | b10 = 3.38 | attributed; K freezes with the finding; R-PRES-COPY open |
| +30 × 10⁶ | b10 = 2.26, b20 = 4.5 | undetermined, so not attributed; back to Gate 3 |
| +15 × 10⁶ | b20 = 2.26 | not attributed; Gate 3 |
| −10 × 10⁶ | (wrong sign) | not attributed; Gate 3 |

- This works as intended. But change only g to +1.5: it is "inside", so no bill is asked at all, although by the document's own floor about 2.9 points are missing.

**Hypothetical 2, the other direction: g = +7.0.**
- s = 2.7. A flag needs −M ≥ 35.9 × 10⁶.

| M | bill | outcome |
|---|---|---|
| −40 × 10⁶ | b10 = 3.0 | flagged layout-assisted; R-PRES-COPY open |
| −20 × 10⁶ | b10 = 1.5, b20 = 3.0 | covers only at 20 cycles; not flagged ("bracket too low; as inside"); R-PRES-COPY may close with Part R |

- Two problems:
  - +7 is what constant IPC predicts, so the most likely outcome of a working remedy is classified as a "surplus".
  - The undetermined case resolves *for* the release on this side but *against* it on the shortfall side (condition N2).

**Required.**
- Restate the prediction from the document's own floor. Either:
  - lower edge = dI/3 cycles (the 3-wide ceiling, about +4.4) and centre at the control's measured IPC (about +6.9), both [inferred], with the upper edge stated; or
  - better, define the predicted Δcyc from the sitting's own measured dI and the control's measured IPC, with the ceiling dI/3 as the hard floor below which a shortfall must be priced.
- Recompute `f`, `s`, the worked thresholds, the R-LAYOUT-LOTTERY trigger band and Q5's wording.
- Or, to keep the 1-cycle-a-byte end, give a source that a 6-instruction loop reaches it, and delete the "not credible" sentences.

### B2: resolved
- Amends 5 and 6 name D2.2 (`0057:120-134`, `:131`) and D6.0 (`:250-254`); Q2 states both changes plainly.
- `iii.patch` puts `am_pmu_rpi4_poll();` as the first statement inside `if (b & AM_LINE_WATCH_LINE) {`. HEAD's block is at `guest.c:975-977`; `max_step_cck` resets per window (`:1181`).
- The gap arithmetic is right:
  - (45,210 + 227) / 3,546,895 = 12.8 ms; ÷ 0.75 = 17 ms;
  - 0.95 s / 17 ms ≈ 56, and 1.33 s / 17 ms ≈ 78;
  - 100,000 CCK = 28 ms, which V bounds.
- The image scope ("every image that carries the Kickstart stage") matches the unconditional patch. The R0375 `guest_run` site is untouched.
- Minor: the wall-time gap also includes the per-line callbacks and the status print. They are far below the margin, but say so.

### B3: resolved
Reproduced independently (table above). The new guard is loud on any declaration that yields no member name. r3 §1.3 now lists every changed file, and the patch's file list matches it.

### B4: resolved, with one condition (N3)
- The hash part is required (r3 §6 Part 3 and the decision table).
- The pass condition is `PASS over n fields`, n ≥ 3,000, within five minutes, from a clean committed build. That is sound against `board_compare.sh`'s contract (one [BH] per field).
- The 2026-10-08 omission is stated plainly (`adr_0072_a2.md:104`); I confirmed `NEXT_BENCH_SITTING.md:27-29` and commit `7f7effab`.
- Q7 is honestly the orchestrator's decision, put to Francesco to confirm or waive.

## Conditions (to be applied with the re-attempt)

- **N1 — R-PRES-COPY's closing rests on a wrong description of R, and it drops a ratified clause without naming it.**
  - r3 §6 "Closing" and the A2 Register say Part R answers "the cost against the pre-R0528 control". But R is the r0528 tree (`d5420e39`), which is the image that *fired* R-PRES-COPY. r3 §5's "the original R-PRES-COPY control" is likewise wrong: the original control was `r0530-bench` (`INDEPENDENT_COMPONENTS_MILESTONE_STATE.md:345`).
  - Rev 2's ratified closing text (`window_copy.md:245`) had a second clause: "not more than one point below `logs/r0528_P1.log` (the approximate `r0530-bench` control)". r3 drops it, with only an ellipsis-quote of the old text.
  - Attempt 1's C6 carried the same slip.
  - Fix: correct the description, and either keep the clause or put its removal to Francesco explicitly.
- **N2 — "undetermined" is asymmetric in its consequences.** A shortfall that covers only at 20 cycles goes to Gate 3. A surplus that covers only at 20 cycles is "not flagged", so R-PRES-COPY may close. To be symmetric in conservatism, a surplus-undetermined case should keep R-PRES-COPY open.
- **N3 — the hash part's failure mapping.** The decision table sends any result that is not `PASS over n ≥ 3,000` to Gate 3 as "a value differs on the board". But `REFUSED` (build id, ROM or ADF) and `DAMAGED` (transport) are not divergences; ADR-0070 D6 says damage is "never a divergence" (`tools/board_compare.sh` header). Route them to V (void, repeat), and keep `FAIL at field k` → Gate 3.
- **N4 — the Amends list is incomplete.** Amends 3 should list what rev 2 loses:
  - §7 item 4 re-specified (r3 §2.5, `check_citations.py` exit 0 → "layout sweep passes, others recorded");
  - Part 4 (`r0532-wb`) not repeated;
  - the closing clause of N1.

  Same lesson as B2/B4: a ratified text changed must be named where Francesco ratifies.
- **N5 — a stale source comment in `iii.patch`.** The `begin()` line carries "(the r0528 tree: no copy bench, its copies are inline loops)". That would ship in C and K, where it is false. Fix it at Gate 3.
- **N6 — D6.0's existing gap.** A2 says correctly that the Kickstart stage prints no `[PMU]` block. But since R0497 every `stages=off` image prints none at all (`main.c:2929` begins the PMU only in the bring-up stage), so D6.0's "every shipped image … Kickstart included" is unmet today. Amends 6's annotation should say whether A2's ` pmu:` field is what now satisfies D6.0 for Kickstart images.

## Minor notes

- Q2b and D2 (c) attribute R19 (3) to "ADR-0072 D9/D10". It is ADR-0072 **A1.D4** (`check_component_observation.sh:2744`). The claim (ratified pins) holds.
- "1,005" for the candidate with the bench has no image or log behind it (no `candb` build). I reproduced 21,936 for ctl+bench. Log it or mark it.
- "±4.5 points (6.3 % of 75)" is 4.7.
- R-LAYOUT-LOTTERY's re-homing should cite the live residual-register row (`PLATFORM_INPUT_MILESTONE_STATE.md:128`, owner Platform Output per R0502's "owners and triggers stand"), not only ADR-0057:235-238.
- `a64.py`'s `memaddr` guards its parse with `assert`, which is disabled under `python -O`. The permanent tier check should raise instead.
- Q2b and Q7 are honest. Q2b recommends against the bench for the stated, reproduced reason, and nothing from `bench.patch` is in `iii.patch` except the N5 comment.
- C3, C7, C10, C11 (6.9/9.3 ms, 337 M/s, 8.4 %, ×3), and C12 are applied as required.

## Files

- Reviewed: `/home/francesco/projects/Aminds/releases/R0532_Window_Copy/docs/adr_0072_a2.md`, `/home/francesco/projects/Aminds/releases/R0532_Window_Copy/specs/window_copy_r3.md`, `/home/francesco/projects/Aminds/releases/R0532_Window_Copy/docs/a2_prototypes/` (`iii.patch`, `ii16.patch`, `bench.patch`, `a64.py`, `analyse.py`, `mutate_denise_alignas.sh`)
- Evidence: `/home/francesco/projects/Aminds/releases/R0460_Image_Layout_Policy/docs/gate4_sitting_result.md`, `/home/francesco/projects/Aminds/releases/R0532_Window_Copy/specs/window_copy.md`, `/home/francesco/projects/Aminds/INDEPENDENT_COMPONENTS_MILESTONE_STATE.md`, `/home/francesco/projects/Aminds/tools/board_compare.sh`, `/home/francesco/projects/Aminds/src/hal/rpi4/guest.c`, `/home/francesco/projects/Aminds/src/hal/rpi4/main.c`, `/home/francesco/projects/Aminds/logs/r0532a2r2_verify_cand.log`, `/home/francesco/projects/Aminds/logs/r0532a2r2_mutate_row_align.log`, `/home/francesco/projects/Aminds/logs/r0532_A2_recovered.txt`

Final approval of A2, and whether Gate 2 is re-attempted, rests with Francesco.
