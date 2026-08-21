# R0241 — Release-Specific Documentation

R0241 introduces **no new ADR**. The dispatch mechanism (ADR-0007) is
untouched: seven more rows. Each handler body reuses an already-proven
per-submode address-computation formula directly (re-derived, not
called as a shared function) — instruction semantics (documented in
`specs/lea_semantics.md`), not a dispatch-mechanism or module-boundary
change.

## Why LEA was scoped as its own isolated Release, batched across submodes

Per Francesco's CPU Architecture Release Optimization Protocol, LEA
qualifies as "new architecture" (a genuinely new instruction shape:
zero CCR effect, no destination Memory access, the first mechanism in
this project's own history with a guaranteed-success decode path at
its AI submode) and so was kept as its own isolated Release rather
than folded into a larger batch with an unrelated instruction family.
Within that isolation, its own seven addressing submodes were batched
together, since none of them introduce new addressing-mode machinery -
every one reuses a formula already proven at R0230/R0236/R0238/R0240
or MOVE's own R0053/R0055. This is the protocol's own "isolate new
architecture, batch proven submodes within it" principle applied for
the first time to a brand-new mnemonic rather than to a mechanism
extension of an existing one (as R0240 was for ADDQ/SUBQ).

## Why the CCR-untouched proof needed a dedicated test, not just code inspection

Every prior instruction in this project's own history touched at
least N/Z. It would have been easy to trust that LEA's handler bodies
simply never write `cpu->sr` by reading the code, without a positive
test proving it. Instead, a dedicated test poisons the ENTIRE SR
(`0xFFFF`, every flag and every system bit) before execution and
confirms it is bit-for-bit unchanged afterward - a genuinely different
verification shape from every prior "V and C cleared"/"N and Z
computed" test this project has written, since here the assertion is
that NOTHING changes at all.

See `specs/lea_semantics.md` for the full instruction-semantics
treatment.
