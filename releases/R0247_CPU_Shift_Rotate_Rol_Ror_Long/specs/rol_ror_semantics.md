# Technical Specification — ROL/ROR #<data>,Dn Semantics
Release: R0247_CPU_Shift_Rotate_Rol_Ror_Long

## Objective
Derive `ROL`/`ROR #<data>,Dn`'s encoding and CCR effects precisely
enough to implement and test them without ambiguity, per Manifest
Sec 4.2 ("Historical Accuracy Over Convenience"), for the quick-
immediate count, Dn-destination, `.L`-size-only form.

## Encoding

```
ROL.L #<data>,Dn: 1110 ccc 1 10 0 11 rrr
ROR.L #<data>,Dn: 1110 ccc 0 10 0 11 rrr
```

Identical to ASL/ASR/LSL/LSR's own R0245/R0246 shape except `tt`
(bits 4-3) = `11` (Rotate) instead of `00`/`01`.

`AM_CPU_OPCODE_ROL_L_DN_MASK = 0xF1F8`,
`AM_CPU_OPCODE_ROL_L_DN_MATCH = 0xE198` (the quick-count field
wildcarded to `0`).
`AM_CPU_OPCODE_ROR_L_DN_MASK = 0xF1F8`,
`AM_CPU_OPCODE_ROR_L_DN_MATCH = 0xE098`.

Cross-checked against two well-known real-hardware opcode values with
the quick-count field explicitly ORed in at 1: `ROL.L #1,D0 =
(0xE198 | (1 << 9)) = 0xE398`, `ROR.L #1,D0 = (0xE098 | (1 << 9)) =
0xE298` — both match. Also cross-checked indirectly: `tt = 10`
(Rotate-through-Extend, not this Release's own scope) yields base
`0xE190`, matching the well-known `ROXL.L #1,D0 = 0xE390` — confirming
the `tt` field ordering (`00`=AS, `01`=LS, `10`=ROX, `11`=RO) used
throughout this whole derivation chain.

## Applying R0245's own lesson proactively, a third time

Both MATCH constants were derived correctly as their own field=0 base
from the start (not the field=1 cross-check value), verified by direct
arithmetic before any handler code was written — the third consecutive
Shift/Rotate Release to apply this discipline correctly.

## GENUINELY NEW: X is not touched at all by Rotate

Re-confirmed by direct inspection of Musashi's own `rol,32,s`/
`ror,32,s` handlers, neither of which assigns `FLAG_X` anywhere. Every
Shift instruction (ASL, ASR, LSL, LSR) sets `X = C` together — Rotate
only ever affects `C`. The handler must therefore NOT include
`AM_CPU_SR_X` in its own flag-clearing mask, a deliberate departure
from every prior CCR-affecting handler in this project (which always
explicitly clears and then conditionally re-sets every flag it
touches).

Proven with TWO dedicated tests per mnemonic:
1. **X starts clear, this rotation sets C** → X remains clear
   (positively distinguishing "X is left alone" from "X happens to
   already match the new C value").
2. **X starts set, this rotation does NOT set C** → X remains set
   (ruling out an implementation that accidentally clears X
   unconditionally, or one that copies C into X the way shifts do).

## V is ALWAYS CLEAR

Confirmed via Musashi's own `FLAG_V = VFLAG_CLEAR` in both `rol,32,s`
and `ror,32,s`.

## C — re-derived independently, not assumed to transfer from the shift instructions

- **ROL's own `C`**: bit `(32 - data)` of the ORIGINAL value (the bit
  rotated out of the top) — the SAME bit position ASL's/LSL's own `C`
  uses.
- **ROR's own `C`**: bit `(data - 1)` of the ORIGINAL value (the bit
  rotated out of the bottom) — the SAME bit position ASR's/LSR's own
  `C` uses.

Though the formulas turned out identical to the corresponding shift
instructions' own, this was verified independently against Musashi's
own `rol,32,s`/`ror,32,s` source (via the same `src << (24-shift)` /
`src >> (9-shift)` bit-position tricks used there), not assumed to
transfer merely because the table shape and general pattern look
similar.

## The rotation itself

`ROL(a, data) = (a << data) | (a >> (32 - data))`.
`ROR(a, data) = (a >> data) | (a << (32 - data))`.

Safe for `data` in `1..8` — never `0` or `32`, avoiding any shift-
amount UB (a right-operand of 0 or ≥ the type's own bit width is
undefined behavior in C for the shift operators).

## No fallible operation

Both forms operate purely on registers — no Memory access at all.
`pc += 2` unconditionally.

## Non-collision, both within the pair and against ASL/ASR

Confirmed by dedicated regressions: ROL's own sibling ROR opcode (and
vice versa) still decodes through its own handler; ASL's own real
opcode (differing only in `tt`) still decodes through ITS OWN handler
when presented to a test built around ROL's own MASK/MATCH constants
(and symmetrically for ASR vs ROR).

## Proactive collision check: ZERO collisions found

`grep`'d the entire header/source tree for this Release's own two new
opcode values before writing any code.

## What remains deferred

`.B`/`.W` sizes; the register-count form; ROXL/ROXR (Rotate through
Extend — the most complex remaining type, since X participates IN the
rotation itself, unlike here where it is untouched); every Memory
`<ea>` destination form.
