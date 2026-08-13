# R0059 — Release-Specific Documentation

R0059 introduces **no new ADR** — the 54th consecutive Release
reaching this determination (after R0006 through R0058), reasoned
fresh against Manifest §7.5's actual bar despite being the first
Release to combine an already-proven addressing mechanism with a
DIFFERENT mnemonic than the one that originally proved it.

## Why crossing a mnemonic boundary still doesn't need a new ADR

Both candidate architectural boundaries, examined explicitly:

1. **CPU-to-Memory interaction (ADR-0005).** Unaffected — this
   Release calls `am_memory_read32`, already existing since R0004,
   called exactly as MOVE's own R0025 already calls it.

2. **The opcode dispatch table (ADR-0007).** Unaffected — one more
   row, decoded the same linear-scan way every prior row has been.

`read_address_register` and `am_memory_read32` were already reused
across every MOVE addressing-mode mechanism (a direction/size
boundary, proven many times over R0025-R0058). This Release proves the
SAME reuse holds across a MNEMONIC boundary — the helpers' own design
was always register-number- and memory-address-agnostic, never
tied to MOVE's own semantics specifically. Combining them with a
DIFFERENT mnemonic's own CCR formula (ADD's, not MOVE's copy
semantics) is a data-flow-level composition of two independently-
proven pieces, not a new subsystem relationship or dispatch shape.

## The genuinely new question this Release answers: does a CCR
formula care where its operand came from?

R0010's own ADD.L Dn,Dn CCR formula was proven for two REGISTER
operands. This Release confirms — via a full four-quadrant V/C
boundary matrix, not assumed — that the identical formula produces
identical results when one operand is Memory-sourced instead. The
arithmetic itself (`a + b`, carry/overflow bit tricks) only ever
touches two `uint32_t` values; it has no way to know or care where
either one came from. This is the foundational finding the milestone's
own new phase (non-MOVE `<ea>` support) depends on: every future
mnemonic's own CCR formula should compose with a Memory-sourced
operand the same way, without needing its own from-scratch proof.

## The sequencing decision behind this Release

See `CPU_MILESTONE_STATE.md` at the repo root for the full reasoning:
build ADD's own COMPLETE addressing-mode matrix before moving to any
other non-MOVE mnemonic, and within ADD, start with the plain Address
Register Indirect mechanism (mirroring MOVE's own R0025 starting
point) since it requires no extension word and no signed arithmetic,
letting this Release isolate the ONE genuinely new question (CCR
composition with a Memory operand) without any address-computation
complexity riding along.

See `specs/add_ai_dn_semantics.md` for the full instruction-semantics
treatment.
