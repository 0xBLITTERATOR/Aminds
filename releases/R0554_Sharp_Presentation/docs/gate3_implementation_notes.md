# R0554 Gate 3 — implementation notes (ADR-0058 Amendment A4)

**Governed by** ADR-0058 Amendment A4, revision 2, **RATIFIED 2026-11-08**. Francesco's words, verbatim: *"0554 A4: ratifico; R3 a."*

**Model.** Opus 5.5, the session in force (rule 14 deviation; the default is Sonnet).

**Branch.** `r0554-gate0`, worktree `/home/francesco/aminds-build/r0554-wt`.

| A4.5 / A4.7 item | done |
|---|---|
| 1. `src/hal/rpi4/config.txt` | `hdmi_mode=31`, then `scaling_kernel=8` with its unsourced comment. The R0510-A comment is restated, and the "Unchanged since R0123" header is rewritten. The option lines (non-comment, non-blank) are byte-identical to the delivery directory's `config-c-1080p50-nearest.txt`, which he tried (`diff`, empty) |
| 2. B12, amended where it lives | `tests/check_smp_barrier.sh`: R0554's declared hunk (`tests/host/declared/src__hal__rpi4__config.txt.patch`, sha256 `7f1abe4b…`, pinned as `R0554_CONFIG_PATCH_SHA256`) is reverse-applied with `patch -R -F 0` to `unflip`'s output, for `config.txt` only, before the comparison with the base. The pass text says so. **Mutation check:** `force_turbo=0` (outside the hunk) gives `[FAIL] B12: src/hal/rpi4/config.txt differs from the base`; `scaling_kernel=3` (inside it) gives the same FAIL; the right file PASSes. The whole script runs with 0 `[FAIL]` |
| A4.2's source, re-read | `docs/sources/rpi_docs_quotes.md`: verbatim from `raspberrypi/documentation` `21d772e7`, `legacy_config_txt/video.adoc:159`, `:273-276` (mode 19, 720p 50Hz), `:345-348` (mode 31, 1080p 50Hz), `legacy.adoc:1-5`. `scaling_kernel` appears in 0 files |
| A4.7, ADR-0058 | the Status line; D6.6's first sentence (history, with the 1080p50 geometry); A3.D8 (superseded); the amendment's ratified text appended as "Amendment A4 (R0554)" |
| A4.7, ADR-0084 | the U sentence at `:245` (the same 19.2 ms active time, nothing re-bound, R-PA-1080-LOG); `:330` (the 50 Hz mode stays) |
| A4.7, ADR-0074 | D11 at `:191` and the register at `:259`: R-PROBE-FWREV fired, re-probe by his R3 (a) |
| A4.6 / A4.7, the register (`SIMD_PATHS_MILESTONE_STATE.md`) | R-PA-720P closed as superseded; R-SCALEK-UNSRC, R-PA-1080-LOG and R-PA-INT2 added; R-PROBE-FWREV annotated; the ledger row for R0554 |
| 3. the full host verify | **PASS at `bf12f242`**: clean clone, Release, `-j3`, `TMPDIR` outside the clone. `EXIT 0` after 59 min 21 s, with 32,983 `[PASS]` and no top-level `[FAIL]`. B12 passes with R0554's declared hunk; the R0543 runner reads 76/76 killed. The log's sha256 starts `b7de9f43…` (not committed). The first run, at `bcf42a4c`, is the finding below |
| 4. the delivery directory | at the freeze: the shipped `config.txt` beside the kernel; the trial variants removed |

## Findings

1. **The first full verify (at `bcf42a4c`) failed at a second copy of B12.** It ended `EXIT 2` after 42 min 26 s, with 32,369 `[PASS]` and one `[FAIL]`. B12 itself passed in the tree. The failure came from R0543's `mutate_default_flip.sh`, which copies a subset of the tree into a scratch directory and runs `check_smp_barrier.sh` on it. R0554's declared directory was not in that subset, so the unmutated copy failed B12: *"R0554's declared config.txt hunk is missing or differs from its pin"*.
   - R0546 and R0550 had amended the same lists for their own declared directories. This was amended where it lives in the same way: R0554's declared directory is added to the copy lists of `mutate_default_flip.sh` (R0543, in `verify`) and of `mutate_smp_bar.sh` (R0536, which also runs B12 on its copy, outside `verify`).
   - R0535's `mutate_smp.sh` and R0539's `mutate_flip.sh` copy the declared directories but do not run `check_smp_barrier.sh`, so they are not edited.
   - The R0543 runner then gave *"76 mutant(s): 76 killed, 0 survived"*.
