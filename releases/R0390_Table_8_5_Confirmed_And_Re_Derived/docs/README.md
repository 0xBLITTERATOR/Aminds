# R0390 — Documentation

## No new ADR

ADR-0014 Decision 4 already requires that a constant trace to a source
cell and that a transcription error have to survive two differently
shaped records. This release satisfies that standard for Table 8-5 and
makes the satisfaction reproducible.

## Two flagged cells closed

`ADDQ.W #imm,An` and `ANDI.L #imm,Dn`, opened at R0389, closed here
in favour of the values already published. **Zero code change.**

## One flagged cell still open

`MOVE.L (d16,PC),(xxx).L` - the last unattached timing cell in the
whole reference corpus, on ADR-0014's own flagged list. It needs Table
8-2/8-3, not Table 8-5, so this release does not touch it.
