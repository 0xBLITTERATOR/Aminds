# R0243 — Release-Specific Documentation

R0243 introduces **no new ADR**. The dispatch mechanism (ADR-0007) is
untouched: four more rows. Each handler body implements its own
mnemonic-specific one-line modification rule around a shared
bit-extraction shape (re-derived per handler, not called as a shared
function, matching the project's own "one handler per table row"
convention) — instruction semantics (documented in
`specs/bit_manipulation_register_semantics.md`), not a
dispatch-mechanism or module-boundary change.

## Why this family was scoped as its own isolated Release, batched across four mnemonics

Per Francesco's CPU Architecture Release Optimization Protocol, this
family qualifies as "new architecture" (a genuinely new CCR shape: the
first mnemonic family whose Z flag is not "result == 0") and so was
kept as its own isolated Release. Within that isolation, its four
mnemonics were batched together, since BTST/BCHG/BCLR/BSET share an
identical bit-extraction and Z-flag shape, differing only in a
one-line modification rule each — the same reasoning R0016 applied
when it batched AND.L and OR.L into one Release, extended here to four
mnemonics instead of two.

## Why `set_nz_flags` could not be reused, and why a new helper was introduced instead of inlining the Z logic four times

`set_nz_flags` computes BOTH N and Z from a single result value — using
it here would have required either (a) accepting an incorrect N write
(this family never touches N) or (b) manually restoring N after
calling it, an awkward and error-prone pattern. Introducing
`set_z_flag_from_tested_bit` as a small, file-local helper (following
the exact placement and framing precedent `set_nz_flags` itself
established at R0004) keeps each of the four handlers' own CCR line
identical and readable, rather than four copies of a raw bit-twiddling
expression.

## Why the same-register-source-and-destination case needed its own dedicated test

`BTST/BCHG/BCLR/BSET D0,D0` is a legal, meaningful case where a single
register supplies BOTH the bit-number source and the tested/modified
destination value. It would have been easy to assume this "just
works" from the general two-register case without checking - a
dedicated test for each mnemonic confirms the arithmetic (bit number
extracted from D0's own value, then applied back to that same D0)
produces the documented result.

See `specs/bit_manipulation_register_semantics.md` for the full
instruction-semantics treatment.
