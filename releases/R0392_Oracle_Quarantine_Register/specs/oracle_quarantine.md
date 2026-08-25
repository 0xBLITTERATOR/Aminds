# Specification — Quarantining an Oracle

## S-1 — An oracle's disclosed bug is quarantined, never chased

When a reference corpus's own documentation states that its figure for
a form is wrong, comparing against that figure measures the oracle's
bug. The comparison is excluded, the exclusion is counted, and the
justification quotes the disclosure.

This is not a licence to dismiss inconvenient divergences. The bar is a
**written disclosure by the oracle's own authors**, not a judgement that
the oracle looks wrong.

## S-2 — R0370's quarantine discipline applies unchanged

Written justification; **printed every run**; **removed if it never
fires**.

An oracle quarantine is the mirror of this project's own quarantines
and gets no weaker treatment for pointing outward.

## S-3 — Normative: quarantine what fires, and only what fires

The corpus README disclaims TAS *and* TRAPV. TRAPV measures 2,500/2,500
on all five dimensions, so no TRAPV entry exists — S-2's third rule
forbids writing an entry that would never fire, and that rule binds at
authoring time, not only at review time.

Equally, `TAS Dn` is excluded from the quarantine though it shares the
mnemonic: it agrees 392/392, and the disclaimer is about
read-modify-write timing that a register destination never performs.
**Quarantine the form the disclosure actually covers, not the whole
mnemonic.**

## S-4 — Entries name the encoding the model itself uses

Each entry carries the mask and match of the model's own dispatch row
for that form. A reader checks the register against the dispatch table
line by line; nobody has to decode a compressed mask to learn which
forms are excluded.
