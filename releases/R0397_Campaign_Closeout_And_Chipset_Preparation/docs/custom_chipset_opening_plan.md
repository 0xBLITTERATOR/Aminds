# Custom Chipset — What Is Already In Hand

**This document does not open the milestone.** Opening is a Roadmap
decision and Francesco's alone. This records what exists, so that
opening is a decision rather than a research project.

Order, from the campaign brief's §6: **CIA A, CIA B, Agnus, Paula,
Denise.**

## Already built, waiting to be used

- **The fixed DMA slot grid** (R0395). AHRM Figure 6-9's allocation as
  checked data: 27 fixed slots per line, none of them CPU-eligible.
  F-13 resolved, H-5 answered, H-M8 registered for disk's three-of-four.
  It is **data, not arbitration** — Agnus builds the arbiter on top.
- **The bus trace instrument** (R0396). Per-cycle records with
  instruction boundaries in the stream, and a comparison mode that
  names the first differing field. Off by default. It is how DMA
  contention gets observed rather than argued.
- **Machine profiles** (R0394). PAL and NTSC both composable, and a
  machine can be asked which it is. Agnus is the first component that
  needs the answer.

## Per-component notes, from the existing record

### CIA A, CIA B — first

- **H-M4 is theirs.** The CIA pages are `UNCONDITIONED` on the bus
  until an E-clock model exists (R0356, ADR-0016 Decision 3). That
  debt discharges here and nowhere earlier.
- **H-6 is adjacent**: the autovectored interrupt-acknowledge duration
  and the E-clock phase convention, still unconsulted in the M68000
  User's Manual Appendix B. Whatever the CIA release concludes about
  the E clock, H-6 should be revisited in the same breath.
- ADR-0012's autovectored interrupt entry already exists; the CIAs are
  what will actually drive it.

### Agnus

- Consumes the slot grid, and turns fixed allocation into arbitration —
  including the case the grid deliberately does not model: *a device
  that does not request its slot leaves it open for others.*
- **Bitplane DMA is deliberately absent from the grid** because its
  slots are conditional on the display window, `DDFSTRT`/`DDFSTOP` and
  resolution. That is Agnus's first real piece of work.
- Consumes the machine profile for line and field structure.
- **H-1** (which NTSC lines are long) and **H-5**'s remaining context
  live here.

### Paula

- Audio's four slots per line are already in the grid at `$11`–`$17`,
  channels 0–3 in order.
- Disk's three slots sit under **convention H-M8**, which says the three
  lowest of four odd positions and admits it is a convention. The disk
  release is one of its two triggers.

### Denise

- Last, and the least constrained by anything this campaign built.

## The instrument that should be used first

**The bus trace, on the CIA release.** Every DMA-contention question
the chipset raises is exactly the shape H-2 and H-3 are conventions
about, and R0396 exists so those get settled by evidence instead of
inheriting a convention into a second subsystem.
