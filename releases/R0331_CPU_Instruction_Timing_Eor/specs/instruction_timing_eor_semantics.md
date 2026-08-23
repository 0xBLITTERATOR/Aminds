# Technical Specification — Batch B5: EOR Timing Data
Release: R0331_CPU_Instruction_Timing_Eor
Authority: ADR-0014 (Accepted, R0326) — no new decision. The
composition mechanism for EOR's own `dn_m` forms is R0328's, reused
unchanged; the `dn_dn` self case required this Release's own
interpretive resolution, documented below.

## 1. Objective

Attach EXACT timing data to every EOR.B/W/L dispatch row.

## 2. Exact scope: the 24 rows

All handlers matching `handle_eor_[bwl]_dn_*`, extracted with a
function-definition-anchored regex. All 24 are `dn_XX` shaped (Dn is
always the source register field; XX is the destination — one of
`{ai,al,aw,di,dn,ix,pd,pi}`). EOR has no `imm`, `pcdi`, `pcix`, or
`an`-suffixed forms at all, and no `XX_dn` forms in the reverse
direction — a structurally simpler, but semantically distinct, surface
from every other mnemonic this campaign has attached.

| Family | Count |
|---|---|
| EOR.B (8 forms) | 8 |
| EOR.W (8 forms) | 8 |
| EOR.L (8 forms) | 8 |
| **Total** | **24** |

## 3. Table 8-4's EOR row — a genuinely different shape

| Size | op\<ea\>,An | op\<ea\>,Dn | op Dn,\<M\> |
|---|---|---|---|
| Byte, Word | — | 4(1/0)\*\*\* | 8(1/1)+ |
| Long | — | 8(1/0)\*\*\* | 12(1/2)+ |

The `op<ea>,Dn` column carries **no `+` sign** (contrast every other
mnemonic's own corresponding column, which always does) and is marked
`***`: "Only available effective address mode is data register
direct." The `op Dn,<M>` column carries a `+` and behaves exactly like
every prior mnemonic's own `dn_m` composition.

## 4. Resolving the `***` cell — verified, not assumed

**Question:** does the `***`-marked cell describe a composition base
(add Table 8-1's own EA time on top, as every `+`-marked cell does), or
is it a complete, standalone value for the one case it applies to
(`EOR Dn,Dn`, since "the only available EA mode is data register
direct" leaves no other case for this column to describe)?

**Resolved: it is a complete, standalone value.** Two independent
pieces of evidence, both checked before any code was written:

1. **The absence of the `+` sign is itself the textual answer** — every
   other composable cell in Tables 8-4 and 8-1 carries `+`; EOR's own
   `op<ea>,Dn` cell is the only one in the mnemonics this campaign has
   touched that does not, and the `***` footnote explains why: there is
   only one legal EA for this column (`Dn` itself), so there is nothing
   left to compose — the number already accounts for the only case.
2. **Direct inspection of the real handler code**, the decisive check:
   `handle_eor_b_dn_dn` and `handle_eor_l_dn_dn` both contain
   `(void)memory;` and perform **zero** calls to any `am_memory_*`
   function — the only bus access in either handler is the
   dispatcher's own opcode fetch (`r=1`, `w=0`). This matches the
   printed cells `4(1/0)` (B/W) and `8(1/0)` (L) exactly, with no
   addition needed or possible (Table 8-1's own `Dn, An` row is
   `0(0/0)` in any case, so composing would have produced the identical
   number — but the ABSENCE of the `+` sign means composing was never
   the intended reading, and this is confirmed independently by the
   code performing no EA calculation of any kind, not merely by the
   arithmetic happening to come out the same).

## 5. Composition formula

```
if dst_suffix == "dn":
    n, r, w = the printed *** cell directly (4,1,0 at B/W; 8,1,0 at L)
else:
    base = Table8-4["op Dn,<M>"][size]   # 8(1/1) at B/W; 12(1/2) at L
    ea = Table8-1[dst_suffix][size in {"b","w"} ? "Byte,Word" : "Long"]
    n = base.n + ea.n; r = base.r + ea.r; w = base.w + ea.w
```

No `**` bump applies anywhere in EOR's own row (it has none printed).

## 6. Opcode encoding — confirmed before writing the generator

`handle_eor_b_dn_dn`: `reg_src` (Dn, the EOR source) at bits 11-9,
`reg_dst` (the destination register-direct field, self-referential
here) at bits 2-0. `handle_eor_b_dn_ai`: `reg_src` at bits 11-9,
`reg_dst_an` (the destination's own An base register) at bits 2-0.
Same convention as every prior batch (register operand at bits 11-9,
EA's own register at bits 2-0); confirmed directly, not assumed to
transfer.

## 7. Test suite requirements

- `tests/machine/test_cpu_timing_eor.c`: one exposure test per form
  (24 forms, 48 checks).
- `tests/machine/test_cpu_timing_access_count.c`, extended:
  **all 24 forms**, exhaustively — not a representative sample, unlike
  B2-B4's own practice — because the `***`-cell interpretation is this
  batch's own central risk and deserves the strongest available
  confirmation, including the self-referential `Dn,Dn` case at every
  size.

## 8. Error contract

Unchanged from ADR-0014.

## 9. Out of scope (disclosed)

Every item in the Release Document's Section 4 Excluded list.
