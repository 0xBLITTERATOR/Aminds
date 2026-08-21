# Technical Specification — Accuracy Classification
Release: R0266_CPU_Immediate_Register

## Objective
State this Release's Accuracy Classification explicitly, per Manifest
Sec 17.6.

## Selected level: Functional Accuracy

Unchanged from every prior Release. R0266 reproduces `ADDI/SUBI/ANDI/
ORI/EORI.B/.W/.L #imm,Dn`'s correct documented *effect*, Dn-only.

## Sec 20.3 — unchanged argument, re-verified

`am_cpu_execute_instruction` remains individually, host-test-invoked
only. 15 new table rows are internal decode extensions — ADR-0006
stands, re-verified via an empty `git diff` on `am_machine.c`/
`am_machine.h`.

## Sec 20.1 / 20.2 — aggressive batching without skipping verification

The temptation in a "batch aggressively" Release is to treat all five
mnemonics as interchangeable once the first one works. This Release
resisted that: each mnemonic's own CCR formula was read directly from
its own existing Dn,Dn handler (not copied from a sibling and assumed
to match) before any `*I` handler was written, which is what surfaced
the real, load-bearing distinction between the two formula groups
(ADDI/SUBI mirror X into C; ANDI/ORI/EORI leave X untouched) rather
than risking a single formula applied uniformly across all five.

**EORI's own status as a genuinely new capability was re-verified, not
just carried forward from R0265's own prior finding** — a fresh grep
for any `EOR_*_IMM_*` constant confirmed no hidden path already
existed, before the dedicated full-bit-inversion test was written to
make the claim concrete rather than asserted.

**A specific collision concern was investigated rather than dismissed
as unlikely**: opcode `0x0000` (now ORI.B D0) is also an extremely
common plain data-value literal throughout the test tree (zero
displacements, zero-valued operands). Rather than trust a raw grep's
inability to distinguish "opcode word" from "data value" contexts, a
full `verify` run was executed specifically to let the real dispatcher
settle the question empirically — zero failures resulted, confirming
no pre-existing test's own use of that literal value was ever executed
as a dispatched opcode.

## Sec 20.4 — unchanged

Remains not-yet-applicable.

## What remains deferred

ADDI/SUBI/ANDI/ORI/EORI's own memory `<ea>` forms. ANDI/ORI/EORI to
CCR/SR. CMPI's own memory `<ea>` forms. CMPM.
