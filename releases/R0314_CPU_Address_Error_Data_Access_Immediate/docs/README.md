# R0314 — Release-Specific Documentation

R0314 introduces **no new ADR** - reuses ADR-0011 unchanged.

## The largest batch so far, with no increase in risk

At 140 call sites across 70 handlers, R0314 is the largest single
conversion in the rollout campaign to date (R0312: 92, R0313: 91).
The size increase reflects the family's own five-mnemonic breadth
(ADDI/SUBI/ANDI/ORI/EORI all share the identical `#imm,ea` shape), not
any new complexity - the conversion script, unchanged since R0312,
required no modification, and the two-extension-word case it proves
here (immediate + ea displacement, both excluded, only the computed
destination wrapped) is a direct, mechanical extension of the single-
extension-word case R0312's own DI/PCDI tests already proved. Per the
Optimization Protocol's own batching guidance, a larger proven-
pattern batch carries no more Gate 4 risk than a smaller one - the
`verify`-immediately-after-conversion discipline scales with the
change, not with review effort per call site.

## Gate Model Policy

Sonnet throughout, per Concurrent Release Protocol rule 11.

See `specs/data_access_alignment_semantics.md` for the two-extension-
word shape and the register-only-forms exclusion.
