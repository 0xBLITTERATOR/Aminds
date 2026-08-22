# R0302 — MULU.W/MULS.W Semantics

## Encoding

`MULU.W Dy,Dx`: `1100 DDD 011 000 SSS`, MASK `0xF1F8`, MATCH `0xC0C0`.
`MULS.W Dy,Dx`: `1100 DDD 111 000 SSS`, MASK `0xF1F8`, MATCH `0xC1C0`.

`DDD` = destination register (bits 11-9), `SSS` = source register
(bits 2-0) — the same field layout AND.L/W/B's own forward form uses.
Opmode `011`/`111` sits in AND's own `1100` top nibble, already named
in R0016's own doc comment as MULU's/MULS's own unclaimed territory,
and independently corroborated by `test_cpu_and.c`'s own pre-existing
`OPCODE_AND_OPMODE_011_SHAPE` regression constant (which had asserted
`0xC0C0` as "not yet implemented" since R0016).

## Semantics

```
MULU.W Dy,Dx:
    a = (uint32_t)(uint16_t)Dy   # low word, zero-extended
    b = (uint32_t)(uint16_t)Dx   # low word, zero-extended
    Dx = a * b                  # full 32-bit product, entire register overwritten
    N = result bit 31
    Z = result == 0
    V = 0   # always - 16x16 unsigned product cannot exceed 32 bits
    C = 0   # always
    # X unaffected
    pc += 2

MULS.W Dy,Dx:
    a = (int32_t)(int16_t)Dy   # low word, sign-extended
    b = (int32_t)(int16_t)Dx   # low word, sign-extended
    Dx = a * b                # full 32-bit product, entire register overwritten
    N = result bit 31
    Z = result == 0
    V = 0   # always - 16x16 signed product cannot exceed 32 bits
    C = 0   # always
    # X unaffected
    pc += 2
```

## The Width-Widening Mechanism

Every prior arithmetic instruction in this codebase (ADD, SUB, CMP,
ADDX, SUBX, NEG, NEGX, ABCD, SBCD) computes a result at the SAME width
as its operand(s) — a byte operation produces a byte result, a word
operation a word result, and so on. MULU.W/MULS.W read two 16-bit
values and produce a 32-bit product stored into the FULL destination
register — the first instruction family in this project's own history
to do so.

Because the destination register's own upper word never held part of
the multiplicand, only the LOW word of `Dx` participates as an operand
— its own upper word's prior contents are irrelevant and are
unconditionally overwritten by the product.

## Why V/C Are Unconditionally Cleared

A 16-bit unsigned value's own maximum is 65535 (`0xFFFF`); the widest
possible unsigned product is `65535 * 65535 = 4294836225`
(`0xFFFE0001`), which fits entirely within 32 bits. A 16-bit signed
value's own widest-magnitude value is `-32768` (`0x8000`); the widest
possible signed product is `(-32768) * (-32768) = 1073741824`
(`0x40000000`), which also fits comfortably within 32 bits (the signed
32-bit range extends to `0x7FFFFFFF`). Unlike ADD/SUB/CMP, where
overflow and carry are genuinely data-dependent, a 16x16 multiply
mathematically CANNOT overflow a 32-bit result — there is no boundary
case to compute, so V and C are unconditionally cleared on every
execution.

## X Not Affected

Matching CMP's and EXG's own precedent: MULU.W/MULS.W do not
participate in extended-precision arithmetic chains (unlike ADD/SUB/
ADDX/SUBX), so X is left completely untouched.

## Scoping: Dy,Dx Only

MULU's/MULS's own real source operand is a general read-only
twelve-form `<ea>` (matching ADD's/SUB's/CMP's own addressing-mode
surface). This Release deliberately scopes to the `Dy,Dx` register-
direct form only, so the width-widening result mechanism gets its own
dedicated verification before combining it with eleven more
addressing-mode variations — matching CHK's own Dn,Dn-then-memory-
forms precedent (R0298 -> R0299).

## DIVU/DIVS Deliberately Excluded

Division introduces its own new mechanism (divide-by-zero and
quotient-overflow traps, vector 5) that multiplication has no
equivalent of — matching the NEG/NEGX and ADDX/ABCD split precedent
of keeping genuinely distinct mechanisms in separate Releases. DIVU.W
Dy,Dx's own opcode (`0xC0C0`'s own OR-family counterpart, `0x80C0`)
remains the active "legally-defined-but-undecoded" canary, untouched
by this Release.
