# R0396 — Documentation

## No new ADR

The instrument adds no mechanism to the machine model: one nullable
pointer, one predicted branch, and three functions that read or write
caller-owned memory. ADR-0015's bus stays as it is.

## What this unblocks

**H-2, H-3, H-6, H-7** each read "event-accurate until bus-trace
evidence exists". This is that evidence path. None of them is settled
by this release - the instrument exists, the evidence gathering is its
own work.

It is also the substrate for the Visual68000-derived cycle-exact
validation track: comparing a run against a reference trace is what
`am_bus_trace_compare` does.
