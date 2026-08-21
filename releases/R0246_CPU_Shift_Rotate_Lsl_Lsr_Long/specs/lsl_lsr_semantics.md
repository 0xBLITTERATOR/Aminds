# Technical Specification — LSL/LSR #<data>,Dn Semantics
Release: R0246_CPU_Shift_Rotate_Lsl_Lsr_Long

## Objective
Derive `LSL`/`LSR #<data>,Dn`'s encoding and CCR effects precisely
enough to implement and test them without ambiguity, per Manifest
Sec 4.2 ("Historical Accuracy Over Convenience"), for the quick-
immediate count, Dn-destination, `.L`-size-only form.

## Encoding

```
LSL.L #<data>,Dn: 1110 ccc 1 10 0 01 rrr
LSR.L #<data>,Dn: 1110 ccc 0 10 0 01 rrr
```

Identical to ASL/ASR's own R0245 shape except `tt` (bits 4-3) = `01`
(Logical Shift) instead of `00` (Arithmetic Shift).

`AM_CPU_OPCODE_LSL_L_DN_MASK = 0xF1F8`,
`AM_CPU_OPCODE_LSL_L_DN_MATCH = 0xE188` (the quick-count field
wildcarded to `0`).
`AM_CPU_OPCODE_LSR_L_DN_MASK = 0xF1F8`,
`AM_CPU_OPCODE_LSR_L_DN_MATCH = 0xE088`.

Cross-checked against two well-known real-hardware opcode values with
the quick-count field explicitly ORed in at 1: `LSL.L #1,D0 =
(0xE188 | (1 << 9)) = 0xE388`, `LSR.L #1,D0 = (0xE088 | (1 << 9)) =
0xE288` — both match.

## Applying R0245's own lesson proactively

R0245's own MATCH constants were initially derived incorrectly (the
field=1 cross-check value baked in, instead of the field=0 base),
causing a total dispatch failure caught only by the first test run.
This Release's own constants were derived correctly as the field=0
base from the start, verified by direct arithmetic before any handler
code was written. Zero test-authoring bugs resulted.

## LSL's own CCR — identical to ASL's own R0245 formula except V

Re-derived from Musashi's own `lsl,32,s` handler, not assumed to
mirror ASL's own formula merely because the table shape is identical:

- **N/Z**: `set_nz_flags`, unchanged.
- **X = C**: the LAST bit shifted out of the top, i.e. bit
  `(32 - data)` of the ORIGINAL value — identical to ASL's own R0245
  formula.
- **V**: ALWAYS CLEAR — re-confirmed via direct inspection of
  Musashi's own `lsl,32,s` handler (`FLAG_V = VFLAG_CLEAR`, no
  top-bits-uniform check at all, unlike ASL's own formula).

**Proven with a dedicated test using the EXACT operand that sets V for
ASL**: `D0 = 0x80000000`, `LSL.L #1,D0` → `D0 = 0`, `C` set, `V`
CLEAR — the identical bit pattern that made ASL's own V set at R0245
does NOT set V for LSL, positively demonstrating the difference rather
than merely omitting a positive V test.

## LSR's own CCR

- **Result**: a plain UNSIGNED right shift with ZERO fill —
  `result = a >> data` — NOT sign-extended, unlike ASR's own explicit
  sign-extension formula. Re-derived from Musashi's own `lsr,32,s`
  handler.
- **N**: Musashi's own handler writes a literal `FLAG_N = NFLAG_
  CLEAR`. Re-confirmed by direct reasoning (not merely assumed
  equivalent) that `set_nz_flags` produces the IDENTICAL outcome:
  for any quick count in 1-8, the zero-filled result's own bit 31 is
  always 0 (since the top `data` bits, including bit 31, are always
  the zero-filled ones), so `set_nz_flags`'s own N computation from
  the result value naturally yields N=0 in every case. A dedicated
  test confirms N is clear even for the most negative original value
  (`D0 = 0x80000000`).
- **V**: ALWAYS CLEAR, matching ASR's own R0245 finding.
- **X = C**: bit `(data - 1)` of the ORIGINAL value — identical to
  ASR's own R0245 formula.

## No fallible operation

Both forms operate purely on registers — no Memory access at all.
`pc += 2` unconditionally.

## Non-collision, both within the pair and against ASL/ASR

Confirmed by dedicated regressions: LSL's own sibling LSR opcode (and
vice versa) still decodes through its own handler; ASL's own real
opcode (differing only in `tt`) still decodes through ITS OWN handler
when presented to a test built around LSL's own MASK/MATCH constants
(and symmetrically for ASR vs LSR) — proving the `tt` field
distinguishes the two types correctly, not merely that each type's own
opcode decodes in isolation.

## Proactive collision check: ZERO collisions found

`grep`'d the entire header/source tree for this Release's own two new
opcode values before writing any code.

## What remains deferred

`.B`/`.W` sizes; the register-count form; ROXL/ROXR, ROL/ROR; every
Memory `<ea>` destination form.
