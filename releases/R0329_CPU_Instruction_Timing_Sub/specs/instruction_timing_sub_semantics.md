# Technical Specification — Batch B3: SUB/SUBA Timing Data
Release: R0329_CPU_Instruction_Timing_Sub
Authority: ADR-0014 (Accepted, R0326) — no new decision. Composition
mechanism and opcode-encoding convention both inherited from R0328
unchanged, re-verified against SUB's own code, not assumed to transfer.

## 1. Objective

Attach EXACT timing data to every SUB.B/W/L and SUBA.W/L dispatch row,
computed as `Table 8-4 SUB base + Table 8-1 EA`.

## 2. Exact scope: the 78 rows

All handlers matching `handle_sub_[bwl]_*` or `handle_suba_[wl]_*`.
None were previously attached (unlike ADD, no prior Release touched
SUB). Verified: 78 real function definitions (a broad string-match
found a spurious 79th hit, `handle_sub_l_dn_an`, which appears only in
a comment referencing another handler's shape by analogy — confirmed
not a real function or table row; excluded).

| Family | Count |
|---|---|
| SUBA.L (12 source modes → An) | 12 |
| SUBA.W (12 source modes → An) | 12 |
| SUB.B (18 forms) | 18 |
| SUB.W (18 forms) | 18 |
| SUB.L (18 forms) | 18 |
| **Total** | **78** |

## 3. Table 8-4's SUB row — confirmed identical to ADD/ADDA's, not assumed

| Size | op\<ea\>,An | op\<ea\>,Dn | op Dn,\<M\> |
|---|---|---|---|
| Byte, Word | 8(1/0) | 4(1/0) | 8(1/1) |
| Long | 6(1/0)\*\* | 6(1/0)\*\* | 12(1/2) |

Byte-for-byte identical to Table 8-4's ADD/ADDA row, confirmed by
direct comparison of both rows' printed text in F-10 (not inferred
from the mnemonics sharing an arithmetic shape). The `**` bump rule
(Long-size `op<ea>,An`/`op<ea>,Dn`, base increased to `(8,1,0)` when
the EA mode is `Dn`/`An`/`#<data>`, with Table 8-1's own EA time still
added on top) is R0328's own resolved reading, reused unchanged — its
own three-way verification (text, independent transcription, and
direct inspection of `handle_add_l_dn_dn`/`handle_add_l_imm_dn`'s real
access counts) is not repeated here since the rule itself, not the
mnemonic, was what needed resolving.

## 4. Composition formula

Identical to R0328's (`specs/instruction_timing_add_semantics.md`
Sec 4), with SUB's own Table 8-4 base cells substituted (numerically
the same values, per Section 3 above).

## 5. Opcode encoding — re-verified, not assumed to transfer

R0328's own finding (register operand — `Dn` for SUB, `An` for SUBA —
always at bits 11-9; the EA's own register, if any, always at bits
2-0, regardless of direction) was checked directly against SUB's own
handler code before this Release's test suite was written:
`handle_sub_b_ai_dn` (`reg_dst` at `>>9`, `reg_src_an` at `&7`),
`handle_sub_b_dn_ai` / `handle_sub_b_dn_pd` / `handle_sub_b_dn_aw`
(`reg_src` — the `Dn` — at `>>9` in every case), and `handle_suba_w_ai`
(`reg_dst` at `>>9`, `reg_src` at `&7`). All five confirm the same
convention as ADD; no correction was needed this time.

## 6. Test suite requirements

- `tests/machine/test_cpu_timing_sub.c`: one exposure test per form
  (78 forms, 156 checks).
- `tests/machine/test_cpu_timing_access_count.c`, extended: 26
  representative forms (the same shape as B2's own sample — both
  `**`-bump triggers at every size, six addressing-mode families in
  both directions, absolute short/long, PC-relative, four SUBA source
  modes).

## 7. Error contract

Unchanged from ADR-0014.

## 8. Out of scope (disclosed)

Every item in the Release Document's Section 4 Excluded list.
