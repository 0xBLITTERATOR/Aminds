# R0322 — Validation Strategy

## Helper-Side Transform: Hand-Edited, Confirmed Against the Original

Each of the 6 helpers was edited directly (not scripted, given their
distinct loop bodies). After editing, a proactive scan confirmed zero
remaining direct `am_memory_read16/read32/write16/write32` calls
inside any function whose name contains `transfer`.

## Caller-Side Transform: Scripted, Proven on a Scratch Copy First,
## Bug Found and Fixed Before the Real File Was Touched

The 28-caller conversion script was run against a scratch copy first.
Its own output (27 handlers touched) was compared against the
independently-derived expected count (28, from a direct `grep`
enumeration of every `movem_*_transfer(cpu` call site performed
BEFORE writing the script). The mismatch was investigated immediately
- `handle_movem_w_er_pcdi`'s own trailing comment on `return status;`
broke the script's own single-line-comment assumption - fixed, re-run
on a fresh scratch copy, confirmed 28/28, THEN applied to the real
file.

## Immediate Full-Regression Check

The full `verify` target was run immediately after both transforms
were applied to the real file, before any new test was written. This
surfaced a SEPARATE, unrelated issue: a shell-quoting bug in the new
`CMakeLists.txt` echo string (literal parentheses, the same R0284-
class bug), which broke the `verify` target's own build before any
test could even run. Fixed immediately (removing the parentheses,
matching every other echo string's own plain-text convention), then
`verify` re-run to completion: zero `[FAIL]` lines, including every
pre-existing MOVEM test (`test_cpu_movem`, `test_cpu_movem_write`,
`test_cpu_movem_long` - R0306/R0307/R0308's own original suites,
completely unmodified by this Release, confirmed still passing).

## Host-Side Automated Validation

`tests/machine/test_cpu_address_error_movem.c` (12 checks across 4
test functions):

- An odd STARTING address for the read-direction ascending loop traps
  before any register is transferred, with both selected registers
  (D0 and D1) confirmed completely unchanged and the fault address
  matching the odd starting address.
- **The central correctness property this Release exists to
  establish**: the calling handler's own `pc` is loaded from vector
  3's own handler address - NOT advanced by the caller's own
  `cpu->pc += 4u;`, which would have executed unconditionally under
  the pre-R0322 code shape.
- A positive control: an all-even-address transfer completes
  normally, the register IS updated, and `pc` DOES advance - proving
  the new check doesn't spuriously fire.
- The write-direction Predecrement form (`movem_w_re_pd_transfer`)
  traps correctly at an odd predecremented address, with the same
  caller-non-advance property confirmed, and the destination byte
  confirmed unwritten.
- The `.L` read direction (`movem_l_er_transfer`) traps correctly.

## Bare-Metal Target Validation

Not applicable - see `target/NOT_APPLICABLE.md`.

## Regression

Full `cmake --build build --target verify` run (after the shell-
quoting fix): zero `[FAIL]` lines across the entire suite (86 test
executables including `test_cpu_address_error_movem` itself), with
every pre-existing MOVEM suite confirmed unchanged.
