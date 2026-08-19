# Docs — R0166

## No new ADR

- The dispatch mechanism itself (ADR-0007) is unchanged — this
  Release adds exactly two rows.
- ADR-0005 (CPU-Memory interaction) is unaffected — the same
  `am_memory_read16`/`am_memory_read8` primitives, reused unchanged
  from ADD's own R0077 finding.
- AND's own defining forward-role, fixed-V/C-clear, X-untouched CCR
  shape is unchanged from R0016's/R0146's own finding; the two-sided
  partial-width idiom is unchanged from R0146's own finding; the
  no-base-register address computation is unchanged from R0164's own
  finding.
- The "A7 not applicable by construction" finding is re-confirmed at
  byte/word sizes too, not newly discovered — first established for
  AND at Absolute Short by R0164's own `.L`-direction finding.

No genuinely new architectural pattern is introduced. This Release
opens Absolute Short's own byte/word wave, READ direction. This is the
twenty-third consecutive Release in AND's own fresh sub-streak (43rd
overall since R0123's own ADR-0008) to reach this conclusion.

## Test-authoring bug

One genuine test-authoring bug occurred this Release (not an
architectural or handler bug) — see `specs/validation_strategy.md` for
the full account. Self-caught by the test suite's own first build/test
run, fixed immediately, and documented transparently per this
project's own "test-authoring pitfalls" discipline (the same
discipline first demonstrated at R0154).
