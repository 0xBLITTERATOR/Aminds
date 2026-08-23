# R0328 — Validation Strategy

## Required Host-Side Automated Validation

### `tests/machine/test_cpu_timing_add.c` (new)

One test per form (77 total), each: build the opcode from the
handler's own `MASK`/`MATCH` pair, set up the minimum register/memory
state the addressing mode needs (register operand always at bits 11-9,
EA's own register always at bits 2-0 — see semantics spec Sec 6),
execute, and assert `cpu.last_instruction_timing == { EXACT, n, r, w }`
for the independently-composed cell named in the test's own comment.
154 checks (execute-succeeds + timing-matches, per form).

### `tests/machine/test_cpu_timing_access_count.c` (extended)

New function `test_match_rows_b2`: 26 forms — `Dn,Dn` and `#imm,Dn` at
all three sizes (the two `**`-bump trigger cases, directly measured,
not only argued from the footnote), both directions of six
addressing-mode families, absolute short/long, PC-relative, and four
ADDA source modes — each using `seed_instruction`/`counters_reset`/
`expect_match`. 52 checks.

## First-run result and the one authoring bug found

Both suites were authored, then run, before being declared correct
(Manifest Sec 5.1/5.5). The exposure suite's first run produced 12
failures — 5 "executes" failures with a wrong-but-in-bounds effective
address, 7 "executes" failures from a broken MASK/MATCH decode — traced
to reusing MOVE's own (correct-for-MOVE, wrong-for-ADD) register-field
convention. Fixed by correcting the opcode-construction logic (register
operand always at bits 11-9 for ADD's own encoding, never swapped) and
re-run: all 154 checks passed. No expected value was ever adjusted to
make a check pass — the bug was in test construction, not in the
published data, and is disclosed here rather than silently corrected.

## Immediate full-regression check

`cmake --build build --target verify` immediately after implementation,
then again in a clean out-of-tree build directory at Gate 4.

## Zero-diff confirmation

`git diff --stat` on `include/aminds/am_cpu.h`, `include/aminds/am_memory.h`,
`src/machine/am_memory.c`, `include/aminds/am_chipset.h`,
`src/machine/am_chipset.c`, `include/aminds/am_timing.h`,
`src/machine/am_timing.c`, `include/aminds/am_machine.h`,
`src/machine/am_machine.c`, `include/aminds/am_status.h`, `src/hal/`,
`src/bootstrap/`, `releases/` (other than this folder), `docs/adr/`,
`MACHINE_TIMING_MILESTONE_STATE.md`, `tests/machine/test_cpu_timing_move.c`,
and `tests/machine/test_cpu_timing_exposure.c` must all be empty.

## Bare-Metal Target Validation

Not applicable — see `../target/NOT_APPLICABLE.md`.
