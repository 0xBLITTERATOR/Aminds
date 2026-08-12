# R0041 — Release-Specific Documentation

R0041 introduces **no new ADR** — the 36th consecutive Release
reaching this determination (after R0006 through R0040), reasoned
fresh against Manifest §7.5's actual bar despite being, by a wide
margin, the most instruction-level-complex Release since predecrement
(R0033) or displacement (R0037) — arguably the most complex single
addressing-mode read Release in the project's own history so far.

## Why genuinely new decoding complexity still doesn't need a new ADR

Both candidate architectural boundaries, examined explicitly:

1. **CPU-to-Memory interaction (ADR-0005).** Unaffected — this
   Release calls `am_memory_read16`/`read32`, both already existing.
   Two Memory accesses (extension word, then effective address),
   exactly as R0037's own read direction already established.

2. **The opcode dispatch table (ADR-0007).** Unaffected — one more
   MASK/MATCH row, one handler, decoded the same linear-scan way every
   prior row has been. The handler's own INTERNAL branching
   (`index_is_an`, `index_is_long`) does not select which handler
   runs — dispatch already happened before the handler's own body
   executes a single instruction. ADR-0007 governs opcode-to-handler
   SELECTION, not a selected handler's own data-flow logic. Every
   handler with more than a single unconditional path already
   branches internally (`resolve_conditional_branch`'s own
   `disp_byte == 0` check, `resolve_dbcc`'s own condition evaluation,
   this Release's own predecessors' failure-path early returns) —
   this is not a new category of internal complexity, just a larger
   instance of an already-accepted one.

## What IS genuinely new, named explicitly rather than glossed over

The extension word's own bits must be decoded into FOUR sub-fields
(register type, register number, size, displacement) rather than read
as one atomic value. This is real, novel instruction-semantics
complexity - documented in full in
`specs/move_ix_dn_semantics.md`, cross-checked against two independent
sources (PRM prose and Musashi's own C decode logic) before any code
was written. Calling this "no new ADR" is not a claim that the work
was simple - it is a claim, examined honestly, that this complexity
lives entirely within ONE instruction's own semantics, not across a
module boundary Manifest Sec 7.5 exists to protect.

## "First" pattern, confirmed at its most complex instance yet

R0025/R0029/R0033/R0037 (each mechanism's own FIRST instruction) each
introduced new machinery. R0041, as Indexed addressing's own first
instruction, continues this pattern - but with substantially more new
machinery than any prior "first" Release (extension-word sub-field
decoding, a three-term address sum, A7 aliasing at a second role). This
was flagged as the expected outcome in `CPU_MILESTONE_STATE.md`'s own
prior "Next Atomic Action" entry, and confirmed, not merely assumed.

See `specs/move_ix_dn_semantics.md` for the full instruction-semantics
treatment, including the brief-extension-word bit layout and its own
dual-source ground-truth verification.
