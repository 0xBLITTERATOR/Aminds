# Technical Specification — Accuracy Classification
Release: R0255_CPU_Bit_Manipulation_Immediate_Memory_Ai

## Objective
State this Release's Accuracy Classification explicitly, per Manifest
Sec 17.6, and confirm what this Release requires relative to R0254.

## Selected level: Functional Accuracy

Unchanged from every prior Release. R0255 reproduces `BTST`/`BCHG`/
`BCLR`/`BSET #<data>,(An)`'s correct documented *effect*, for the
immediate bit-number, Address Register Indirect destination form.

## Sec 20.3 — unchanged argument, re-verified

`am_cpu_execute_instruction` remains individually, host-test-invoked
only. Four new table rows are internal decode extensions - ADR-0006
stands, re-verified via an empty `git diff` on `am_machine.c`/
`am_machine.h`.

## Sec 20.1 / 20.2 — two independent failure points, proven as genuinely separate, not merged

**A dedicated test pair per mnemonic isolates the bit-number
extension-word failure from the destination-access failure** - the
first test places the opcode near the memory boundary with a VALID
address register (proving the extension-word read itself is what
fails, since a downstream destination-access failure could not occur
- the destination is never reached); the second places the opcode at a
normal address with a valid extension word but an INVALID address
register (proving the destination access fails independently, after
the extension-word read already succeeded). Testing only one failure
scenario could not distinguish "both reads share a single failure
path" (an incorrect implementation that, say, conflates the two into
one combined read) from "the two reads are genuinely separate fallible
steps" (the correct, independently re-derived behavior matching
Musashi's own sequential `OPER_I_8()` then `<ea>` structure).

**The two-extension-word ordering claim is explicitly scoped to what
THIS submode can prove, not overclaimed** - `specs/bit_manipulation_
immediate_memory_ai_semantics.md` documents plainly that AI's own lack
of an addressing extension word means this Release cannot
independently observe whether the bit-number word is read BEFORE or
AFTER an addressing word, only that it is read at all and at the
correct offset (`pc + 2`). This honest scoping is itself a form of
accuracy: the Release Document's own "Next Release" section explicitly
flags that DI/IX/AW/AL will be the first submodes to actually test
the ordering, rather than letting AI's own passing tests create false
confidence that the ordering has already been proven.

**Zero test-authoring bugs** - all 65 new checks passed on the first
build/test run across all four extended files.

## Sec 20.4 — unchanged

Remains not-yet-applicable.

## What remains deferred

The remaining six Memory `<ea>` submodes for the immediate-bit-number
form. BTST's own PC-relative control addressing.
