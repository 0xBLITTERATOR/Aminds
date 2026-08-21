# R0239 — Release-Specific Documentation

R0239 introduces **no new ADR**. The dispatch mechanism (ADR-0007) is
untouched: four more rows. The brief-extension-word decode inside
each handler body reuses `handle_eor_b_dn_ix`'s/`handle_eor_w_dn_ix`'s
own R0220 shape directly (re-derived, not called as a shared
function), combined with R0231's own AI byte/word partial-width CCR
idiom — instruction semantics (documented in
`specs/addq_subq_ix_semantics_bw.md`), not a dispatch-mechanism or
module-boundary change.

## Why "no exception, in either role" needed re-confirming, not assuming

Postincrement's (R0233) and Predecrement's (R0235) own byte/word waves
each discovered a genuine A7 exception. Displacement's own byte/word
wave (R0237) found none. It would have been easy to assume Indexed's
own byte/word wave (this Release) would simply repeat whichever
outcome felt more likely without checking — instead, four dedicated
tests independently proved the address register unchanged in every
combination of role (base, index) and privilege mode (user,
supervisor), confirming the negative result explicitly rather than
inferring it from Displacement's own precedent alone.

See `specs/addq_subq_ix_semantics_bw.md` for the full instruction-
semantics treatment.
