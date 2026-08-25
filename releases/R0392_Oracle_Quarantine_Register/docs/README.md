# R0392 — Documentation

## No new ADR

A reporting change to a host instrument plus a written quarantine. No
mechanism, no CPU state, no model change.

## What was deliberately NOT quarantined

- **TRAPV**, though the corpus README disclaims it alongside TAS: it
  measures 2500/2500 on all five dimensions, so the entry would never
  fire and R0370's rule forbids writing it.
- **TAS Dn**, though it shares the mnemonic: it agrees 392/392, and the
  README's disclaimer is about read-modify-write timing that a register
  destination does not perform.
