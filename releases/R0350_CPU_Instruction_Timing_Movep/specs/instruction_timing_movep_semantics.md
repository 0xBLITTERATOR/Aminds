# R0350 — Technical Specification: Table 8-13 MOVEP Timing Data

Release: R0350_CPU_Instruction_Timing_Movep
Authority: ADR-0014 (Accepted, R0326) — Decision 1 only.

## 1. Objective

Attach Table 8-13's four MOVEP rows, closing the table.

## 2. The cells

| Size | Register→Memory | Memory→Register |
|---|---|---|
| Word | 16(2/2) | 16(4/0) |
| Long | 24(2/4) | 24(6/0) |

Complete printed values; nothing is composed with Table 8-1 (MOVEP's
addressing mode is fixed: `(d16,An)`).

## 3. Byte counts, not word counts — verified

MOVEP transfers alternating bytes to or from consecutive odd/even
addresses: two bytes at Word size, four at Long. Every other Section 8
table this campaign has attached counts **word** bus cycles, so these
figures mean something different, and the discipline that applies is
the campaign's standing one — confirm against the handlers rather than
read the numbers at face value.

| Form | Documented | Real (measured) |
|---|---|---|
| MOVEP.W R→M | (2/2) | opcode + displacement word; 2 byte writes |
| MOVEP.W M→R | (4/0) | opcode + displacement word + 2 byte reads |
| MOVEP.L R→M | (2/4) | opcode + displacement word; 4 byte writes |
| MOVEP.L M→R | (6/0) | opcode + displacement word + 4 byte reads |

All four match exactly. No exception-list entry, no convention, no
disclosed simplification.

## 4. Publication placement

Each handler has exactly one `cpu->pc +=` on its success path; the
publish call follows it. Address-Error trapped transfers return earlier
and stay with the central publisher.

## 5. Error contract

Unchanged from ADR-0014.

## 6. Out of scope (disclosed)

Every item in the Release Document's Section 3 Excluded list.
