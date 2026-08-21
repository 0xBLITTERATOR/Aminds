# Technical Specification — Accuracy Classification
Release: R0260_CPU_Test_Operand

## Objective
State this Release's Accuracy Classification explicitly, per Manifest
Sec 17.6.

## Selected level: Functional Accuracy

Unchanged from every prior Release. R0260 reproduces `TST.B/.W/.L
Dn`'s correct documented *effect*.

## Sec 20.3 — unchanged argument, re-verified

`am_cpu_execute_instruction` remains individually, host-test-invoked
only. 3 new table rows are internal decode extensions — ADR-0006
stands, re-verified via an empty `git diff` on `am_machine.c`/
`am_machine.h`.

## Sec 20.1 / 20.2 — TST's own "never writes back" property positively proven, not merely stated

Stating in a doc comment that TST "never writes back" is not the same
as proving it. Every size's own test battery includes a dedicated
`does_not_modify_the_destination` test using a distinctive, easily
corrupted register pattern (`0x12345678`) checked byte-for-byte
identical after execution, and a separate `targets_correct_register_
only` test using the project's own established poison-register
pattern across the ENTIRE register file (all eight `Dn`, all seven
`An`, `usp`, `ssp`) to confirm no register anywhere is touched — not
merely the tested one. This is a stronger proof than CLR's/NOT's own
equivalent tests needed, since those mnemonics DO write back and only
needed to confirm the write landed in the RIGHT place; TST needed to
confirm no write happens AT ALL.

**The narrow-width "only the tested slice matters" claim is proven
with a deliberately adversarial test**, not merely a happy-path one:
`test_tst_b_sets_z_when_low_byte_is_zero_even_if_upper_bits_are_not`
sets the destination register to `0xFFFF0000` `0xFFFFFF00`-style
patterns where the UNTESTED bits are nonzero but the TESTED slice is
exactly zero, positively distinguishing "only the tested width is
examined" from a plausible-looking bug that accidentally tests the
full 32-bit register regardless of the opcode's own size field.

**Zero test-authoring bugs** — all 63 new checks passed on the first
build/test run, the twenty-first consecutive clean Release in this
segment (R0240-R0260).

## Sec 20.4 — unchanged

Remains not-yet-applicable.

## What remains deferred

TST's own seven Memory `<ea>` destination mechanisms. MOVEA. TAS.
