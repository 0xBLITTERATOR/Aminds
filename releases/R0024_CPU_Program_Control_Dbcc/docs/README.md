# R0024 — Release-Specific Documentation

R0024 introduces **no new ADR** — the 19th consecutive Release
reaching this determination (after R0006 through R0023), reasoned
fresh against Manifest §7.5's actual bar.

The dispatch mechanism (ADR-0007) is untouched: sixteen more rows,
each a fully-pinned condition value using R0023's own corrected mask
shape directly. Each of the sixteen handlers still supplies only its
own fixed condition test; which handler runs is still decided purely
by the table's own mask/match.

## Reusing a corrected lesson, verified not merely copied

R0023's own `docs/README.md` named the exhaustive-truth-table
discipline as the reason its own mask bug was caught at all, and
explicitly flagged that "any future condition-code-consuming Release
(starting with R0024's own DBcc)" should reuse the discipline rather
than assume the mechanism is "basically the same as last time." This
Release does exactly that: `MASK = 0xFFF8` is reused directly, and its
own acceptance criteria (Section 9 of the Release Document) require an
explicit byte-for-byte comparison against R0023's own constants during
Gate 4 - not just "the tests passed," given that R0023's own first two
attempts also compiled and ran without crashing before their bug was
found.

## A test mistake, not a production bug - why the distinction matters

This Release's own Gate 4 caught a mistake in a NEWLY-WRITTEN test
(reusing ST's own already-real opcode as a "not yet implemented"
regression target), not a defect in `am_cpu.c`. Recording this
precisely - rather than folding it into "another own-regression-
opcode correction" - matters because the two categories have different
implications: a production bug (like R0023's own mask issue) means the
SHIPPED BEHAVIOR was wrong; a test-authoring mistake caught before
freeze means the test itself was wrong but the underlying
implementation was correct throughout. Conflating them would either
overstate this Release's own risk (if treated as a production issue)
or understate the value of catching test mistakes before they ship (if
dismissed as "just a typo").

See `specs/dbcc_semantics.md` for the full instruction-semantics
treatment, including the encoding, the classic DBRA loop's own
counter+1 behavior, and both corrections made this Release.
