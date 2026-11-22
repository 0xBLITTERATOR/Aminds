# R0566: blind Gate 2 Architecture Review, attempt 2 (narrow)

- **Reviewer:** subagent `gate-architecture-review`, Opus 5.5.
- **Input:** `r0566-gate0` at `19c3904a`, read-only. The rework under review is `df29ace4`, diffed against `864677c4`.
- **Record:** committed by the coordinating session from the reviewer's final message.

## Recommendation: PASS WITH CONDITIONS C2-1 to C2-4

- Every attempt-1 finding is resolved: B-1 to B-3 and C-1 to C-8 were checked in the sources, and N-1 to N-9 are applied.
- The rework introduced no BLOCKING defect.
- No owner decision is reopened.

## Independent checks

- **B-1, simulated move.** `check_audio_lazy_structure.sh` passes on the base. On the unamended move only row (d) fails. With §2.6's rows it passes (59 rows).
- **The two dispositions are right:**
  - `am_keymap_build` fills with `0xFF` and is marked **O** (`am_keymap.c:125`, `am_keymap.h:30`).
  - `am_keymap_validate` zeroes a local array and is marked **Z** (`:151`).
- **B-2.** Two extracts both give `unknown-dirty`, with cmp-identical identity headers. There is no `__FILE__`, `__DATE__` or `__TIME__` in `src/hal`, `src/machine` or `include`.
- **The `verify` scripts:** 101 that need no artifact were run on the base and on the move. With the spec's edits applied they give the same results.
- **The six unit-test targets** were built and run at the base and at the move. Their output is identical: `test_rp2040_firmware` reports 91 PASS.
- **The two `git ls-files` sweeps** were run in real work trees: `check_denise_process_structure.sh` and `check_denise_structure.sh`. Both pass, and both include all ten moved `.c` files.

## Conditions (applied in `9c664c09` by the coordinating session)

- **C2-1:** `specs/usbhid_move.md:133`. Backticks inside the double-quoted bash `expect` string. Fix: removed.
- **C2-2:** `:241`. The sweep definition missed `git ls-files` and `git grep`, and the step must run in a work tree. The parenthetical claim was corrected.
- **C2-3:** `:185`, `:202`. `<clone>` should be `<T>`, the `git archive` extract.
- **C2-4:** `adr_0034_a2_draft.md:175`. A2.9 (3) now also names `include/aminds/am_packet.h`.

## Notes

| Note | Where | What was found | Action |
|---|---|---|---|
| N2-1 | `main.c` range | Cited as `:447-470` | Widened to `:447-476` |
| N2-2 | ADR-0088 S2 | The independence rule is the session's | Marked PROPOSED, and added to the status line's list |
| N2-3 | §2.7 | `check_cia_lazy_structure.sh` was not named for the case where R0561 integrates first | Named conditionally |
| N2-4 | `check_usbhid_move.sh` | Has to expand `src/hal/*.{c,h}` explicitly and tolerate an empty match | Left for Gate 3 to write that way |
| N2-5 | A2.4 cells | A few are paraphrases | Harmless under the "binding nothing" label |
| N2-6 | `ratifica.md` item 3 | — | Now names the new standing check and P4's duty to amend it |
| N2-7 | — | Nothing is decided for a later release | — |

## Not verified

- No Pi or RP2040 image was built.
- The full `verify` was not run, and neither was `check_usbhid_move.sh`, a Gate 3 artefact.
- Eight `verify` commands that need build artifacts were not run.
- R0561's `check_cia_lazy_structure.sh` aborts on `main` before row (d).
- The four ECNs were checked by hash only; their content is owed to P3.
