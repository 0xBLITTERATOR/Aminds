# R0312 — Validation Strategy

## Script Correctness Check (Before Touching the Real File)

The conversion script was run first against a scratch copy of
`am_cpu.c`, scoped to the ADD family only. Its output was diffed by
hand against several representative handlers: a plain AI form
(`handle_add_l_ai_dn`), a read-modify-write AI form
(`handle_add_l_dn_ai`), a Displacement form (`handle_add_w_di_dn`),
and a PC-relative form (`handle_add_w_pcix_dn`) - specifically chosen
because the latter two contain BOTH an excluded call (the extension-
word read at `cpu->pc + 2u`) and an included call (the computed-
address operand read), the exact case most likely to reveal an
exclusion-rule bug. All four matched the intended transform exactly:
correct wrapper function selected by size/direction, correct `int
trapped;` declaration placement, correct exclusion of the extension-
word read. Only after this check did the script run against the real
file, for both ADD and SUB.

## Immediate Full-Regression Check Before Writing New Tests

The full `verify` target was run immediately after the scripted
conversion, before any new test was written - matching R0310's and
R0311's own discipline for changes touching many existing handlers at
once. Zero failures: no pre-existing test used an odd data address for
any of the 92 converted call sites.

## Host-Side Automated Validation

`tests/machine/test_cpu_address_error_add_sub.c` (21 checks across 7
test functions):

- Plain AI forms: `ADD.W (An),Dn` and `SUB.W (An),Dn` at an odd source
  address trap with the destination register unchanged and the fault
  address matching the odd source; `ADD.L Dn,(An)` and `SUB.L Dn,(An)`
  at an odd destination address trap before any Memory byte is
  written (confirmed by reading back the would-be destination byte).
- Displacement form: `ADD.W (d16,An),Dn` with an EVEN base and an
  ODD-producing displacement - the extension-word read at `pc+2`
  succeeds normally (proven by the trap firing only after `pc+2`
  would already have been consumed), the computed operand address
  traps, with the fault-address field matching the COMPUTED address,
  not the extension word's own even address.
- PC-relative form: `ADD.W (d16,PC),Dn` with a displacement that makes
  the PC-relative base+displacement odd - same distinction confirmed
  with a PC-derived base instead of an An-derived one.
- Non-interference: an even data address executes ADD normally (value
  computed correctly, `pc` advances, no trap).

## Bare-Metal Target Validation

Not applicable - see `target/NOT_APPLICABLE.md`.

## Regression

Full `cmake --build build --target verify` run: zero `[FAIL]` lines
across the entire suite (76 test executables including
`test_cpu_address_error_add_sub` itself), confirming no prior
Release's behavior changed.
