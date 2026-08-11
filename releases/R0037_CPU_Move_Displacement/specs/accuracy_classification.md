# Technical Specification — Accuracy Classification
Release: R0037_CPU_Move_Displacement

## Objective
State this Release's Accuracy Classification explicitly, per Manifest
Sec 17.6, and confirm what changes and what stays the same relative to
R0036.

## Selected level: Functional Accuracy

Unchanged from R0003-R0036. R0037 reproduces `MOVE.L (d16,An),Dn`'s
correct documented *effect*, including the real signed 16-bit
displacement arithmetic - not real bus-cycle timing.

## Sec 20.2 — the highest-value fact this Release closes

This is the project's FIRST Address Register Indirect with
Displacement instruction - the fourth distinct addressing-mode
mechanism (after plain indirect, postincrement, predecrement), and the
first to consume a second extension word for address computation
rather than an auto-modifying register side effect.

## Sec 20.2 — extension-word reuse justified by shared primitive, new
data-flow role

BRA (R0020), Bcc (R0021), and DBcc (R0024) each already read a second
word at `pc+2` via `am_memory_read16`, using it as a branch-target
displacement. This Release reuses the identical primitive and failure
discipline, but the fetched word feeds an ADDRESS computation instead
of a branch target - a new DATA-FLOW role for an already-proven
mechanism, not a new subsystem relationship. This distinction is what
grounds the "no new ADR" determination below.

## Sec 20.2 — sign-extension, verified by direct contrast

The displacement's sign-extension is proven with a positive-value test
(top bit clear, `0x0140`) and a negative-value test (`0xFFFC = -4`,
confirmed to SUBTRACT from An), directly contrasted within the same
suite - the same "prove a signed/scoped fact by contrast, not
isolation" discipline R0031's own A7-exception tests established,
applied here to sign-extension instead of register-scoping.

## Sec 20.2 — two-step fallible operation, a new failure-testing shape

This is the first handler with two independently fallible Memory
reads. Both failure points are tested separately and each confirmed,
via full `memcmp`, to leave `cpu` completely unmodified - extending the
non-partial-update discipline (established R0004, reused every Release
since) to a two-step fallible operation for the first time.

## Sec 20.2 — no other new correctness-critical mechanism

Beyond the extension-word-as-address-input role and its sign-extension,
this Release combines only already-proven pieces:
`read_address_register` (R0025, reused unchanged), `am_memory_read32`
(R0025), and the `int64_t`-widen-then-truncate signed-arithmetic idiom
`handle_bra` (R0020) already established. No new Memory primitive, no
new address-register helper signature change, no new A7 exception.

## Sec 20.3 — unchanged argument, re-verified

`am_cpu_execute_instruction` remains individually, host-test-invoked
only (ADR-0006 stands, 35th consecutive Release re-verifying
`am_machine.c`/`am_machine.h`'s empty git diff).

## Sec 20.1 / 20.4 — unchanged

Memory access continues through the already-existing
`am_memory_read16`/`read32`, both still governed by ADR-0005's
"CPU↔Memory only" scope. Sec 20.4 remains not-yet-applicable.

## What remains deferred

MOVE.L Dn,(d16,An) (write direction); MOVE.B/W (d16,An),Dn (byte/word
second wave); Indexed, absolute, PC-relative, and immediate addressing
modes; JMP, JSR; every non-MOVE instruction family's own addressing-
mode support; odd-address checking; cycle-accurate timing.
