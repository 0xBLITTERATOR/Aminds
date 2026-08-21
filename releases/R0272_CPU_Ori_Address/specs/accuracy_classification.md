# Technical Specification — Accuracy Classification
Release: R0272_CPU_Ori_Address

## Objective
State this Release's Accuracy Classification explicitly, per Manifest
Sec 17.6.

## Selected level: Functional Accuracy

Unchanged from every prior Release. R0272 reproduces `ORI.B/.W/.L
<ea>`'s correct documented *effect* across all seven legal
data-alterable destination forms.

## Sec 20.3 — unchanged argument, re-verified

`am_cpu_execute_instruction` remains individually, host-test-invoked
only. 21 new table rows are internal decode extensions — ADR-0006
stands, re-verified via an empty `git diff` on `am_machine.c`/
`am_machine.h`.

## Sec 20.1 / 20.2 — the fourth write-back combination of the same family of mechanisms, the simplest transformation yet

ANDI's own R0271 was the first Release whose own transformation
deleted arithmetic logic rather than substituting it (since ANDI's own
CCR shape has none). This Release's own transformation is simpler
still: since ORI's own CCR formula is IDENTICAL to ANDI's own
(N/Z from the result, V/C unconditionally cleared, X untouched), the
only substitution needed was the bitwise operator itself (`&` → `|`).
The transformation script still asserted the absence of leftover
`handle_andi_`/`a & b` tokens across its own output before any line
was spliced into `am_cpu.c` — a one-line-per-handler substitution is
still a substitution, and the assertion discipline established across
R0269-R0271 does not relax just because the change is small.

**Scoping ORI alone, not batched with EORI's own memory forms,
mirrors R0269's, R0270's, and R0271's own reasoning for keeping their
own sibling mnemonics solo** — ORI's own 21 write-back handlers
already match the established ceiling for a single write-back
memory-form Release. Keeping ORI solo preserves the established
single-mechanism-per-release audit trail; EORI's own memory forms
(the last of the five-mnemonic immediate memory-form effort) come
next.

## Sec 20.4 — unchanged

Remains not-yet-applicable.

## What remains deferred

EORI's own memory `<ea>` form. ORI's own An-direct, PC-relative, and
immediate-source forms (illegal on real hardware). ORI's own
`<ea>,SR` form. CMPM.
