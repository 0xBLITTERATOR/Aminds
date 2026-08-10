# Technical Specification — ADD.B/W Dn,Dn Semantics
Release: R0013_CPU_Add_Byte_Word

## Objective
Derive ADD.B/W Dn,Dn's encoding and CCR effects precisely, and
document the three-idiom combination this Release introduces for the
first time, per Manifest Sec 4.2.

## Encoding

Same ADD encoding family as ADD.L (R0010's own opmode table, reused
directly, no new web search needed this Release):

```
ADD.B Dn,Dn: 1101 DDD 000 000 SSS   (opmode 000 = byte)
ADD.W Dn,Dn: 1101 DDD 001 000 SSS   (opmode 001 = word)
```

`AM_CPU_OPCODE_ADD_B_DN_DN_MASK = 0xF1F8`, `_MATCH = 0xD000`.
`AM_CPU_OPCODE_ADD_W_DN_DN_MASK = 0xF1F8`, `_MATCH = 0xD040`.

Verified concretely: `ADD.B D0,D1 = 0xD200` (`& 0xF1F8 == 0xD000`),
`ADD.W D0,D1 = 0xD240` (`& 0xF1F8 == 0xD040`).

No adjacency hazard: ADDA has no byte form at all (address registers
cannot hold bytes - the same fact as MOVEA.B's non-existence, R0009);
its word form lives at opmode `011`, not `000`/`001`.

## These exact opcodes were R0010's own regression opcodes

`tests/machine/test_cpu_add.c` (R0010) defined `OPCODE_ADD_B_SHAPE =
0xD000` and `OPCODE_ADD_W_SHAPE = 0xD040` (both dst=src=D0) as
misdecode-regression opcodes, asserting `AM_ERROR_OPCODE_NOT_IMPLEMENTED`.
Both are now real, legal `ADD.B D0,D0` / `ADD.W D0,D0` encodings
(self-doubling, the same legal-degenerate shape as `ADD.L D3,D3`).

The two corresponding tests (`test_add_does_not_misdecode_add_b_shaped_opcode`,
`_w_shaped_opcode`) are **updated in place, not deleted** - they keep
their original names and purpose (proving ADD.L's mask doesn't
misdecode these opcodes as itself) but now assert the opcode produces
*its own real effect* rather than rejection. This mirrors the exact
pattern `tests/machine/test_cpu_swap.c` used for EXT.W/EXT.L's opcodes
when they became real in R0007 (`test_swap_does_not_misdecode_ext_opcodes`
was similarly updated from "is rejected" to "produces its own real
effect, not SWAP's"). The distinction from R0007's case: this
correction was **planned and Gate-0-anticipated** (known in advance
from R0010's own test file), not discovered unexpectedly at Gate 4.

## The three-idiom combination

No prior Release has combined these three previously-separate idioms
in one handler:

1. **Two-sided partial-width read/write** (`handle_move_b_dn_dn`/
   `handle_move_w_dn_dn`, R0009): source's stale upper bits discarded,
   destination's stale upper bits preserved via masked-preserve store.
2. **Widen-for-flags-only for N/Z** (`handle_ext_w`, R0007): the
   narrow result is sign-extended purely so `set_nz_flags`'s bit-31/
   zero test reflects the narrow value's own sign/zero-ness.
3. **Real, data-dependent V/C/X computation** (`handle_add_l_dn_dn`,
   R0010) - but computed **at the narrower width itself**. This is the
   genuinely new part: no prior Release computed carry/overflow from
   anything narrower than 32 bits. The carry test becomes a simple
   comparison against the width's own maximum (`sum > 0xFFu` for byte,
   `sum > 0xFFFFu` for word) instead of ADD.L's 64-bit widening -
   analogous to how SUB.L's borrow (`a < b`) turned out simpler than
   ADD.L's carry (R0011) - and the overflow bit-trick uses the width's
   own sign bit (`0x80`/`0x8000`) instead of `0x80000000`.

## CCR effects, hand-verified per size (re-checked via Python script
during Gate 4, same discipline as every prior arithmetic Release)

**Byte** (sign bit `0x80`, width `0xFF`):

| Case | Operands | Result | V | C |
|------|----------|--------|---|---|
| positive+positive overflow | `0x7F + 0x01` | `0x80` | 1 | 0 |
| negative+negative overflow | `0x80 + 0x81` | `0x01` | 1 | 1 |
| unsigned wrap, no overflow | `0xFF + 0x01` | `0x00` | 0 | 1 |
| ordinary case | `10 + 20` | `30` | 0 | 0 |

**Word** (sign bit `0x8000`, width `0xFFFF`):

| Case | Operands | Result | V | C |
|------|----------|--------|---|---|
| positive+positive overflow | `0x7FFF + 0x0001` | `0x8000` | 1 | 0 |
| negative+negative overflow | `0x8000 + 0x8001` | `0x0001` | 1 | 1 |
| unsigned wrap, no overflow | `0xFFFF + 0x0001` | `0x0000` | 0 | 1 |
| ordinary case | `10 + 20` | `30` | 0 | 0 |

Both matrices mirror ADD.L's own matrix shape exactly, at the
narrower width - the same relative boundary positions, scaled down.
`X` is set identically to `C` at each width, same convention as ADD.L.

## No shared handler across sizes

ADR-0007 already settles this - "one handler per opcode, never
shared/branching handlers" - not a new decision this Release makes.
`handle_add_b_dn_dn`, `handle_add_w_dn_dn`, and `handle_add_l_dn_dn`
remain three independent straight-line functions, the same shape every
prior size-form triple (MOVE.B/W/L) already established.

## What remains deferred

SUB.B/W, CMP.B/W (natural "second waves" for their own mnemonics);
ADDA.B (doesn't exist)/ADDA.W (different mnemonic); ADDX; any
memory-addressing-mode form of ADD; odd-`pc` Address Error checking.
