# Technical Specification — Accuracy Classification
Release: R0262_CPU_Add_Sub_Address

## Objective
State this Release's Accuracy Classification explicitly, per Manifest
Sec 17.6.

## Selected level: Functional Accuracy

Unchanged from every prior Release. R0262 reproduces `ADDA.W/.L
<ea>,An`'s and `SUBA.W/.L <ea>,An`'s correct documented *effect*
across all twelve legal source addressing forms each.

## Sec 20.3 — unchanged argument, re-verified

`am_cpu_execute_instruction` remains individually, host-test-invoked
only. 48 new table rows are internal decode extensions — ADR-0006
stands, re-verified via an empty `git diff` on `am_machine.c`/
`am_machine.h`.

## Sec 20.1 / 20.2 — every non-obvious claim independently re-verified against Musashi, none assumed to transfer from MOVEA

This Release could easily have assumed ADDA/SUBA simply "work like
MOVEA, but add/subtract instead of overwrite." Three facts were
independently re-derived instead, each confirmed by direct Musashi
inspection rather than analogy: (1) ADDA/SUBA set NO CCR flags at all
— genuinely re-confirmed, not assumed, since CMPA (deliberately
excluded from this Release) turns out to be a real counter-example
sharing the same addressing pattern but a completely different,
flag-setting CCR shape; (2) ADDA.W/SUBA.W sign-extend the SOURCE
operand before combining it with An's own existing value, not the
final result the way MOVEA.W does — a genuine formula divergence, not
a cosmetic one; (3) the same-register source/destination `(An)+`/
`-(An)` case uses the POST-adjusted value as the accumulator base —
a question that literally cannot arise for MOVEA (which never reads
its own destination's prior value) and had to be answered from first
principles by tracing Musashi's own C evaluation order.

**The same-register ordering question is proven with a dedicated test
per mnemonic, not merely inferred from code review** —
`test_adda_w_pi_same_register_for_source_and_destination`/
`test_suba_w_pi_same_register_for_source_and_destination` compute the
expected result using the POST-adjusted base explicitly, giving an
unambiguous pass/fail signal rather than a value that could
coincidentally match either possible ordering.

**Fifty pre-existing regression tests across two files were
individually confirmed, by reading each one's own opcode constant
directly, to genuinely require updating** — including several in
`test_cpu_add.c` whose own function names ("misdecode_movea") do not
match what they actually test, a naming artifact this Release's own
review caught rather than propagated by trusting names alone.

**One own arithmetic slip caught and fixed on the first run**:
`test_suba_w_does_not_misdecode_l_shape_or_ordinary_sub`'s own
hand-computed subtraction (`0x10000 - 0xBEEF`) was initially
miscalculated as `0x1111` instead of the correct `0x4111` - a
test-authoring error, not a handler defect (the underlying handler's
own subtraction was correct from the start, and every other check
across both new 95-check files passed on the first run).

## Sec 20.4 — unchanged

Remains not-yet-applicable.

## What remains deferred

CMPA (genuinely different CCR shape, its own future Release). ADDA.B/
SUBA.B (do not exist on real hardware).
