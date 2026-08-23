# R0345 — Technical Specification: Table 8-9 Conditional Timing Data

Release: R0345_CPU_Instruction_Timing_Conditional
Authority: ADR-0014 (Accepted, R0326) — no new decision. Decision 1
(`EXACT`), Decision 5's Class **P** for the three new exception-list
entries, and R0341's already-proven outcome-dependent selection.

## 1. Objective

Attach the 18 remaining Table 8-9 rows — BRA, BSR, 16 DBcc — closing
the table.

## 2. Exact scope

| Family | Rows |
|---|---|
| BRA (one row, both displacement forms) | 1 |
| BSR (one row, both displacement forms) | 1 |
| DBcc (16 conditions, one shared resolver) | 16 |
| **Total** | **18** |

Bcc's own 14 rows were attached at R0326 and are untouched here.

## 3. The five constants

| Constant | Value | Cell |
|---|---|---|
| `k_timing_bra` | 10(2/0) | BRA, Byte and Word |
| `k_timing_bsr` | 18(2/2) | BSR, Byte and Word |
| `k_timing_dbcc_cc_true` | 12(2/0) | DBcc, cc true |
| `k_timing_dbcc_branch_taken` | 10(2/0) | DBcc, cc false, count not expired |
| `k_timing_dbcc_expired` | 14(3/0) | DBcc, cc false, counter expired |

BRA and BSR need one constant each because Table 8-9 prints the same
cell for both displacement forms.

## 4. DBcc's three paths, mapped by reading the code

`resolve_dbcc` is the single shared function all sixteen handlers
delegate to. Its three success paths map one-to-one onto the three
printed cells:

```c
if (condition_true) { cpu->pc = base + 2u; return AM_OK; }   /* 12(2/0) */
...
if (new_low != 0xFFFFu) { cpu->pc = base + displacement; }   /* 10(2/0) */
else                    { cpu->pc = base + 2u; }             /* 14(3/0) */
```

This extends R0341's Scc pattern from two constants to three. **Unlike
Scc, the three cells differ in `r` as well as `n`** (2, 2, 3), so
selecting the wrong one would misreport bus cycles, not only clocks.

Reachability: DBT's condition is unconditionally true, so only its
cc-true cell exists; DBRA/DBF's is unconditionally false, so only its
two false cells exist. 14 x 3 + 1 + 2 = **45 reachable DBcc forms**.

## 5. Publication placement

- `handle_bra`: after the final `cpu->pc = ...`, before its last
  `return AM_OK`.
- `handle_bsr`: after `cpu->pc = branch_target`, **not** on the
  Address-Error trapped path — a trapped execution's cost is the
  entry's, published centrally (X-C2/X-P5), and publishing here would
  overwrite it.
- `resolve_dbcc`: three sites, one per cell.

## 6. The three new exception-list entries

| Entry | Form | Documented | Real | Difference |
|---|---|---|---|---|
| X-P8 | BRA.B | 10(2/0) | (1/0) | −1 read |
| X-P9 | BSR.B | 18(2/2) | (1/2) | −1 read |
| X-P10 | DBcc, cc false, counter expired | 14(3/0) | (2/0) | −1 read |

All three are S-1's fetch-ahead. The byte-displacement branches carry
their displacement inside the opcode and read no extension word; DBcc's
counter-expired path performs the same two reads as its siblings while
the table prints three.

**Why not X-P1.** R0326's own list reads "Bcc.B taken; BRA.B **(if
resolver-shared)**". The condition is false — `handle_bra` does not
call `resolve_conditional_branch`, because R0021 deliberately
duplicated the computation rather than modify R0020's frozen handler.
Extending X-P1 would silently change what a frozen record asserts, so
new numbers were taken instead (Manifest Sec 11.2).

The existing `expect_recorded_difference` helper was reused unchanged:
its message already attributes the difference to "the fetch-ahead S-1
does not model", which is correct here — unlike TAS at R0340, which
needed its own helper because its cause was different.

## 7. Error contract

Unchanged from ADR-0014.

## 8. Out of scope (disclosed)

Every item in the Release Document's Section 4 Excluded list.
