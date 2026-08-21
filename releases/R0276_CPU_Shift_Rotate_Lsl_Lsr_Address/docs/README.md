# R0276 — Release-Specific Documentation

R0276 introduces **no new ADR**. The dispatch mechanism (ADR-0007) is
untouched: fourteen more rows, reusing R0275's own already-derived
opcode sub-format unchanged.

## Why this Release returns to the transformation-script discipline after R0275's own dedicated research

R0275 needed a dedicated Gate 0 research pass because ASL/ASR's own
memory forms had no sibling Release to derive from — they were the
family's own first. This Release has that sibling now: ASL's/ASR's
own frozen R0275 source. Rather than re-deriving the opcode encoding
from scratch (which R0275's own research already settled correctly
for the entire family, type field included), this Release transforms
R0275's own source directly, the same discipline every memory-form
Release since R0270 has applied once a proven precedent exists. This
is a direct illustration of the CPU Architecture Release Optimization
Protocol's own two-sided guidance: R0275 scoped conservatively
because the architecture was genuinely new; R0276 batches aggressively
(via transformation) because the pattern is now proven.

## Why the transformation removed logic for LSL and changed a different piece of logic for LSR

Unlike ORI's own R0272 transformation from ANDI (a pure operator
substitution) or ANDI's own R0271 transformation from ADDI (a pure
deletion), this Release's own transformation is asymmetric between its
two mnemonics: LSL's own transformation from ASL deletes the computed
V formula entirely (the same "deletion, not substitution" pattern
ANDI's own R0271 established for a different family), while LSR's own
transformation from ASR replaces the sign-extension step with a plain
zero-fill (a substitution, not a deletion). Both pieces were
transformed independently, each verified against its own Dn-only
already-established formula (LSL's/LSR's own R0246) rather than
assumed to follow automatically from the family's own shared shift
mechanics.

## Why LSL/LSR was scoped together, mirroring R0246's own precedent

LSL and LSR share the `tt=01` "logical" type value and were already
batched together for their own Dn-only forms at R0246, on the same
reasoning R0245's own ASL+ASR pairing and this Release's own ASL/ASR-
to-LSL/LSR transformation both apply: the natural pair within each of
the four shift/rotate type families. ROL/ROR (`tt=11`) and ROXL/ROXR
(`tt=10`) each remain their own future Release — and, since this
Release's own transformation-from-a-proven-source approach worked
cleanly a second time, each of those two remaining pairs is a strong
candidate for the same treatment, transforming from either this
Release's own frozen source (for ROL/ROR, which like LSL/LSR touches
no X at all... actually ROL/ROR touches C only, not X - a genuinely
different CCR shape from both AS and LS) or requiring its own fresh
derivation (for ROXL/ROXR, whose own X-consumed-as-input mechanic has
no precedent yet in any memory-form Release).

See `specs/lsl_lsr_address_semantics.md` for the full instruction-
semantics treatment.
