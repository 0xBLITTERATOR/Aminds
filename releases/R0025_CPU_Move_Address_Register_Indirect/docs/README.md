# R0025 — Release-Specific Documentation

R0025 introduces **no new ADR** — the 20th consecutive Release
reaching this determination (after R0006 through R0024), reasoned
fresh against Manifest §7.5's actual bar. This Release deserves
careful re-derivation despite being the CPU Architecture milestone's
first memory-addressing-mode instruction, precisely BECAUSE it is a
milestone moment worth getting the ADR question right about, not
waved through by habit.

## Why the first memory-addressing-mode instruction still doesn't need
a new ADR

The two candidate architectural boundaries this Release could plausibly
cross, examined explicitly:

1. **CPU-to-Memory interaction (ADR-0005).** This Release's own Memory
   read (`am_memory_read32`, called from `handle_move_l_ai_dn`) is the
   SAME pattern R0020's BRA and R0022's BSR/RTS already established:
   CPU calling Memory's own public accessor directly, still the only
   actor, still no arbitration need. The *source* of the address being
   read (a computed value from a register, rather than `cpu->pc` or a
   fixed vector) is an instruction-semantics detail, not a new
   caller/callee relationship.
2. **The opcode dispatch table (ADR-0007).** One more row, decoded the
   same way every prior row has been - `handle_move_l_ai_dn` owns its
   own opcode's full decode, including the source register field's own
   A7 special case, without introducing any shared/branching dispatch
   logic.

Neither boundary moves. What IS new - and is documented with real
weight in `specs/move_ai_semantics.md` precisely because it is new -
is the `read_address_register` helper's own correctness obligation
(A7 is not a physical `cpu->a[]` entry) and the fact that this
Release's own instruction is the first whose operand VALUE is
Memory-sourced from a *computed* address. Both are instruction-
semantics and internal-helper concerns, not subsystem-boundary
decisions - the same distinction R0017's EOR role-reversal, R0022's
BSR/RTS stack mechanism, and R0023's Scc mask-derivation bug were all
found not to cross either.

## `read_address_register` is deliberately built for reuse, not just
for this one instruction

R0004's own deferred-accessor note (redeemed in R0022) established
this project's own precedent: don't build speculative surface ahead
of a concrete need, but DO build it as soon as a concrete need exists,
generally enough for the need's own natural continuation. Every future
addressing mode using an An register field (postincrement,
predecrement, displacement, indexed) will face the identical A7
special case this Release resolves once - `read_address_register` is
written to be that one resolution, not re-derived per future Release.

See `specs/move_ai_semantics.md` for the full instruction-semantics
treatment, including the encoding, the AN-direct (mode `001`)
non-hazard, and the "no side effect on An" fact this Release proves
precisely so future postincrement/predecrement Releases have an
unambiguous contrast to their own, different behavior.
