# R0339 — Release-Specific Documentation

R0339 is batch B8's own second slice, Table 8-6's "NBCD" row — the
simplest remaining option after R0338's own CLR/NEG/NEGX/NOT slice, as
that Release's own closing section predicted.

## A quiet Release, deliberately

Every prior Release in this campaign that reused an established
composition shape still ran the full verification sequence — two
independent transcription paths, direct handler inspection, an
exhaustive or sampled cross-check — even when the shape itself held no
surprises. NBCD is a case where that discipline paid off in the
ordinary way: nothing needed correcting. The composition formula
matched on the first attempt, the register-form naming convention
carried over exactly from R0338, and neither of the two pre-existing
"still un-attached form" tests needed touching (NBCD was never used as
their own placeholder opcode — TST inherited that role at R0338, not
NBCD). This Release's own value is in confirming, not discovering:
proof that R0338's own shape genuinely generalizes to a second
Table 8-6 mnemonic, not just a coincidence of the first one checked.

## What NBCD's own BCD arithmetic does and doesn't affect

NBCD computes a ten's-complement (decimal) subtraction with
extend-flag borrow propagation — genuinely different arithmetic from
CLR's own "write all zero bits" or NOT's own bitwise complement. None
of that difference shows up in this Release's own scope: timing data
tracks bus accesses, not the arithmetic performed between them, and
NBCD's own real read-then-write shape is bit-for-bit identical to
CLR's. This is worth stating plainly because it would be easy to
assume BCD instructions carry some special timing cost from their own
more complex computation — the M68000 does not charge extra cycles for
NBCD's own arithmetic complexity, only for its own bus access pattern,
which happens to be the plainest possible read-modify-write.
