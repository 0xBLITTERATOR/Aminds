# Technical Specification — CMP.L Dn,Dn Semantics
Release: R0012_CPU_Cmp_Long

## Objective
Derive CMP.L Dn,Dn's encoding and CCR effects precisely, and state
explicitly what is reused from SUB.L (R0011) versus what is genuinely
different, per Manifest Sec 4.2 ("Historical Accuracy Over
Convenience").

## The defining new property: computes but never stores

Every instruction decoded through R0011 (back to MOVEQ, R0005) wrote
to at least one register. CMP.L Dn,Dn is this project's **first
instruction that computes a result purely to set condition codes and
discards it** — neither the source nor the destination register is
ever modified. This is the central correctness property this Release
exists to prove, and it gets the most prominent tests in
`tests/machine/test_cpu_cmp.c`.

## Encoding

Same structural family as SUB (Motorola MC68000 Family Programmer's
Reference Manual, general format `1011 | Register | Opmode | <ea>`).
Confirmed via web search: CMP's opmode field is `000`=byte, `001`=word,
`010`=long — the same three values SUB uses for its own `Dn - <ea>`
forms, at identical bit positions.

```
CMP.L Dn,Dn: 1011 DDD 010 000 SSS
```

`AM_CPU_OPCODE_CMP_L_DN_DN_MASK = 0xF1F8`,
`AM_CPU_OPCODE_CMP_L_DN_DN_MATCH = 0xB080`.

Verified concretely: `CMP.L D0,D1` (dest=D1 -> ddd=001, src=D0 ->
sss=000) = `0xB280`. `0xB280 & 0xF1F8 == 0xB080`. ✓

## Two distinct non-hazard reasons (not one, unlike ADD/SUB)

ADD.L and SUB.L each needed a single "no adjacency hazard" argument
(their own reversed-direction opmode, `111`, is a different mnemonic
entirely). CMP needs two, verified separately via web search:

1. **CMPA** (address-register destination, e.g. `CMPA.L`, a different
   mnemonic with different CCR behavior) lives at opmode `011`/`111` —
   same structural argument as ADDA/SUBA.
2. **CMPM** (memory-to-memory compare) is architecturally different
   from ADD/SUB's own opmode `100`-`110` forms: those are legitimate
   "reversed direction, store to `<ea>`" forms of the *same* ADD/SUB
   mnemonic. CMP has no such reversed-direction form at all — CMPM is
   a distinct mnemonic that **requires** both operands to use
   address-register-indirect-with-postincrement addressing (mode
   `001`), confirmed via search: "Both source and destination operands
   must be specified using address register indirect with
   postincrement." Since this Release's match fixes `<ea>` mode at
   `000` (Dn direct), CMPM's real encoding can never collide with it
   **regardless of which opmode value CMPM itself occupies** — a
   stronger non-hazard argument than ADD/SUB needed to make, since it
   doesn't depend on precisely which opmode bits CMPM claims.

Both facts are tested independently in
`tests/machine/test_cpu_cmp.c` (`test_cmp_does_not_misdecode_cmpa_shaped_opcode`,
`test_cmp_does_not_misdecode_opmode_100_shaped_opcode`), not conflated
as "CMP is safe for the same reason ADD/SUB were."

## CCR effects — reused formulas, one genuine difference

Confirmed via the same direct-source fetch performed during R0011
planning: "Except for the Extend flag, the flags are set as if the
source operand were subtracted from the destination."

- **N**/**Z**: standard, from `a - b` (destination minus source),
  computed but never stored.
- **V** (signed overflow): **identical formula to SUB.L's** —
  `((a^b) & (a^result) & 0x80000000) != 0`.
- **C** (unsigned borrow): **identical formula to SUB.L's** —
  `a < b`.
- **X**: **explicitly NOT affected** — the one genuine difference from
  SUB.L, which sets X identically to C. This is the fact R0011's own
  planning surfaced and named as the reason to do this Release next.

The V/C formulas are reused verbatim from `sub_semantics.md` (same
underlying subtraction) — but **independently re-verified** during
this Release's Gate 4, not trusted by inheritance. A copy-paste sign
error transplanting SUB.L's formula would be a real, easy, silent
mistake here specifically, since the code shape is otherwise nearly
identical to `handle_sub_l_dn_dn`.

Hand-verified boundary values (same four operand patterns as
`sub_semantics.md`'s own matrix, re-checked via Python script during
Gate 4):

| Case | Operands | V | C |
|------|----------|---|---|
| positive - negative overflow | `0x7FFFFFFF - 0xFFFFFFFF` | 1 | 1 |
| negative - positive overflow | `0x80000000 - 1` | 1 | 0 |
| ordinary borrow, no overflow | `3 - 5` | 0 | 1 |
| ordinary case | `10 - 3` | 0 | 0 |

## Same-register degenerate case — a different fact than SUB.L's

`CMP.L D3,D3` (source == destination) is legal, always sets `Z` (any
value compared to itself is equal), and — unlike `SUB.L D3,D3`, which
always **writes** zero into the register — modifies **nothing at all**,
not even to zero. This is the sharpest illustration of the "computes
but never stores" property: even the guaranteed-equal degenerate case
leaves every register byte-for-byte untouched.

## No shared helper with SUB.L (same reasoning as ADD.L/SUB.L)

Although the V/C formulas are textually identical to SUB.L's, the
overall handler shape is not identical: `handle_sub_l_dn_dn` writes
`cpu->d[reg_dst] = result` and sets X; `handle_cmp_l_dn_dn` does
neither. A shared "compute flags" helper would only save the ~2-line
V/C computation, at the cost of introducing a branch parameter for
"store or don't, touch X or don't" — not clearly better than the
inline duplication, per the same "no premature abstraction" reasoning
`docs/README.md` from R0010/R0011 already established.

## What remains deferred

CMP.B/CMP.W (a natural "second wave"); CMPA.L/CMPA.W (different
mnemonics, different CCR behavior — CMPA does affect flags but via
different rules than plain CMP); CMPM (memory-to-memory, restricted
addressing, different mnemonic entirely); CMPI (immediate compare);
any memory-addressing-mode form of CMP; odd-`pc` Address Error
checking (unchanged posture).
