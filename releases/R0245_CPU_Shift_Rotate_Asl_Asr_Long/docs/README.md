# R0245 — Release-Specific Documentation

R0245 introduces **no new ADR**. The dispatch mechanism (ADR-0007) is
untouched: two more rows. Each handler body implements its own
CCR formula re-derived directly from Musashi's own `asl,32,s`/
`asr,32,s` reference handlers — instruction semantics (documented in
`specs/asl_asr_semantics.md`), not a dispatch-mechanism or module-
boundary change.

## Why this Release was scoped conservatively, unlike R0240's own twelve-handler batch

Per Francesco's CPU Architecture Release Optimization Protocol,
Absolute Short/Long (R0240) qualified for aggressive batching because
every one of their own building blocks (CCR idioms, extension-word
shapes) was already proven elsewhere in the codebase. Shift/Rotate is
the opposite case: its own CCR rules (V depending on a multi-bit
"sign changed during the shift" check, C/X depending on which end of
the operand a bit falls off, ASR's own always-clear V) are genuinely
new territory with no prior mnemonic's own formula to reuse. The
protocol's own guidance to "prefer smaller Releases when introducing
new architecture" was applied here, opening with only ONE type
(Arithmetic Shift), ONE size (`.L`), and the simplest count form
(quick-immediate) - mirroring ADDQ's own R0225 precedent for exactly
this reason.

## Why the MATCH-constant bug happened, and why it's worth documenting explicitly

Every quick-data MATCH constant in this project (ADDQ, SUBQ) follows
the same convention: the quick-data field is wildcarded to `0` in the
constant itself, and the opcode-builder function ORs in the real field
value. This Release's own initial draft broke that convention by
mistake, deriving MATCH directly from the count=1 cross-check value
instead of the field=0 base. The bug was caught immediately (the very
first check in the very first test failed), which is itself evidence
that this project's own test-first, build-then-run discipline works:
a structurally wrong MATCH constant produces a total decode failure,
not a subtle boundary-case bug, making it impossible to miss. The fix
and the underlying convention are now stated explicitly in the header
doc comment, reducing the chance of the same mistake recurring the
next time this project opens a new quick-data-shaped family (e.g.
LSL/LSR or ROL/ROR, both of which share the exact same quick-count
field shape).

See `specs/asl_asr_semantics.md` for the full instruction-semantics
treatment.
