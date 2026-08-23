# R0347 — Release-Specific Documentation

R0347 closes Table 8-10 with MOVEM, and discharges a quarantine R0326
set nineteen Releases earlier.

## A quarantine that worked exactly as designed

R0326 did something unusual when it wrote its own specification: it
looked at Table 8-10, noticed two MOVEM cells that did not fit their
neighbours, and instead of guessing, **forbade any batch from attaching
them** until either a page image confirmed them or the batch registering
them wrote down a numbered convention. It then wrote the proposed values
it believed correct and left them for whoever arrived.

Nineteen Releases later, that instruction did its job. The batch that
reached MOVEM could not simply transcribe and move on; it had to stop,
read the frozen rule, and settle the question on the record. This is
worth noting because quarantines like that are cheap to write and easy
to quietly ignore later — the mechanism only has value if a future
session actually honours it when it costs something.

**The page image could not be obtained.** That is stated plainly here
and in the Release Document rather than glossed: no page-image
confirmation was performed by this Release, and the check remains
available to Francesco if he wants to close it differently. Sec 8.3
anticipated exactly this and provided the alternative route, which is
what was taken.

## Why the proposed values are right, with numbers

R0326's proposals could have been adopted on trust. They were not.
The instrumented harness measures what this model really does, and at
eight registers the two candidate readings look nothing alike:

| Form (n = 8) | Real reads | Printed value says | Registered value says |
|---|---|---|---|
| MOVEM.L M→R `(An)+` | 18 | 11 | 19 |
| MOVEM.W M→R `(d16,PC)` | 11 | 32 | 12 |

Every other memory-to-register form in the table shows exactly **one**
documented read more than the model performs. The registered values put
these two on that same footing — −1, like their fourteen siblings. The
printed values would make them the only cells in the whole campaign
where the relationship differs in kind, and for `(An)+` would have the
model performing *more* bus cycles than the documented figure. That
direction is not merely unusual; it is impossible under the
simplification that explains every other divergence, because prefetch
makes a documented count **higher** than the real one, never lower.

One detail is worth keeping. At n = 1, printed `4n` and registered
`4+n` both evaluate to 4. A test that exercised a single register count
would have passed under either reading and settled nothing. That is why
every form here is asserted at n = 1, 8 **and** 16 — the coefficient,
not just the value, is what is under test.

## Three quantities that scale, not one

R0343 introduced computed publication: shifts compute `n` while `r`/`w`
stay fixed at `(1/0)`. MOVEM goes further — its read and write counts
scale with the register count too. `MOVEM.L D0-D7,−(A0)` publishes
`72(2/16)`: two reads regardless, sixteen writes because eight long
registers are thirty-two bytes.

No `am_cpu_timing_cell_t` can hold that, so this Release adds a
six-coefficient struct. It is worth being clear about what that is and
is not: a file-local type in `am_cpu.c`, no header change, no new CPU
state, no public API. ADR-0014 Decision 4 names `12+4n` alongside
`6+2n` as a shape it provides for, with `n` supplied by "the handler,
which alone knows it". The struct is that provision's representation,
not an extension of it.

## An extra read that is not S-1, and why that mattered

Reading all four transfer helpers showed each performs exactly one
access per set bit — no more. So every memory-to-register form is one
read short of its documented figure, uniformly.

The tempting move was to reuse `expect_recorded_difference`, the helper
that has asserted every Class P entry since R0326. It fits
mechanically: same shape, same −1, same "documented exceeds real". But
its message names S-1's instruction fetch-ahead as the cause, and that
is not what is happening here. The MC68000's MOVEM memory-to-register
reads one word *beyond the last register transferred* — a behaviour of
the transfer loop itself, unrelated to instruction prefetch.

Using the S-1 helper would have written a false cause into all
thirty-two assertion messages, permanently, in a record meant to be
read years from now. So MOVEM got its own helper and its own disclosed
simplification, S-3, exactly as TAS's bus lock got S-2 at R0340. The
mechanical fit of an existing helper is not evidence that its
explanation applies.

The register-to-memory direction matches exactly at every mode, size
and count — and that contrast is what makes the read-side deficit
credible as a real behaviour rather than an arithmetic slip on this
side of the table.
