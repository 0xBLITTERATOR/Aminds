# Technical Specification — Batch B7 (First Slice): ADDI/SUBI Timing Data
Release: R0333_CPU_Instruction_Timing_Addi_Subi
Authority: ADR-0014 (Accepted, R0326) — no new decision. The
composition shape (a standalone register-direct column plus a
composable memory column) is structurally new for this campaign — the
first Table 8-5 row attached — but the underlying mechanism
(`timing_publish_cell`, per-row gates) is unchanged.

## 1. Objective

Attach EXACT timing data to every ADDI.B/W/L and SUBI.B/W/L dispatch
row.

## 2. Exact scope: the 48 rows

All handlers matching `handle_addi_[bwl]_*` and `handle_subi_[bwl]_*`,
extracted with a function-definition-anchored regex — 8 addressing
modes (`{ai,al,aw,di,dn,ix,pd,pi}`) × 3 sizes × 2 mnemonics = 48 rows.
**No `imm`, `an`, `pcdi`, or `pcix` forms exist for either mnemonic**,
confirmed by exhaustive enumeration against the expected 8-mode grid:
an immediate instruction cannot itself take another immediate as its
destination, cannot target an address register directly (only data-
alterable addressing modes are legal ADDI/SUBI destinations), and
cannot write to a PC-relative "address" (PC-relative modes are
read-only effective addresses on the 68000).

| Family | Count |
|---|---|
| ADDI.B (8 forms) | 8 |
| ADDI.W (8 forms) | 8 |
| ADDI.L (8 forms) | 8 |
| SUBI.B (8 forms) | 8 |
| SUBI.W (8 forms) | 8 |
| SUBI.L (8 forms) | 8 |
| **Total** | **48** |

## 3. Table 8-5's ADDI/SUBI rows

| Size | op #,Dn | op #,An | op #,M |
|---|---|---|---|
| Byte, Word | 8(2/0) | — | 12(2/1)+ |
| Long | 16(3/0) | — | 20(3/2)+ |

ADDI and SUBI print byte-for-byte identical values — the same
relationship ADD/ADDA and SUB/SUBA held at Table 8-4. The `op #,An`
column is entirely absent ("—"): ADDI/SUBI cannot target an address
register at all (that would require ADDA/SUBA with a quick or full
immediate, a different instruction encoding not covered by this row).
**The `op #,Dn` column carries no `+` sign at any size** — a
structural fact, not an exceptional one: Table 8-1's own `Dn`/`An` row
is `0(0/0)`, so a `+` composition would add nothing; the table's own
author printed the complete answer directly.

## 4. Confirming the standalone `#,Dn` reading — verified, not assumed

**Question:** does the `op #,Dn` column's own absent `+` mean the
printed value is complete (matching this campaign's own precedent from
EOR's `***`-marked cell at Table 8-4), or could it still imply a
composition this table simply forgot to mark?

**Resolved: standalone, confirmed by direct code inspection.**
`handle_addi_b_dn` was read in full: it performs exactly one bus
access beyond the dispatcher's own opcode fetch (`am_memory_read16` for
the immediate word), with **no** effective-address calculation of any
kind — the destination is the register itself, accessed directly via
`cpu->d[reg_dst]`. This matches the printed cell `8(1,0)` exactly (`r =
1` opcode-implicit `+ 1` immediate read `= 2`, matching `8(2/0)`), with
nothing left to compose.

## 5. Composition formula

```
if mode == "dn":
    n, r, w = the printed op #,Dn cell directly (8,2,0 at B/W; 16,3,0 at L)
else:
    base = Table8-5["op #,M"][size]   # 12(2/1) at B/W; 20(3/2) at L
    ea = Table8-1[mode][size in {"b","w"} ? "Byte,Word" : "Long"]
    n = base.n + ea.n; r = base.r + ea.r; w = base.w + ea.w
```

No conditional bump applies anywhere in Table 8-5's own ADDI/SUBI rows
(none printed).

## 6. Immediate-word-before-EA-extension-word ordering

Confirmed against `handle_addi_b_al` and `handle_addi_l_al`: the
immediate value's own extension word(s) always occupy `pc+2` (one word
for Byte/Word, two words for Long); any EA extension word(s) the
addressing mode itself needs (absolute address, displacement, brief
extension word) follow immediately after, at `pc+4` (Byte/Word
immediate) or `pc+6` (Long immediate). This ordering — immediate
first, then EA — is opposite to nothing in this campaign (every prior
batch's own forms either had no immediate operand or, for `imm`-mode
EAs like ADD's own `#imm,Dn`, the immediate WAS the EA's own extension
word); it is simply the first batch where an instruction's own fixed
immediate operand and its own variable EA extension word coexist in
the same form, so the ordering had to be confirmed rather than assumed.

## 7. Opcode encoding — confirmed before writing the generator

`handle_addi_b_ai`: the EA's own register (`reg_an`) at bits 2-0.
**No register field at bits 11-9 at all** — those bits are fixed as
part of the opcode's own size/mnemonic identity (`0000 0110` for ADDI,
`0000 0100` for SUBI), not a second operand-selecting field, because
Table 8-5's own immediate instructions have only one register operand.
This is a genuinely different convention from every Table 8-4 mnemonic
this campaign has attached (which always had two register-selecting
fields), confirmed directly rather than assumed to carry over.

## 8. Test suite requirements

- `tests/machine/test_cpu_timing_addi_subi.c`: one exposure test per
  form (48 forms, 96 checks).
- `tests/machine/test_cpu_timing_access_count.c`, extended: a
  representative sample (16 of the 48 forms, 32 checks) covering every
  addressing mode at least once for both mnemonics, spread across
  sizes — following B2/B3's own sampling depth, since this batch
  introduces no genuinely ambiguous footnote (unlike B5/B6's own
  crux claims).

## 9. Error contract

Unchanged from ADR-0014.

## 10. Out of scope (disclosed)

Every item in the Release Document's Section 4 Excluded list.
