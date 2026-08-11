# R0035 — Release-Specific Documentation

R0035 introduces **no new ADR** — the 30th consecutive Release
reaching this determination (after R0006 through R0034), reasoned
fresh against Manifest §7.5's actual bar despite implementing a real
hardware exception whose own arc (identify → defer → defer again →
implement, this time with a deliberately fresh helper) spans three
Releases (R0033, R0034, R0035), directly mirroring postincrement's own
R0029→R0030→R0031 arc.

## Why implementing the A7 byte-size predecrement exception still
doesn't need a new ADR

Both candidate architectural boundaries, examined explicitly:

1. **CPU-to-Memory interaction (ADR-0005).** Unaffected - the A7
   exception lives entirely in how much to decrement a CPU-internal
   register by.
2. **The opcode dispatch table (ADR-0007).** Two more rows, decoded
   the same way every prior row has been.

Neither boundary moves. The A7 exception is instruction semantics, not
a new subsystem relationship.

## Making good on a precedent, not just stating it

R0033's own documentation established a precedent: don't reuse a
helper across two mechanisms just because their computed VALUES
happen to coincide. This Release is where that precedent is actually
exercised under real pressure - `predecrement_byte_amount` and
`postincrement_byte_amount` compute IDENTICAL values for every input,
which makes the temptation to just call the existing function
(or `#define` an alias) genuinely present, not hypothetical. This
Release's own Gate 4 work included a direct textual check confirming
`predecrement_byte_amount` is NOT a wrapper or alias - a concrete
verification that the precedent was honored in the actual
implementation, not merely repeated in a comment.

## A fourth data point for the "first vs. mirror" pattern, with a
twist

R0030/R0032/R0034 each confirmed that the Release completing an
addressing mode's own read/write matrix typically needs no new
mechanism. R0035 is different in kind: it is NOT a matrix-completing
Release (predecrement's own write-side byte/word still remains, R0036
or later) - it is the byte/word SECOND WAVE of an already-started
mechanism, the same shape R0027 and R0031 each had. Consistent with
those two precedents, this Release DOES introduce new machinery (the
A7 exception helper) precisely because it is the first byte-sized
Release in its own family - matching the pattern that "first byte-
sized" Releases introduce new machinery even when "long-only" and
"matrix-completing" Releases typically do not.

See `specs/move_pd_dn_semantics_bw.md` for the full instruction-
semantics treatment, including the encoding derivation and the
explicit contrast-based test design proving the exception applies to
exactly the right register at exactly the right width.
