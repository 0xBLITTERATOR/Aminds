# R0260 — Release-Specific Documentation

R0260 introduces **no new ADR**. The dispatch mechanism (ADR-0007) is
untouched: three more rows, following the exact `MASK = 0xFFF8`
single-operand shape CLR's/NOT's own R0006 constants already
established for a genuinely new opcode line.

## Why the comprehensive status assessment mattered for this Release's own scoping

This session conducted a full, read-only inventory of the entire CPU
implementation against the complete MC68000 specification immediately
after R0259's own freeze — not as an aspirational roadmap exercise,
but specifically to answer "what is the highest-value next step,
given actual repository state, not release count." Its own finding
that TST and MOVEA — two of the most commonly executed real-world
68000 opcodes — were BOTH entirely absent was not previously visible
from the milestone document's own running "Next Atomic Action"
sections, which had been enumerating candidates (MULU/MULS/DIVU/DIVS,
the immediate-to-`<ea>` forms, exception architecture) without ever
having surfaced TST or MOVEA by name. This is a direct, concrete
demonstration of why the assessment's own findings are now folded into
`CPU_MILESTONE_STATE.md`'s own standing scope tracker rather than
treated as a one-off report: without it, this Release's own choice of
TST would likely not have been made next.

## Why TST was chosen over MOVEA for this specific Release

Both are real, high-value gaps. TST was chosen first because it opens
a self-contained opcode line with zero coupling to any already-frozen
family's own addressing-mode grid — the exact shape CLR's/NOT's own
R0006 precedent already proved safe. MOVEA, by contrast, would require
reasoning carefully about its own interaction with the ALREADY-FROZEN
MOVE opcode surface (211 existing constants), since MOVEA's own
encoding reuses MOVE's own top-level opcode class distinguished only
by its own mode field — a structurally coupled Release, not a
self-contained one. Per the Release Optimization Protocol's own
"batch aggressively on a proven pattern, scope conservatively on new
architecture" principle, TST is the safer immediate win; MOVEA is
flagged explicitly in this Release's own Section 15 as the natural
next candidate, now that TST's own clean landing re-confirms the
"self-contained new opcode line" pattern is safe to reuse again.

## Why TST needed no per-size split the way NOT once did

NOT's own byte/word "second wave" (R0104) was deliberately separated
from its own `.L` form (R0006) because NOT's own narrower-width
formulas required a genuinely new derivation each time (a fresh
bitwise complement computed at each width). TST has no such
derivation - it never computes anything, only reads - so there was no
comparable risk to isolate by splitting this Release across multiple
sizes. This reasoning is stated explicitly in
`specs/tst_semantics.md` rather than left implicit, since a future
Release opening a new single-operand mnemonic should re-derive this
question for ITS OWN mnemonic rather than assume TST's own answer
transfers automatically.

See `specs/tst_semantics.md` for the full instruction-semantics
treatment.
