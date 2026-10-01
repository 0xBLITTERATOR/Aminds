# ADR-0065 — The 68000's line: its time, its estimated position, its debt, its interrupts, and ε

- **Status:** **PROPOSED, revision 3 (2026-10-02)** — Scanline Skeleton
  milestone, R0516 Gate 0, decision 3 of 7. Revision 1 FAILED its blind
  Gate 2 (B1, B2, B8, C5); revision 2 FAILED attempt 2 (BL2, BL3, C-b, C-e,
  C-g, C-h and minors — `releases/R0516_Skeleton_Gate0/docs/gate2_blind_review_2.md`),
  all applied here. Awaiting a third blind Gate 2 and Francesco's
  ratification (§6.3). Implements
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

### D3 — When the budget ends: stall and debt, specified (findings C5, C-g)

Two straddles. **(a)** An access finds no opportunity left in the line:
the instruction is suspended with that access pending; at the next line
**first** the pending access is served at the line's first opportunity and
charged there (its own two colour clocks are *not* in the debt), **then**
the instruction's remaining cycles — the debt — are charged, **then** new
instructions begin. **(b)** An instruction's internal, ROM or CIA cycles
run past the line's 454 clocks with no chip access pending (§20.3's main
case): the instruction completes in the line's time accounting, and the
overrun — the clocks past 454 — is the debt charged at the start of the
next line before any new instruction, so that the next line's estimated
positions start at the overrun, not at 0. Unspent budget never carries.
Debt is deterministic because the budget is.

### D4 — The CPU's view of interrupts and of the registers that report them (findings B8, BL3, C-e)

The CPU samples its interrupt priority level at the instruction boundaries
the MC68000 defines, against a view that includes, at its current
estimated position p: **(a)** raises positioned ≤ p from sources it may
observe — the Copper's raises and the Copper's `INTENA`/`INTREQ` writes of
this line, its own `INTREQ` `SET` writes, the CIAs' timer/TOD/serial raises
(in its own process, exact on the E clock); **(b)** raises it can compute
in closed form from published state — each audio channel's `AUDxIR` at its
sample positions from period and length, the Blitter's `BLIT` at the plan's
completion position, `VERTB` at line 0 position 0 (the Reference's
disclosed first-frame gap kept); **(c)** the disk's and serial port's
raises, positioned at the line's last position, seen at the next line
start; **(d)** its own acknowledges and enable changes immediately. Raises,
acknowledges and enable changes in this view are ordered by the merge's
tie-break, so the level never disagrees with the published `INTREQ` at the
barrier **and**, between barriers, **every CPU read of `INTREQR`, `INTENAR`,
`DMACONR` (its `BBUSY` and `BZERO` bits from the plan's completion
position) and `VPOSR`/`VHPOSR` is served from this same view** (finding
BL3): a handler that reads `INTREQR` sees the bit that raised its level.
The interrupt acknowledge cycle is an ESYNC cycle (ADR-0024 A1), charged
as a closed-form E-clock duration, not as an opportunity; `STOP` wakes at
the position of the first raise in the view at or above its mask, or at
the next line start if none. Exception processing is charged at the
MC68000's cycle counts, its stack and vector accesses as opportunities,
which positions the handler's first write.

### D5 — ε, derived as a formula from the slot tables, measured only to confirm (findings B1, BL2, C-h)

**Where the error comes from.** The CPU's estimated position differs from
the hardware's only through the **opportunities the plan attributes
differently from the arbiter**; a CPU off the chip bus (ROM, CIAs,
internal cycles) runs on time alone and has no error. Per line, the
attributable difference has three terms, each computable from the slot
tables of ADR-0064 for the line's display mode and DMA state:

- **T_blit** (nasty off, blit active): the released slots the virtual
  68000 of ADR-0064 D3 is granted and the real one may not take — at most
  the released **fifth** of the open slots of the line; zero under nasty on
  (the Blitter takes all and the CPU none, in both machines) and zero
  without a blit.
- **T_cop** (only in a line where the CPU writes `COPJMPx`, `COPxLC` or the
  Copper's `DMACON` bits, which the Copper does not see until the barrier,
  §17.6): the Copper's take for the rest of that line — at most half the
  open slots after the write's position.
- **T_fix**: zero — the fixed owners' slots, audio and disk included, are
  exact in the plan (ADR-0064 D1).

With `O` the line's open slots after the fixed owners and the Copper,
**ε_line = (T_blit + T_cop) / O**, and over a span of lines
**ε = Σ(T_blit + T_cop) / ΣO** — the relative difference in opportunities,
hence in CPU chip-bus throughput, hence in estimated time. The numbers,
from the tables: a lores 4-plane line has 227 − 3 − 16 − 80 = 128 open
slots before audio, disk and Copper; under a nasty-off blit **T_blit ≤
128/5 ≈ 26**, so **ε_line ≤ 0.20** in such a line and **ε = 0** in lines
without a blit or a Copper-control write. A span's ε is the fraction of
its lines that carry those terms, times 0.20 (or 0.5 for the Copper
term in its one line). **These are upper bounds, not fits:** they are
computed before any run. The first implementing release writes the
per-title span analysis to `golden/<title>/epsilon.txt` **from the plan
alone** (which lines had a nasty-off blit, which a Copper-control write),
hands that ε to the Oracle's `ε·L`, and then **measures** the real
difference against the Reference's per-slot trace only to confirm
measured ≤ derived — a measurement above the bound is a defect in the
plan, never a new tolerance.

**Resynchronisation points (finding C-h)** are where the CPU's estimated
time is re-anchored to an exact event, resetting the accumulation: a wait
for `VERTB` or a CIA timer interrupt (exact lines/E-clocks), a Copper raise
(exact position), a `VHPOSR`/`VPOSR` read that the program **compares
against a constant** (a beam wait: the loop exits when the exact line is
reached, since the line number is exact), and a `WaitBlit` whose blit
completed in an earlier line. The exporter marks each in its trace. The
**per-event bound** of a CPU display write (ADR-0063 D6) is
`ceil(ε · (lines since the last resynchronisation point))`, and the frame
rule's admitted span is **symmetric** — rows `line−bound−1 .. line+bound`
— because the error runs both ways (finding C-b); **R0513's span is amended
accordingly, as a dependency of this ADR's first implementing release.**

## Alternatives

- **A fixed cycle share without positions** — rejected: no positions.
- **Opportunities in the past** — rejected: program order would run
  backwards within one source.
- **ε = 0 with a per-stage allowance (revision 1)** — rejected by B1.
- **ε measured on the acceptance set (revision 2)** — rejected by BL2: a
  tolerance fitted to the run it judges; the formula above is derived
  first and the measurement only confirms it.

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
