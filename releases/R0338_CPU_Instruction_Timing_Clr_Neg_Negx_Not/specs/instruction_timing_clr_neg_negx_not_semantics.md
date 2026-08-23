# Technical Specification — Batch B8 (First Slice): CLR/NEG/NEGX/NOT Timing Data
Release: R0338_CPU_Instruction_Timing_Clr_Neg_Negx_Not
Authority: ADR-0014 (Accepted, R0326) — no new decision. The `Memory`
composition mechanism is R0328's own, reused unchanged; the register-
form naming convention is genuinely new for this campaign (bare size
suffix, no operand suffix, since single-operand instructions have only
one operand to select).

## 1. Objective

Attach EXACT timing data to every CLR.B/W/L, NEG.B/W/L, NEGX.B/W/L,
and NOT.B/W/L dispatch row.

## 2. Exact scope: the 96 rows

All handlers matching `handle_(clr|neg|negx|not)_[bwl](_(ai|al|aw|di|ix|pd|pi))?`,
extracted with a function-definition-anchored regex — 8 forms (1
register + 7 memory modes: `ai`, `al`, `aw`, `di`, `ix`, `pd`, `pi`) ×
3 sizes × 4 mnemonics = 96 rows.

| Family | Count |
|---|---|
| CLR.B/W/L (8 forms × 3) | 24 |
| NEG.B/W/L (8 forms × 3) | 24 |
| NEGX.B/W/L (8 forms × 3) | 24 |
| NOT.B/W/L (8 forms × 3) | 24 |
| **Total** | **96** |

## 3. Table 8-6's CLR/NEG/NEGX/NOT rows

| Mnemonic | Size | Register | Memory |
|---|---|---|---|
| CLR | Byte, Word | 4(1/0) | 8(1/1)+ |
| | Long | 6(1/0) | 12(1/2)+ |
| NEG | Byte, Word | 4(1/0) | 8(1/1)+ |
| | Long | 6(1/0) | 12(1/2)+ |
| NEGX | Byte, Word | 4(1/0) | 8(1/1)+ |
| | Long | 6(1/0) | 12(1/2)+ |
| NOT | Byte, Word | 4(1/0) | 8(1/1)+ |
| | Long | 6(1/0) | 12(1/2)+ |

All four mnemonics print byte-for-byte identical values. `Register` is
a standalone value (the destination is Dn, EA time zero, no
composition); `Memory` composes with Table 8-1 across the seven
addressing modes.

## 4. Confirming the real-read-then-write memory shape

`handle_clr_b_ai` was read in full: it performs a real
`am_memory_read8` (into a variable explicitly named `discarded`, with
a comment citing the M68000's own documented behaviour — "real
hardware performs this read before the write for a memory
destination", referencing `AM_CPU_OPCODE_CLR_B_AI_MASK`'s own doc
comment in `am_cpu.h`), followed by a real `am_memory_write8`. This
matches the printed `8(1/1)+` base exactly (`r=1` explicit read `+1`
implicit opcode `=2` composed with EA; `w=1` explicit write) and
confirms the same read-modify-write bus shape ADD/SUB/AND/OR's own
memory forms had at Table 8-4 applies here, even though CLR's own
computed result (all zero bits) never depends on the read's own value.

## 5. Composition formula

```
if mode == "reg":
    n, r, w = the printed Register cell directly (4,1,0 at B/W; 6,1,0 at L)
else:
    base = Table8-6["Memory"][size]   # 8(1/1) at B/W; 12(1/2) at L - identical for all four mnemonics
    ea = Table8-1[mode][size in {"b","w"} ? "Byte,Word" : "Long"]
    n = base.n + ea.n; r = base.r + ea.r; w = base.w + ea.w
```

No conditional bump applies anywhere in Table 8-6's own CLR/NEG/NEGX/
NOT rows (none printed).

## 6. Opcode encoding — confirmed before writing the generator

`handle_clr_b` (the register form): `reg = opcode & 0x0007` — a single
register field at bits 2-0, no second field at all, since a
single-operand instruction selects only one operand. `handle_clr_b_ai`
(a memory form): `reg_an = opcode & 0x07` — the EA's own register,
same bit position. **Register-form handler naming is genuinely
different from every prior mnemonic this campaign has attached**: the
bare size suffix (`handle_clr_b`) IS the register form — there is no
`handle_clr_b_dn`. Confirmed directly against `handle_clr_b`,
`handle_neg_l`, `handle_negx_b`, and `handle_not_w` before this file
was written, rather than assumed to carry the "_dn"-suffix convention
forward from Table 8-4/8-5.

## 7. The disclosed test correction

`test_cpu_timing_exposure.c` (two tests:
`test_an_unattached_form_reports_unavailable`,
`test_an_unattached_trapped_form_reports_unavailable`, plus
`test_publication_is_deterministic`'s own mixed sequence) and
`test_cpu_timing_access_count.c` (one test:
`test_an_unattached_form_is_measured_and_recorded`) all used `CLR.W`
as their own worked example of a still-gated-`0`/`UNAVAILABLE` form —
following the exact precedent `test_cpu_timing_exposure.c` itself
documents from R0327, where `MOVE.L (An),Dn` was swapped away once B1
attached it. This Release attaches CLR's own dispatch rows, so all
four uses are swapped to `TST.W` — confirmed still gated `0` (Table
8-6's own TST row remains un-attached by this Release's own scope)
before the swap. This is a mechanical, disclosed correction, not a new
finding about CPU behaviour.

## 8. Test suite requirements

- `tests/machine/test_cpu_timing_clr_neg_negx_not.c`: one exposure
  test per form (96 forms, 192 checks).
- `tests/machine/test_cpu_timing_access_count.c`, extended: a
  representative sample (32 of the 96 forms, 64 checks) covering every
  addressing mode at least once for all four mnemonics, spread across
  sizes.
- The disclosed correction of Section 7, applied to
  `test_cpu_timing_exposure.c` (two tests) and
  `test_cpu_timing_access_count.c` (one test, plus the one already
  counted in the sample above).

## 9. Error contract

Unchanged from ADR-0014.

## 10. Out of scope (disclosed)

Every item in the Release Document's Section 4 Excluded list.
