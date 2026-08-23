# R0346 — Validation Strategy

## Required Host-Side Automated Validation

### `tests/machine/test_cpu_timing_jmp_jsr_lea_pea.c` (new)

Four functions, one per mnemonic, 28 forms, 56 checks. Each form
asserts the whole published tuple against the transcribed cell.

### `tests/machine/test_cpu_timing_access_count.c` (extended)

- `test_match_rows_b12` (24 forms): every form whose documented `r`/`w`
  the model really performs.
- `test_table_8_10_prefetch_exception_list` (4 forms): X-P11, asserting
  both halves — the real count and the recorded deficit against the
  published figure — so the entry is enforced rather than narrated.

52 checks. The existing `expect_recorded_difference` helper is reused
unchanged.

## Measurement before assumption

The real access shape of all 28 handlers was extracted
programmatically — counting `read16`/`read32`/`write32` call sites per
body and adding the dispatcher's own opcode fetch — **before** any
constant was written, and the divergence set fell out of that
measurement rather than being predicted and then confirmed. That is
why X-P11 lists exactly four forms and not, say, all of JMP: the
measurement showed `(d16,An)`, `(xxx).W`, `(xxx).L` and `(d16,PC)`
matching.

## Zero-diff confirmation

`git diff --stat` on `include/aminds/am_cpu.h`, the other machine
headers and sources, `src/hal/`, `src/bootstrap/`, `releases/` (other
than this folder), `docs/adr/`, `tests/machine/test_cpu_timing_exposure.c`
and every prior `tests/machine/test_cpu_timing_*.c` suite must be
empty. Only `am_cpu.c`, `CMakeLists.txt`,
`test_cpu_timing_access_count.c` and the new suite may differ. No
placeholder swap is due — `CMPM.W (An)+,(An)+` belongs to Table 8-11.

## Bare-Metal Target Validation

Not applicable — see `../target/NOT_APPLICABLE.md`.
