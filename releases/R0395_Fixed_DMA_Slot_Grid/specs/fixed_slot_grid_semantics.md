# Specification — The Fixed DMA Slot Grid

## S-1 — Fixed channels sit on odd CCK positions; the 68000 takes even

AHRM Figure 6-9 and Chapter 6, which agree. Chapter 2's Copper section
labels the parities oppositely and is recorded as the outlier (F-13).

The resolution is **testable, not editorial**: the AHRM's own
explanation that the CPU "appears to have the memory all of the time"
holds only under this labelling, so the suite asserts that no fixed slot
is ever CPU-eligible. Flip the labels and that test fails.

## S-2 — The grid is data; arbitration is Agnus's

It answers ownership by fixed allocation. It does not decide grants, and
it does not model a device declining its slot.

## S-3 — A conditional claim is not a fixed allocation

Bitplane DMA depends on the display window, `DDFSTRT`/`DDFSTOP` and
resolution, so it is **not** in this table. `$38` and beyond are FREE as
far as the fixed grid is concerned, and that is a statement about this
table's scope, not about the hardware.

## S-4 — Normative: separate what the sources determine from what they do not

Counts plus the parity rule determine refresh, audio and sprite
outright. They leave disk with three slots among four positions.

**The determined regions are stated as facts and the undetermined one as
a numbered convention (H-M8), in the same table.** Rounding disk into
the pattern that fitted would have been invisible and wrong; the
difference between "this follows" and "this was chosen" must survive in
the code, not only in a document.

## S-5 — H-5 was answered by arithmetic and says so

Four refresh slots, four odd positions, no freedom left. The hypothesis
is discharged without the figure being read again, and the reasoning is
recorded at the table so nobody re-opens it looking for a source
reading that was never needed.
