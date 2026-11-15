# R0559 Gate 0 evidence (index)

All of it is a record of the method and the numbers; **nothing here is repository tooling and nothing is under `src/`**. The scratch trees were `git archive` of `main` `8259b2d8` plus a patch, under `/home/francesco/aminds-build/r0559-scratch/` (deleted at the end of Gate 0). The ROM and the diskettes were read in place; no ROM or ADF bytes are in this directory.

| file | what |
|---|---|
| `prototype_E.diff` | prototype E (a debt and a horizon counted in calls): the form the draft amendment proposes |
| `prototype_L1.diff` | prototype L1: R0545's P2 shape (a base clock and an absolute `skip_until`) ported to this `main` |
| `prototype_F_vs_E.diff` | prototype F, the `(debt, span)` variant, as a diff against E |
| `counters_patch.diff`, `counters.txt` | the per-tick counters of the unchanged machine and of L1, and their readings on the four titles |
| `ab_runs.txt`, `ab_summary.txt` | the interleaved A/B timing (three runs, three repetitions, CPU 2 pinned): ms per field and end-state digests |
| `lp_spooky_summary.txt`, `lp_others_summary.txt` | core 0's host cost per line (R0555's `lineprof.patch`), E against the unchanged machine |
| `asm_aud_tick_base.txt` | the audio tick as the board's compiler lays it out (flags in the file), with the instruction counts by hand |
| `digests.txt` | end-state, rows+audio stream and per-cycle bus-trace digests, unchanged against E and L1, full length |
| `oracle_E.txt` | the Oracle at epsilon = 0 and the per-line barrier stream, E against the unchanged machine and the Reference |
| `cores_E.txt` | the cores schedule with prototype E |
| `mutants_titles.txt`, `mutants_harness.txt` | the mutants of E read by the titles' digests and per-line hash, and by the audio differential harness |
| `audio_diff_result.txt` | the audio differential harness, E against the Reference's trace |
| `alignment_ab.txt` | the A/B repeated at two more function alignments |
| `tools/` | `ab.sh`, `summ.py` (A/B), `bench_bus.c` (the lean harness: R0545's, one line changed), `build_variants.sh`, `build_align.sh`, `lp_run.sh`, `lp_summ.py`, `digests.sh`, `oracle_run.sh`, `cores_check.sh`, `mutants.sh`, `mutants_ad.sh`, `audio_diff.c` (the harness). They name scratch paths: they are a record of the method. |

Evidence classes: MEASURED (observed with a named instrument), DERIVED (arithmetic on measured figures), ESTIMATED (a projection with its basis), INFERRED, HYPOTHESIS.
