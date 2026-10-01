# ADR-0065 — The 68000's line: its time, its estimated position, its debt, its interrupts, and ε

- **Status:** **PROPOSED, revision 2 (2026-10-02)** — Scanline Skeleton
  milestone, R0516 Gate 0, decision 3 of 7. Revision 1 FAILED its blind
  Gate 2 (findings B1, B2, B8, C5 and minors, all applied here). Awaiting a
  second blind Gate 2 and Francesco's ratification (§6.3). Implements
  Manifest v2.0 §17.3 (the budget's unit, the estimated position, the
  CPU's view of interrupts), §20.3 and §20.4.
- **Scope:** the new machine's CPU process. The MC68000's instruction
  semantics and its own instruction timing (the Reference's, through the
  CPU milestone and R0425's prefetch model) are **kept**; only the bus
  coupling and the interrupt sampling change.

## Decisions

### D1 — Line time is the CPU's own clock, charged by the Reference's instruction timing

The CPU keeps its per-instruction cycle counts. Line time runs 0..454 CPU
clocks (227 colour clocks × 2; PAL only). Each instruction's cycles are
charged as it executes; the **estimated position** is `line_time / 2` in
colour clocks.

### D2 — A chip access is charged to an opportunity, which positions it

An arbitrated access (chip RAM, custom registers) takes the **next unused
opportunity at or after the current estimated position** (ADR-0064 D4);
the access's position is that opportunity's; line time advances to it if
behind. ROM, CIA (on the E clock, ADR-0024's ESYNC arithmetic kept as a
closed-form duration) and internal cycles charge time only. A write's
event carries the opportunity's position; a `VHPOSR`/`VPOSR` read returns
the position **of its own opportunity** (after it is charged) and the exact
line number (minor of revision 1 settled).

### D3 — When the budget ends: stall and debt, specified (finding C5)

If an access finds no opportunity left in the line, the instruction is
suspended with that access pending; at the next line **first** the pending
access is served at the line's first opportunity and charged there (its
own two colour clocks are *not* in the debt), **then** the instruction's
remaining cycles — the debt — are charged, **then** new instructions
begin. Unspent budget never carries. Debt is deterministic because the
budget is.

### D4 — The CPU's view of interrupts within the line (finding B8)

The CPU samples its interrupt priority level at the instruction boundaries
the MC68000 defines, against a view that includes, at its current
estimated position p: **(a)** raises positioned ≤ p from sources it may
observe — the Copper's raises of this line, its own `INTREQ` `SET` writes,
the CIAs' timer/TOD/serial raises (in its own process, exact on the E
clock); **(b)** raises it can compute in closed form from published state
— each audio channel's `AUDxIR` at its sample positions from period and
length, the Blitter's `BLIT` at the plan's completion position, `VERTB` at
line 0 position 0, the Copper's `COPER` at its MOVE position; **(c)** the
disk's and serial port's raises, positioned at the line's last position,
hence seen at the next line start; **(d)** its own acknowledges
immediately. Raises and acknowledges in this view are ordered by the
merge's tie-break, so the CPU's level never disagrees with the published
`INTREQ`. Exception processing is charged at the MC68000's cycle counts,
its stack and vector accesses as opportunities like any other, which
positions the handler's first write.

### D5 — ε, derived from the mechanism and measured before it is stated (finding B1)

The estimated position differs from the hardware's by the difference in
**CPU throughput** between the budget and the hardware: within a line the
budget grants opportunities at the same positions as the hardware's
arbiter *only* when the Copper's and the Blitter's demand in the line
equals what the plan assumed; otherwise the CPU runs **ahead or behind**,
and the difference **accumulates** over any open-loop stretch — a handler,
a decrunch, MFM decoding — until the software resynchronises on the beam
(`VHPOSR`), on an interrupt (`VERTB`, a CIA timer) or on a device wait
(`WaitBlit`). Hence: **ε is the worst relative throughput difference per
open-loop span**, bounded above analytically by the largest fraction of a
line the plan can misattribute (the Blitter's assumed-demand share under
nasty off, ADR-0064 D3, is the dominant term; the fixed owners contribute
nothing, the Copper nothing) and **measured** against the Reference's
per-slot traces on the three titles at the first implementing release:
the measured value, with its derivation, is written into
`golden/<title>/epsilon.txt` and given to the Oracle's `ε·L` (R0515's form,
kept). **The per-event bound** of a CPU display write (ADR-0063 D6) is the
error accumulated since the CPU's last resynchronisation point, in lines:
`ceil(ε · (time since resync) / line)` — one line for any span under
`1/ε` lines, which the first release measures to be the common case; the
previous revision's "never earlier" is withdrawn.

## Alternatives

- **A fixed cycle share without positions** — rejected: no positions.
- **Opportunities in the past** — rejected: program order would run
  backwards within one source.
- **ε = 0 with a per-stage allowance (revision 1)** — rejected by finding
  B1: the error accumulates in open-loop stretches; an additive constant is
  not §17.8's "bounded relative to the stage's length".

## Consequences

- The CPU's accessors are the surface of change in `am_cpu.c`'s 619
  bus-coupled sites; instruction tables untouched; R0425's prefetch kept
  as timing with its bus cycles as opportunities.
- ε is a measured number per title with a derivation on record; a release
  that changes the budget re-measures it.

## Residuals and decisions for Francesco

- **R-SK4** The CIAs' only in-line writer is the CPU (the chipset's TOD
  and the keyboard's `SP` arrive at the barrier) — confirmed at Gate 1
  against ADR-0022/0024.
- **Decision for Francesco:** ratify D1–D5; D5's ε is the derivation he is
  asked to read, because the Oracle's acceptance rests on it.
