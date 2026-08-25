# Specification — The Bus Trace Instrument

## S-1 — Off by default, and off means untouched

`am_bus_init` leaves the hook NULL. A machine that has not been asked to
trace does no trace work and takes no trace branch beyond one predicted
NULL test.

The evidence that this holds is that every suite written before the
instrument existed passes unchanged.

## S-2 — Storage is the caller's

No allocation, ever. A trace with nowhere to write — NULL storage or
zero capacity — is **refused at attach**, never accepted and then
silently dropping everything.

An attach zeroes `count` and `dropped`, so it always begins a fresh
trace; a half-full buffer continuing from a previous run would make a
comparison meaningless.

## S-3 — A dropped record is counted, and poisons a comparison

R0387 S-5 applied to a new instrument at birth. `dropped` is part of the
trace struct, and `am_bus_trace_compare` reports an incomplete trace as
**diverging at its drop point** rather than comparing it against its own
prefix and calling it identical.

## S-4 — The record is byte-comparable by construction

Exactly 24 bytes, no implicit padding, `reserved` always zero. Two
traces can therefore be `memcmp`'d and the answer means something.
Asserted by test, not assumed from the field list.

## S-5 — A divergence report names the field

An index alone is not actionable. `compare` returns the first differing
record's index **and** which part of it differed, checked in the order a
reader wants: what kind of event, then where, then when, then how long
it waited.

## S-6 — Waits belong to the grant that suffered them

Not one record per denied CCK. The denial count is the quantity H-3
adopts a convention for, so it is recorded against the grant, and the
trace stays one record per bus cycle — the unit a reference trace
speaks in.

## S-7 — Instruction boundaries are events, not metadata

They live in the same stream, so a divergence can be located to an
instruction rather than only to a cycle number.

## S-8 — Normative: one definition of the parity rule

`AM_SLOT_CPU_ELIGIBLE`. A predicate evaluated inside the machine's
hottest loop is a macro, not a cross-module call. Nothing may spell
`(cck & 1) == 0` locally again — R0395 made that claim and R0396 made
it true.
