# R0549 — Gate 4, the host part (2026-11-01)

**Model in force:** Opus 5.5, a delegated fork. This is a recorded deviation under rule 14, because Gate 4 runs on Sonnet by default.

**Recorded deviation: Gate 3 ran before Gate 2.**
- D6 asks for a blind Gate 2 review on Opus by `gate-architecture-review`. The fork that ran Gates 1, 3 and 4 cannot start subagents, so the orchestrating session runs that review in parallel; its report will be `docs/gate2_blind_review_1.md`.
- Everything here is on branch `r0549-gate0` only.
- The board kernels stay under `/home/francesco/aminds-build/r0549-board/`. They are placed in the delivery directory only after the Gate 2 verdict.

The evidence files are in `gate4_host_evidence/`.

## Results

| check | tree | result |
|---|---|---|
| **`verify`** on a clean clone (`/home/francesco/aminds-build/r0549-verify/vclone`, Release, ROM and diskettes read in place) | `d926f6a9` | **exit 0, 32,556 `[PASS]`, 47,442 lines.** Every `[FAIL]` printed is a mutant runner's quoted expected failure. R0549's lines: `test_idle_claim` in both trees, T-REFGUARD for three patches, B12 with the R0549 pins, CS7 against `09558f1d` plus the declared hunk, and both re-derived blitter suites. |
| **ctest** (the whole suite) | `74c58ae4`, then the pins | Three tests failed in the first run (`smp_barrier_check`, `reference_recipe_check`, `cores_off_preprocessed_identity`). All three are the pins that Gate 3 then re-cut, and they pass on rerun. `cores_mutants` and `r0543_default_flip_mutants` passed. |
| **ctest, the heavy timing tests, each alone** | the same | `smp_barrier_unit`, `cores_wake_lat`, and `cores_live` (with outline, plain, tsan): all PASS. |
| **The Oracle at ε = 0**: R0541's `oracle_cores.sh`, the shipped machine (serial and cores schedules) against the corrected Reference | `d926f6a9` | **ε = 0 on the three titles**, frames and audio. 31 `[PASS]`: the F lines equal the new `golden/`, BARRIERS identical, the delay seeds identical. Exit 5 is **the rcm finding as before**: host CPU time per replay of 1.2–20.4 ms, against 1.0–12.8 ms at R0546's freeze. It is a host measure, and the schedules are identical. |
| **T-CUT** (R0546 `run_flip_cut_tests.sh`), before re-derivation | `d926f6a9` | Every property holds: mismatch 0, mix 0 with the cut, mix equal to the independent count without it, cdrop 0, flips 12,800 / 11,265 / 6,000. The **pinned values moved**: the chains, and State of the Art's wrap-spanning steps, 1,074 → 1,000. |
| **T-CUT**, after re-derivation where it lives | `d2c40406` | **every expectation holds**: chains 2a9480095c4b757f / c73ac2db51a730b5 / 3add5292f4a0cca3, State of the Art's nocut mix = span = 1,000 |
| **T-CUT --mutants** | `d2c40406` | 6 killed, plus the one NOTE as before |
| **Independent cross-check of the chains**: R0528's `pict.c` in MODE_FORMH on the same machine | `d926f6a9` build | Capricorn One c73ac2db51a730b5 and Workbench 1.3 3add5292f4a0cca3 equal T-CUT's. State of the Art's Form H chain is 8e9f40e4396876c7 and differs from the cut chain because its 1,000 wrap-spanning steps make the two forms differ. That was already true before R0549 (4be2baf2… against 6eae6544…). |
| **R0546's source-only checks**: `check_publish_clean.sh`, the readers and their mutants, inside `verify` | `d926f6a9` | PASS |
| **R0540's recipe checks** RB1–RB12 and `build_reference_images.sh --identity-only` | worktree | PASS. IDENTITY reads `patches=f2baed22,aa855b40,960cbd5d`. |
| **`mutate_idle_claim.sh`** | worktree | M0 passes, and M1–M5 are each killed in both trees |

`verify` ran on `d926f6a9`. The later commits change only R0546's T-CUT harness, which is not in `verify`, and the documents of this release.

## Blast-radius sweep (Family A, corollary b)

| searched | hits outside documents | disposition |
|---|---|---|
| the old END totals `c386ee16`, `9a15a595`, `04e0ce16` | none | only in R0547's research record and this release's documents (history) |
| `frozen-reference-r0531` | none in code | It names the current tag in `CLAUDE.md`, the state files, ADR-0061 and R0531's documents. The new tag `frozen-reference-r0549` is made at the freeze; `CLAUDE.md` and the state file are updated then. |
| `09558f1d` | `off_preprocessed_identity.sh` (amended, Gate 3 notes §4); `elprof_deletion_identity.sh check 09558f1d` | The second checks a named historical commit, does not build the current tree, and is DISABLED. Untouched. |
| the chains `6eae6544…`, `864df0cd…`, `94c8e9d2…` and `1,074` | R0546's T-CUT (amended); R0528's `pict_run.sh` EXP | `pict_run.sh` is R0528's HEAD-against-changed differential, run outside ctest and `verify`. Its EXP are the specification values of R0528's machine. It is a historical instrument and is left as it is. |
| the old patch hash `66dd3479…` | none | the first cut, never committed outside `74c58ae4`'s tree; recorded in the Gate 3 notes |

## Not done here

- The board sitting is Francesco's alone; see `run_sheet.md`.
- The board Oracle on the two H images and the reading of his captures follow the sitting.
