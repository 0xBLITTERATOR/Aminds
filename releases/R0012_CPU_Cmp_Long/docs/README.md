# R0012 — Release-Specific Documentation

R0012 introduces **no new ADR** — the 7th consecutive Release reaching
this determination (after R0006, R0007, R0008, R0009, R0010, R0011),
each reasoned fresh against Manifest §7.5's actual bar rather than
assumed from precedent.

The dispatch mechanism (ADR-0007) is untouched: one more row,
mechanically the same "N+1th row" every Release since R0005 has added.
The genuinely new fact this Release introduces — a handler that
computes a result and never stores it anywhere — is a data-flow/
instruction-semantics detail (`specs/cmp_semantics.md`), the same
category as "MOVE never sign-extends its stored value, EXT always
does" (R0007/R0009): it changes what the handler *does with* a
computed value, not any existing architectural boundary. `cpu->d[]` is
only ever **read** by `handle_cmp_l_dn_dn` — a narrower interaction
with the register file than every prior handler, not a new kind of
interaction. ADR-0005 (CPU↔Memory direct call) is unaffected — CMP.L
Dn,Dn touches no memory. ADR-0006 (execution stays a CPU-local
primitive) is unaffected. State ownership (Manifest Sec 15.6) is
unaffected — no state is written at all.

## Reused-but-independently-verified V/C formulas

The V/C computation is textually identical to `handle_sub_l_dn_dn`'s
(confirmed directly: "the flags are set as if the source operand were
subtracted from the destination"). This Release deliberately
re-verifies the boundary matrix by hand/script rather than trusting
the inheritance from R0011 — a copy-paste sign error transplanting
SUB.L's formula would be a real, easy, silent mistake given how
similar the two handler bodies are. See `specs/cmp_semantics.md`.

## No shared helper with SUB.L

Despite the V/C formulas being identical, `handle_sub_l_dn_dn` and
`handle_cmp_l_dn_dn` differ in what they do with the result (store +
set X, vs. discard + leave X alone). Extracting a shared "compute
flags" helper would only save ~2 lines at the cost of a branch
parameter — not clearly better than the current duplication, per the
same "no premature abstraction" reasoning R0010/R0011's `docs/README.md`
already established for ADD.L/SUB.L's own non-shared helper.

See `specs/cmp_semantics.md` for the full instruction-semantics
treatment, including the two distinct non-hazard reasons (CMPA vs.
CMPM — genuinely different arguments, not the same one restated) and
the same-register degenerate case contrasted explicitly against
SUB.L's own (`D3,D3` always writes zero for SUB.L; modifies nothing at
all for CMP.L).
