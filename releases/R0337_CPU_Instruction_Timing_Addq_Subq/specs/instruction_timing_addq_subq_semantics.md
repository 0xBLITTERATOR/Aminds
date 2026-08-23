# Technical Specification — Batch B7 (Fifth Slice): ADDQ/SUBQ Timing Data
Release: R0337_CPU_Instruction_Timing_Addq_Subq
Authority: ADR-0014 (Accepted, R0326) — no new decision. The `op #,M`
composition mechanism is R0333's own, reused unchanged; the three-way
`Dn`/`An`/`M` destination split and the quick-immediate opcode
encoding are structurally new for this campaign — the first Table 8-5
row with both a standalone `An` column and no immediate extension word
of any kind.

## 1. Objective

Attach EXACT timing data to every ADDQ.B/W/L and SUBQ.B/W/L dispatch
row.

## 2. Exact scope: the 52 rows

All handlers matching `handle_(addq|subq)_[bwl]_(ai|al|an|aw|di|dn|ix|pd|pi)`,
extracted with a function-definition-anchored regex — confirmed 26
handlers per mnemonic: the 8-mode × 3-size grid (24: `ai`, `al`, `aw`,
`di`, `dn`, `ix`, `pd`, `pi`, at B/W/L) plus `_w_an` and `_l_an` — **no
`_b_an`**, confirmed by exhaustive enumeration.

| Family | Count |
|---|---|
| ADDQ.B (8 forms) | 8 |
| ADDQ.W (9 forms, includes `an`) | 9 |
| ADDQ.L (9 forms, includes `an`) | 9 |
| SUBQ.B (8 forms) | 8 |
| SUBQ.W (9 forms, includes `an`) | 9 |
| SUBQ.L (9 forms, includes `an`) | 9 |
| **Total** | **52** |

## 3. Table 8-5's ADDQ/SUBQ rows

| Mnemonic | Size | op #,Dn | op #,An | op #,M |
|---|---|---|---|---|
| ADDQ | Byte, Word | 4(1/0) | 4(1/0)* | 8(1/1)+ |
| | Long | 8(1/0) | 8(1/0) | 12(1/2)+ |
| SUBQ | Byte, Word | 4(1/0) | 8(1/0)* | 8(1/1)+ |
| | Long | 8(1/0) | 8(1/0) | 12(1/2)+ |

Unlike every other Table 8-5 mnemonic (a two-way `Dn`/`M` split), this
row is genuinely three-way: `op #,Dn`, `op #,An`, `op #,M`, all
distinct columns. **Both `op #,Dn` and `op #,An` are standalone
values** — neither composes with Table 8-1, since both describe a
fixed register-direct case (Dn or An respectively), not an
EA-varying axis. Only `op #,M` composes, across the seven remaining
addressing modes.

## 4. Resolving the footnote — verified, not assumed

**Question:** the footnote "`*` as printed in the source; word-size
only for An" — does the asterisk (on the Byte/Word row's own `op #,An`
cell) mean the Long-sized `op #,An` form doesn't exist at all, or that
the "Byte, Word" row's own An cell describes only the Word case
(because Byte-sized An doesn't exist)?

**Resolved: the latter — the asterisk marks the absence of a
Byte-sized An form, not a Long-sized one.** Two pieces of evidence,
both checked before any constant was written:

1. **The asterisk's own position in the printed table**: it sits only
   on the "Byte, Word" row's own `op #,An` cell (`4(1/0)*` for ADDQ,
   `8(1/0)*` for SUBQ); the Long row's own `op #,An` cell is plain and
   unmarked (`8(1/0)` for both mnemonics) — if the asterisk meant "no
   Long form," it would more naturally sit on (or reference) the Long
   row instead.
2. **Direct handler enumeration**: `handle_addq_w_an`,
   `handle_addq_l_an`, `handle_subq_w_an`, and `handle_subq_l_an` all
   exist as real, separate dispatch rows in `k_opcode_table`. No
   `handle_addq_b_an`/`handle_subq_b_an` exists at all. This confirms
   the Long-sized An form is real (contradicting the "no Long form"
   reading) and that the true absence is at Byte size — consistent
   with the M68000's own general rule that address registers are
   never byte-accessed.

## 5. The ADDQ-vs-SUBQ Word `op #,An` asymmetry — confirmed by code

ADDQ's own Word `op #,An` value (`4(1/0)`) equals its own `op #,Dn`
value at the same size. SUBQ's own Word `op #,An` value (`8(1/0)`) is
**double** its own `op #,Dn` value (`4(1/0)`) — a genuine, printed
asymmetry between the two otherwise-parallel mnemonics.
`handle_addq_w_an` and `handle_subq_w_an` were read in full and found
structurally identical: register read, arithmetic (`+`/`-`), register
write, zero memory access (`(void)memory;`), `r=1` (the implicit
opcode fetch only), `w=0`. The asymmetry lives entirely in the
documented `n`, not in any difference in real bus behaviour — the same
"`n` differs, `r`/`w` does not" pattern this campaign has documented
repeatedly (Table 8-4's own `**`-bump cases, R0328; ANDI's own
differing Long `#,Dn` value, R0334).

## 6. Composition formula

```
if mode == "dn":
    n, r, w = the printed op #,Dn cell directly (4,1,0 at B/W; 8,1,0 at L, both mnemonics)
elif mode == "an":
    n, r, w = the printed op #,An cell directly
              (ADDQ: 4,1,0 at W; 8,1,0 at L / SUBQ: 8,1,0 at W; 8,1,0 at L)
else:
    base = Table8-5["op #,M"][size]   # 8(1/1) at B/W; 12(1/2) at L - same for both mnemonics
    ea = Table8-1[mode][size in {"b","w"} ? "Byte,Word" : "Long"]
    n = base.n + ea.n; r = base.r + ea.r; w = base.w + ea.w
```

## 7. Opcode encoding — confirmed before writing the generator

`handle_addq_b_dn`: the 3-bit quick-data field at bits 11-9
(`(((opcode >> 9) - 1u) & 0x07u) + 1u`, remapping the 3-bit 0-7
encoding to the M68000's own 1-8 quick-data range — an opcode field of
`000` means "add 8," not "add 0"). `handle_addq_b_ai`: the EA's own
register at bits 2-0 — the ADDI-family's own convention, confirmed
directly rather than assumed to match MOVEQ's own bits-11-9 register
convention (MOVEQ's own bits 11-9 hold a REGISTER field; ADDQ/SUBQ's
own bits 11-9 hold a DATA-VALUE field — coincidentally the same bit
position, semantically unrelated).

## 8. Test suite requirements

- `tests/machine/test_cpu_timing_addq_subq.c`: one exposure test per
  form (52 forms, 104 checks).
- `tests/machine/test_cpu_timing_access_count.c`, extended: a
  representative sample (24 of the 52 forms, 48 checks) covering every
  addressing mode at least once for both mnemonics, with all four
  `op #,An` forms measured **exhaustively** — the batch's own crux
  claim (the ADDQ-vs-SUBQ asymmetry).

## 9. Error contract

Unchanged from ADR-0014.

## 10. Out of scope (disclosed)

Every item in the Release Document's Section 4 Excluded list.
