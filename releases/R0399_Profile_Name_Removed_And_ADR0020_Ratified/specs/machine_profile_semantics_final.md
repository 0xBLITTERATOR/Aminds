# Specification — Machine Profiles (final form)

**Supersedes R0398's amended S-2, which itself superseded R0394's.**
Both are frozen and stand as history (§11.2).

## S-2 (final) — A profile carries exactly what it controls. No exception.

A field that describes without controlling is a second source of truth.

R0394 stated this rule and broke it in the same release, shipping a
`name` field that controlled nothing. R0398 repaired it by carving out
one field for Manifest §15.3's identity question. **Francesco chose the
cleaner repair: R0399 removes the field, and the rule stands with no
carve-out.**

That matters more than the field did. The review's closing argument was
that the danger is not `name` itself but `name` as **precedent** — a
member shipped under a rule saying members must control something. A
carve-out, however tightly worded, is still something a later field can
point at. Nothing points at anything now.

## S-12 — Identity is the profile object, not data inside it

Manifest §15.3 asks *"What real computer configuration did this
represent?"* The answer is **which profile a machine points at**.
`am_machine_profile_a500_pal` and `am_machine_profile_a500_ntsc` are
each named for the machine they describe.

This is why removing `name` left §15.3 answered rather than unanswered,
and it is the reason the removal was available as a repair at all.

A future release wanting a human-readable name must show what it
controls, or add an accessor that derives it from the profile's
identity — not a stored field.
