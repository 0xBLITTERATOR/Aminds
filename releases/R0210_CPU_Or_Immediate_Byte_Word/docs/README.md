# Docs — R0210

## No new ADR

- The dispatch mechanism itself (ADR-0007) is unchanged — this
  Release adds exactly two rows.
- ADR-0005 (CPU-Memory interaction) is unaffected — the same
  `am_memory_read16` primitive (for both sizes, masked for byte),
  reused unchanged from AND's own R0176 finding.
- OR's own defining forward-role, fixed-V/C-clear, X-untouched CCR
  shape is unchanged from R0016's/R0019's own finding; the two-sided
  partial-width idiom is unchanged from R0179's own finding.
- The byte-size 16-bit-read-then-mask quirk is re-verified fresh (not
  assumed) against AND's own R0176 finding and Musashi's own
  `m68ki_read_imm_8` — a genuine departure from every other byte-sized
  OR handler in this project, since Immediate addressing has no
  effective address at all.
- The "no write direction" and "A7 not applicable" findings are
  re-confirmed at byte/word sizes too, not newly discovered — first
  established for OR at Immediate by R0209's own `.L`-direction
  finding.

No genuinely new architectural pattern is introduced, despite the
genuinely new byte-read-width fact. This Release closes OR's own
ENTIRE addressing-mode surface — the FIFTH of the CPU Architecture
milestone's own multi-mnemonic `<ea>` surfaces to close entirely,
after MOVE's own, ADD's own, SUB's own, and AND's own.
