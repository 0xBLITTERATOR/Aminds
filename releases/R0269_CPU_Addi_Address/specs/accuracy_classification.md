# Technical Specification — Accuracy Classification
Release: R0269_CPU_Addi_Address

## Objective
State this Release's Accuracy Classification explicitly, per Manifest
Sec 17.6.

## Selected level: Functional Accuracy

Unchanged from every prior Release. R0269 reproduces `ADDI.B/.W/.L
<ea>`'s correct documented *effect* across all seven legal
data-alterable destination forms.

## Sec 20.3 — unchanged argument, re-verified

`am_cpu_execute_instruction` remains individually, host-test-invoked
only. 21 new table rows are internal decode extensions — ADR-0006
stands, re-verified via an empty `git diff` on `am_machine.c`/
`am_machine.h`.

## Sec 20.1 / 20.2 — the first write-back combination of two proven mechanisms, verified by reading generated output directly

CMPI's own R0267 was the first Release to combine an immediate operand
with an addressing-mode extension word; this Release is the first to
combine that SAME ordering with a genuine write-back. It would have
been reasonable to treat this as "the same shape as CMPI, just with a
write instead of a compare" and move quickly. Instead, each of the
three composed pieces (extension-word ordering, read-modify-write
idiom, CCR formula) was traced back to its own specific prior Release
before being trusted, and — applying the lesson R0267's own generator
bug taught directly — a representative sample of the generated handler
source (AI, PI, AW, AL, DI) was read line-by-line before any table row
was wired, rather than trusting the generator script's own "21
handlers produced" success message alone.

**Scoping ADDI alone, not batched with SUBI, was a deliberate choice
against the more aggressive batching R0262 (ADDA+SUBA) used** — the
milestone tracking file itself flagged the full five-mnemonic memory-
form effort as needing a split, and this Release's own 21 write-back
handlers are already the largest write-back memory-form batch
attempted (CMPI's own 21 handlers were read-only, a simpler failure
surface). Keeping ADDI solo preserves a clean audit trail for this
larger effort's own first step.

## Sec 20.4 — unchanged

Remains not-yet-applicable.

## What remains deferred

SUBI/ANDI/ORI/EORI's own memory `<ea>` forms. ADDI's own An-direct,
PC-relative, and immediate-source forms (illegal on real hardware).
CMPM.
