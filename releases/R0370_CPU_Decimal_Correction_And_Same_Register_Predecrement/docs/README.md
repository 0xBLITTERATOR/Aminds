# R0370 — Documentation

## No new ADR

Reasoned fresh. Two defects were corrected inside existing handlers and
twelve duplicated code paths were replaced by two shared static
functions in the same translation unit. No mechanism was introduced, no
boundary moved, no CPU state created, no dispatch row added or removed.

The MCL68 quarantine is a change to a **test instrument**, specified in
`specs/decimal_correction.md` S-6, which amends R0369's specification
rather than introducing architecture.

## The investigation

The Gate 0 work for this release was empirical rather than documentary,
because the Authorized source is deliberately silent on the question
that mattered. The MC68000 User's Manual defines these instructions only
over BCD operands; every candidate algorithm agrees there. What
separated them was behaviour on non-decimal digits, which was settled
against the R0367 reference corpus and then re-checked against the
manual's definition over the whole defined domain.

That order matters and is recorded so it is not inverted later: **the
manual decided what correct means, and the corpus decided only among
implementations the manual does not distinguish.**
