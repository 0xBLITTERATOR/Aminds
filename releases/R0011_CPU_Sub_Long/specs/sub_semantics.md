# Technical Specification — SUB.L Dn,Dn Semantics
Release: R0011_CPU_Sub_Long

## Objective
Derive SUB.L Dn,Dn's encoding and CCR effects precisely, and state
explicitly how they differ from ADD.L's (R0010) rather than assuming
"SUB mirrors ADD," per Manifest Sec 4.2 ("Historical Accuracy Over
Convenience").

## A discarded web-search result

An initial web search summarized SUB's condition codes as leaving X
**unaffected**. This is wrong - it is CMP's behavior, not SUB's. A
direct fetch of a 68k instruction-set reference was used to
cross-check, and returned unambiguously:

> SUB instruction: "The Extend, Negative, Zero, Overflow, and Carry
> flags are all affected as per the result of the subtraction."
>
> CMP instruction: "Except for the Extend flag, the flags are set as
> if the source operand were subtracted from the destination."

SUB affects all five flags (X, N, Z, V, C); CMP affects four (N, Z, V,
C), deliberately excluding X. Same discipline as the MOVE size-field
search error caught during R0008 planning: an internally-suspicious
claim was cross-checked against a second source before being trusted,
and discarded once contradicted.

## Encoding

Same structural family as ADD (Motorola MC68000 Family Programmer's
Reference Manual, general format `1001 | Register | Opmode | <ea>`):

| Opmode | Size  | Operation           |
|--------|-------|----------------------|
| 000    | Byte  | `Dn - <ea> -> Dn`     |
| 001    | Word  | `Dn - <ea> -> Dn`     |
| 010    | Long  | `Dn - <ea> -> Dn`     |
| 011    | Word  | `An - <ea> -> An` (SUBA.W - different mnemonic) |
| 100    | Byte  | `<ea> - Dn -> <ea>`   |
| 101    | Word  | `<ea> - Dn -> <ea>`   |
| 110    | Long  | `<ea> - Dn -> <ea>`   |
| 111    | Long  | `An - <ea> -> An` (SUBA.L - different mnemonic) |

This Release targets opmode `010` (long, `Dn-<ea>->Dn`) with `<ea>`
fixed at mode `000` (Dn direct):

```
SUB.L Dn,Dn: 1001 DDD 010 000 SSS
```

`AM_CPU_OPCODE_SUB_L_DN_DN_MASK = 0xF1F8`,
`AM_CPU_OPCODE_SUB_L_DN_DN_MATCH = 0x9080`.

Verified concretely: `SUB.L D0,D1` (dest=D1 -> ddd=001, src=D0 ->
sss=000) = `0x9280`. `0x9280 & 0xF1F8 == 0x9080`. ✓

## No SUBA-style adjacency hazard

Same structural argument as `add_semantics.md`: the register field
(bits 11-9) is always a data register for opmodes 000-110; only
opmode `111` selects an address-register destination (SUBA.L), a
different 3-bit value entirely, not reachable through this match.
Confirmed by a dedicated regression test in `tests/machine/test_cpu_sub.c`
(`test_sub_does_not_misdecode_suba_shaped_opcode`), not left as an
unstated assumption transferred from ADD's own conclusion.

## CCR effects — genuinely different formulas from ADD.L's

- **N**/**Z**: standard `set_nz_flags` usage, from the full 32-bit
  result.
- **C** (borrow): set when the destination is unsigned-less-than the
  source: `is_borrow = a < b` (plain `uint32_t` comparison). This is
  **simpler than ADD.L's 64-bit-widening carry trick** - a
  subtraction borrow doesn't need widening the way an addition carry
  does. This asymmetry is a genuine algorithmic fact, not a
  simplification of ADD's approach.
- **V** (signed overflow): `((a^b) & (a^result) & 0x80000000) != 0` -
  note the **missing `~`** compared to ADD.L's
  `~(a^b) & (a^result) & 0x80000000`. Subtraction overflows when the
  operands have **different** signs and the result's sign differs
  from the minuend's (`a`'s); addition overflows when the operands
  **share** a sign.
- **X**: set identically to C (borrow) - confirmed affected (see
  above), same convention as ADD.L.

Hand-verified boundary values (re-checked via a Python script during
Gate 4, same discipline as R0006/R0010):

| Case | Operands | Result | V | C |
|------|----------|--------|---|---|
| positive - negative overflow | `0x7FFFFFFF - 0xFFFFFFFF` (i.e. `- (-1)`) | `0x80000000` | 1 | 1 |
| negative - positive overflow | `0x80000000 - 1` | `0x7FFFFFFF` | 1 | 0 |
| ordinary borrow, no overflow | `3 - 5` | `0xFFFFFFFE` (-2) | 0 | 1 |
| ordinary case | `10 - 3` | `7` | 0 | 0 |

All four V/C combinations occur, at **different operand patterns**
than ADD.L's own matrix (`add_semantics.md`) - the independence
property is freshly reproven for subtraction, not assumed to transfer
from addition.

## Same-register degenerate case — a different fact than ADD.L's

`SUB.L D3,D3` (source == destination) always yields **exactly zero**
(`Dn - Dn = 0` for any value of `Dn`) - deterministic, `Z` always set.
This contrasts with ADD.L's same-register case, which doubles the
value and is data-dependent (not always the same result). Both are
legal, real hardware encodings; neither is a no-op.

## No shared overflow/carry helper with ADD.L

ADD.L's carry needs 64-bit widening; SUB.L's borrow is a plain
unsigned comparison. ADD.L's overflow formula uses `~(a^b)`; SUB.L's
uses `(a^b)` with no negation. A shared helper would need an
`is_subtract` branch parameter selecting between genuinely different
carry computations and flipping one XOR term - no cleaner than two
independent ~4-line straight-line blocks, and would be the project's
first branching helper (every existing helper, e.g. `set_nz_flags`, is
unconditional). This resolves the question R0010's `docs/README.md`
explicitly left open for this Release to answer.

## What remains deferred

SUB.B/SUB.W (a natural "second wave", mirroring ADD.B/W's own
deferral); SUBA.L/SUBA.W (different mnemonics, no CCR effect); any
memory-addressing-mode form of SUB; SUBX (uses X as an input, not just
an output); CMP (structurally similar to SUB but does NOT affect X -
the exact discarded claim above, now correctly attributed); odd-`pc`
Address Error checking (unchanged posture).
