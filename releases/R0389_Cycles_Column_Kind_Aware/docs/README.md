# R0389 — Documentation

## No new ADR

ADR-0014 Decision 1 already defines the five kinds and what each
promises. The instrument was not honouring them; the model was
violating Decision 3 on one path. Both are conformance defects.

## Flagged cells: two added, one confirmed

Added under ADR-0014's existing flagged-cell procedure:

- `ADDQ.W #imm,An` — Table 8-5 reads 4(1/0); the corpus says 8; SUBQ's
  identical shape one row down reads 8.
- `ANDI.L #imm,Dn` — Table 8-5 reads 14(3/0); the corpus says 16;
  ADDI/EORI/ORI/SUBI all read 16.

**Both need a page image, which this environment cannot produce** - no
rasteriser, and the text extraction is visibly damaged in these very
tables. One page image of MC68000UM Table 8-5 settles both.

Confirmed still open: `MOVE.L (d16,PC),(xxx).L`, the last unattached
cell in the whole corpus and already on ADR-0014's own flagged list.
