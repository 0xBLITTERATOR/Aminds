# R0246 — Release-Specific Documentation

R0246 introduces **no new ADR**. The dispatch mechanism (ADR-0007) is
untouched: two more rows. Each handler body implements its own CCR
formula re-derived directly from Musashi's own `lsl,32,s`/`lsr,32,s`
reference handlers — instruction semantics (documented in
`specs/lsl_lsr_semantics.md`), not a dispatch-mechanism or module-
boundary change.

## Why this Release reused R0245's own table shape but re-derived every CCR fact independently

LSL/LSR occupy the exact same opcode positions ASL/ASR do (differing
only in the `tt` field), and it would have been tempting to assume
their own CCR formulas differ only in the obvious way (V always
clear). Instead, each fact was checked directly against Musashi's own
`lsl,32,s`/`lsr,32,s` handlers: LSL's own `X`/`C` formula turned out
to be byte-for-byte identical to ASL's own, but LSR's own result
computation is genuinely different from ASR's own (zero-fill instead
of sign-extension) rather than merely "ASR without the sign check" -
a distinction worth re-deriving explicitly rather than assuming.

## Why R0245's own lesson was worth restating, not just silently fixed

R0245's own MATCH-constant bug (the quick-count field baked into
MATCH instead of wildcarded to 0) was a structural mistake specific to
how this project builds quick-data opcodes. Since this Release opens
the SAME kind of quick-data family (LSL/LSR share ASL/ASR's own
exact `ccc` field shape), the risk of repeating that exact mistake was
real. The lesson was applied proactively: both MATCH constants were
verified by direct arithmetic (field=0 base, cross-checked against
the field=1 real-hardware value) before any handler code was written,
and the resulting zero-test-authoring-bug outcome is documented
explicitly here as evidence the lesson was internalized, not just
patched over.

See `specs/lsl_lsr_semantics.md` for the full instruction-semantics
treatment.
