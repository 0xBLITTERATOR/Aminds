# Technical Specification — Accuracy Classification
Release: R0009_CPU_Move_Byte_Word

## Objective
State this Release's Accuracy Classification explicitly, per Manifest
Sec 17.6, and confirm what changes and what stays the same relative to
R0008.

## Selected level: Functional Accuracy

Unchanged from R0003-R0008. R0009 reproduces MOVE.B/W Dn,Dn's correct
documented *effect* — not real bus-cycle timing (unconfirmed, same
posture as R0008's MOVE.L).

## Sec 20.3 — unchanged argument, re-verified

`am_cpu_execute_instruction` remains individually, host-test-invoked
only. The two new table rows are an internal decode extension — ADR-0006
stands (7th consecutive Release re-verifying `am_machine.c`/
`am_machine.h`'s empty git diff, counting from R0003).

## Sec 20.2 — two genuinely new instruction-accuracy facts

**Two-sided partial-width interaction**: unlike every prior handler
(which read/wrote at most one register's own width, or a full 32-bit
destination from a narrower source, EXT.L), MOVE.B/W Dn,Dn
simultaneously discards the source's stale upper bits and preserves
the destination's stale upper bits. `move_semantics_bw.md` documents
this precisely; `test_cpu_move.c` proves it with dedicated tests per
size, not merely implied by code-path reuse.

**The two distinct destination-mode-`001` adjacency facts** must be
stated separately, per Manifest Sec 4.2 ("Historical Accuracy Over
Convenience") — `.W`'s is legitimate MOVEA.W (different mnemonic, no
CCR effect); `.B`'s is a reserved/illegal pattern (no MOVEA.B exists
on real hardware at all). Conflating "this project hasn't decoded it"
with either fact would be inaccurate; `move_semantics_bw.md` names
each precisely.

## Sec 20.1 / 20.4 — unchanged

Both instructions are register-only; the opcode fetch itself continues
through `am_memory_read16`, ADR-0005's "CPU↔Memory only" scope
unchanged (neither handler touches `memory`). Sec 20.4 remains
not-yet-applicable.

## What remains deferred

Any memory-addressing-mode MOVE; MOVEA.B (illegal, not implementable
as MOVEA since it doesn't exist) / MOVEA.W; `AM_CPU_SR_X`; odd-`pc`
Address Error checking.
