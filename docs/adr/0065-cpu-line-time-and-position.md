# ADR-0065 — The 68000's line: its time, its estimated position, its debt, and ε

- **Status:** **PROPOSED 2026-10-01** (Scanline Skeleton milestone, R0516
  Gate 0, decision 3 of 7). **Blind Gate 2 attempt 1 (2026-10-01): FAIL** — eight blocking
  findings, all accepted, recorded with their dispositions in
  `releases/R0516_Skeleton_Gate0/docs/gate2_blind_review_1.md`; revision 2
  follows, after Francesco's erratum on §17.3 (finding B7). Then a second
  blind Gate 2 and his ratification (§6.3). Implements Manifest v2.0 §17.3 (the budget's unit,
  the estimated position), §20.3 (debt) and §20.4.
- **Scope:** the new machine's CPU process. The MC68000's instruction
  semantics and its own instruction timing (the Reference's, validated
  through the CPU milestone and R0425's prefetch model) are **kept**;
  only the bus coupling changes.

## Context

In the Reference every CPU bus cycle waits on the arbiter, so the CPU's
position in the line is exact and its writes land where the hardware's
would. In the new machine the CPU runs its line against a budget
(ADR-0064 D4); its writes need a position for the merge and for Denise,
and the Oracle needs the error of that position stated as ε.

## Decisions

### D1 — Line time is the CPU's own clock, charged by the Reference's instruction timing

The CPU keeps its cycle counts per instruction (bus cycles and internal
cycles as the MC68000 Programmer's Reference and the Reference's tables
give them). Its line time runs from 0 to 454 CPU clocks (227 colour
clocks × 2; 456 on the long line). Each instruction's cycles are charged
as it executes; the CPU's **estimated position** at any moment is
`line_time / 2` in colour clocks.

### D2 — A chip access is charged to an opportunity, which positions it

A chip-RAM or custom-register access (an **arbitrated** access, ADR-0015's
class, kept as a classification) takes the **next unused opportunity at or
after the CPU's current estimated position** in the line's plan (ADR-0064
D4); the access's position *is* that opportunity's position, and the
CPU's line time advances to it if it was behind (the hardware's wait).
ROM, CIA (on the E clock, kept exactly: ADR-0024's ESYNC arithmetic is a
closed-form duration, allowed by §17.3) and internal cycles charge time
only. A write's event (ADR-0063 D2) carries the opportunity's position; a
read of chip RAM reads the CPU's view (published image plus its own log
plus the Copper's writes at or before that position).

### D3 — When the budget ends: stall and debt

If an access finds no opportunity left in the line, the CPU stalls to the
line's end: the access is served at the **first opportunity of the next
line**, and the instruction in flight is carried as **debt** — its
remaining cycles are charged at the start of the next line before any new
instruction (§20.3: an instruction that straddles the line completes and
its overrun carries; unspent budget does not). Debt is deterministic
because the budget is.

### D4 — The CPU's reads of the beam

`VHPOSR`/`VPOSR` return the line number and **the estimated position**
(D1) — the same value the CPU's own writes carry at that moment (§17.3).
Software that polls the beam sees a monotone position within the line
and the exact line number; software that measures time by the beam
across lines is exact to the line.

### D5 — ε, derived and stated

The estimated position differs from the hardware's by the accumulated
difference between *where the hardware would have granted each chip
access* and *where the budget granted it*. Within a line that difference
is bounded by the span between consecutive opportunities, at most the
longest run of taken slots in the plan — on a 4-plane lores line, 4
colour clocks; under a nasty blit, up to the blit's share; **never more
than the line**, because the budget is exhausted at the line's end and
the position saturates. Across lines the error does **not** accumulate
in time: every line starts at position 0 and the line count is exact; it
accumulates only through *debt*, which shifts which instruction starts a
line, not when the line starts. Hence: **ε for the Progress rule is 0 at
the frame scale** — a frame-locked title's stage starts on the field its
VBLANK counter says, in both machines, unless the title's own software
drops or gains a step through a handler whose duration crosses a field
boundary because of in-line displacement; that is the one path by which
a stage can move by a field, and its bound is **one field per stage
boundary that a handler straddles**, not a ratio of stage length. The
Oracle's `ceil(ε·L)` therefore takes **ε = 0 with a per-stage allowance of
1 field** when the title's own trace shows a handler crossing the field
boundary at that stage — a form the Oracle's R0515 parameter does not yet
have (it has only ε·L); **the Oracle gains a per-stage allowance file**
in this milestone's first Oracle-facing release. And the frame rule's
per-event `bound` (ADR-0063 D6) is **1 line**: a CPU write's display effect
can land one row later than the hardware's when the estimate places it
past the line's fetch, never earlier and never further.

## Alternatives

- **A fixed share of the line for the CPU** (a cycle count, no
  positions). Rejected: no position for writes.
- **Let the CPU take opportunities in the past** (an access earlier than
  its estimated position, when the plan has one free). Rejected: positions
  would go backwards within the CPU's own program order, breaking the
  merge's "within one source by program order".
- **ε as a global ratio of stage length.** Rejected by D5's analysis: the
  error is bounded per line and does not accumulate in time; a ratio would
  be a number without a mechanism — the Roadmap's "number that makes a
  test pass".

## Consequences

- The CPU's accessors (`am_bus_cpu_cycle` and the memory sextet's
  arbitrated path) are the whole surface of change in `am_cpu.c`'s 619
  bus-coupled sites; the instruction tables are untouched.
- R0425's prefetch model is kept as timing; its *bus* cycles become
  charged opportunities like any other.
- The Oracle's Progress rule gains a per-stage allowance (D5); R0515's
  `ε·L` form stays available for a machine that states a ratio.

## Residuals and decisions for Francesco

- **R-SK4** The CIA on the E clock inside the CPU's process assumes the
  CIAs' only writer within a line is the CPU (the chipset's `TOD` and the
  keyboard's `SP` arrive at the barrier) — confirmed at Gate 1 against
  ADR-0022/0024; if a same-line path exists, it is positioned.
- **Decision for Francesco:** ratify D1–D5; D5's ε is the one derivation
  he is asked to read, because the Oracle's acceptance rests on it.
