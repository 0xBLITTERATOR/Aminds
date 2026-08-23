# Technical Specification — Batch B2: ADD/ADDA Timing Data
Release: R0328_CPU_Instruction_Timing_Add
Authority: ADR-0014 (Accepted, R0326) — no new decision.

## 1. Objective

Attach EXACT timing data to every ADD.B/W/L and ADDA.W/L dispatch row
not already attached by R0326, computed as a composition of Table 8-4's
single "ADD/ADDA" row and Table 8-1's Effective Address Calculation
Times, per Section 8's own "+" rule.

## 2. Exact scope: the 77 rows

All handlers matching `handle_add_[bwl]_*` or `handle_adda_[wl]_*`,
excluding `handle_add_w_ai_dn` (R0326's own proof-set form). Verified
count: 78 total, minus 1 = 77.

| Family | Count |
|---|---|
| ADDA.L (12 source modes → An) | 12 |
| ADDA.W (12 source modes → An) | 12 |
| ADD.B (18 forms) | 18 |
| ADD.W (18 forms, minus `ai_dn` already done) | 17 |
| ADD.L (18 forms) | 18 |
| **Total** | **77** |

## 3. Table 8-4's ADD/ADDA row

Three base cells per size class (columns: `op<ea>,An` — ADDA;
`op<ea>,Dn` — ADD reading into a register; `op Dn,<M>` — ADD writing to
memory):

| Size | op\<ea\>,An | op\<ea\>,Dn | op Dn,\<M\> |
|---|---|---|---|
| Byte, Word | 8(1/0) | 4(1/0) | 8(1/1) |
| Long | 6(1/0)\*\* | 6(1/0)\*\* | 12(1/2) |

`**`: "The base time of six clock periods is increased to eight if the
effective address mode is register direct or immediate (effective
address time should also be added)" — applies only to the Long-size
`op<ea>,An`/`op<ea>,Dn` columns, and only when the EA mode is `Dn`,
`An`, or `#<data>`. It never applies to `op Dn,<M>` (that column's own
EA is always a memory mode, never register-direct or immediate — the
table's own notation, `M`, explicitly excludes register-direct).

## 4. Composition formula

For a form with addressing-mode suffix `ea_suffix` and size `size`:

```
base = Table8-4[size][column]
if size == "l" and column in {"op<ea>,An", "op<ea>,Dn"} and ea_suffix in {"dn","an","imm"}:
    base = (8, 1, 0)   # the ** bump
ea = Table8-1[ea_suffix][size in {"b","w"} ? "Byte,Word" : "Long"]
n = base.n + ea.n
r = base.r + ea.r
w = base.w + ea.w
```

This is identical in shape to the composition R0326's own proof-set
form (`ADD.W (An),Dn`) already established (`k_timing_add_ea_dn_byte_word`
+ `k_timing_ea_ai_byte_word`); B2 extends the same mechanism to the
full Table 8-1 (all eleven addressing-mode rows, not only `(An)`) and
adds the `**` bump case Table 8-4's Long row introduces.

## 5. The `**` bump: resolved, not left ambiguous

The footnote's parenthetical ("effective address time should also be
added") settles the question textually: the bump changes only the
BASE, and Table 8-1's own EA time is still added on top — it does not
replace the EA addition. This reading was verified two further,
independent ways before being adopted (Manifest Sec 6.4):

1. **Physical consistency.** `r`/`w` must equal the handler's actual
   bus accesses. Under the "bump replaces EA" reading,
   `handle_add_l_imm_dn`'s published `r` would be 1 (fetch only) — but
   the handler performs `am_memory_read32` for its immediate operand
   (1 call = 2 word cycles per ADR-0013 3(a)), making the true access
   count 3. Only the "bump, then still add EA" reading produces `r=3`,
   matching the real code.
2. **Direct inspection**, not inference: `handle_add_l_dn_dn` performs
   exactly one memory-subsystem-touching operation (the dispatcher's
   own opcode fetch; the handler itself calls `(void)memory` and
   touches no `am_memory_*` function) — matching the bumped base
   `(8,1,0)`'s own `r=1` with zero EA contribution, exactly as
   Table 8-1's `Dn, An (register direct)` row (`0,0,0`) predicts.
   `handle_add_l_imm_dn` performs the opcode fetch plus one
   `am_memory_read32` — matching `bumped-base(1) + immediate-EA(2) = 3`
   exactly.

## 6. Opcode encoding — a genuine correction from this batch's own Gate 3

Unlike MOVE (Release R0327), which swaps its register field between
bits 11-9 and bits 2-0 depending on which side (source or destination)
of the mnemonic each operand plays, **ADD's own standard-instruction
encoding keeps the register operand fixed at bits 11-9 regardless of
direction**: for `op<ea>,Dn` it is the destination `Dn`; for `op Dn,<M>`
it is the source `Dn`; for `op<ea>,An` (ADDA) it is the destination
`An`. The effective address's own register (if the addressing mode
needs one — `ai`/`pi`/`pd`/`di`/`ix`) is always at bits 2-0, regardless
of role. Verified directly against `handle_add_b_ai_dn`,
`handle_add_b_dn_ai`, `handle_add_b_dn_pd` and `handle_add_b_dn_aw`'s
own field-extraction code. A first draft of the test suite that
imported MOVE's own (correct-for-MOVE) convention produced 12 failures
on its first run — 5 with a coincidentally-still-in-bounds but
semantically wrong effective address, 7 with a broken MASK/MATCH decode
(`AM_ERROR_OPCODE_NOT_IMPLEMENTED`) — caught before any check was
reported passing, and fixed by correcting the generator, not by
adjusting expected values.

## 7. Test suite requirements

- `tests/machine/test_cpu_timing_add.c`: one exposure test per form (77
  forms, 154 checks), expected `n(r/w)` transcribed independently of
  the implementation constants, citing the composed base+EA in each
  test's own comment.
- `tests/machine/test_cpu_timing_access_count.c`, extended: 26
  representative forms, explicitly including both `**`-bump trigger
  cases (`Dn,Dn` and `#imm,Dn`) at all three sizes, plus one instance
  per remaining addressing-mode family in both directions where
  applicable, plus four ADDA source modes.

## 8. Error contract

Unchanged from ADR-0014.

## 9. Out of scope (disclosed)

Every item in the Release Document's Section 4 Excluded list.
