# Technical Specification — Accuracy Classification
Release: R0063_CPU_Add_Postincrement

## Objective
State this Release's Accuracy Classification explicitly, per Manifest
Sec 17.6, and confirm what changes and what stays the same relative to
R0062.

## Selected level: Functional Accuracy

Unchanged from R0003-R0062. R0063 reproduces `ADD.L (An)+,Dn`'s
correct documented *effect* — not real bus-cycle timing.

## Sec 20.2 — the highest-value fact this Release establishes

The SECOND ADD addressing-mode mechanism. Confirms that
`write_address_register` (R0029), like `read_address_register`
(R0059), is genuinely reusable across a mnemonic boundary — not just
within MOVE's own mechanisms.

## Sec 20.2 — read-before-increment ordering re-confirmed, not
assumed

A dedicated test plants different values at the pre- and post-
increment addresses to confirm the pre-increment value is fetched —
the same ordering MOVE's own R0029 already established, now verified
fresh for ADD rather than assumed to transfer.

## Sec 20.2 — CCR formula re-confirmed unaffected by the address's own
timing

R0059's own plain-indirect CCR finding holds unchanged when the
address itself is about to be incremented — the arithmetic only sees
the fetched value, never the address computation's own side effect.

## Sec 20.3 / 20.1 / 20.4 — unchanged

`am_cpu_execute_instruction` remains individually, host-test-invoked
only (ADR-0006 stands, 58th consecutive Release). Memory access
continues through `am_memory_read32`, already existing since R0004.
Sec 20.4 remains not-yet-applicable.

## What remains deferred

`ADD.L Dn,(An)+` (write direction); `ADD.B/W` postincrement byte/word
waves (including the A7 byte-size exception, not yet re-confirmed for
ADD); every other addressing mode for ADD; SUB/CMP/AND/OR/EOR's own
`<ea>` support; every other non-MOVE instruction family's own
addressing-mode support; JMP, JSR; odd-address checking;
cycle-accurate timing.
