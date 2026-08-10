# Technical Specification — ADD.L Dn,Dn Semantics
Release: R0010_CPU_Add_Long

## Objective
Derive ADD.L Dn,Dn's encoding and CCR effects precisely enough to
implement and test them without ambiguity, per Manifest Sec 4.2
("Historical Accuracy Over Convenience").

## Encoding

Motorola MC68000 Family Programmer's Reference Manual, ADD general
format:

```
1101 | Register (3) | Opmode (3) | Effective Address (6)
```

`Register` (bits 11-9) is always a data register. `Opmode` (bits 8-6)
jointly selects size and direction:

| Opmode | Size  | Operation           |
|--------|-------|----------------------|
| 000    | Byte  | `<ea> + Dn -> Dn`     |
| 001    | Word  | `<ea> + Dn -> Dn`     |
| 010    | Long  | `<ea> + Dn -> Dn`     |
| 011    | Word  | `<ea> + An -> An` (ADDA.W - different mnemonic) |
| 100    | Byte  | `Dn + <ea> -> <ea>`   |
| 101    | Word  | `Dn + <ea> -> <ea>`   |
| 110    | Long  | `Dn + <ea> -> <ea>`   |
| 111    | Long  | `<ea> + An -> An` (ADDA.L - different mnemonic) |

This Release targets opmode `010` (long, `<ea>+Dn->Dn`) with the
effective address fixed at mode `000` (Dn direct):

```
ADD.L Dn,Dn: 1101 DDD 010 000 SSS
```

`DDD` (bits 11-9) = destination data register. `SSS` (bits 2-0) =
source data register.

`AM_CPU_OPCODE_ADD_L_DN_DN_MASK = 0xF1F8`,
`AM_CPU_OPCODE_ADD_L_DN_DN_MATCH = 0xD080` — the same tightest-wildcard
mask shape used by MOVE.L/B/W (two independent 3-bit register fields,
everything else fixed).

Verified concretely: `ADD.L D0,D1` (dest=D1 -> ddd=001, src=D0 ->
sss=000) = `0xD280`. `0xD280 & 0xF1F8 == 0xD080`. ✓

## No MOVEA-style adjacency hazard

MOVE.L/B/W each had to exclude a real adjacent mnemonic living at
destination-mode `001` within their own match (MOVEA.L, MOVEA.W, or
the reserved MOVE.B-mode-001 pattern - R0008/R0009). ADD's situation
is structurally different: the register field (bits 11-9) is *always*
a data register for every opmode 000-110; only opmode `111` selects an
address-register destination (ADDA.L), and that is an entirely
different 3-bit opmode value, not a mode-field variation hiding inside
opmode `010`'s own bit pattern. Fixing opmode at `010` in the match
already, structurally, excludes ADDA.L - there is no reserved or
different-mnemonic form reachable through this exact match.

This is confirmed, not just asserted: `tests/machine/test_cpu_add.c`
includes a dedicated regression proving an ADDA.L-shaped opcode
(opmode `111`, `0xD1C0`) is rejected via `AM_ERROR_OPCODE_NOT_IMPLEMENTED`,
not misdecoded.

## CCR effects (verified via web search, cross-checked against
established ADD semantics)

- **N**: set if the 32-bit result is negative (bit 31 set); standard
  `set_nz_flags` usage, from the full result - no partial-width
  subtlety here (unlike EXT.W/MOVE.B/MOVE.W, this instruction's result
  is always the full 32 bits).
- **Z**: set if the 32-bit result is exactly zero; standard
  `set_nz_flags` usage.
- **V** (overflow): set on **signed overflow**. Classic addition
  overflow bit-trick: overflow occurs exactly when both operands share
  a sign and the result's sign differs from theirs:
  `(~(a^b) & (a^result) & 0x80000000) != 0`.
- **C** (carry): set on **unsigned carry** out of bit 31. Computed by
  widening both operands to 64 bits: `((uint64_t)a + (uint64_t)b) >>
  32 != 0`.
- **X**: set **identically to C** - this is the first instruction in
  the project that reads or writes X at all (deferred R0003-R0009,
  6 consecutive Releases, per `am_cpu.h`'s own now-updated comment).

V and C are computed independently of one another (not one derived
from the other) - this is deliberately proven, not merely implied, by
a 2x2 boundary matrix in the test suite:

| Case | Operands | Result | V | C |
|------|----------|--------|---|---|
| positive + positive overflow | `0x7FFFFFFF + 1` | `0x80000000` | 1 | 0 |
| negative + negative overflow | `0x80000000 + 0x80000001` | `0x00000001` | 1 | 1 |
| unsigned wrap, no signed overflow | `0xFFFFFFFF + 1` | `0x00000000` | 0 | 1 |
| ordinary case | `10 + 20` | `30` | 0 | 0 |

Each row hand-verified against the formulas above and independently
re-checked via a short Python script during Gate 4 (same discipline as
R0006's caught NOT.L opcode error).

## Two real-operand semantics

ADD.L Dn,Dn is this project's first instruction where the destination
is also a genuine *input* to the computation, not merely an output
slot (contrast MOVE.L, which reads source and writes destination, but
the destination's *prior* value never participates in the result).
`ADD.L D3,D3` (source == destination) is legal, real hardware
behavior - doubling the register - and is explicitly **not** a no-op,
unlike MOVE's same-register case.

## What remains deferred

ADD.B/ADD.W (a natural "second wave", same shape as MOVE.B/W following
MOVE.L); SUB.L (the mirrored arithmetic instruction, deliberately kept
out of this Release's scope - see the Release Document, Section 2);
ADDA.L/ADDA.W (a different mnemonic entirely, no CCR effect); any
memory-addressing-mode form of ADD; ADDX (uses X as an input, not just
an output - a genuinely different mechanism); odd-`pc` Address Error
checking (unchanged posture, deferred since R0003/R0004).
