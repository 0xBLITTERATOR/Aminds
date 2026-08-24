# R0361 — Gate 1 evidence: the MOVE timing tables

**Amended 2026-08-24 after Gate 2.** The first issue of this document
published the quarantined cell below as ordinary data — a violation of
ADR-0014 Decision 5 that pass 2 of the review caught. It is withheld
here, and the two cross-checks the reviews required have been added.

## What was done

Tables 8-2 (byte and word) and 8-3 (long) of the M68000 User's Manual
were parsed MECHANICALLY from the manual text rather than retyped. The
parser asserts exactly 108 cells per table, so a truncated or
misaligned read fails loudly instead of silently.

## Cross-check 1 — against the frozen MOVE constants: 62 / 62

Every `k_timing_move_*` constant already in `am_cpu.c`, transcribed by
hand over many earlier Releases, was compared with the parsed table:
**62 constants, 62 matches, 0 mismatches.**

*Correction on the record:* the first issue of this document reported
**60**. That number was an artefact of the extraction pattern, which
required a single space before `=` and so missed two definitions whose
formatting is column-aligned (`k_timing_move_l_dn_ai   = { … }` and
`k_timing_move_w_ai_dn   = { … }`). Pass 2 of the review measured 62;
re-run with a tolerant pattern, the count is 62 and every one matches.
The first issue also claimed the constants span "roughly forty
Releases"; that figure could not be reproduced and has been dropped
rather than restated — the verifiable claim is the 62/62 agreement.

## Cross-check 2 — against MOVEA: 24 / 24

MOVEA's 24 frozen constants pin the `An` DESTINATION column of these
same two tables — a column MOVE itself never uses. Compared against the
parse: **24 constants, 24 matches, 0 mismatches.** This validates a
column that no MOVE constant can reach, at zero cost.

## Cross-check 3 — the additive structural invariant: 215 / 216

Both tables decompose exactly into a base cost plus a per-source and a
per-destination contribution:

```
n(src,dst) = 4 + s[size][src] + d[size][dst]
r(src,dst) = 1 + sr[size][src] + dext[dst]
w          = 0 (register destination) | 1 (byte/word memory) | 2 (long memory)
```

**A correction to the form in which pass 1 proposed this invariant.**
Pass 1 wrote the read term as `1 + sr[src] + dr[dst]`, charging the
destination as if it were READ. For a memory destination the
destination access is a WRITE: run as written, that formula reports
**168 false violations** out of 216. The destination contributes only
its own EXTENSION-WORD reads — `dext = [0,0,0,0,0,1,1,1,2]` over the
nine columns. With that correction the invariant reproduces **215 of
216 cells exactly**, and pass 2 (which derived its own additive model
independently) reports the same single anomaly.

Adopted as the test-enforced second record required by ADR-0014
Decision 4, with an exception list of exactly one entry.

### The one anomaly — and it is the cell already under quarantine

`MOVE.L (d16,PC),(xxx).L` is printed **32(5/2)**; the structure
requires **32(6/2)**, and the access pattern agrees (opcode 1 +
displacement word 1 + source long 2 + destination address words 2 = 6
reads). This is the cell research finding **F-10** flagged as
transcription-suspect at R0325, quarantined at R0326 and explicitly
left untouched by R0327.

**No value is adopted here.** ADR-0014 Decision 5 permits data for a
flagged cell only after a page-image verification or a numbered
convention, and a structural argument is neither. R0361 records that it
has touched the cell without resolving it; the open transcription check
stays open. The dispatch row for this one form carries
`publishes_timing = 0`, so the machine publishes `UNAVAILABLE` for it —
the disclosed-absence mechanism ADR-0014 built for exactly this case.

### An asymmetry the tables contain and a symmetric layer would lose

The destination cost of `-(An)` is NOT the source cost of `-(An)`:
4 versus 6 at byte/word, 8 versus 10 at long. A destination
predecrement is charged as if it were `(An)`. Collapsing the two
dimensions into one shared per-mode cost vector — which the symmetric
`ea_read`/`ea_write` framing actively invites — puts **24 cells wrong**
by 2 clocks each, and no per-form test would catch it.

Format below: `n(r/w)` — clock periods, read cycles, write cycles.

## Table 8-2 — Move Byte and Word

