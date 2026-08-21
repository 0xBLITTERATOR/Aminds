# Technical Specification — ADDQ.L #<data>,Dn Semantics
Release: R0225_CPU_Addq_Long

## Objective
Derive ADDQ.L #<data>,Dn's encoding and CCR effects precisely enough
to implement and test them without ambiguity, per Manifest Sec 4.2
("Historical Accuracy Over Convenience").

## Encoding

Motorola MC68000 Family Programmer's Reference Manual, ADDQ general
format, confirmed via direct inspection of the cached Musashi source
(`m68k_in.c`, `M68KMAKE_OP(addq, ...)` handler family):

```
0101 | Data (3) | 0 | Size (2) | Effective Address (6)
```

`Data` (bits 11-9) is a 3-bit quick-immediate field encoding 1-8 — a
field value of `0` means `8`, NOT `0`:
`data = (((opcode >> 9) - 1) & 7) + 1`. Bit 8 discriminates ADDQ (`0`)
from SUBQ (`1`) — both mnemonics share the same top nibble (`0101`)
and only differ at this one bit. `Size` (bits 7-6) selects
`00`=byte, `01`=word, `10`=long. `Effective Address` (bits 5-0) is an
ordinary `<ea>` field.

This Release targets size `10` (long) with the effective address
fixed at mode `000` (Dn direct):

```
ADDQ.L #<data>,Dn: 0101 ddd 010 000 RRR
```

`ddd` (bits 11-9) = the quick data field. `RRR` (bits 2-0) =
destination data register.

`AM_CPU_OPCODE_ADDQ_L_DN_MASK = 0xF1F8`,
`AM_CPU_OPCODE_ADDQ_L_DN_MATCH = 0x5080`.

Verified concretely: `ADDQ.L #1,D3` (data field=001, dst=011) =
`0101 001 010 000 011` = `0x5283`. `0x5283 & 0xF1F8 == 0x5080`. Y

## GENUINELY NEW MASK-DERIVATION RATIONALE, SAME `0xF1F8` SHAPE

Every prior `<ea>`-Dn MASK in this project (`0xF1F8`) wildcards two
independent 3-bit REGISTER fields (bits 11-9 and bits 2-0). ADDQ's own
`0xF1F8` shape wildcards the SAME two bit ranges, but bits 11-9 here
is the quick DATA field, not a second register — confirmed via direct
Musashi inspection that the data value never affects which handler
dispatches, only what it computes, so it is legitimately treated as a
"don't care for matching purposes" field exactly like a register
field would be. This is a structurally different reason for an
identical bit-shape, documented explicitly rather than assumed from
the coincidence.

## No MOVEA/ADDA-style adjacency hazard, BY DELIBERATE EXCLUSION

Unlike ADD's own opmode-based exclusion (R0010, where ADDA lives at an
entirely different 3-bit opmode value), ADDQ's own "ADDQ to An" form
lives at mode `001` WITHIN the same size field ADDQ.L Dn uses — a real
mode-field adjacency, the same shape MOVE.L/B/W (R0008/R0009) each had
to exclude for MOVEA. Real hardware treats mode-001 ADDQ as a
structurally different, no-CCR-effect operation (word/long only, no
byte form). This project has consistently left that form as a
tracked, not-yet-implemented gap (MOVEA, ADDA) rather than folding it
into the same handler — R0225 continues that posture rather than
introducing a new one. `MASK=0xF1F8` fixes the mode field (bits 5-3)
at exactly `000`, so an ADDQ-to-An-shaped opcode (mode `001`, e.g.
`0x5288`) correctly does not match here.

This is confirmed, not just asserted:
`tests/machine/test_cpu_addq.c` includes a dedicated regression
proving an ADDQ-to-An-shaped opcode is rejected via
`AM_ERROR_OPCODE_NOT_IMPLEMENTED`, not misdecoded, with the `cpu`
struct completely unmodified on rejection.

## CCR effects — pixel-identical to ADD.L Dn,Dn's own formula (R0010)

Confirmed via direct Musashi inspection (`M68KMAKE_OP(addq, 32, ., d)`
computes `FLAG_N`/`FLAG_V`/`FLAG_X`/`FLAG_C`/`FLAG_Z` with the exact
same formulas as `M68KMAKE_OP(add, 32, rr, .)`):

- **N**: set if the 32-bit result is negative (bit 31 set); standard
  `set_nz_flags` usage.
- **Z**: set if the 32-bit result is exactly zero.
- **V** (overflow): `(~(a^b) & (a^result) & 0x80000000) != 0`, with
  `b` = the quick data value (widened to 32 bits).
- **C** (carry): `((uint64_t)a + (uint64_t)b) >> 32 != 0`.
- **X**: set identically to C.

## GENUINELY NEW STRUCTURAL FACT: V and C can never both be set

Because the quick data value `b` is always in `[1,8]` — always
positive, always small — the classic "two large-magnitude negative
operands overflow AND carry" case general ADD.L Dn,Dn can reach (e.g.
`0x80000000 + 0x80000001`, both V=1 and C=1) is UNREACHABLE for ADDQ:

- The overflow formula requires `a` and `b` to share a sign. Since `b`
  is always positive (its sign bit is always 0, as `8 = 0b1000` fits
  well within a positive 32-bit value), overflow can only occur when
  `a` is ALSO positive.
- The maximum reachable sum in that case is `0x7FFFFFFF + 8 =
  0x80000007` — comfortably within the 32-bit unsigned range, so `C`
  is always `0` whenever `V` is `1`.

This is proven, not merely argued, by
`test_addq_l_v_and_c_are_never_both_set` in `test_cpu_addq.c`, which
sweeps every quick-data value (1-8) across the tightest positive-
overflow boundary (`0x7FFFFFF8`-`0x80000007`) and confirms `V` and `C`
are never simultaneously observed.

## No two-real-operand semantics quirk

Unlike ADD.L Dn,Dn (R0010), ADDQ has only ONE register operand — the
quick data is embedded directly in the opcode word, not read from a
second register. There is no "same-register source and destination"
case to consider (no source register exists at all).

## ONE fallible operation: none

Dn-direct has no Memory access — `(void)memory` in the handler body,
matching R0010's own ADD.L Dn,Dn shape exactly. `pc += 2` (opcode word
only, no extension words — the quick data lives inside the opcode
word itself).

## What remains deferred

ADDQ.B/ADDQ.W (a natural "second wave", same shape as ADD.L→ADD.B/W's
own R0010→R0013 precedent); SUBQ.L/B/W (the mirrored arithmetic
instruction); the ADDQ-to-An form (a different mnemonic entirely, no
CCR effect); any memory-addressing-mode `<ea>` form of ADDQ;
odd-`pc` Address Error checking (unchanged posture).
