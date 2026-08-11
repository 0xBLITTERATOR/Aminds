# Technical Specification — Accuracy Classification
Release: R0033_CPU_Move_Predecrement

## Objective
State this Release's Accuracy Classification explicitly, per Manifest
Sec 17.6, and confirm what changes and what stays the same relative to
R0032.

## Selected level: Functional Accuracy

Unchanged from R0003-R0032. R0033 reproduces `MOVE.L -(An),Dn`'s
correct documented *effect*, including its defining decrement-before-
access ordering - not real bus-cycle timing.

## Sec 20.2 — the highest-risk fact this Release introduces

Decrement-before-access is the single fact most likely to be
implemented backwards by accident, precisely because Predecrement's
own handler shape so closely resembles Postincrement's own already-
frozen `handle_move_l_pi_dn` (R0029) - both call
`read_address_register`, both call `am_memory_read32`, both call
`write_address_register` on success. The RISK is a careless
implementation that copies postincrement's own "access at current
value, increment after" shape and merely flips `+` to `-` at the wrong
location, silently producing "access at current value, THEN
decrement" - which is WRONG (real hardware decrements first). This was
guarded against with a test using distinct poison values at the
original and new addresses specifically so an order bug would produce
a visibly wrong fetched value, not merely a wrong register value that
could be misread as "close enough."

## Sec 20.2 — a genuinely different failure-path test, examined
explicitly

Every prior addressing-mode Release's own read-failure test used a
simple too-high out-of-range address. This Release's own failure test
instead exercises `am_memory_read32`'s own overflow-aware bounds check
(`address + 4u < address`) via an address whose OWN decremented value
wraps below zero in `uint32_t` arithmetic - a genuinely different code
path within the same bounds-check function, worth exercising
explicitly rather than assuming the too-high case already covers it
(overflow and out-of-range are two structurally different conditions
in the same `if`, and a bug in only one of them could otherwise go
unnoticed).

## Sec 20.2 — the A7 byte-size exception, deferred with an explicit
non-reuse warning

Unlike R0029's own deferral (which simply stated the exception
doesn't yet apply), this Release's own deferral goes one step further:
it explicitly warns that R0031's own `postincrement_byte_amount`
helper must NOT be reused for predecrement's own future byte-size
exception, even though the two would compute an identical magnitude -
because the NAME would mislead a reader at the call site. This is
recorded here, in the Accuracy Classification, not just in the
semantics spec, because a naming-clarity violation is itself a form of
accuracy risk under the Manifest's own "no magic" principle (Sec 4.2):
code that is technically correct but reads as wrong invites a future,
genuinely incorrect "fix."

## Sec 20.2 — non-collision against two sibling rows, examined
explicitly

This is the first Release to introduce a THIRD distinct source-mode
value for the same destination-mode/mnemonic pairing (after R0025's
`010` and R0029's `011`). The risk of a MASK/MATCH derivation error
silently shadowing an EARLIER table row (rather than merely being
itself misdecoded) grows with each additional sibling - both prior
sibling opcodes are exercised directly in this Release's own test
suite, not just the new opcode's own correctness.

## Sec 20.3 — unchanged argument, re-verified

`am_cpu_execute_instruction` remains individually, host-test-invoked
only (ADR-0006 stands, 31st consecutive Release re-verifying
`am_machine.c`/`am_machine.h`'s empty git diff).

## Sec 20.1 / 20.4 — unchanged

`MOVE.L -(An),Dn`'s own Memory access continues through
`am_memory_read32`, ADR-0005's "CPU↔Memory only" scope unchanged. Sec
20.4 remains not-yet-applicable.

## What remains deferred

MOVE.B/W -(An),Dn (including the A7 byte-size -2 exception, its own
fresh derivation); MOVE.L Dn,-(An); displacement, indexed, absolute,
and PC-relative addressing modes; JMP, JSR; odd-address checking;
cycle-accurate timing.
