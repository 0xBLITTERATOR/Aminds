# Technical Specification — Accuracy Classification
Release: R0020_CPU_Program_Control_Bra

## Objective
State this Release's Accuracy Classification explicitly, per Manifest
Sec 17.6, and confirm what changes and what stays the same relative to
R0019.

## Selected level: Functional Accuracy

Unchanged from R0003-R0019. R0020 reproduces BRA's correct documented
*effect* — not real bus-cycle timing (the real MC68000 takes a
different number of clock cycles depending on which displacement form
is used; Aminds does not yet model cycle counts at all, unchanged
posture since R0001).

## Sec 20.3 — a genuinely new fact, reasoned precisely rather than
assumed unchanged

`am_cpu_execute_instruction` remains individually, host-test-invoked
only (ADR-0006 stands, 18th consecutive Release re-verifying
`am_machine.c`/`am_machine.h`'s empty git diff). But this Release
introduces the project's first handler-initiated Memory read
(`handle_bra` calling `am_memory_read16` for its own extension word,
independent of the opcode-fetch call `am_cpu_execute_instruction`
itself already makes). This is examined explicitly rather than glossed
over: it does not change ADR-0005's boundary (CPU-subsystem-to-Memory,
not through a Machine Bus) since the handler is still CPU-subsystem
code calling Memory's own public accessor - see
`bra_semantics.md` and `docs/README.md` for the full reasoning.

## Sec 20.2 — the first instruction whose own pc-effect is not a fixed
constant

Every prior instruction's accuracy story was "does it compute the
right *value*, and does it advance pc by exactly 2." BRA's own
accuracy story is different in kind: the value it produces **is**
`cpu->pc` itself, computed from a base and a signed displacement whose
size (byte or word) is itself opcode-dependent. This Release's own
test suite reflects that: boundary coverage is organized around
displacement *range* (byte min/max, word min/max), not a CCR
boundary matrix (BRA sets no flags at all - a stronger, simpler
absence-of-effect than any prior instruction's own CCR story).

## Sec 20.2 — the first handler-level failure path

Every prior handler was unconditionally successful once
`am_cpu_execute_instruction`'s own opcode-fetch dispatch selected it.
`handle_bra` can itself fail (its own extension-word read may fall
outside Memory's bounds) - the first time a *handler*, not just the
top-level fetch, needs to propagate an `am_status_t` failure and
guarantee the same non-partial-update discipline every prior
rejection path has honored. Verified via a dedicated test using a
full `memcmp`, not merely checking that `pc` didn't advance.

## Sec 20.1 / 20.4 — mostly unchanged, one honest new gap

BRA's own opcode fetch and (conditional) extension-word read both
continue through `am_memory_read16`, ADR-0005's "CPU↔Memory only"
scope unchanged. Sec 20.4 remains not-yet-applicable. Odd-`pc`
(Address Error) checking remains deferred (R0003's own posture) - now
also reached via a *computed* branch target, not only via the
opcode-fetch path's own sequential advance, worth naming explicitly
as the same deferred gap reached a new way, not a new gap.

## What remains deferred

BSR; the fourteen conditional Bcc variants; DBcc, Scc, JMP, JSR, RTS,
RTE; any memory-addressing-mode form of anything; odd-`pc` Address
Error checking; cycle-accurate timing (both displacement forms take
real, different cycle counts on physical hardware, not yet modeled).
