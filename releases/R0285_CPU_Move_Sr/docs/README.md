# R0285 — Release-Specific Documentation

R0285 introduces **no new ADR**. Twelve more `k_opcode_table` rows,
reusing R0284's own already-established source-`<ea>` decode
mechanism and R0281's own privilege-check helper unchanged.

## Executing the second step of an already-made plan

R0283's own Release Document, Section 15, laid out a concrete three-
Release plan for the remaining `MOVE to/from SR/CCR` forms, including
the specific reasoning for placing `MOVE <ea>,SR` second (adjacent to
`MOVE <ea>,CCR` so the freshly-built pattern gets reused immediately).
This Release executes exactly that step without re-litigating the
ordering decision - the call was already made and the reasoning
already recorded at R0283's own freeze.

## Two independent confirmations of the encoding's own single differing bit

`MOVE <ea>,SR`'s own base opcode (`0x46C0`) differs from `MOVE
<ea>,CCR`'s own (`0x44C0`) in exactly bit 9. This was confirmed two
ways before any new constant was written: by direct cross-check
against R0284's own already-frozen constants, and independently
against this codebase's own already-frozen CLR/NOT doc comment
(R0264), which names this exact `0x46C0`-`0x46FF` territory as "real
hardware's own MOVE-to-SR/reserved territory" from an entirely
separate Release written years earlier in this codebase's own history.
Two independent sources agreeing is stronger evidence than one
assumption checked twice.

## Building on R0284's own adaptation, not going back to MOVEA directly

This Release's own handlers are copy-adapted from `handle_move_ccr_*`
(R0284), not from `handle_movea_w_*` directly - R0284 already did the
harder work of stripping out the destination-register dimension.
Building on that intermediate adaptation, rather than re-deriving from
MOVEA a second time, keeps this Release's own diff small and its own
risk concentrated into exactly two changes: the privilege check, and
the full-word-vs-low-byte write. Each is independently tested.

## Re-verifying, not assuming, that self-demotion applies here too

R0282's own `ANDI #imm,SR` established that a full-`sr`-write
instruction can legitimately demote the CPU out of Supervisor mode.
This Release does not assume that property automatically transfers to
`MOVE <ea>,SR` just because both write the full register - it re-
confirms the property holds here specifically, via its own dedicated
test, following this codebase's own standing practice of verifying
each new instruction's own behavior directly rather than inferring it
from a similarly-shaped sibling.

## Applying R0284's own lesson before it could recur

R0284's own first `verify` attempt failed because a literal `<ea>` in
a `CMakeLists.txt` echo string was interpreted as shell redirection.
This Release's own new echo string used plain "ea" from the start,
confirmed clean on the first build - the lesson was applied
proactively rather than rediscovered.

See `specs/move_sr_semantics.md` for the full instruction-semantics
treatment, and the Release Document's own Section 15 for the final,
unchanged remaining step of R0283's own three-Release plan.
