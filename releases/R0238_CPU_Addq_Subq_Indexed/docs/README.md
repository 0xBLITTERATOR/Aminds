# R0238 — Release-Specific Documentation

R0238 introduces **no new ADR**. The dispatch mechanism (ADR-0007) is
untouched: two more rows. The brief-extension-word decode and
three-term effective-address computation inside each handler body
reuses `handle_eor_l_dn_ix`'s own R0219 shape directly (re-derived,
not called as a shared function) — instruction semantics (documented
in `specs/addq_subq_ix_semantics.md`), not a dispatch-mechanism or
module-boundary change.

## Why Indexed's own extension word was re-derived, not assumed from Displacement's own shape

Displacement's own extension word (R0236) is a single 16-bit signed
field. It would have been a mistake to assume Indexed's own extension
word follows the same simple shape merely because it is "the next
`<ea>` mode in the same family" — instead, `handle_eor_l_dn_ix`'s own
actual R0219 source was checked directly, revealing a genuinely more
complex three-field packing (register-file selector, register-number
selector, size selector) plus only an 8-bit displacement rather than
16. None of these facts could have been safely assumed from
Displacement's own simpler precedent.

## Why the fallible-operation count needed re-confirming despite the greater complexity

It would have been reasonable to guess that Indexed's own more complex
address computation might introduce a new fallible operation (for
instance, if the index register's own value needed a separate Memory
read). Direct inspection confirmed this is not the case: the index
value comes from a CPU register (`cpu->d[]` or `read_address_register`),
never from Memory, so the fallible-operation count stays at exactly
three, unchanged from Displacement's own R0236 finding. This is a
genuinely interesting negative result worth recording explicitly,
not simply assumed by "it worked for Displacement so it'll work here."

## Why the address-collision lesson was pre-applied here too

Continuing R0235's own, R0236's own, and R0237's own proactive
discipline, every test address in this Release was pre-planned into
separated ranges before any test was written, resulting in zero
test-authoring bugs.

See `specs/addq_subq_ix_semantics.md` for the full instruction-
semantics treatment.
