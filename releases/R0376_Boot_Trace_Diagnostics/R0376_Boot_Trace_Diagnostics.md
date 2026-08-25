# R0376 — Boot Trace Diagnostics

**Status:** **SATISFIED BY R0374. Identifier retired, never reused
(Manifest §10.1).**
**Date:** 2026-08-25 — **Code delivered here:** none.

## Why this release has no content

The campaign brief §1 lists R0376 as *"Adds per-stage UART markers for
self-diagnosis and failure localization during R0374 and R0375
validation."*

**That work is already done, and the brief itself is why.** Its §4 —
*"R0374: The boot trace for self-diagnosis"* — states that the trace is
*"a deliverable, not a convenience"* **of R0374**, lists the eight
stages, and requires the diagnosis table in R0374's validation report.
§3.5 lists it again among R0374's deliverables.

So §1 and §4 assign the same work to two different releases. §4 is the
detailed one and it is the one that was implemented.

## What was delivered, and where

In R0374, and **validated on hardware on 25/08/2026**:

- Eight boot-stage markers over UART0, with marker 4 placed immediately
  after the MMU enable so that it is the first output produced through
  the new memory attributes.
- The diagnosis table in `releases/R0374_Target_Configuration/target/
  validation_report.md` §5, with a first action for every point at which
  the output could stop.
- The named consequence that `AM_ERROR_ALREADY_INITIALIZED` from
  `am_machine_init` **means the `.bss` clear failed** — the subtlest
  failure available in that release, which the program now explains in
  its own output when it happens.

R0375 used the same mechanism and added its own diagnosis table.

## Why it was not opened anyway

Opening a release whose entire content is markers that already exist,
already work, and have already been exercised on hardware would be
machinery without a case (Manifest §7.2) and scope creep of exactly the
kind the brief's own §8 forbids. Recording the disposition costs one
document; performing it twice costs a release.

**If Francesco wants the trace formalised as its own release regardless,
say so and it will be opened** — this is a judgement recorded openly, not
a decision taken quietly.
