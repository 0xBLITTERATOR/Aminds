# R0230 — Release-Specific Documentation

R0230 introduces **no new ADR**. The dispatch mechanism (ADR-0007) is
untouched: two more rows. The CCR computation logic inside each
handler body reuses `handle_add_l_dn_dn`'s/`handle_sub_l_dn_dn`'s own
R0010/R0011 formulas directly (inlined, not called as a function) —
instruction semantics (documented in `specs/addq_subq_ai_semantics.md`),
not a dispatch-mechanism or module-boundary change. ADR-0005 (CPU↔Memory
direct call) is exercised in its already-established shape — `<ea>`
memory access via `am_memory_read32`/`am_memory_write32`, nothing new.
ADR-0006 is unaffected.

## Why this mechanism, mirroring EOR's own R0211 pattern exactly

Francesco explicitly directed continuing deeper into ADDQ/SUBQ rather
than pivoting to shifts/rotates or another fresh family. With both
mnemonics' own Dn-direct and An-direct forms complete (R0225-R0229),
the only remaining ADDQ/SUBQ surface is the `<ea>` memory-destination
form — and the natural, lowest-risk first step is the SAME mechanism
EOR's own `<ea>` phase opened with at R0211 (Address Register
Indirect), for the same reason: it has no extension word, no auto-
modify side effect, and the smallest fallible-operation count (two:
destination read, destination write) of any `<ea>` mechanism. Starting
here re-uses a well-proven pattern rather than picking a more complex
mechanism (Displacement, Indexed) first.

## Why the CCR shape needed fresh Musashi confirmation, not an assumption from R0229

It would have been tempting to assume ADDQ/SUBQ's own `<ea>` form
inherits R0229's own "flag completely untouched" shape, since both are
"quick" (embedded-immediate) forms of the same two mnemonics. Direct
Musashi inspection confirmed this is WRONG: the flag-untouched
behavior is a property specific to the An-DIRECT destination-register
form (mode `001`) — real 68000 hardware's own MOVEA/ADDA-shaped
"address arithmetic doesn't touch flags" convention — not a general
"ADDQ/SUBQ never touches flags" rule. The `<ea>` memory-destination
form (mode `010`-`111`) computes full CCR, the same shape every other
ADDQ/SUBQ form (Dn-direct, and every non-EOR mnemonic's own `<ea>`
write direction) already established. Catching this before writing
any code — rather than discovering it as a test failure — is exactly
the kind of "re-verify per mnemonic and per form, never assume from
adjacency" discipline this project has applied since its own first
Release.

See `specs/addq_subq_ai_semantics.md` for the full instruction-
semantics treatment.