| src \ dst | Dn | An | (An) | (An)+ | -(An) | (d16,An) | (d8,An,Xn) | (xxx).W | (xxx).L |
|---|---|---|---|---|---|---|---|---|---|
| `Dn` | 4(1/0) | 4(1/0) | 8(1/1) | 8(1/1) | 8(1/1) | 12(2/1) | 14(2/1) | 12(2/1) | 16(3/1) |
| `An` | 4(1/0) | 4(1/0) | 8(1/1) | 8(1/1) | 8(1/1) | 12(2/1) | 14(2/1) | 12(2/1) | 16(3/1) |
| `(An)` | 8(2/0) | 8(2/0) | 12(2/1) | 12(2/1) | 12(2/1) | 16(3/1) | 18(3/1) | 16(3/1) | 20(4/1) |
| `(An)+` | 8(2/0) | 8(2/0) | 12(2/1) | 12(2/1) | 12(2/1) | 16(3/1) | 18(3/1) | 16(3/1) | 20(4/1) |
| `-(An)` | 10(2/0) | 10(2/0) | 14(2/1) | 14(2/1) | 14(2/1) | 18(3/1) | 20(3/1) | 18(3/1) | 22(4/1) |
| `(d16,An)` | 12(3/0) | 12(3/0) | 16(3/1) | 16(3/1) | 16(3/1) | 20(4/1) | 22(4/1) | 20(4/1) | 24(5/1) |
| `(d8,An,Xn)` | 14(3/0) | 14(3/0) | 18(3/1) | 18(3/1) | 18(3/1) | 22(4/1) | 24(4/1) | 22(4/1) | 26(5/1) |
| `(xxx).W` | 12(3/0) | 12(3/0) | 16(3/1) | 16(3/1) | 16(3/1) | 20(4/1) | 22(4/1) | 20(4/1) | 24(5/1) |
| `(xxx).L` | 16(4/0) | 16(4/0) | 20(4/1) | 20(4/1) | 20(4/1) | 24(5/1) | 26(5/1) | 24(5/1) | 28(6/1) |
| `(d16,PC)` | 12(3/0) | 12(3/0) | 16(3/1) | 16(3/1) | 16(3/1) | 20(4/1) | 22(4/1) | 20(4/1) | 24(5/1) |
| `(d8,PC,Xn)` | 14(3/0) | 14(3/0) | 18(3/1) | 18(3/1) | 18(3/1) | 22(4/1) | 24(4/1) | 22(4/1) | 26(5/1) |
| `#imm` | 8(2/0) | 8(2/0) | 12(2/1) | 12(2/1) | 12(2/1) | 16(3/1) | 18(3/1) | 16(3/1) | 20(4/1) |

## Table 8-3 — Move Long

| src \ dst | Dn | An | (An) | (An)+ | -(An) | (d16,An) | (d8,An,Xn) | (xxx).W | (xxx).L |
|---|---|---|---|---|---|---|---|---|---|
| `Dn` | 4(1/0) | 4(1/0) | 12(1/2) | 12(1/2) | 12(1/2) | 16(2/2) | 18(2/2) | 16(2/2) | 20(3/2) |
| `An` | 4(1/0) | 4(1/0) | 12(1/2) | 12(1/2) | 12(1/2) | 16(2/2) | 18(2/2) | 16(2/2) | 20(3/2) |
| `(An)` | 12(3/0) | 12(3/0) | 20(3/2) | 20(3/2) | 20(3/2) | 24(4/2) | 26(4/2) | 24(4/2) | 28(5/2) |
| `(An)+` | 12(3/0) | 12(3/0) | 20(3/2) | 20(3/2) | 20(3/2) | 24(4/2) | 26(4/2) | 24(4/2) | 28(5/2) |
| `-(An)` | 14(3/0) | 14(3/0) | 22(3/2) | 22(3/2) | 22(3/2) | 26(4/2) | 28(4/2) | 26(4/2) | 30(5/2) |
| `(d16,An)` | 16(4/0) | 16(4/0) | 24(4/2) | 24(4/2) | 24(4/2) | 28(5/2) | 30(5/2) | 28(5/2) | 32(6/2) |
| `(d8,An,Xn)` | 18(4/0) | 18(4/0) | 26(4/2) | 26(4/2) | 26(4/2) | 30(5/2) | 32(5/2) | 30(5/2) | 34(6/2) |
| `(xxx).W` | 16(4/0) | 16(4/0) | 24(4/2) | 24(4/2) | 24(4/2) | 28(5/2) | 30(5/2) | 28(5/2) | 32(6/2) |
| `(xxx).L` | 20(5/0) | 20(5/0) | 28(5/2) | 28(5/2) | 28(5/2) | 32(6/2) | 34(6/2) | 32(6/2) | 36(7/2) |
| `(d16,PC)` | 16(4/0) | 16(4/0) | 24(4/2) | 24(4/2) | 24(4/2) | 28(5/2) | 30(5/2) | 28(5/2) | **QUARANTINED** |
| `(d8,PC,Xn)` | 18(4/0) | 18(4/0) | 26(4/2) | 26(4/2) | 26(4/2) | 30(5/2) | 32(5/2) | 30(5/2) | 34(6/2) |
| `#imm` | 12(3/0) | 12(3/0) | 20(3/2) | 20(3/2) | 20(3/2) | 24(4/2) | 26(4/2) | 24(4/2) | 28(5/2) |

## Notes

- The `An` destination column belongs to MOVEA, not MOVE. R0361 does
  not adopt the layer for MOVEA (ADR-0017 Decision 8); the column is
  transcribed because it is the second cross-check above, and is
  otherwise unused by this Release.
- `An` as a SOURCE is illegal at byte size. The cell exists in the
  printed table and is unreachable through a legal encoding, which is
  why the legal-cell count is `3 × 12 × 8 − 8 = 280` and not 288.
- Byte and word share Table 8-2 and are numerically identical in every
  cell; the implementation therefore indexes by size CLASS (byte/word,
  long), so the two cannot drift apart in transcription.