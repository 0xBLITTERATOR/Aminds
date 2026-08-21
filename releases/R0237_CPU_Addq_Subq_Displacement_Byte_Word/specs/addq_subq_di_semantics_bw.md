# Technical Specification — ADDQ/SUBQ #<data>,(d16,An) Byte/Word Semantics
Release: R0237_CPU_Addq_Subq_Displacement_Byte_Word

## Objective
Derive ADDQ.B/W #<data>,(d16,An) and SUBQ.B/W #<data>,(d16,An)'s
encoding and CCR effects precisely enough to implement and test them
without ambiguity, per Manifest Sec 4.2 ("Historical Accuracy Over
Convenience").

## Encoding

Same `101` (Address Register Indirect with Displacement) mode as
R0236's own `.L` form, with the size field selecting byte (`00`) or
word (`01`) instead of long (`10`):

```
ADDQ.B #<data>,(d16,An): 0101 ddd 000 101 AAA, + 16-bit displacement
ADDQ.W #<data>,(d16,An): 0101 ddd 001 101 AAA, + 16-bit displacement
SUBQ.B #<data>,(d16,An): 0101 ddd 100 101 AAA, + 16-bit displacement
SUBQ.W #<data>,(d16,An): 0101 ddd 101 101 AAA, + 16-bit displacement
```

`AM_CPU_OPCODE_ADDQ_B_DI_MASK = 0xF1F8`,
`AM_CPU_OPCODE_ADDQ_B_DI_MATCH = 0x5028`.
`AM_CPU_OPCODE_ADDQ_W_DI_MASK = 0xF1F8`,
`AM_CPU_OPCODE_ADDQ_W_DI_MATCH = 0x5068`.
`AM_CPU_OPCODE_SUBQ_B_DI_MASK = 0xF1F8`,
`AM_CPU_OPCODE_SUBQ_B_DI_MATCH = 0x5128`.
`AM_CPU_OPCODE_SUBQ_W_DI_MASK = 0xF1F8`,
`AM_CPU_OPCODE_SUBQ_W_DI_MATCH = 0x5168`.

Each is R0231's own AI byte/word MATCH `+0x0018` (three mode steps:
AI(`010`)→PI(`011`)→PD(`100`)→DI(`101`)), re-confirmed via direct
subtraction against EOR's own step:
`AM_CPU_OPCODE_EOR_B_DN_DI_MATCH - AM_CPU_OPCODE_EOR_B_DN_AI_MATCH ==
0x0018`.

## Combines R0236's own extension-word shape with R0231's own partial-width idiom

Confirmed via direct inspection of `handle_eor_b_dn_di`'s own R0218
source: the extension-word-first, three-fallible-operation ordering
established at `.L` size (R0236) persists unchanged at byte/word - the
extension word is read at `pc + 2` regardless of operand width, only
the destination read/write width narrows (`am_memory_read8`/`write8`
for byte, `am_memory_read16`/`write16` for word). This was
re-confirmed, not assumed to hold merely because it held at `.L`.

## CCR — reuses R0231's own AI byte/word partial-width formula

Real N/Z/V/C/X computation at narrow width (NOT R0236's own
full-32-bit `.L` formula, and NOT EOR's own always-cleared V/C
shape) — identical to `handle_addq_b_ai`'s/`handle_addq_w_ai`'s own
R0231 formula, substituting the effective-address computation for the
plain `An` address.

## NO A7 byte-width exception — re-confirmed, not assumed

Displacement has no auto-modify at ANY size (unlike Postincrement
R0233 and Predecrement R0235, both of which DID discover an A7
byte-width exception at their own byte/word wave).
`postincrement_byte_amount`/`predecrement_byte_amount` do not apply
here at all, at any width - there is no increment or decrement to
apply them to. A dedicated test at byte width confirms the address
register is bit-for-bit unchanged after execution, exercised in both
privilege modes for A7 specifically.

## `pc += 4` at every size

Matches R0236's own `.L`-size finding: opcode word plus one 16-bit
displacement extension word, regardless of operand width.

## Non-collision with the `.L`-size Displacement shape

Confirmed by a dedicated regression: an ADDQ.L/SUBQ.L
`#<data>,(d16,An)`-shaped opcode (R0236's own real encoding, size
`10`) still decodes through its OWN 32-bit-wide handler, not misrouted
through this Release's new byte/word handlers.

## Proactive cross-file check: ZERO collisions found

`grep`'d both `test_cpu_addq.c` and `test_cpu_subq.c` for this
Release's own four new opcode values before writing any code. Found
zero existing misdecode-regression tests using these shapes.

## Address-collision risk: pre-planned, continuing R0235's/R0236's own discipline

Every test address in this Release was pre-planned into strictly
separated ranges (opcode+extension-word: `0x0B0-0x180`, data:
`0x210+`) BEFORE any test was written, continuing the proactive
application first demonstrated at R0235 and repeated at R0236.

## What remains deferred

Every other addressing-mode mechanism (Indexed, Absolute Short,
Absolute Long); PC-relative and Immediate forms; odd-`pc` Address
Error checking.
