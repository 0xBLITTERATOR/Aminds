# R0278 — Release-Specific Documentation

R0278 introduces **no new ADR**. The dispatch mechanism (ADR-0007) is
untouched: fourteen more rows, reusing R0275's own already-derived
opcode sub-format unchanged.

## Why this Release could not transform any prior Shift/Rotate memory-form Release's own source

R0276 transformed ASL's/ASR's own source into LSL/LSR because both
families' own CCR-clear masks share the same shape. R0277 explained
in detail why it declined to transform either ASL's/ASR's or LSL's/
LSR's own source into ROL/ROR: the CCR-clear mask differs in kind,
not merely in which flags get re-set. This Release goes one step
further than R0277's own reasoning: ROXL's/ROXR's own compute step
doesn't just produce a differently-shaped CCR update — it reads X as
an INPUT before the compute step even runs. No prior Shift/Rotate
memory-form handler, across any of R0275/R0276/R0277, ever reads a
CCR bit as an input to its own compute step; every one of them treats
the CCR purely as an output written at the end. This means there was
literally no candidate source anywhere in the codebase whose own
structure could be transformed to add this input-reading step — fresh
templates were not a choice made for safety among several viable
options, they were the only structurally available approach.

## Why the dedicated "old X consumed as input" test matters here specifically

R0277's own docs/README.md explained why a dedicated "X is never
touched" test was needed for ROL/ROR: getting that formula wrong
would not fail loudly. The equivalent risk here is arguably larger:
ROXL's/ROXR's own formula has TWO places to get wrong (the input read
and the output write) instead of one, and a bug that swaps which one
happens first, or that accidentally uses the NEW X value instead of
the OLD one as the input, would still compile and would still pass
any test that doesn't specifically set X to a known value before the
instruction and check the destination's own vacated bit afterward.
The `test_roxl_w_ai_old_x_rotates_into_the_vacated_bit`/
`test_roxr_w_ai_old_x_rotates_into_the_vacated_bit` tests exist
specifically to catch this: each sets X to a KNOWN, non-default value
(1, when the natural default would be 0) and confirms the destination
picks up exactly that value in its own vacated bit, not a zero or the
freshly-computed carry.

## Closing the eight-mnemonic Shift/Rotate memory-form family

With this Release frozen, ASL, ASR, LSL, LSR, ROL, ROR, ROXL, and
ROXR all have complete addressing-mode parity between their own
Dn-only and seven-form memory-destination shapes. The family
initiated at R0275 - itself opened only after a dedicated Gate 0
research pass established the family's own genuinely-new-relative-to-
every-other-mnemonic opcode sub-format - is now closed across all
four type pairs, each Release choosing its own appropriate derivation
strategy: R0275 required fresh research (no precedent existed at
all); R0276 successfully transformed a proven sibling's own source
(the CCR shapes matched); R0277 and R0278 each declined transformation
for their own stated, specific reasons (a CCR-mask shape difference
in kind for R0277, a genuinely new input-reading data-flow shape for
R0278). No single approach was applied uniformly across the family
merely for consistency's own sake - each Release's own approach was
chosen to fit what that specific pair's own mechanics actually
required.

See `specs/roxl_roxr_address_semantics.md` for the full instruction-
semantics treatment.
