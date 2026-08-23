# R0343 — Validation Strategy

## Required Host-Side Automated Validation

### `tests/machine/test_cpu_timing_shift_rotate.c` (new)

24 functions, 364 checks. Per mnemonic:

- **immediate counts** — Byte/Word/Long at count 1 and count 8 (the
  encoding where the 3-bit field reads 0);
- **register counts** — Byte/Word/Long at count 0 (the zero-count
  early-return path), 1, and 63 (the 6-bit maximum); ROXL and ROXR
  additionally at their own zero-net-effect period (9 / 17 / 33);
- **memory forms** — all seven word addressing modes.

### `tests/machine/test_cpu_timing_access_count.c` (extended)

`test_match_rows_b9`, 268 checks: every mnemonic and size at the
quick-immediate maximum, at register-count 0 and 63, at the ROXL/ROXR
periods, and all 56 memory forms — proving real `r`/`w` stay `(1/0)`
for register forms no matter what `n` the formula yields, and that the
memory forms match their composed cells.

### `tests/machine/test_cpu_timing_exposure.c` (the disclosed correction)

Three call sites swapped from `ASL.W (An)` to `CMPM.W (An)+,(An)+`.

## Sequencing: implement first, then observe the predicted failure

Per R0338's "fail first" discipline the 103 rows were implemented and
Gate 4 run **before** the placeholder swap, producing three genuine
failures (see `host/validation_report_template.md`). The swap was then
applied and Gate 4 re-run clean, confirming necessity and sufficiency.

## Why the count axis is covered exhaustively

The interpretive risk in this batch is not the memory composition — it
is numerically identical to Table 8-6's already-verified CLR Byte/Word
row — but the count. Specifically, that `n` must be the raw masked
count and not the reduced rotate amount. That claim is asserted, per
size, for both ROXL and ROXR, rather than described in prose only.

## Zero-diff confirmation

`git diff --stat` on `include/aminds/am_cpu.h`, the other machine
headers and sources, `src/hal/`, `src/bootstrap/`, `releases/` (other
than this folder), `docs/adr/`, and every prior
`tests/machine/test_cpu_timing_*.c` suite must be empty.
`test_cpu_timing_exposure.c` and `test_cpu_timing_access_count.c` are
EXPECTED to be non-empty — the disclosed correction.

## Bare-Metal Target Validation

Not applicable — see `../target/NOT_APPLICABLE.md`.
