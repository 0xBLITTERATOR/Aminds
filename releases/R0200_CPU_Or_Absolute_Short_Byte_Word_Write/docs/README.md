# Docs — R0200

## No new ADR

- The dispatch mechanism itself (ADR-0007) is unchanged — this
  Release adds exactly two rows.
- ADR-0005 (CPU-Memory interaction) is unaffected — the same
  `am_memory_read16`/`am_memory_read8`/`am_memory_write8`/
  `am_memory_write16` primitives, reused unchanged from AND's own
  R0167 finding.
- OR's own defining forward-role, fixed-V/C-clear, X-untouched CCR
  shape is unchanged from R0016's/R0180's own finding; the extension-
  word-first read-modify-write ordering is unchanged from R0198's own
  finding; the no-base-register address computation is unchanged from
  R0197's own finding.
- The "A7 not applicable by construction" finding is re-confirmed for
  the WRITE direction at byte/word sizes too, not newly discovered.

No genuinely new architectural pattern is introduced. This Release
closes Absolute Short's own byte/word wave at every direction,
completing OR's own Absolute Short mechanism at every size and
direction — the SIXTH of OR's own ten mechanisms to reach that full
state.

## Test-authoring bugs

Three genuine test-authoring bugs occurred this Release (not
architectural or handler bugs) — see `specs/validation_strategy.md`
for the full account. Self-caught by the test suite's own first
build/test run, fixed immediately, and documented transparently per
this project's own "test-authoring pitfalls" discipline. The root
cause — copy-adapting a poisoned register value from AND's own
`&`-semantics test without re-deriving it for OR's own `|`
semantics — is now recorded as a durable lesson for future Releases
that adapt tests across mnemonics with different bitwise operators.
