# Technical Specification — ADDQ/SUBQ #<data>,(d8,An,Xn) Byte/Word Semantics
Release: R0239_CPU_Addq_Subq_Indexed_Byte_Word

## Objective
Derive ADDQ.B/W #<data>,(d8,An,Xn) and SUBQ.B/W #<data>,(d8,An,Xn)'s
encoding and CCR effects precisely enough to implement and test them
without ambiguity, per Manifest Sec 4.2 ("Historical Accuracy Over
Convenience").

## Encoding

Same `110` (Address Register Indirect with Index) mode as R0238's own
`.L` form, with the size field selecting byte (`00`) or word (`01`)
instead of long (`10`):

```
ADDQ.B #<data>,(d8,An,Xn): 0101 ddd 000 110 AAA, + brief extension word
ADDQ.W #<data>,(d8,An,Xn): 0101 ddd 001 110 AAA, + brief extension word
SUBQ.B #<data>,(d8,An,Xn): 0101 ddd 100 110 AAA, + brief extension word
SUBQ.W #<data>,(d8,An,Xn): 0101 ddd 101 110 AAA, + brief extension word
```

`AM_CPU_OPCODE_ADDQ_B_IX_MASK = 0xF1F8`,
`AM_CPU_OPCODE_ADDQ_B_IX_MATCH = 0x5030`.
`AM_CPU_OPCODE_ADDQ_W_IX_MASK = 0xF1F8`,
`AM_CPU_OPCODE_ADDQ_W_IX_MATCH = 0x5070`.
`AM_CPU_OPCODE_SUBQ_B_IX_MASK = 0xF1F8`,
`AM_CPU_OPCODE_SUBQ_B_IX_MATCH = 0x5130`.
`AM_CPU_OPCODE_SUBQ_W_IX_MASK = 0xF1F8`,
`AM_CPU_OPCODE_SUBQ_W_IX_MATCH = 0x5170`.

Each is R0237's own DI byte/word MATCH `+0x0008` (mode `110` instead
of `101`), re-confirmed via direct subtraction against EOR's own step:
`AM_CPU_OPCODE_EOR_B_DN_IX_MATCH - AM_CPU_OPCODE_EOR_B_DN_DI_MATCH ==
0x0008`.

## Combines R0238's own brief-extension-word shape with R0231's own partial-width idiom

Confirmed via direct inspection of `handle_eor_b_dn_ix`'s own R0220
source: the brief-extension-word decode (index register-file select,
register select, size select, 8-bit displacement) established at `.L`
size (R0238) persists unchanged at byte/word - only the destination
read/write width narrows (`am_memory_read8`/`write8` for byte,
`am_memory_read16`/`write16` for word).

## CCR — reuses R0231's own AI byte/word partial-width formula

Real N/Z/V/C/X computation at narrow width - identical to
`handle_addq_b_ai`'s/`handle_addq_w_ai`'s own R0231 formula,
substituting the three-term effective-address computation for the
plain `An` address.

## NO A7 byte-width exception — re-confirmed in BOTH roles

Indexed has no auto-modify at ANY size, for EITHER register role (base
or index). A dedicated test at byte width confirms the address
register is bit-for-bit unchanged whether A7 appears as the base or
the index, exercised in both privilege modes for each role - four
combinations total, matching Displacement's own R0237 "no exception"
outcome rather than Postincrement's/Predecrement's own "exception
found" outcome.

## `pc += 4` at every size

Matches R0238's own `.L`-size finding.

## Non-collision with the `.L`-size Indexed shape

Confirmed by a dedicated regression: an ADDQ.L/SUBQ.L
`#<data>,(d8,An,Xn)`-shaped opcode (R0238's own real encoding, size
`10`) still decodes through its OWN 32-bit-wide handler, not misrouted
through this Release's new byte/word handlers.

## Proactive cross-file check: ZERO collisions found

`grep`'d both `test_cpu_addq.c` and `test_cpu_subq.c` for this
Release's own four new opcode values before writing any code. Found
zero existing misdecode-regression tests using these shapes.

## Address-collision risk: pre-planned, continuing R0235's/R0236's/R0237's/R0238's own discipline

Every test address in this Release was pre-planned into strictly
separated ranges (opcode+extension-word: `0x270-0x350`, data:
`0x360+`) BEFORE any test was written.

## What remains deferred

Every other addressing-mode mechanism (Absolute Short, Absolute
Long); PC-relative and Immediate forms; odd-`pc` Address Error
checking.
