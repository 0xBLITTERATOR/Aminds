# R0061 — Release-Specific Documentation

R0061 introduces **no new ADR** — the 56th consecutive Release
reaching this determination (after R0006 through R0060), reasoned
fresh against Manifest §7.5's actual bar.

## Why this byte/word wave still doesn't need a new ADR

Both candidate architectural boundaries, examined explicitly:

1. **CPU-to-Memory interaction (ADR-0005).** Unaffected — this
   Release calls `am_memory_read8`/`read16`, both already existing
   since R0027.

2. **The opcode dispatch table (ADR-0007).** Unaffected — two more
   rows, decoded the same linear-scan way every prior row has been.

## Re-confirmed, not assumed: no new machinery

Checked the actual facts for ADD's own byte/word read wave
specifically (am_memory_read8/read16 already exist; no A7 exception
applies to Address Register Indirect, for any mnemonic, at any width)
rather than pattern-matching a same-shaped precedent from a different
mnemonic or mechanism. Also confirmed via Musashi's own C decode logic
that both forms use a genuine narrow read (`m68ki_read_8`/`_16`
directly at the effective address), not a wider read masked down —
distinguishing this from R0058's own Immediate byte quirk.

See `specs/add_ai_dn_semantics_bw.md` for the full instruction-
semantics treatment.
