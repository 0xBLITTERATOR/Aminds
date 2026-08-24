# R0360 — Release-Specific Documentation

## What the first real binary found

Twenty-three distinct opcodes the milestone had never decoded, in code
that no hand-written test program would have produced. The pattern is
worth stating plainly, because it is the reason this Release exists:

The CPU Architecture milestone built MOVE as {every source → Dn} plus
{Dn → every destination}. That is the shape a *human* writes tests in:
one addressing mode at a time, against a data register. A *compiler*
writes the other quadrant — it pushes constants and pointers with
`MOVE.L #imm,-(SP)` and `MOVE.L An,-(SP)`, reads pointers into data
registers with `MOVE.L An,Dn`, compares them with `CMP.L An,Dn`. Those
forms are neither exotic nor rare; they are the everyday vocabulary of
compiled code, and 1,165 dispatch rows of hand-directed coverage had
not touched a single one.

No amount of additional hand-written testing would have found this.
It took one real binary, and it took ten minutes.

## Why the slice is bounded, and why that is not a shortcut

This Release implements the eleven forms the two R0359 binaries
actually contain, at the sizes they contain — not the whole orthogonal
matrix. The Smallest Correct Change principle argues for that; the No
Magic principle demands the remainder be *registered* rather than
quietly left as an unexplained hole, which is what Release Document
Sec 5 does. Unimplemented forms return AM_ERROR_OPCODE_NOT_IMPLEMENTED
— a disclosed absence, never a wrong execution. The next real binary
will surface its own slice the same way, and if Francesco prefers a
systematic completion campaign (the shape the timing batches B1–B17
used), the registration is where that decision attaches.

## The measured cross-check

Eight of the eleven forms are visible to the `--wrap` access-count
instrument, and all eight are MATCH rows: the bus cycles the handlers
really perform equal the cells transcribed from the User's Manual, to
the cycle, with no exception-list entry. Hand transcription of timing
tables is exactly where silent errors live, so having the machine
measure them back is the check that matters.

## An expiry honoured for the fourth time

Seventeen tests asserted that the An-direct source shape was rejected.
They were regression tests for mask discipline — the fact they prove
(each family's mask excludes source mode 001) is permanent; the
consequence they observed (therefore it is rejected) expired the
moment this Release implemented the form. Rewritten to the positive
form, comment trail kept: the R0345 precedent, still holding.
