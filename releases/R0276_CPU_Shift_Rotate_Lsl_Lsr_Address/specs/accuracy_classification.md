# Technical Specification — Accuracy Classification
Release: R0276_CPU_Shift_Rotate_Lsl_Lsr_Address

## Objective
State this Release's Accuracy Classification explicitly, per Manifest
Sec 17.6.

## Selected level: Functional Accuracy

Unchanged from every prior Release. R0276 reproduces `LSL.W/LSR.W
<ea>`'s correct documented *effect* across all seven legal
data-alterable destination forms.

## Sec 20.3 — unchanged argument, re-verified

`am_cpu_execute_instruction` remains individually, host-test-invoked
only. 14 new table rows are internal decode extensions — ADR-0006
stands, re-verified via an empty `git diff` on `am_machine.c`/
`am_machine.h`.

## Sec 20.1 / 20.2 — the Shift/Rotate family's own second memory-form Release, returning to the transformation-script discipline

R0275 required a dedicated Gate 0 research pass because it introduced
a genuinely new opcode sub-format with no prior sibling to derive
from. This Release has that sibling — ASL's/ASR's own frozen R0275
source — and returns to the transformation-script discipline every
memory-form Release since R0270 has used when a proven precedent
exists. The transformation removed ASL's own computed V formula
(`top_bits`/`is_overflow`) entirely for LSL, and ASR's own
sign-extension step for LSR, replacing each with the corresponding
simpler behavior LSL's/LSR's own Dn-only forms (R0246) already
establish. The transformation script asserted the complete absence of
leftover ASL/ASR-shaped tokens across its own output before any line
was spliced into `am_cpu.c` — the same assertion discipline every
transformation-based memory-form Release has applied since R0270,
regardless of whether the transformation adds, substitutes, or
removes logic.

**Deliberately scoped to LSL/LSR alone**, mirroring R0246's own
Dn-form pairing precedent for these two mnemonics specifically
(shared `tt=01` "logical" type). ROL/ROR and ROXL/ROXR each remain
their own future Release.

## Sec 20.4 — unchanged

Remains not-yet-applicable.

## What remains deferred

ROL/ROR, ROXL/ROXR's own memory `<ea>` forms. LSL's/LSR's own
`.B`/`.L`, Dn-direct, An-direct, PC-relative, and immediate-source
memory forms.
