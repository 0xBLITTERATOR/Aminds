# Specification — Divide by Zero's Entry Cost, and DIV's Undefined Flags

## S-1 — Vector 5 takes the form's EA time, like vector 6

ADR-0014 Decision 2, unchanged. The central publisher writes Table
8-14's 38(4/3); the handler adds the form's Table 8-1 effective-address
time.

**Both vectors that Table 8-14 marks with "+" are now complete.** No
other Table 8-14 row carries the marker, so this closes the class.

## S-2 — Recover a "+" addend from whatever the form's own cell contains

CHK's no-trap cell is `10 + EA`, so the addend fell out of subtracting
two rows. DIV's is a **starred maximum**, so the addend is recovered
from the documented basic value: `EA = cell - basic`, with `basic` the
Table 8-4 figure (140 / 158).

The general rule: **derive the addend from data the form already
carries; never transcribe a second per-mode EA table.** A second table
is a second chance to mistranscribe the same source (§7.2).

## S-3 — A zero-divide entry publishes EXACT, never MAXIMUM

The starred maximum describes the division. **A division by zero never
performs one.** Only the entry occurs, and Table 8-14's entry row is
not starred, so the published kind is EXACT.

## S-4 — Normative: where no oracle has a case, the tests are the whole net

The reference corpus contains **zero** divide-by-zero cases in either
family — verified by inspecting every case's vector reads, not assumed.

When a release discovers that no oracle covers the behaviour it is
changing, it must **say so in the release document** and cover the
behaviour with hand-written tests spanning the parameter that the
defect turned on. Here that parameter is the EA addend, so a zero-EA
form and a non-zero-EA form are both tested; a `Dn`-only test passes
against a handler that ignores the addend entirely.

## S-5 — DIVU/DIVS `sr` is finished; do not reopen it

Measured against the PRM: **zero divergences on any defined bit, in
either family.** X is never affected. Every non-overflow case agrees
exactly. Every divergence is N and/or Z in an overflow case — the two
bits the manual declares undefined exactly there.

This model leaves N and Z untouched on overflow because no data value
exists to reflect. That is a legal realisation of "undefined"; so is
the corpus's. **The measured `sr` percentages are not defect
measurements**, and moving toward the oracle to raise them is forbidden
by R0367 S-6.
