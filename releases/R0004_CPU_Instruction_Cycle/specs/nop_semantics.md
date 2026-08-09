# Technical Specification — NOP Semantics
Release: R0004_CPU_Instruction_Cycle

## Objective
Define NOP's documented MC68000 behavior — the ground truth this
Release validates against, per Manifest Sec 4.3.1/20.2.

## Encoding

`0100 1110 0111 0001` (0x4E71). Source: Motorola MC68000 Family
Programmer's Reference Manual — Authorized Technical Ground Truth per
Manifest Sec 4.3.1.

## Documented effect

No operands. No extension words. Affects no data register, address
register, memory location, or condition code (X N Z V C are all left
unchanged). Its only observable effect is consuming one instruction
slot — the program counter advances past the single opcode word, and
nothing else in the machine state changes.

This is why NOP was chosen as R0004's only decoded instruction: it
isolates the fetch-decode-execute *mechanism* from the additional
complexity of operand decoding, addressing modes, or flag effects,
none of which this Release needs to get right in order to prove the
mechanism itself works.

## Execution time

**4 clock periods** — cross-checked via web search against published
MC68000 instruction-execution-time tables (not asserted from training
memory alone, consistent with this project's sourcing standard; see
the conversation record for the specific sources consulted). This
figure is recorded here purely as documentation: no code in this
Release models timing (see `accuracy_classification.md`). It exists so
a future Machine Timing Release does not need to re-derive or re-look
up this value.

**Deliberately not recorded**: the bus read/write-cycle sub-breakdown
(how many of those 4 clock periods are attributable to read vs. write
bus cycles). Available secondary sources disagreed on this specific
detail during verification. Per Manifest Sec 4.3.1, an unconfirmed
detail must be marked as such rather than asserted — so it is left
unspecified here, to be confirmed directly against the primary
Motorola manual when Machine Timing actually needs it, rather than
guessed now.

## What this Release does not implement

CCR bit masks (X/N/Z/V/C) are not defined anywhere in the codebase as
of this Release — NOP does not affect them, so there is nothing yet to
name (Manifest Sec 4.6, avoiding speculative constants ahead of need;
same posture R0003 established for the register model).
