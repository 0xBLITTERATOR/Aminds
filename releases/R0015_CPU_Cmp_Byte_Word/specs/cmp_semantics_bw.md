# Technical Specification — CMP.B/W Dn,Dn Semantics
Release: R0015_CPU_Cmp_Byte_Word

## Objective
Derive CMP.B/W Dn,Dn's encoding and CCR effects precisely, mirroring
`add_semantics_bw.md` (R0013) and `sub_semantics_bw.md` (R0014)'s
structure but with CMP.L's own "never stores"/X-unaffected properties,
per Manifest Sec 4.2.

## Encoding

Same CMP encoding family as CMP.L (R0012's own opmode table, reused
directly, no new web search needed this Release):

```
CMP.B Dn,Dn: 1011 DDD 000 000 SSS   (opmode 000 = byte)
CMP.W Dn,Dn: 1011 DDD 001 000 SSS   (opmode 001 = word)
```

`AM_CPU_OPCODE_CMP_B_DN_DN_MASK = 0xF1F8`, `_MATCH = 0xB000`.
`AM_CPU_OPCODE_CMP_W_DN_DN_MASK = 0xF1F8`, `_MATCH = 0xB040`.

Verified concretely: `CMP.B D0,D1 = 0xB200` (`& 0xF1F8 == 0xB000`),
`CMP.W D0,D1 = 0xB240` (`& 0xF1F8 == 0xB040`).

No adjacency hazard from CMPA: no byte form exists at all (address
registers cannot hold bytes); its word form lives at opmode `011`
(regression opcode `0xB0C0`, dst=A0,src=D0), not `000`/`001`. No
adjacency hazard from CMPM either - same structural argument CMP.L
already established (CMPM requires postincrement addressing, mode
`001`, never reachable through this match regardless of size),
reused directly rather than re-derived.

## These exact opcodes were R0012's own regression opcodes (3rd
occurrence of this exact pattern)

`tests/machine/test_cpu_cmp.c` (R0012) defined `OPCODE_CMP_B_SHAPE =
0xB000` and `OPCODE_CMP_W_SHAPE = 0xB040` (both dst=src=D0) as
misdecode-regression opcodes, asserting `AM_ERROR_OPCODE_NOT_IMPLEMENTED`.
Both are now real, legal `CMP.B D0,D0` / `CMP.W D0,D0` encodings. This
is the sharpest version of the pattern seen twice already
(R0013/ADD.B-W, R0014/SUB.B-W): `D0` compared to itself is always
equal (`Z` set) and - CMP's own defining property (R0012) - **nothing
is ever modified**, not even to a computed value the way SUB.B/W's
always-zero case still involved a write.

The two corresponding tests
(`test_cmp_does_not_misdecode_cmp_b_shaped_opcode`, `_w_shaped_opcode`)
are **updated in place, not deleted** - same names and purpose, new
assertion. Planned, Gate-0-anticipated correction, same category
R0013/R0014 established.

## A four-idiom combination - one more than R0013/R0014's three

CMP.B/W combines: partial-width **read** of both operands (no write at
all, since CMP never stores - simpler than ADD/SUB's read-AND-write
shape, which needed the masked-preserve store idiom), widen-for-
flags-only N/Z, real narrow-width V/C computation (SUB.B/W's formulas,
R0014), and the never-stores/X-unaffected properties CMP.L established
(R0012) - re-verified at narrow width here, not assumed to carry over
automatically.

## CCR effects, hand-verified per size (reused from
`sub_semantics_bw.md`'s already-verified matrices - same underlying
subtraction, re-checked via Python script during this Release's Gate
4 rather than trusted by inheritance)

**Byte** (sign bit `0x80`, width `0xFF`):

| Case | Operands | V | C |
|------|----------|---|---|
| positive-negative overflow | `0x7F - 0xFF` | 1 | 1 |
| negative-positive overflow | `0x80 - 0x01` | 1 | 0 |
| ordinary borrow, no overflow | `3 - 5` | 0 | 1 |
| ordinary case | `10 - 3` | 0 | 0 |

**Word** (sign bit `0x8000`, width `0xFFFF`):

| Case | Operands | V | C |
|------|----------|---|---|
| positive-negative overflow | `0x7FFF - 0xFFFF` | 1 | 1 |
| negative-positive overflow | `0x8000 - 0x0001` | 1 | 0 |
| ordinary borrow, no overflow | `3 - 5` | 0 | 1 |
| ordinary case | `10 - 3` | 0 | 0 |

`X` is explicitly **not affected** at either width - re-verified this
Release (both set-starting and clear-starting cases tested), not
assumed to carry over automatically from CMP.L.

## No shared handler across sizes

ADR-0007 already settles this. `handle_cmp_b_dn_dn`,
`handle_cmp_w_dn_dn`, and `handle_cmp_l_dn_dn` remain three
independent straight-line functions, the same shape the ADD and SUB
size-form triples already established.

## What remains deferred

CMPA.B (doesn't exist)/CMPA.W (different mnemonic); CMPM; CMPI; any
memory-addressing-mode form of CMP; odd-`pc` Address Error checking.
With this Release, all three original arithmetic mnemonics (ADD, SUB,
CMP) are complete at all three Dn,Dn sizes.
