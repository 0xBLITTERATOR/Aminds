# R0348 — Technical Specification: Table 8-11 Multiprecision Timing Data

Release: R0348_CPU_Instruction_Timing_Multiprecision
Authority: ADR-0014 (Accepted, R0326) — Decision 1 only. No Class, no
convention, no new mechanism.

## 1. Objective

Attach Table 8-11's 19 rows, closing the table, and discharge the
placeholder-swap obligation inherited from R0347.

## 2. Exact scope

| Family | Register (`op Dn,Dn`) | Memory (`op M,M`, predecrement) | Rows |
|---|---|---|---|
| ADDX | `_b`, `_w`, `_l` | `_b_pd`, `_w_pd`, `_l_pd` | 6 |
| SUBX | `_b`, `_w`, `_l` | `_b_pd`, `_w_pd`, `_l_pd` | 6 |
| CMPM | — | `_b`, `_w`, `_l` | 3 |
| ABCD | `abcd` | `abcd_pd` | 2 |
| SBCD | `sbcd` | `sbcd_pd` | 2 |
| | | | **19** |

The `op M,M` column is predecrement-only on the MC68000; CMPM is the
exception in the other direction, existing only as `(An)+,(An)+` with
no register form at all. Both facts are printed in the table as "—" and
both hold in the dispatch surface.

## 3. The cells

| Form | Value |
|---|---|
| ADDX/SUBX Byte, Word — Dn,Dn | 4(1/0) |
| ADDX/SUBX Long — Dn,Dn | 8(1/0) |
| ADDX/SUBX Byte, Word — M,M | 18(3/1) |
| ADDX/SUBX Long — M,M | 30(5/2) |
| CMPM Byte, Word — M,M | 12(3/0) |
| CMPM Long — M,M | 20(5/0) |
| ABCD/SBCD Byte — Dn,Dn | 6(1/0) |
| ABCD/SBCD Byte — M,M | 18(3/1) |

Complete values; nothing is composed with Table 8-1.

## 4. All 19 match — recorded as a finding

Real access was extracted from every handler body before any constant
was written. All 19 match their documented `r`/`w` exactly:

- register forms perform the opcode fetch and nothing else — `(1/0)`;
- ADDX/SUBX/ABCD/SBCD memory forms perform two operand reads and one
  write, doubled at Long — `(3/1)` and `(5/2)`;
- CMPM performs two operand reads and no write — `(3/0)`, `(5/0)`.

**No exception-list entry, no numbered convention, no disclosed
simplification, no transcription flag.** After S-2, S-3 and X-P1 /
X-P8..X-P12, a table whose printed figures are simply true of the model
is a positive result: it shows the divergences recorded elsewhere are
specific, localised findings rather than a systematic drift between the
manual and this implementation.

## 5. Publication placement

Each handler has exactly one `cpu->pc +=`, reached only after the
transfer has succeeded; a predecrement operand that faults returns
earlier. The publish call goes immediately after it — success path
only, so a trapped execution keeps the centrally-published entry cost
(X-C2/X-P5).

## 6. The placeholder swap

`CMPM.W (An)+,(An)+` had served as the "still un-attached form"
placeholder since R0343 in four call sites. Attaching Table 8-11
retires it.

**Successor: `MULU.W (An),D0`** (`AM_CPU_OPCODE_MULU_W_AI_MATCH =
0xC0D0`, `handle_mulu_w_ai`), confirmed gated `0` before and after.

Two constraints drove the choice, and both are now recorded in the
tests themselves rather than left to be rediscovered:

1. **Word or long, not byte.** The trapped-form test needs an operand
   access that really faults at an odd address; a byte access never
   does. This narrows the candidate set sharply and is the reason the
   successor cannot be picked by convenience.
2. **Longevity.** `MULU.W (An)` belongs to Table 8-4's starred
   MULU/MULS/DIVU/DIVS residue — the last batch the campaign has left.
   Table 8-12's memory forms or MOVEP would have been retired sooner
   and forced yet another swap.

Gate 4 was run before the swap and failed on all three asserting call
sites, as R0347 predicted. The fourth site,
`test_publication_is_deterministic`, does not assert a `kind` and so
did not fail; its comment and opcode were corrected for accuracy only.

## 7. Error contract

Unchanged from ADR-0014.

## 8. Out of scope (disclosed)

Every item in the Release Document's Section 4 Excluded list.
