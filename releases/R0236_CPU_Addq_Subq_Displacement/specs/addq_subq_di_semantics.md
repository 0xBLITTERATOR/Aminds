# Technical Specification — ADDQ/SUBQ #<data>,(d16,An) Semantics
Release: R0236_CPU_Addq_Subq_Displacement

## Objective
Derive ADDQ.L #<data>,(d16,An) and SUBQ.L #<data>,(d16,An)'s encoding
and CCR effects precisely enough to implement and test them without
ambiguity, per Manifest Sec 4.2 ("Historical Accuracy Over
Convenience").

## Encoding

Mode `101` (Address Register Indirect with Displacement) instead of
`100` (Predecrement):

```
ADDQ.L #<data>,(d16,An): 0101 ddd 010 101 AAA, followed by a 16-bit
                           displacement extension word
SUBQ.L #<data>,(d16,An): 0101 ddd 110 101 AAA, followed by a 16-bit
                           displacement extension word
```

`AM_CPU_OPCODE_ADDQ_L_DI_MASK = 0xF1F8`,
`AM_CPU_OPCODE_ADDQ_L_DI_MATCH = 0x50A8`.
`AM_CPU_OPCODE_SUBQ_L_DI_MASK = 0xF1F8`,
`AM_CPU_OPCODE_SUBQ_L_DI_MATCH = 0x51A8`.

Each is R0234's/R0235's own PD MATCH `+0x0008` (mode `101` instead of
`100`), the same `mode_value * 8` step EOR's own R0217 established at
this identical mechanism — confirmed via direct inspection:
`AM_CPU_OPCODE_EOR_L_DN_DI_MATCH - AM_CPU_OPCODE_EOR_L_DN_PD_MATCH ==
0x0008`.

## Displacement is the FIRST ADDQ/SUBQ `<ea>` mechanism with an extension word — re-derived, not assumed

Confirmed via direct inspection of `handle_eor_l_dn_di`'s own R0217
source: the 16-bit extension word is read FIRST, at `pc + 2` — the
first fallible Memory operation. If that read fails, the CPU is left
completely untouched and `pc` is NOT advanced at all (matching the
"first fallible operation fails, nothing happens" posture every prior
mechanism's own first fallible operation established, but this is the
first time that first operation is an extension-word read rather than
a destination read).

The extension word is sign-extended (`int32_t displacement =
(int32_t)(int16_t)ext_word`) and added to the base address register's
own current value using an `int64_t` intermediate to avoid undefined
behavior from signed overflow in the addition:
`address = (uint32_t)((int64_t)base + (int64_t)displacement)`.

## THREE fallible Memory operations — a new count

Every prior ADDQ/SUBQ `<ea>` mechanism (Address Register Indirect,
Postincrement, Predecrement) has exactly TWO fallible Memory
operations: a destination read, then a destination write. Displacement
has THREE: the extension-word read, then the destination read, then
the destination write — re-derived from `handle_eor_l_dn_di`, not
assumed to extend the two-operation count.

## `pc += 4` — a new value

Every prior ADDQ/SUBQ `<ea>` mechanism advances `pc` by exactly 2 (the
opcode word only). Displacement advances `pc` by exactly 4 — the
opcode word PLUS the one 16-bit displacement extension word.

## NO A7 byte-width exception — no auto-modify at all

Displacement has no auto-modify of any kind: A7 is used purely in its
base-register role via `read_address_register`, with no write-back.
`postincrement_byte_amount`/`predecrement_byte_amount` (R0031/R0035)
do not apply here — there is no increment or decrement to apply them
to. This holds even though this Release is `.L`-only; unlike
Postincrement/Predecrement, byte width will never introduce an A7
exception at Displacement, since there is nothing for A7's own
alignment-preserving step-size logic to act on.

## CCR — reuses R0230's own full-32-bit formula

Identical to `handle_addq_l_ai`'s/`handle_subq_l_ai`'s own R0230
formula, matching every prior mechanism.

## Non-collision with the Predecrement shape

Confirmed by a dedicated regression: an ADDQ.L/SUBQ.L
`#<data>,-(An)`-shaped opcode (R0234's own real encoding, mode `100`)
still decodes through its OWN handler, not misrouted through this
Release's new Displacement handlers — and critically, DECREMENTS its
own An, proving the PD handler (not the new no-auto-modify DI one)
actually ran.

## Proactive cross-file check: ZERO collisions found

`grep`'d both `test_cpu_addq.c` and `test_cpu_subq.c` for this
Release's own two new opcode values before writing any code. Found
zero existing misdecode-regression tests using these shapes.

## Address-collision risk, pre-planned rather than discovered

R0234's own reactively-discovered lesson (an operand address that is
NOT simply equal to `An` risks colliding with the opcode-fetch address
if addresses are chosen carelessly) applies here too, since
Displacement's own effective address is `An + displacement`, not `An`
directly. Every test address in this Release was pre-planned into
strictly separated ranges (opcode+extension-word: `0x000-0x0A0`, data:
`0x100+`) BEFORE any test was written — the same proactive application
R0235 demonstrated for Predecrement, extended here to Displacement's
own distinct effective-address shape.

## What remains deferred

ADDQ.B/W, SUBQ.B/W at this mechanism (a natural "second wave",
mirroring EOR's own R0217→R0218 precedent); every other
addressing-mode mechanism (Indexed, Absolute Short, Absolute Long);
PC-relative and Immediate forms; odd-`pc` Address Error checking.
