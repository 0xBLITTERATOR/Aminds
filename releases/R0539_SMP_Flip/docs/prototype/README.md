# R0539 Gate 1 - prototype (non-normative)

Made in a scratch copy of the R0538 base (`git archive 2f9bf3c6`) with the whole change applied; built with
`aarch64-none-elf-gcc 15.2.rel1`. It is how the identity claims, the `boot.S` hunk, the widened scan and the amended assertions of
`specs/smp_flip.md` were checked. It is not evidence for the release (Gate 3 re-does everything on the real tree) and nothing in it is
committed to `src/`, `tests/` or `tools/`.

| file | what |
|---|---|
| `flip_prototype.patch` | the whole prototype as one unified diff against the base (`src/hal/rpi4`, `tools`, `tests`, R0535's unit test) |
| `declared/` | the five declared-hunk patches (spec 5.3), as cut from the prototype |
| `identity_results.txt` | sha256, size and ELF sha256 of 13 builds: OFF vs base (plain, Kickstart, hash, probe), ON (plain, Kickstart, fault, barrier), default vs explicit ON |
| `structural_checks.txt` | the five structural scripts, R0535's unit test and the boot-image check run on the prototype |
| `rpi4_fpsimd_filter.sh`, `fpsimd_filter_mutants.S`, `fpsimd_filter_result.txt` | the operand scan, its 34-line sample, its 21 hits |
| `symcmp.py`, `symcmp_result.txt` | the per-symbol masked comparison of the default image against the same tree without the `boot.S` hunk: `{primary_core, hang}` |
| `test_flip_adhoc.c`, `adhoc_output.txt` | the compact line and the deviation cases driven through R0535's harness |

Unverified by the prototype: host `verify`, the mutation runners, B14/LP13 (object rules needing K-SMP/K-LP ELFs), anything on the board.
