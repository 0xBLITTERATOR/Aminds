# R0270 — Release-Specific Documentation

R0270 introduces **no new ADR**. The dispatch mechanism (ADR-0007) is
untouched: twenty-one more rows, using an already-proven offset ladder
applied to SUBI's own Dn-form base.

## Why this Release is not "just ADDI with subtraction instead of addition"

ADDI's own R0269 and this Release share almost their entire addressing
surface: the same seven forms, the same offset ladder, the same
extension-word-fetch-before-ea-extension-word ordering, even the same
write-back read-modify-write shape. It would have been easy to treat
R0270 as a pure find-and-replace of R0269's own source. That framing
is not wrong exactly — this Release WAS derived by a scripted
transformation of R0269's own frozen handlers — but the transformation
still needed to be checked for correctness, not merely trusted because
the source material was already proven: subtraction's own borrow and
overflow formulas are not simply "the same formula with a different
operator." Borrow is `a < b` (not `((uint32)a + (uint32)b) > MAX`,
addition's own carry-detection shape), and overflow drops ADD's own
bitwise inversion (`(a ^ b) & (a ^ result)`, not
`~(a ^ b) & (a ^ result)`) — subtraction overflows when the operands'
signs DIFFER and the result's sign differs from the minuend's, the
opposite condition addition overflows under. The transformation script
encoded this distinction explicitly and asserted its own output
contained no leftover addition-shaped tokens before any line reached
`am_cpu.c` — a mechanical check, but one that only works because the
correct formula was known and stated up front, not inferred from the
source material by pattern-matching alone.

## Why a representative sample of the transformed code was read before wiring anything

R0267's own Release Document established the lesson (a generator
script can look successful while still containing a structural bug in
a subset of its output); R0269's own Release Document applied it
proactively even with no known bug present. This Release applied the
same discipline one level further: since the 21 handlers here were
produced by transforming R0269's own already-correct source rather
than generating from scratch, the risk was not a structural bug in
the addressing logic (already proven correct by R0269's own tests) but
a transformation bug in the arithmetic substitution. Two of the
twenty-one transformed handlers (AI, AW — chosen to cover the
register-relative and register-field-free cases) were read in full
before the table was wired, specifically to confirm the borrow/
overflow substitution had been applied correctly and no `is_carry`/
`~(a ^ b)`/`handle_addi_` tokens survived the transformation.

## Why SUBI was kept solo rather than batched with ANDI/ORI/EORI

ANDI's, ORI's, and EORI's own Dn-only forms already exist and share
this Release's own addressing surface modulo the bitwise operator and
a simpler CCR shape (no carry/overflow arithmetic at all — V/C are
unconditionally cleared, not data-dependent). Batching all three onto
this Release would have produced a 63-handler effort (21 × 3), nearly
triple SUBI's own 21 — repeating the exact over-large-Release risk
R0269's own docs/README.md reasoned through when it declined to batch
ADDI with SUBI. SUBI's own 21 handlers already match ADDI's own R0269
size, the largest write-back memory-form Release so far; adding three
more mnemonics on top would abandon the established
single-mechanism-per-release audit trail for no compensating benefit
(unlike R0262's own ADDA+SUBA batching, where the combined mechanism
was still small). ANDI/ORI/EORI's own memory forms come next, on
their own.

See `specs/subi_address_semantics.md` for the full instruction-
semantics treatment.
