# R0304 — DIVU.W/DIVS.W Semantics

## Encoding

`DIVU.W Dy,Dx`: `1000 DDD 011 000 SSS`, MASK `0xF1F8`, MATCH `0x80C0`.
`DIVS.W Dy,Dx`: `1000 DDD 111 000 SSS`, MASK `0xF1F8`, MATCH `0x81C0`.

`DDD` = destination register (bits 11-9), `SSS` = source register
(bits 2-0). Opmode `011`/`111` sits in OR's own `1000` top nibble —
the mirror-image of MULU's/MULS's own territory in AND's own `1100`
top nibble, using the identical opmode-bit-8 substitution
(`0x80C0` -> `0x81C0`, `+0x0100`) MULU -> MULS's own `0xC0C0` ->
`0xC1C0` shift already established.

## Semantics

```
DIVU.W Dy,Dx:
    dividend = (uint32)Dx                 # full 32 bits
    divisor  = (uint32)(uint16)Dy         # low word, zero-extended
    if divisor == 0:
        trap(vector 5)                    # Zero Divide - Dx untouched
        return
    quotient  = dividend / divisor        # unsigned
    remainder = dividend % divisor
    if quotient > 0xFFFF:
        V = 1; C = 0                      # overflow: Dx untouched, N/Z untouched
        pc += 2
        return
    Dx = (remainder << 16) | (quotient & 0xFFFF)
    N = quotient bit 15; Z = quotient == 0
    V = 0; C = 0
    pc += 2

DIVS.W Dy,Dx:
    dividend = (int32)Dx
    divisor  = (int32)(int16)Dy           # low word, sign-extended
    if divisor == 0:
        trap(vector 5)
        return
    if dividend == INT32_MIN and divisor == -1:
        V = 1; C = 0                      # guaranteed overflow, no division performed
        pc += 2
        return
    quotient  = dividend / divisor        # truncating toward zero (C99 semantics)
    remainder = dividend % divisor        # remainder's sign matches the dividend's
    if quotient > 32767 or quotient < -32768:
        V = 1; C = 0                      # overflow: Dx untouched, N/Z untouched
        pc += 2
        return
    Dx = ((uint16)remainder << 16) | (uint16)quotient
    N = quotient bit 15; Z = quotient == 0
    V = 0; C = 0
    pc += 2
```

## Two Independent Failure Paths

Every prior trap-capable instruction in this codebase (CHK, TRAPV)
has exactly ONE condition that triggers a trap. DIVU/DIVS are the
first with two genuinely distinct failure conditions producing two
genuinely distinct outcomes:

- **Divide by zero**: architecturally undefined, cannot proceed —
  traps to vector 5 (Zero Divide) via `am_cpu_raise_exception`,
  reused verbatim. No CCR update occurs before the trap; there is no
  data value of any kind to derive `N` from (unlike CHK's own
  in-range-value case).
- **Quotient overflow**: architecturally DEFINED behavior — the
  division is performed (mathematically, not in the CPU's own
  execution model) but the true quotient does not fit in 16 bits.
  `Dx` is left completely unchanged, `V` is set, `C` is cleared, and
  execution continues normally (`pc` still advances). No trap occurs.

## CCR Resolution on Overflow

`Dx` does not change on the overflow path — a genuine value no-op,
the same shape CHK's own R0298 in-bounds path already established.
Since no data value exists to derive `N`/`Z` from, both are left
completely UNTOUCHED, matching R0298's own "leave the field alone"
resolution rather than R0293's own ABCD/SBCD/NBCD "compute something
deterministic" resolution (which applies only when the destination's
own value DOES change on every execution).

## N/Z Reflect the Quotient's Own Bit 15, Not the Packed Register's Bit 31

On a successful division, the 16-bit quotient occupies the LOW word
of `Dx` and the 16-bit remainder occupies the HIGH word. `N` is set
from the quotient's own bit 15 and `Z` from the quotient's own
zero-ness — NOT from the packed 32-bit register's own bit 31, which
would actually reflect the REMAINDER's own sign bit instead. Verified
directly: dividend `0x00008000`, divisor `1` produces quotient
`0x8000` (bit 15 set) and remainder `0` (bit 31 of the packed result
is 0) — `N` is still correctly set from the quotient alone.

## The INT32_MIN / -1 Undefined-Behavior Guard

C's `/` and `%` operators invoke undefined behavior for
`INT32_MIN / -1` (the true mathematical result, `2^31`, does not fit
in `int32_t`). DIVS's own most-negative-dividend-by-`-1` case is
detected via a bit-pattern comparison
(`dividend_bits == 0x80000000u && divisor == -1`) BEFORE any signed
division is attempted, and is treated as a guaranteed overflow — the
same house style CLR's/NEG's own `0x80000000u`-masked boundary checks
already use, rather than relying on signed comparison against
`INT32_MIN`.

## Scoping: Dy,Dx Only

DIVU's/DIVS's own real source is a general read-only twelve-form
`<ea>` (matching ADD's/SUB's/CMP's/MULU's/MULS's own addressing-mode
surface). This Release deliberately scopes to the `Dy,Dx`
register-direct form only, so the trap-vs-abort mechanism gets its
own dedicated verification before combining it with ten more
addressing-mode variations — matching CHK's own R0298 -> R0299 and
MULU's/MULS's own R0302 -> R0303 precedent.
