# R0271 — Release-Specific Documentation

R0271 introduces **no new ADR**. The dispatch mechanism (ADR-0007) is
untouched: twenty-one more rows, using an already-proven offset ladder
applied to ANDI's own Dn-form base.

## Why this Release removes logic rather than substituting it

ADDI's own R0269 and SUBI's own R0270 each derived their own 21
handlers by substituting one arithmetic formula for another (addition
for subtraction, carry for borrow, an inverted overflow test for a
non-inverted one). This Release's own transformation is different in
kind: ANDI's own CCR formula has no arithmetic at all to substitute —
V and C are unconditionally cleared, X is left completely untouched.
The transformation therefore DELETED the `is_carry`/`is_overflow`
locals, their computation, and the conditional flag-setting block
entirely, replacing it with a single unconditional clear of V and C.
It would have been easy to treat this as "simpler, so less risky" and
skip the same verification rigor; instead the transformation script
asserted the complete absence of leftover arithmetic-shaped tokens
(`is_carry`, `is_overflow`, `AM_CPU_SR_X`) across its own output before
any line reached `am_cpu.c` — a deletion can introduce a bug (an
accidentally-retained conditional, a wrong operand order in the
bitwise combine) just as easily as a substitution can.

## Why a representative sample of the transformed code was read before wiring anything

Continuing the discipline R0267's own Release Document first
established and R0269's/R0270's own Release Documents applied
proactively: two of the twenty-one transformed handlers (AI, AW) were
read in full before the table was wired, confirming the bitwise `&`
substitution was applied correctly, the arithmetic-flag logic was
fully removed (not merely disabled or commented out), and the
register-field-free forms retained their own `(void)opcode;` cast.

## Why ANDI was kept solo rather than batched with ORI/EORI

ORI's and EORI's own Dn-only forms already exist and share this
Release's own addressing surface and identical CCR shape, modulo the
bitwise operator (`|`, `^` instead of `&`). Batching either or both
onto this Release would have produced a 42- or 63-handler effort,
repeating the exact over-large-Release risk R0269's own docs/README.md
first reasoned through when it declined to batch ADDI with SUBI, and
R0270's own docs/README.md reaffirmed when it declined to batch SUBI
with ANDI/ORI/EORI together. ANDI's own 21 handlers already match the
established ceiling for a single write-back memory-form Release.
ORI's own memory forms come next, on their own; EORI's own after that.

See `specs/andi_address_semantics.md` for the full instruction-
semantics treatment.
