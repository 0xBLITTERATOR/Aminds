# R0353 — Bare-Metal Target Validation: Not Applicable

R0353 completes `am_machine_step`'s three-clause definition: the
boundary interrupt poll, the exception-processing step, and the STOP
state. It is entirely host-side machine-model work. `src/hal/**` and
`src/bootstrap/**` are at zero diff, no HAL boundary is crossed, no
platform service is used, and nothing added here depends on any property
of the host or of the eventual target beyond C17 itself. `src/machine/`
remains free of dynamic allocation, so nothing here changes what the
freestanding target can build.

There is nothing to validate on physical Raspberry Pi 4 hardware for
this Release.

**What this Release hands forward to eventual target work**, recorded
rather than assumed away:

- **A real interrupt source will be the first thing that makes this
  code observable from outside the model.** `am_chipset_t::ipl` is
  driven by tests today; Paula drives it for real in the Custom Chipset
  milestone, and INTENA/INTREQ are a second, independent masking layer
  upstream of the SR mask this Release gates on. Nothing about that is
  platform work either — but it is the point at which an interrupt
  becomes something a running program can cause, which is a
  precondition for any hardware-level observation of it.
- **A halted CPU still consumes machine time**, one CCK per step. A
  future platform pacer aligning machine time with a host tick must
  therefore keep pacing a stopped machine — which is correct (the beam
  does not stop when the 68000 does), and is the kind of thing that is
  easy to get wrong once by treating "CPU idle" as "nothing to do". The
  pacer is platform-layer by ADR-0013's own Consequences, does not
  exist, and is not this Release's business.
- **H-6 is open and is a hardware-observable question.** The Amiga's
  autovectored acknowledge is VPA/E-clock-synchronised, and X-C7
  publishes Table 8-14's printed figure with that assumption disclosed
  rather than corrected. Bus-trace evidence from real hardware — the
  Visual68000-derived track, or an E-clock model built for the CIAs —
  is what would eventually settle it. Recorded here so the open question
  travels with the Release that made a convention of it.

This folder exists only to keep the Standard Release Directory Structure
(Manifest Sec 30.2) consistent across every Release.
