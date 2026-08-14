# Docs — R0121

## No new ADR

Reasoned fresh — the 120th consecutive Release reaching this
conclusion, despite the genuinely new single-fallible-operation
handler shape:

- ADR-0005 (CPU-Memory interaction) is unaffected — `am_memory_read32`
  is reused entirely unchanged; ADR-0005's own CPU-Memory interaction
  contract never mandated a minimum operation count per handler.
- ADR-0007 (dispatch table) is unaffected — one more row, decoded
  exactly like every other row.

No genuinely new architectural pattern is introduced. WITH THIS
RELEASE, SUB's own addressing-mode coverage is complete at `.L` size
for ALL TEN mechanisms — only the byte/word Immediate wave remains
before SUB's own addressing-mode surface is 100% closed.
