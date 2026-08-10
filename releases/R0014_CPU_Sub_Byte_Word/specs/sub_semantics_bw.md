# Technical Specification — SUB.B/W Dn,Dn Semantics
Release: R0014_CPU_Sub_Byte_Word

## Objective
Derive SUB.B/W Dn,Dn's encoding and CCR effects precisely, mirroring
`add_semantics_bw.md`'s structure (R0013) but with SUB.L's own
borrow/overflow formulas, not ADD.L's, per Manifest Sec 4.2.

## Encoding

Same SUB encoding family as SUB.L (R0011's own opmode table, reused
directly, no new web search needed this Release):

```
SUB.B Dn,Dn: 1001 DDD 000 000 SSS   (opmode 000 = byte)
SUB.W Dn,Dn: 1001 DDD 001 000 SSS   (opmode 001 = word)
```

`AM_CPU_OPCODE_SUB_B_DN_DN_MASK = 0xF1F8`, `_MATCH = 0x9000`.
`AM_CPU_OPCODE_SUB_W_DN_DN_MASK = 0xF1F8`, `_MATCH = 0x9040`.

Verified concretely: `SUB.B D0,D1 = 0x9200` (`& 0xF1F8 == 0x9000`),
`SUB.W D0,D1 = 0x9240` (`& 0xF1F8 == 0x9040`).

No adjacency hazard: SUBA has no byte form at all (address registers
cannot hold bytes); its word form lives at opmode `011`, not
`000`/`001`.

## These exact opcodes were R0011's own regression opcodes

`tests/machine/test_cpu_sub.c` (R0011) defined `OPCODE_SUB_B_SHAPE =
0x9000` and `OPCODE_SUB_W_SHAPE = 0x9040` (both dst=src=D0) as
misdecode-regression opcodes, asserting `AM_ERROR_OPCODE_NOT_IMPLEMENTED`.
Both are now real, legal `SUB.B D0,D0` / `SUB.W D0,D0` encodings.
Since source equals destination, the result is **always exactly zero
regardless of D0's value** — the same fact `SUB.L D3,D3` already
established (R0011), now reproven at narrower widths, and the sharp
contrast with R0013's `ADD.B/W D0,D0` self-doubling case.

The two corresponding tests
(`test_sub_does_not_misdecode_sub_b_shaped_opcode`, `_w_shaped_opcode`)
are **updated in place, not deleted** — same names and purpose, new
assertion (produces the real always-zero effect instead of rejection).
This is the exact update pattern R0013 established for ADD.B/W's own
analogous opcodes (itself modeled on `test_cpu_swap.c`'s R0007
update): a **planned, Gate-0-anticipated** correction, known in
advance from R0011's own test file.

## The three-idiom combination (same as R0013's, applied to SUB)

1. **Two-sided partial-width read/write** (`handle_move_b_dn_dn`/
   `handle_move_w_dn_dn`, R0009).
2. **Widen-for-flags-only for N/Z** (`handle_ext_w`, R0007).
3. **Real, data-dependent V/C/X computation** (`handle_sub_l_dn_dn`,
   R0011) — computed at the narrower width itself, using SUB.L's own
   formulas: borrow is a plain comparison (`a < b`), no widening
   needed at any width (unlike ADD's carry, which needs a wider
   accumulator at every size); overflow omits the `~` ADD's formula
   has.

## CCR effects, hand-verified per size (re-checked via Python script
during Gate 4)

**Byte** (sign bit `0x80`, width `0xFF`):

| Case | Operands | Result | V | C |
|------|----------|--------|---|---|
| positive-negative overflow | `0x7F - 0xFF` | `0x80` | 1 | 1 |
| negative-positive overflow | `0x80 - 0x01` | `0x7F` | 1 | 0 |
| ordinary borrow, no overflow | `3 - 5` | `0xFE` | 0 | 1 |
| ordinary case | `10 - 3` | `7` | 0 | 0 |

**Word** (sign bit `0x8000`, width `0xFFFF`):

| Case | Operands | Result | V | C |
|------|----------|--------|---|---|
| positive-negative overflow | `0x7FFF - 0xFFFF` | `0x8000` | 1 | 1 |
| negative-positive overflow | `0x8000 - 0x0001` | `0x7FFF` | 1 | 0 |
| ordinary borrow, no overflow | `3 - 5` | `0xFFFE` | 0 | 1 |
| ordinary case | `10 - 3` | `7` | 0 | 0 |

Both matrices mirror SUB.L's own matrix shape exactly, at the
narrower width. `X` is set identically to `C` at each width, same
convention as SUB.L (unlike CMP, which leaves X unaffected).

## No shared handler across sizes

ADR-0007 already settles this. `handle_sub_b_dn_dn`,
`handle_sub_w_dn_dn`, and `handle_sub_l_dn_dn` remain three
independent straight-line functions, the same shape the ADD size-form
triple (R0010/R0013) and the MOVE size-form triple (R0008/R0009)
already established.

## What remains deferred

CMP.B/W (the remaining "second wave" for the third arithmetic
mnemonic); SUBA.B (doesn't exist)/SUBA.W (different mnemonic); SUBX;
any memory-addressing-mode form of SUB; odd-`pc` Address Error
checking.
