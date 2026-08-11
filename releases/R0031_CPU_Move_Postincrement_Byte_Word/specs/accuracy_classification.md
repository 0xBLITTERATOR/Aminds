# Technical Specification — Accuracy Classification
Release: R0031_CPU_Move_Postincrement_Byte_Word

## Objective
State this Release's Accuracy Classification explicitly, per Manifest
Sec 17.6, and confirm what changes and what stays the same relative to
R0030.

## Selected level: Functional Accuracy

Unchanged from R0003-R0030. R0031 reproduces `MOVE.B (An)+,Dn`'s and
`MOVE.W (An)+,Dn`'s correct documented *effect*, including the real A7
byte-size postincrement exception - not real bus-cycle timing.

## Sec 20.2 — the highest-value fact this Release closes

The A7 byte-size postincrement exception is a genuine, well-documented
piece of real MC68000 hardware behavior that R0029 and R0030 each
explicitly flagged as deferred rather than silently ignored or
incorrectly generalized. This Release closes that gap. The risk
examined explicitly: implementing the exception INCORRECTLY (e.g.
applying it to every register instead of only A7, or applying it at
word/long width where it does not exist) would silently produce wrong
Amiga OS/application behavior for any code using `(A7)+` byte
addressing - a realistic pattern in real 68000 software (byte-wise
stack scanning, or any code walking a byte buffer via A7 for reasons
unrelated to the hardware stack itself). `postincrement_byte_amount`
was deliberately scoped narrowly (ONLY byte size, ONLY register 7) and
tested by direct CONTRAST within the same suite (A7's own `+2` next to
a non-A7 register's own `+1`, and word-size A7 confirmed to be the
SAME `+2` any other register gets at that width) - not merely
asserting the A7 case in isolation, which could pass even if the
exception were accidentally applied too broadly.

## Sec 20.2 — no other new correctness-critical mechanism

Beyond the A7 exception itself, this Release combines only already-
proven pieces: R0029's own postincrement read-path discipline and
R0027's own two-sided partial-width write idiom. No new Memory
primitive, no new address-register helper signature change.

## Sec 20.3 — unchanged argument, re-verified

`am_cpu_execute_instruction` remains individually, host-test-invoked
only (ADR-0006 stands, 29th consecutive Release re-verifying
`am_machine.c`/`am_machine.h`'s empty git diff).

## Sec 20.1 / 20.4 — unchanged

Memory access continues through the already-existing
`am_memory_read8`/`read16`, both still governed by ADR-0005's
"CPU↔Memory only" scope. Sec 20.4 remains not-yet-applicable.

## What remains deferred

MOVE.B/W Dn,(An)+ (write direction - the SAME A7 exception applies on
write-back, not yet implemented); predecrement addressing (its own,
different A7 decrement exception); displacement, indexed, absolute,
and PC-relative addressing modes; JMP, JSR; odd-address checking;
cycle-accurate timing.
