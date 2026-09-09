# R0445 — Gate 4 result (host; A72 pending under ADR-0053 D4's two-arm rule)

**Date:** 2026-09-09. **Branch:** `release/r0445-denise-pipeline-hoists`,
Gate 3 commit `57157516` (the SHIPPED form: `den_shift_cck` + `den_cpath`
helpers, references under `AM_DENISE_HOISTS_SELFTEST`, the sixteenth
structural check, five in-place annotations).

## Fidelity — bit-identical on every oracle (ADR-0053 D3, D4 a–c)

| oracle | result |
|---|---|
| `verify` (129 suites incl. the nineteen `denise_state_*` per-clock goldens) | green — see the verify log line in the state file entry |
| `test_denise_hoists` — D1 vs `den_shift_reference` | **2,506,752 colour clocks** (835,584 cases × 3 consecutive clocks: hires × pf_quiet × den_sr_left 0–16 × bpu 0–7 × pf1h 0–15 × pf2h 0–15 × 6 seeds), `bq`, `den_sr[6]`, `den_sr_left`, `den_out`, `den_hist[6]` identical after every clock |
| `test_denise_hoists` — D2a `den_cpath` vs the pre-change chain | all 65,536 `bplcon0` identical |
| `test_denise_hoists` — D2b `den_colour(den_cpath, PF2PRI)` vs `den_colour_reference` | **50,331,648 cases** (65,536 × 2 × 6 den_hold × 64 b), `(rgb, code, pf1, pf2)` identical; palette pairwise distinct and den_hold nibbles distinct/non-zero asserted |
| frozen guests | busy 26,885,971 steps / 134,784,170 CCK; busy_real same; rulez 26,916,013 / 134,782,603 — all `ALL CHECKS PASSED` |
| `tests/check_denise_structure.sh` | **16/16** (17 PASS lines; check 15 prints two). Check 16 mutation-verified: a tail write `chipset->den_out = b` in `den_tick` → `[FAIL] den_out:[den_shift_cck den_tick]` |
| `sizeof(am_machine_t)` | 1,319,336 unchanged (no header change; `main.c:140` assert holds) |
| no heap | `check_no_dynamic_allocation.sh` green |
| Release `-O3 -flto` build | 0 warnings under `-Wall -Wextra -Werror` |

Extraction diffs of the two references against `main` 1826cc62 are recorded
in the test's header (8 deleted tail locals + `ref_bq[q] = b` + the closing
brace; one rename).

## Performance — the SHIPPED form (D4 d) — `MEASURED ON QEMU/M1`, A72 `TO VERIFY`

Interleaved ×4, Release `-O3 -flto`, fresh `main` (1826cc62) baseline binary
vs the Gate 3 branch; 38.001 s of Amiga time per run (134,784,170 CCK at
3,546,895 Hz).

| guest | main (median) | R0445 shipped form (median) | Δ wall | Amiga-speed multiple |
|---|---:|---:|---:|---|
| **busy_real** (representative) | 5.116 s | **4.895 s** | **−4.3 %** | **7.43× → 7.76×** — every R0445 run below every main run |
| **busy** (criterion referent) | 5.025 s | **4.889 s** | **−2.7 %** | **7.56× → 7.77×** — 3 of 4 R0445 runs below every main run; one outlier (5.179 s) |

Runs: busy_real main 5.117/5.115/5.124/5.114, R0445 4.893/4.892/4.910/4.896;
busy main 5.023/5.016/5.028/5.042, R0445 4.882/4.896/4.869/5.179.

**Reading against D4(d):** not a regression on either guest → passes. The
helper split cost nothing measurable on busy_real (prototype −4.4 % →
shipped −4.3 %); on busy the shipped median is −2.7 % against the
prototype's −4.2 %, with one outlier run in the four (excluding it, −3.0 %);
whether that is the helper split or session variance is not decidable from
four runs and is recorded as such — the ADR's headline is updated to the
shipped form's numbers, the prototype's kept and labelled.

## What Gate 4 does not claim

The A72 sign and magnitude. They are decided by ADR-0053 D4's two-arm rule
(`den:window` net cyc/CCK on busy_real, images from the `--no-ff` merge
commit and its first parent with `-DAMINDS_ENGINE_PROFILE=ON`, kept iff
≥ 7 % better on that slot, otherwise reverted under the pre-declared
branch) in the next target session.
