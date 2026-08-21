# Technical Specification — Accuracy Classification
Release: R0271_CPU_Andi_Address

## Objective
State this Release's Accuracy Classification explicitly, per Manifest
Sec 17.6.

## Selected level: Functional Accuracy

Unchanged from every prior Release. R0271 reproduces `ANDI.B/.W/.L
<ea>`'s correct documented *effect* across all seven legal
data-alterable destination forms.

## Sec 20.3 — unchanged argument, re-verified

`am_cpu_execute_instruction` remains individually, host-test-invoked
only. 21 new table rows are internal decode extensions — ADR-0006
stands, re-verified via an empty `git diff` on `am_machine.c`/
`am_machine.h`.

## Sec 20.1 / 20.2 — the third write-back combination of the same family of mechanisms, with a simplified CCR piece

ADDI's own R0269 and SUBI's own R0270 were the first two Releases to
combine the extension-word ordering with a genuine write-back. This
Release is the third — and, unlike its two predecessors, its own CCR
formula piece required removing logic rather than substituting it:
ANDI's own bitwise CCR shape (N/Z from the result, V/C unconditionally
cleared, X untouched) has no carry/overflow arithmetic at all. The
transformation script that derived these 21 handlers from R0269's own
source therefore deleted the `is_carry`/`is_overflow` computation and
conditional flag-setting entirely, replacing it with an unconditional
V/C clear — and asserted the complete absence of leftover
arithmetic-shaped tokens across its own output before any line was
spliced into `am_cpu.c`, the same discipline R0270's own accuracy
classification applied for its own arithmetic-formula substitution.

**Scoping ANDI alone, not batched with ORI/EORI's own memory forms,
mirrors R0269's and R0270's own reasoning for keeping ADDI and SUBI
solo** — ANDI's own 21 write-back handlers already match the
established ceiling for a single write-back memory-form Release, and
batching two more mnemonics on top would repeat the same
over-large-Release risk. Keeping ANDI solo preserves the established
single-mechanism-per-release audit trail.

## Sec 20.4 — unchanged

Remains not-yet-applicable.

## What remains deferred

ORI/EORI's own memory `<ea>` forms. ANDI's own An-direct, PC-relative,
and immediate-source forms (illegal on real hardware). ANDI's own
`<ea>,SR` form. CMPM.
