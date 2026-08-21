# Technical Specification — ASL/ASR #<data>,Dn Semantics
Release: R0245_CPU_Shift_Rotate_Asl_Asr_Long

## Objective
Derive `ASL`/`ASR #<data>,Dn`'s encoding and CCR effects precisely
enough to implement and test them without ambiguity, per Manifest
Sec 4.2 ("Historical Accuracy Over Convenience"), for the quick-
immediate count, Dn-destination, `.L`-size-only form.

## Encoding

```
ASL.L #<data>,Dn: 1110 ccc 1 10 0 00 rrr
ASR.L #<data>,Dn: 1110 ccc 0 10 0 00 rrr
```

`ccc` (bits 11-9) is the quick shift count (1-8, `0` means `8`, the
SAME "quick data" convention ADDQ's own R0225 established). `d` (bit
8) selects direction (`1`=left/ASL, `0`=right/ASR). `ss` (bits 7-6) =
`10` fixed (long size, the only size this Release implements). `i`
(bit 5) = `0` fixed (quick-immediate count mode; `1` would select the
register-count form, out of scope). `tt` (bits 4-3) = `00` fixed
(Arithmetic Shift; `01`/`10`/`11` select Logical/ROXx/ROx, all out of
scope). `rrr` (bits 2-0) is the destination register (wildcarded).

`AM_CPU_OPCODE_ASL_L_DN_MASK = 0xF1F8`,
`AM_CPU_OPCODE_ASL_L_DN_MATCH = 0xE180` (the quick-count field
wildcarded to `0`, matching the convention every quick-data MATCH
constant in this project uses).
`AM_CPU_OPCODE_ASR_L_DN_MASK = 0xF1F8`,
`AM_CPU_OPCODE_ASR_L_DN_MATCH = 0xE080`.

Cross-checked against two well-known real-hardware opcode values with
the quick-count field explicitly ORed in at 1: `ASL.L #1,D0 =
(0xE180 | (1 << 9)) = 0xE380`, `ASR.L #1,D0 = (0xE080 | (1 << 9)) =
0xE280` — both match.

## A genuine bug: the MATCH constant must be the field=0 base, not a specific-count value

The initial draft set `AM_CPU_OPCODE_ASL_L_DN_MATCH = 0xE380` directly
(the cross-check value for count=1), rather than the field=0 base
(`0xE180`). Since the opcode-builder function computes `MATCH | (field
<< 9) | dst`, using the count=1 value as MATCH meant every real opcode
built this way had the count field effectively doubled (e.g. count=1
became `0xE380 | 0x0200 = 0xE580`, an entirely different, non-existent
opcode), so NO test's own opcode ever matched the dispatch table's own
`(opcode & MASK) == MATCH` check — every call returned
`AM_ERROR_OPCODE_NOT_IMPLEMENTED`. Caught by the first test run
(`ASL.L #1,D0 returns AM_OK` failed); diagnosed via a standalone
scratch C reproduction that isolated the failure to the dispatch
lookup itself (confirmed the handler body was never reached); fixed by
re-deriving `MATCH` as the field=0 base value.

## No "shift count is 0" special case needed

The MC68000 reference defines special CCR behavior when the shift
count is 0 (X unaffected, C cleared, N/Z from the unmodified source) —
this applies ONLY to the general register-count form, where the count
can range 0-63. The quick-immediate form's own count field always
represents 1-8 (0 in the FIELD means 8 in the COUNT, not "count is
0") — re-confirmed by direct inspection of Musashi's own `asl,32,s`/
`asr,32,s` handlers ("static"/quick-count form), which have no such
branch at all, unlike their own `,32,r` (register-count) counterparts.

## ASL's own CCR

Re-derived from Musashi's own `asl,32,s` handler, not assumed to
mirror ADD's own formula:

- **N/Z**: computed from the result exactly like every arithmetic
  mnemonic (`set_nz_flags` reused unchanged).
- **X = C**: the LAST bit shifted out of the top, i.e. bit
  `(32 - data)` of the ORIGINAL value:
  `is_carry = ((a >> (32 - data)) & 1) != 0`.
- **V**: set unless the TOP `(data + 1)` bits of the ORIGINAL value
  are all identical (all `0` or all `1`) — "the sign bit changed at
  some point during the shift". Re-derived from Musashi's own
  `m68ki_shift_32_table`-based mask-and-compare idiom, reimplemented
  here as a direct mask computation (`0xFFFFFFFFu << (32 - (data +
  1))`) rather than a lookup table, since `.L` size never hits the
  width-overflow edge case BYTE size's own static-count form has to
  special-case at `shift == 8` (deferred to a future Release's own
  Gate 0 when `.B` is opened).

**V and C CAN both be set together for ASL** — a genuinely different
outcome from ADDQ's own R0225 finding (where the quick-data operand's
own small positive range structurally prevents this). Proven by a
dedicated test: `D0 = 0x80000000`, `ASL.L #1,D0` → `D0 = 0`, with `Z`,
`C`, `X`, AND `V` all set simultaneously.

## ASR's own CCR

- **N/Z**: `set_nz_flags`, unchanged.
- **V**: ALWAYS CLEAR — arithmetic right shift can never overflow,
  confirmed via Musashi's own `FLAG_V = VFLAG_CLEAR`.
- **X = C**: bit `(data - 1)` of the ORIGINAL value (the last bit
  shifted out of the bottom): `is_carry = ((a >> (data - 1)) & 1) !=
  0`.
- **Result**: computed as an explicit, portable sign-extending right
  shift — `(a >> data) | (sign-extension mask if the original value
  was negative)` — NOT a raw C signed right-shift operator
  (implementation-defined behavior avoided, matching this project's
  own established carefulness elsewhere, e.g. Displacement's own
  explicit `int64_t`-intermediate additions).

## No fallible operation

Both forms operate purely on registers — no Memory access at all.
`pc += 2` unconditionally.

## Non-collision between ASL and ASR

Confirmed by a dedicated regression per file: the sibling mnemonic's
own real opcode (differing only in bit 8, the direction bit) still
decodes through its own handler, not misrouted through this Release's
own handler for the OTHER direction.

## Proactive collision check: ZERO collisions found

`grep`'d the entire header/source tree for this Release's own two new
opcode values before writing any code. Found zero existing constants
or handlers in this range (the `1110`-prefixed opcode class was
entirely untouched).

## What remains deferred

`.B`/`.W` sizes (byte size's own width-overflow edge case at
`shift == 8` deferred to its own Gate 0); the register-count form (its
own "shift count 0" special case deferred); LSL/LSR, ROXL/ROXR,
ROL/ROR; every Memory `<ea>` destination form.
