# R0391 — The Last Withheld Cell, Resolved by Page Image

**Status:** FROZEN — **Date:** 2026-08-26 — **New ADR:** none.
**Closes:** research finding **F-10**, open since R0325.

Francesco supplied page images of Tables 8-2 and 8-3. They settle the
one cell this project has been carrying as a disclosed absence for six
releases, and confirm the other 215.

## 1. What F-10 was

`MOVE.L (d16,PC),(xxx).L` — Table 8-3, row `(d16,PC)`, column
`(xxx).L` — is printed **32(5/2)** while **two independent arguments
say the read count should be 6**:

- the table's own additive structure, which reproduces 215 of its 216
  cells exactly, gives 32(6/2);
- the physical access count agrees — opcode 1 + displacement 1 + source
  long 2 + destination address 2 = **6 reads**.

Flagged at R0325, quarantined at R0326, deliberately left untouched at
R0327. R0361 implemented the form but withheld its data: the cell
carried `{0,0,0}`, its dispatch row carried `publishes_timing = 0`, and
the machine reported `UNAVAILABLE`.

The reason it stayed open is worth restating, because it is the whole
point: **ADR-0014 Decision 5 permits a flagged cell to carry data only
after a page-image verification or a numbered convention**, and R0361
adopted neither — explicitly refusing the structurally-derived 32(6/2)
on the grounds that *a structural argument is not a page image*.

## 2. The page image says 32(5/2)

The condition the ADR names is now met. The cell carries the printed
value, the dispatch row publishes, and `handle_move_generic` no longer
withholds it.

**The read count stays 5, and that is a decision, not an oversight.**
ADR-0014 Decision 1 defines `r`/`w` as *"the **documented** word
bus-cycle counts"* — the documented figure is exactly what this field
is for, so a structural argument does not get to overwrite the page.
The anomaly is recorded, the same treatment R0390 gave Table 8-5's
ADDQ/SUBQ and ANDI asymmetries.

If this project ever needs the count of accesses **actually
performed** — and the bus-trace instrument of the campaign brief's §5
will — that is a different quantity and needs its own field, not a
quiet correction of this one. Stated here so the temptation is
answered in advance.

## 3. The images confirmed 215 other cells too

The value of the images was not one cell. Both tables were transcribed
from them and checked against what this codebase already stored, in a
different shape — two `[12][8]` matrices with the `An` column removed
(it is MOVEA's, a different mnemonic) plus 24 standalone MOVEA
constants carrying that column.

**216 printed cells verified, 216 agree.** The only cell that ever
differed was the withheld one.

## 4. The exception list keeps exactly one entry — its nature changed

The additive structural invariant still reproduces **215 of 216** cells
and still has an exception list of length one. What changed is what
that entry means:

| | before | after |
|---|---|---|
| cells withheld | 1 | **0** |
| structural violations | 0 | **1** |

It was *a cell whose value was withheld*. It is now *a cell whose
printed value is page-verified and disagrees with the structure*.
Verified, not regularised. The test asserts exactly that, and names it.

## 5. Three tests outlived their subject; none was quietly weakened

Each is rewritten to assert the new true state and to say what would
bring it back to life:

- **`test_cpu_timing_move.c`** — asserted the cell publishes
  `UNAVAILABLE`; now asserts `EXACT 32(5/2)`, with the read-count
  reasoning in the assertion text.
- **`test_cpu_move_matrix.c`** — asserted `published_exact == 279 &&
  published_unavailable == 1`; now `280 && 0`, and its structural
  cross-check asserts one *violation* rather than one *withheld*.
- **`test_cpu_dispatch_index.c`** — asserted *"exactly ONE row carries
  `publishes_timing == 0`"*, which gave the dispatcher's `UNAVAILABLE`
  write a test population of one. That population is now **zero**. The
  test asserts zero and records that a future withheld cell makes it
  fail again — which is how it comes back to life rather than rotting.

The gate mechanism itself is untouched: ADR-0014 Decision 3 still
requires it, and `handle_move_generic`'s withheld-cell guard is kept
with a comment saying plainly that it currently never fires and why it
stays.

## 6. An honest limit on the evidence

**The reference corpus does not corroborate 32(5/2).** Its only case
for opcode `23FA` takes an Address Error, so that case publishes the
entry convention and never exercises the cell. The page image is the
sole evidence, which is precisely the evidence ADR-0014 Decision 5
asks for — but nobody should read the corpus's silence as agreement.

## 7. Result

| | |
|---|---|
| printed cells verified against the images | **216 / 216** |
| corpus-wide `UNAVAILABLE` | **1 → 0** |
| F-10 | **closed** |
| timing values changed | 1 (from withheld to the printed cell) |

**Every one of the 317,500 corpus cases now publishes a figure.** There
is no longer a single form in this model whose timing is a disclosed
absence.

`verify`: **25,460 PASS, zero FAIL**, including the new page-image
check. MCL68: `ALL_DONE`.
