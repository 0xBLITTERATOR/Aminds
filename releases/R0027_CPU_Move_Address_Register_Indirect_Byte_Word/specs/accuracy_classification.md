# Technical Specification — Accuracy Classification
Release: R0027_CPU_Move_Address_Register_Indirect_Byte_Word

## Objective
State this Release's Accuracy Classification explicitly, per Manifest
Sec 17.6, and confirm what changes and what stays the same relative to
R0026.

## Selected level: Functional Accuracy

Unchanged from R0003-R0026. R0027 reproduces `MOVE.B (An),Dn`'s and
`MOVE.W (An),Dn`'s correct documented *effect* — not real bus-cycle
timing (a byte access and a word access take genuinely different
cycle counts on physical hardware; not yet modeled).

## Sec 20.2 — the highest-risk fact this Release introduces

`am_memory_read8`/`write8` are new Memory primitives - the first
genuinely new addition to `am_memory.h`/`.c`'s own public interface
since R0004. The risk examined explicitly: a byte-granular accessor
could plausibly be implemented with an off-by-one bounds check (e.g.
reusing the `address + N < address` overflow-check pattern
unnecessarily for N=1, or miscopying the `> AM_MEMORY_INTERIM_SIZE`
comparison instead of the correct `>=` needed when there is no
multi-byte span to account for). Both were derived directly, not
copied mechanically from the 16/32-bit versions, and the resulting
bounds check (`address >= AM_MEMORY_INTERIM_SIZE`) was confirmed
correct by tracing the boundary case explicitly during Gate 4: address
`AM_MEMORY_INTERIM_SIZE - 1` (the last valid byte) must succeed, and
address `AM_MEMORY_INTERIM_SIZE` must fail - both directly exercised
by `test_move_b_ai_dn_read_failure_leaves_cpu_completely_unchanged`.

## Sec 20.2 — reused correctness boundary, not a new one

`read_address_register`'s own A7-aliasing correctness (R0025) is
reused unchanged here, at both sizes. This Release introduces no new
correctness-critical helper for address resolution; it introduces two
new callers of an already-verified one, and re-verifies the specific
reuse (user-mode and supervisor-mode A7 selection) at each size rather
than assuming it generalizes from R0025's own long-size tests alone.

## Sec 20.2 — ground-truth citation precision

A real research-process finding is documented in
`move_ai_dn_semantics_bw.md`: a Musashi opcode-table row's own label
text does not, by itself, guarantee which instruction it encodes -
the row's actual bit pattern must be decoded and cross-checked against
an independently-known-correct MATCH value before being cited. This
Release applies that discipline explicitly rather than repeating a
citation pattern that (harmlessly, since the actual encoding was
independently correct through other means) proved imprecise in
R0025's own spec document.

## Sec 20.2 — the two-sided partial-width write, reused precisely

`MOVE.B/W Dn,Dn`'s own (R0009) "preserve destination's stale upper
bits" idiom is reused unchanged, now combined for the first time with
a Memory-sourced (rather than register-sourced) value. Both
`test_move_b_ai_dn_preserves_destination_upper_bits` and
`test_move_w_ai_dn_preserves_destination_upper_bits` verify this
directly - a plausible mistake, given how closely this combines two
previously-separate idioms (R0009's partial write + R0025's Memory
fetch), would be to accidentally overwrite the destination's full 32
bits (R0025's own `.L` shape) instead of only the narrow low bits.

## Sec 20.3 — unchanged argument, re-verified

`am_cpu_execute_instruction` remains individually, host-test-invoked
only (ADR-0006 stands, 25th consecutive Release re-verifying
`am_machine.c`/`am_machine.h`'s empty git diff).

## Sec 20.1 / 20.4 — unchanged

`MOVE.B/W (An),Dn`'s own Memory access continues through the new
`am_memory_read8`/existing `am_memory_read16`, both still governed by
ADR-0005's "CPU↔Memory only" scope. Sec 20.4 remains not-yet-
applicable.

## What remains deferred

MOVE.B/W Dn,(An) (write side, byte/word); MOVE.L/B/W (An),(An)
(memory-to-memory); MOVE.B/W An,Dn; postincrement, predecrement,
displacement, indexed, absolute, and PC-relative addressing modes;
JMP, JSR; odd-address checking; cycle-accurate timing.
