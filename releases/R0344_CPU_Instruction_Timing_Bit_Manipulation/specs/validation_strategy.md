# R0344 — Validation Strategy

## Required Host-Side Automated Validation

### `tests/machine/test_cpu_timing_bit_manipulation.c` (new)

Four functions, one per mnemonic, covering all 68 forms — 136 checks.
Each form asserts the **whole tuple including `kind`**, through a
helper that prints the kind by name:

```
[PASS] bchg dn_dn publishes MAXIMUM 8(1/0)
[PASS] btst dn_dn publishes EXACT 6(1/0)
```

Asserting the kind is the point of this file. The numbers alone would
pass even if all six starred rows were published as `EXACT`, which
would be a silent accuracy overclaim; and they would equally pass if
BTST's unstarred Long forms were published as `MAXIMUM`, which would be
a silent accuracy *under*claim baked permanently into the data.

### `tests/machine/test_cpu_timing_access_count.c` (extended)

`test_match_rows_b10`, 136 checks: all 68 forms, exhaustively. Every
row is a MATCH row — including the six starred ones, because only `n`
is a maximum while `r`/`w` are exact.

## No placeholder swap this Release

The current "still un-attached form" placeholder is
`CMPM.W (An)+,(An)+` (Table 8-11), which this Release does not touch.
Confirmed rather than assumed: `test_cpu_timing_exposure.c` is at zero
diff after Gate 4.

## First-run result

Both suites passed on their first run — 136/136 and 136/136 — no
correction needed.

## Zero-diff confirmation

`git diff --stat` on `include/aminds/am_cpu.h`, the other machine
headers and sources, `src/hal/`, `src/bootstrap/`, `releases/` (other
than this folder), `docs/adr/`, `tests/machine/test_cpu_timing_exposure.c`
and every prior `tests/machine/test_cpu_timing_*.c` suite must be
empty. Only `am_cpu.c`, `CMakeLists.txt`,
`test_cpu_timing_access_count.c` and the new suite may differ.

## Bare-Metal Target Validation

Not applicable — see `../target/NOT_APPLICABLE.md`.
