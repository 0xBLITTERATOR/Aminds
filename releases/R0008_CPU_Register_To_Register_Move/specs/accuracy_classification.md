# Technical Specification — Accuracy Classification
Release: R0008_CPU_Register_To_Register_Move

## Objective
State this Release's Accuracy Classification explicitly, per Manifest
Sec 17.6, and confirm what changes and what stays the same relative to
R0007.

## Selected level: Functional Accuracy

Unchanged from R0003-R0007. R0008 reproduces MOVE.L Dn,Dn's correct
documented *effect* — not real bus-cycle timing (execution time is
explicitly unconfirmed this session — see `move_semantics.md`).

## Sec 20.3 — unchanged argument, re-verified

`am_cpu_execute_instruction` remains individually, host-test-invoked
only. The new table row and handler are an internal decode extension,
not a timing or scheduling change — ADR-0006 stands (6th consecutive
Release re-verifying `am_machine.c`/`am_machine.h`'s empty git diff,
counting from R0003).

## Sec 20.2 — no new flag-computation distinction, but a real addressing-mode distinction

MOVE.L Dn,Dn's CCR shape (N/Z data-dependent via ordinary
`set_nz_flags` on the full 32-bit value; V/C unconditionally cleared;
X unaffected) is byte-for-byte identical to
MOVEQ/CLR.L/NOT.L/SWAP/EXT.L. Unlike R0007's EXT.W (whose flags
reflect a value narrower than what's stored), there is no new
flag-computation pattern here to call out.

**What does warrant a dedicated callout is the MOVEA-adjacency fact**:
MOVE and MOVEA are bit-adjacent (differing only in the destination
mode field) but have *opposite* CCR behavior — MOVE sets N/Z and
clears V/C; MOVEA affects no condition codes at all. This is exactly
the kind of "instruction accuracy… addressing modes" fact Sec 20.2
requires validating and documenting, and it is the one place a
naively loosened mask (e.g. widening the destination-mode bits) would
silently produce wrong CCR behavior on real hardware. See
`move_semantics.md` and the dedicated regression test in
`test_cpu_move.c`.

## Sec 20.1 / 20.4 — unchanged

MOVE.L Dn,Dn is register-only; the opcode fetch itself continues
through `am_memory_read16`, ADR-0005's "CPU↔Memory only" scope
unchanged (the handler never touches `memory`). Sec 20.4 remains
not-yet-applicable.

## What remains deferred

MOVE.B/W Dn,Dn; any memory-addressing-mode MOVE; MOVEA itself;
`AM_CPU_SR_X`; odd-`pc` Address Error checking.
