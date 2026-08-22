# R0298 — Validation Strategy

## Host-Side Automated Validation

`tests/machine/test_cpu_chk.c` (26 checks):

- In-bounds cases: ordinary in-range value, the inclusive lower bound
  (`value==0`), the inclusive upper bound (`value==bound`) - all
  confirmed to leave the stack pointer and every CCR field completely
  untouched.
- Trap cases: negative value (`N` set) and value exceeding the bound
  (`N` cleared) - both confirmed via the actual pushed frame contents
  (not just the final `pc`/`sr`), matching TRAP's/TRAPV's own pushed-
  frame verification discipline.
- `X` confirmed never affected, even through a genuine trap.
- Register isolation: the destination (value) register is never
  written by CHK; every other register unaffected.
- Full-atomicity: a push failure after `N` was tentatively set leaves
  `cpu` (including `sr`) completely unchanged - initially attempted via
  an "uninitialized vector table entry" technique that turned out not
  to trigger a failure in this codebase's own Memory model (reads only
  fail on out-of-range addresses), corrected to the "ssp too small for
  the push" technique `test_cpu_trap.c`'s own via-dispatch failure test
  already established.
- Misdecode regression against LEA's own adjacent opmode.
- Determinism across two identical instances.

## Bare-Metal Target Validation

Not applicable — see `target/NOT_APPLICABLE.md`.

## Regression

Full `cmake --build build --target verify` run: zero `[FAIL]` lines
across the entire suite (68 test executables including `test_cpu_chk`
itself), confirming no prior Release's behavior changed.
