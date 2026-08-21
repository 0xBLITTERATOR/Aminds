# Technical Specification — Accuracy Classification
Release: R0273_CPU_Eori_Address

## Objective
State this Release's Accuracy Classification explicitly, per Manifest
Sec 17.6.

## Selected level: Functional Accuracy

Unchanged from every prior Release. R0273 reproduces `EORI.B/.W/.L
<ea>`'s correct documented *effect* across all seven legal
data-alterable destination forms.

## Sec 20.3 — unchanged argument, re-verified

`am_cpu_execute_instruction` remains individually, host-test-invoked
only. 21 new table rows are internal decode extensions — ADR-0006
stands, re-verified via an empty `git diff` on `am_machine.c`/
`am_machine.h`.

## Sec 20.1 / 20.2 — the fifth and closing write-back combination of the same family of mechanisms

ANDI's own R0271 and ORI's own R0272 each transformed a sibling
Release's own source with only a bitwise-operator substitution. This
Release's own transformation is the same shape once more (`|` → `^`)
— and received the identical verification rigor: the transformation
script asserted the absence of leftover `handle_ori_`/`a | b` tokens
across its own output before any line was spliced into `am_cpu.c`.
With this Release, the five-mnemonic immediate memory-form family
(ADDI/SUBI/ANDI/ORI/EORI) reaches full closure — every mnemonic in
this family now has complete addressing-mode parity between its own
Dn-only and seven-form memory-destination shapes.

**No batching decision was needed for this Release** — EORI is the
last mnemonic in the family, so unlike R0269-R0272, there was no
remaining sibling to weigh against for a potential (and rejected)
batching. This Release's own 21 handlers still match the established
ceiling for a single write-back memory-form Release, consistent with
every prior Release in the family.

## Sec 20.4 — unchanged

Remains not-yet-applicable.

## What remains deferred

EORI's own An-direct, PC-relative, and immediate-source forms
(illegal on real hardware). ANDI's/ORI's/EORI's own `<ea>,SR` and
register-direct-to-SR forms (all still blocked pending real
privilege-checking machinery — now the largest remaining gap
specifically within the immediate-instruction family). CMPM.
