# R0249 — Release-Specific Documentation

R0249 introduces **no new ADR**. The dispatch mechanism (ADR-0007) is
untouched: two more rows. Each handler body implements its own CCR
formula re-derived directly from Musashi's own `asl,32,r`/`asr,32,r`
reference handlers — instruction semantics (documented in
`specs/asl_asr_register_semantics.md`), not a dispatch-mechanism or
module-boundary change.

## Why this Release is scoped to two mnemonics, not eight

The CPU Architecture Release Optimization Protocol calls for batching
aggressively when a pattern is already proven, and scoping
conservatively when genuinely new architecture is introduced. The
register-count Shift/Rotate form qualifies as the latter: its
`count == 0` and `count >= 32` branches have no analogue anywhere in
the quick-count family (R0245-R0248), whose field is always 1-8. Not
scoping the remaining six register-count mnemonics (LSL/LSR, ROL/ROR,
ROXL/ROXR) in this same Release keeps the Gate 4 validation surface
focused: each of those six mnemonics will need its own re-derivation
from Musashi's own `,32,r` handlers, since - as R0246 and R0247 both
demonstrated for the quick-count family - table-shape similarity does
not guarantee CCR-formula similarity. Opening ASL/ASR alone first, and
proving the general three-way-branch SHAPE works correctly, de-risks
whichever Release opens the remaining six.

## Why "X untouched at count == 0" needed a poisoned-value test, not a default-value test

An `am_cpu_t` initialized via `am_cpu_init` starts with `X` clear. A
test that merely checks `X` is clear after a `count == 0` instruction
could not distinguish "X was genuinely left alone" from "X happened to
already be clear and the handler clears it anyway" (an incorrect
implementation that mistakenly does clear X unconditionally, matching
ROL's own R0247 discipline for its own X-independence tests but for
the opposite historical reason - there, Rotate's own X-untouched
behavior was the WHOLE mnemonic's shape; here it is a single BRANCH
within a Shift instruction that otherwise sets X = C). `X` is
deliberately poisoned to a known SET value before the `count == 0`
test executes, positively proving it survives.

## Why ASL's and ASR's own `count >= 32` behavior needed SEPARATE dedicated tests, not one shared assumption

It would have been easy to assume both mnemonics' own `count >= 32`
behavior collapses the same way, since both collapse the RESULT to a
fixed value. Musashi's own two handlers show this is only true for the
result - the flags diverge: ASL's own `C`/`X` genuinely depend on
`count == 32` EXACTLY (reading the original value's own bit 0 only at
that one count), while ASR's own `C`/`X` depend ONLY on the sign bit,
identically for every count `>= 32`. A single shared test using only
`count == 32` for both mnemonics could never have surfaced this
divergence - it required a SECOND test per mnemonic, using a count
strictly greater than 32, to prove ASL's own `C`/`X` clear
unconditionally there while ASR's own stay governed by the sign bit
alone.

See `specs/asl_asr_register_semantics.md` for the full
instruction-semantics treatment.
