# R0362 — Release-Specific Documentation

## The number the manual would have got wrong

The interesting part of this release is three colour clocks wide.

A delay loop of `SUBQ.L #1,Dn` and `BNE` costs, by the User's Manual,
8 + 10 = 18 clock periods = 9 colour clocks per iteration. Calibrate
from that and the two-second delay comes out about 10% short.

The real cost in this machine is **~10.015 CCK**, and both parts of the
excess are things the project built deliberately and then had to
rediscover from the outside: the published cost of an instruction
includes the bus waits it actually incurs (ADR-0013's clause iii), and
a PAL scanline is 227 colour clocks — an odd number — so the even-slot
grid re-phases once per line, which is the finding that came out of the
Machine Timing milestone.

So the constant was fitted against the model rather than derived from
the manual: measure the loop at two points, measure the line-to-line
spacing directly, converge. The result holds to **8 colour clocks in
seven million**, and the residual jitter is not error but structure —
each delay begins at a different point in the scanline and crosses a
different number of line boundaries.

This is a small illustration of a large point: a cycle-accurate model
is only useful if you calibrate against *it*, not against the document
it was built from. The document tells you what an instruction costs;
the machine tells you what it costs *here*, in this phase, on this
line.

## Two seconds of whose time?

The request said "every two seconds", and in a modelled machine that
question has two answers. This release adopted Amiga time — the
machine's own clock — because it is the only reading that is
deterministic, reproducible on any host, and checkable from inside.

That choice has a visible consequence, and the honest thing was to
measure it rather than let it surprise anyone: **this host runs the
model at 0.469× real Amiga speed**, so watching the program you see a
line every ~4.3 seconds, not every 2.

Real-time pacing was considered and rejected, for a reason worth
recording: pacing can only slow down a model that runs *too fast*. This
one runs slower than the hardware it models, so a pacing mechanism
would be machinery that never acts — exactly the kind of thing §7.2
exists to keep out.

Wanting two seconds of *wall clock* is a legitimate but different
program: the delay would be calibrated to ~0.94 s of Amiga time and
would need re-calibrating on every host it ran on. That is a decision,
not a defect, and it is Francesco's to make.

## What this test covers that nothing else did

Every existing suite asserts what the machine computes. This one
asserts *when* — nineteen consecutive intervals across 135 million
colour clocks and 27 million instructions. It is the first test in the
project to exercise the master clock at that scale, and the first to
demonstrate that the timing model stays coherent over tens of seconds
of modelled time rather than tens of microseconds.
