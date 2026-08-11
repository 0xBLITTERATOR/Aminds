# R0026 — Release-Specific Documentation

R0026 introduces **no new ADR** — the 21st consecutive Release
reaching this determination (after R0006 through R0025), reasoned
fresh against Manifest §7.5's actual bar. This Release is `MOVE`'s own
first handler-initiated Memory WRITE, which deserves careful
re-derivation rather than being waved through simply because R0022's
`BSR` already established the general write pattern.

## Why `MOVE`'s own first Memory write still doesn't need a new ADR

The two candidate architectural boundaries this Release could plausibly
cross, examined explicitly:

1. **CPU-to-Memory interaction (ADR-0005).** This Release's own Memory
   write (`am_memory_write32`, called from `handle_move_l_dn_ai`) is
   the SAME pattern R0022's `BSR` already established: CPU calling
   Memory's own public accessor directly, still the only actor, still
   no arbitration need, still using the same local `const`-discard
   idiom rather than a shared-signature change. That `MOVE` specifically
   (rather than `BSR`) is now the caller is an instruction-semantics
   fact, not a new caller/callee relationship — the relationship
   itself was already established.
2. **The opcode dispatch table (ADR-0007).** One more row, decoded the
   same way every prior row has been — `handle_move_l_dn_ai` owns its
   own opcode's full decode, including the destination register
   field's own A7 special case (via `read_address_register`, reused
   unchanged from R0025), without introducing any shared/branching
   dispatch logic.

Neither boundary moves. What IS new — and is documented with real
weight in `specs/move_dn_ai_semantics.md` precisely because it is new
— is the write-path non-partial-update discipline's own extended test
requirement (a `memcmp` of the entire `am_memory_t`, not just `cpu`,
on the failure path) and the MASK/MATCH re-derivation risk of treating
R0025's own mirror-image encoding as a pattern to copy rather than a
bit layout to re-derive. Both are instruction-semantics and
test-methodology concerns, not subsystem-boundary decisions — the
same distinction R0017's EOR role-reversal, R0022's BSR/RTS stack
mechanism, and R0023's Scc mask-derivation bug were all found not to
cross.

## `read_address_register`'s own reuse confirms R0025's design intent

R0025's own `docs/README.md` stated that `read_address_register` was
"deliberately built for reuse, not just for this one instruction."
This Release is the first concrete test of that claim, and the helper
required zero changes to be reused correctly on the destination side —
confirming, rather than merely asserting, that the earlier design
choice was sound.

See `specs/move_dn_ai_semantics.md` for the full instruction-semantics
treatment, including the encoding's mirror-image relationship to
R0025's own, the two adjacency non-hazards (MOVEA, memory-to-memory),
and the write-path atomicity discipline this Release reapplies from
R0022's own `BSR`.
