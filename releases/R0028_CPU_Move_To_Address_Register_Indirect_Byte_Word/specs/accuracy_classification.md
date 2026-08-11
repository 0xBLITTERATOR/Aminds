# Technical Specification — Accuracy Classification
Release: R0028_CPU_Move_To_Address_Register_Indirect_Byte_Word

## Objective
State this Release's Accuracy Classification explicitly, per Manifest
Sec 17.6, and confirm what changes and what stays the same relative to
R0027.

## Selected level: Functional Accuracy

Unchanged from R0003-R0027. R0028 reproduces `MOVE.B Dn,(An)`'s and
`MOVE.W Dn,(An)`'s correct documented *effect* — not real bus-cycle
timing.

## Sec 20.2 — no new correctness-critical mechanism this Release

Distinct from every other Release in this addressing-mode family
(R0025 introduced `read_address_register`; R0026 introduced MOVE's own
handler-initiated write pattern; R0027 introduced `am_memory_read8`/
`write8`), R0028 introduces no new mechanism of its own - it combines
already-proven pieces (R0026's write-path discipline, R0009's source-
side narrowing, R0027's `am_memory_write8`) at already-existing
widths. This is stated explicitly rather than silently assumed: the
absence of new mechanism was confirmed by checking, for each of the
four prior Releases' own "what's new" facts, whether this Release
reintroduces or modifies any of them - it does not.

## Sec 20.2 — reused correctness boundary, re-verified at both sizes

`read_address_register`'s own A7-aliasing correctness (R0025) is
reused unchanged here, on the destination side, at both sizes -
re-verified in both user mode and supervisor mode rather than assumed
to generalize from R0026's own long-size destination-side tests alone.

## Sec 20.2 — write-failure atomicity, reapplied at both sizes

R0026's own requirement (full `memcmp` on BOTH `cpu` and `memory` on a
failed write, not just `cpu`) is reapplied unchanged at both sizes.
`am_memory_write8`'s own bounds-check-before-any-byte-write ordering
was already hand-verified during R0027's own Gate 4; `am_memory_
write16`'s was already hand-verified during R0004-era work reused by
R0022's own BSR. Neither required re-verification here since neither
function itself changed - only the caller (a new handler) is new.

## Sec 20.3 — unchanged argument, re-verified

`am_cpu_execute_instruction` remains individually, host-test-invoked
only (ADR-0006 stands, 26th consecutive Release re-verifying
`am_machine.c`/`am_machine.h`'s empty git diff).

## Sec 20.1 / 20.4 — unchanged

`MOVE.B/W Dn,(An)`'s own Memory access continues through the already-
existing `am_memory_write8`/`write16`, both still governed by
ADR-0005's "CPU↔Memory only" scope. Sec 20.4 remains not-yet-
applicable.

## What remains deferred

MOVE.L/B/W (An),(An) (memory-to-memory); MOVE.L/B/W Dn,An / An,Dn-
reversed forms; postincrement, predecrement, displacement, indexed,
absolute, and PC-relative addressing modes; JMP, JSR; odd-address
checking; cycle-accurate timing.
