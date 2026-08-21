# R0275 — Release-Specific Documentation

R0275 introduces **no new ADR**. The dispatch mechanism (ADR-0007) is
untouched: fourteen more rows, in a newly-derived (but not newly
architected) opcode sub-table.

## Why this Release required a dedicated Gate 0 research pass, unlike every prior memory-form Release

CLR/NOT (R0264), CMPI (R0267), ADDI/SUBI/ANDI/ORI/EORI (R0269-R0273),
and TST (R0274) each derived their own memory-form MATCH values by
applying MOVEA's own already-proven offset ladder to an already-
implemented Dn-only base — a mechanical, low-risk derivation once the
ladder itself was proven. The Shift/Rotate memory form breaks this
pattern: it is not an extension of the Dn-only opcode's own mode
field, it is a DIFFERENT sub-table entirely, distinguished by
repurposing the register form's own size field to an otherwise-
illegal value. Attempting to reverse-engineer this from the four
already-known Dn-only hex values alone (as an initial pass in this
session did, before recognizing the risk) produced a plausible-
looking but unverified bit-layout guess for the type field's own
position — exactly the kind of error that would have compounded
silently across all 14 handlers if implemented without verification.
A dedicated background research subagent was tasked with deriving the
encoding from Motorola-manual-style first principles and cross-
checking the result against Musashi's own opcode-info table before a
single line of implementation code was written. This is a direct
application of the CPU Architecture Release Optimization Protocol's
own stated principle: "scope conservatively when genuinely new
architecture is introduced."

## Why this Release generated fresh templates with no sibling to transform from

Every memory-form Release since R0270 (SUBI, ANDI, ORI, EORI) derived
its own handlers by transforming an immediately preceding sibling
Release's own frozen source. ASL/ASR's own memory forms are the
family's own first — there is no prior memory-form Shift/Rotate
Release to transform from. The 14 handlers were therefore generated
from explicit per-form Python templates that spell out the full
addressing computation, the shift-by-1 compute step, and the CCR
formula for each of the two mnemonics, keeping the composition of
three already-proven mechanisms (extension-word ordering, read-
modify-write idiom, Dn-only compute/CCR formulas) visible rather than
folded into any transformation script's own assumptions. A
representative sample was still read directly before wiring,
continuing the discipline every memory-form Release since R0267 has
followed regardless of generation method.

## Why ASL/ASR was scoped together, mirroring R0245's own precedent

ASL and ASR share the `tt=00` "arithmetic" type value and were
already batched together for their own Dn-only forms at R0245, on
the reasoning that they are the natural pair within the four
shift/rotate type families (arithmetic, logical, rotate-with-extend,
rotate). This Release reapplies that exact pairing for the memory
forms, deferring LSL/LSR (`tt=01`), ROL/ROR (`tt=11`), and ROXL/ROXR
(`tt=10`) to their own future Releases — each of which, once this
Release's own read-modify-write mechanism is proven, can be derived
by transforming THIS Release's own frozen source rather than
requiring fresh templates again.

See `specs/asl_asr_address_semantics.md` for the full instruction-
semantics treatment.
