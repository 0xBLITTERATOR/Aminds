# R0323 — Release-Specific Documentation

R0323 introduces **no new ADR** - reuses ADR-0011 unchanged. The
reentrancy question ADR-0011 itself raised was resolved by reading
existing code, not by a new architectural decision.

## Resolving a flagged question by reading the code, not by
## speculating about it

ADR-0011's own Future Implications section named the SP-relative
question explicitly, but did not resolve it - deliberately, since
resolving it required information (whether the trap machinery's own
pushes were themselves checked) that was more efficiently obtained by
reading `am_cpu_raise_exception`/`am_cpu_raise_address_error` directly
than by reasoning abstractly about what "should" happen. This
Release's own Gate 0 did exactly that: read the two functions, found
they were already unwrapped by design, and concluded the 21 sites
could be converted safely with zero new risk. This is the same
discipline this project applies throughout - verify against the
actual code, not against an assumption about what the code probably
does - now applied to answering an architectural question rather than
a narrow factual one.

## A fourth instance of an already-known false-positive shape

R0312's own Gate 0 inventory had already found and hand-excluded three
functions (`handle_bra`, `resolve_dbcc`, `resolve_conditional_branch`)
sharing the "extension word read via a `base` variable, not literal
`cpu->pc`" shape - but those three were never run through the
mechanical conversion script (excluded from every prior batch by
name), so the script's own blind spot for this shape never actually
triggered until `handle_bsr`, which happens to share a name prefix
with an in-scope family. Finding it via a post-conversion call-count
check (comparing actual conversions against a pre-derived expected
count) - rather than via a build failure or a wrong test result -
is the same "verify the mechanical step before trusting it" discipline
R0315's and R0322's own script fixes already established, applied
here to catch a false INCLUSION rather than a false EXCLUSION.

## What "100% complete" means, precisely

With this Release, Address Error's own scope (ADR-0009's own original
naming) is fully closed: instruction-fetch alignment (R0310) and
data-access alignment across every ordinary operand access (R0311-
R0322, the 871-site campaign) AND the SP-relative implicit push/pop
family (R0323, this Release). What remains OUT of this scope,
explicitly and by design, not by oversight: the trap machinery's own
frame-push alignment (a HALT/double-fault question, a genuinely
separate piece of CPU architecture this codebase does not model), and
Interrupts/autovectoring (blocked on the Machine Timing milestone,
per ADR-0009's own original scoping).

## Gate Model Policy

Sonnet throughout, per Concurrent Release Protocol rule 11 - the
reentrancy question was resolved by reading existing, unchanged code,
not by introducing new architecture or CPU state.

See `specs/data_access_alignment_semantics.md` for the full
reentrancy argument and the `handle_bsr` false-positive analysis.
