# R0237 — Release-Specific Documentation

R0237 introduces **no new ADR**. The dispatch mechanism (ADR-0007) is
untouched: four more rows. The extension-word-first ordering inside
each handler body reuses `handle_eor_b_dn_di`'s/`handle_eor_w_dn_di`'s
own R0218 shape directly (re-derived, not called as a shared
function), combined with R0231's own AI byte/word partial-width CCR
idiom — instruction semantics (documented in
`specs/addq_subq_di_semantics_bw.md`), not a dispatch-mechanism or
module-boundary change.

## Why the "no A7 exception" finding needed re-confirming, not assuming

Every prior ADDQ/SUBQ `<ea>` mechanism with an auto-modify step
(Postincrement at R0233, Predecrement at R0235) discovered an A7
byte-width exception the moment its own byte/word wave was
implemented. It would have been easy to assume Displacement's own
byte/word wave would behave the same way, purely by pattern-matching
against those two prior "second wave" Releases. Instead,
`handle_eor_b_dn_di`'s own R0218 source was checked directly, and a
dedicated test was written specifically to prove the address register
is bit-for-bit unchanged after execution at byte width, in both
privilege modes — confirming the negative (no exception exists here)
with the same rigor the positive findings at R0233/R0235 received.
This is the genuinely interesting outcome of this Release: not every
"second wave" byte/word extension surfaces a new A7 fact, and knowing
which mechanisms do and don't requires checking each one, not
generalizing from the two that did.

## Why the address-collision lesson was pre-applied here too

Continuing R0235's own and R0236's own proactive discipline, every
test address in this Release was pre-planned into separated ranges
before any test was written, resulting in zero test-authoring bugs.

See `specs/addq_subq_di_semantics_bw.md` for the full instruction-
semantics treatment.
