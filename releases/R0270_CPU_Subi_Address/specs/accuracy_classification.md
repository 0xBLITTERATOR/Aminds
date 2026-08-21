# Technical Specification — Accuracy Classification
Release: R0270_CPU_Subi_Address

## Objective
State this Release's Accuracy Classification explicitly, per Manifest
Sec 17.6.

## Selected level: Functional Accuracy

Unchanged from every prior Release. R0270 reproduces `SUBI.B/.W/.L
<ea>`'s correct documented *effect* across all seven legal
data-alterable destination forms.

## Sec 20.3 — unchanged argument, re-verified

`am_cpu_execute_instruction` remains individually, host-test-invoked
only. 21 new table rows are internal decode extensions — ADR-0006
stands, re-verified via an empty `git diff` on `am_machine.c`/
`am_machine.h`.

## Sec 20.1 / 20.2 — the second write-back combination of the same three proven mechanisms, verified by transformation-script assertions plus direct reading

ADDI's own R0269 was the first Release to combine the extension-word
ordering with a genuine write-back. This Release is the second — and
was derived not by hand-writing new handlers but by a mechanical
transformation of R0269's own already-frozen source (add → subtract,
carry → borrow, overflow formula un-inverted). It would have been easy
to treat that mechanical origin as sufficient proof of correctness on
its own; instead, the transformation script itself asserted the
complete absence of leftover ADD-shaped tokens across its own output
before any line was spliced into `am_cpu.c`, and a representative
sample of the transformed handlers (AI, AW) was read directly
afterward — applying the same "verify generated/transformed output by
reading it, not by trusting the tool" discipline R0267's own generator
bug first taught and R0269's own Release Document applied proactively.

**Scoping SUBI alone, not batched with ANDI/ORI/EORI's own memory
forms, mirrors R0269's own reasoning for keeping ADDI solo** — SUBI's
own 21 write-back handlers already match ADDI's own R0269 size, and
batching three more mnemonics on top would repeat the same
over-large-Release risk R0269's own docs/README.md reasoned through
when it declined to batch ADDI with SUBI. Keeping SUBI solo preserves
the established single-mechanism-per-release audit trail.

## Sec 20.4 — unchanged

Remains not-yet-applicable.

## What remains deferred

ANDI/ORI/EORI's own memory `<ea>` forms. SUBI's own An-direct,
PC-relative, and immediate-source forms (illegal on real hardware).
CMPM.
