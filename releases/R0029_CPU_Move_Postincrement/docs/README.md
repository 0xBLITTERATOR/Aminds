# R0029 — Release-Specific Documentation

R0029 introduces **no new ADR** — the 24th consecutive Release
reaching this determination (after R0006 through R0028), reasoned
fresh against Manifest §7.5's actual bar despite being the CPU
Architecture milestone's first genuinely new addressing mode since
R0025 itself.

## Why the first Postincrement instruction still doesn't need a new
ADR

The two candidate architectural boundaries this Release could plausibly
cross, examined explicitly:

1. **CPU-to-Memory interaction (ADR-0005).** This Release's own Memory
   read (`am_memory_read32`, called from `handle_move_l_pi_dn`) is the
   SAME pattern R0025's own `MOVE.L (An),Dn` already established: CPU
   calling Memory's own public accessor directly. The address
   register's own post-read increment is a CPU-internal state update
   (writing to `cpu->a[]` or the A7 alias), not a Memory access at
   all - no new fact about the CPU-Memory relationship.
2. **The opcode dispatch table (ADR-0007).** One more row, decoded the
   same way every prior row has been - `handle_move_l_pi_dn` owns its
   own opcode's full decode without introducing any shared/branching
   dispatch logic.

Neither boundary moves. What IS new - and is documented with real
weight in `specs/move_pi_dn_semantics.md` precisely because it is new
- is the `write_address_register` helper's own correctness obligation
(the write-side mirror of R0025's own read-side A7 risk), the read-
then-increment ordering fact that defines postincrement addressing
itself, and the explicit, non-silent deferral of the A7 byte-size
increment exception. All three are instruction-semantics and internal-
helper concerns, not subsystem-boundary decisions - the same
distinction R0025's own `read_address_register` was found not to
cross when it was itself the milestone's first memory-addressing
instruction.

## `write_address_register` is deliberately built for reuse, the same
precedent `read_address_register` itself set

R0025's own `docs/README.md` argued that building `read_address_
register` "ahead of being strictly required by only one instruction"
was justified because every future addressing mode using an An field
would need the identical resolution - not speculative surface, but the
concrete first instance of an already-certain future need (Manifest
Sec 4.6). `write_address_register` is built under the exact same
reasoning: predecrement addressing and any future auto-indexing form
will need the identical A7 write-back resolution, and building it now,
generally, is cheaper and more consistent than re-deriving it per
future Release.

## The A7 byte-size exception is a documented gap, not a silent one

Real MC68000 hardware increments/decrements A7 by 2 (not 1) for
byte-sized postincrement/predecrement operations, to preserve stack
pointer word-alignment. This Release's own `.L`-only scope means the
exception does not yet apply (long-size increments are uniformly 4
regardless of register), but the fact is recorded explicitly in
`specs/move_pi_dn_semantics.md` and this Release's own "Out of Scope"
section - a deliberate act of documentation discipline (Manifest Sec
7.4/8.2: undocumented gaps are treated as defects, not mere omissions)
rather than something a future Release's own author would need to
rediscover from scratch.

See `specs/move_pi_dn_semantics.md` for the full instruction-semantics
treatment, including the encoding derivation, the ground-truth
citation (correctly distinguishing this direction from Musashi's own
explicitly-named opposite-direction row), and the order-of-operations
proof.
