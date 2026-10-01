# ADR-0065 — The 68000's line: its time, its estimated position, its debt, its interrupts, and ε

- **Status:** **PROPOSED, revision 4 (2026-10-02)** — Scanline Skeleton
  milestone, R0516 Gate 0, decision 3 of 7. Revision 1 FAILED its blind
  Gate 2 (B1, B2, B8, C5); revision 2 FAILED attempt 2 (BL2, BL3, C-b, C-e, C-g, C-h); revision 3
  FAILED attempt 3 (X1, K4–K6, K8 — `gate2_blind_review_3.md`), all
  applied here. Awaiting a fourth blind Gate 2 and Francesco's
  ratification (§6.3). Implements
  Manifest v2.0 §17.3 (the budget's unit, the estimated position, the
  CPU's view of interrupts), §20.3 and §20.4.
- **Scope:** the new machine's CPU process. The MC68000's instruction
  semantics and its own instruction timing (the Reference's, through the
  CPU milestone and R0425's prefetch model) are **kept**; only the bus
  coupling and the interrupt sampling change.

## Decisions

### D1 — Line time is the CPU's own clock, charged by the Reference's instruction timing

The CPU keeps its per-instruction cycle counts. Line time runs 454 CPU
clocks, 0..453, (227 colour clocks × 2; PAL only). Each instruction's cycles are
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
**first** the pending access is served at the first opportunity **at or
after the overrun position** (the clocks the instruction had already run
past the line's end, finding K5) and charged there (its own two colour clocks are *not* in the debt), **then**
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
as a closed-form E-clock duration, not as an opportunity; `STOP` ends at
the position of the first raise in the view at or above its mask, or
re-evaluates at the next line start if none. Exception processing is charged at the
MC68000's cycle counts, its stack and vector accesses as opportunities,
which positions the handler's first write.

### D5 — ε, derived from the mechanisms and their worst cases, frozen per title from the Reference's trace, confirmed by measurement (findings B1, BL2, X1, K4, K6, K8)

**Where the error comes from — all the mechanisms, each with its bound in
the line it occurs.** The CPU's estimated position differs from the
hardware's wherever the plan or the schedule gives the CPU a different
progress than the arbiter would have. Per line:

- **T_nasty** (nasty off, blit active): the replay of ADR-0064 D3 fixes
  the released slots from the previous line's demand; where this line's
  demand differs, the CPU runs faster or slower than the hardware. Worst
  case from the slot simulation: a CPU at one access per 2–4 internal
  clocks gets up to **+52 %** more accesses than in the Reference under a
  maximal assumption, and correspondingly fewer under a minimal one; in
  steady demand the term is zero. Bound per such line: **0.52** of the
  CPU's chip throughput.
- **T_blitstart** (§17.3's provisional barrier start of CPU-written
  blits): in the `BLTSIZE` line the hardware's CPU loses slots to the blit
  from the write's position p to the line's end (all of them under nasty
  on) while the new CPU runs free: up to **227 − p colour clocks** of
  extra progress; and every completion is seen up to **one line late**,
  which a `WaitBlit` loop turns into one line of delay per blit, **accumulating
  across a chain**. Bound: one line per blit started by the CPU, plus the
  `BLTSIZE` line's remainder. (This term is the measurable cost of the
  provisional choice Francesco is to decide on with the 2-per-scanline
  number; with a mid-line start it vanishes.)
- **T_cop** (a line in which the CPU writes `COPJMPx`, `COPxLC` or the
  Copper's `DMACON` bits, which the Copper sees only at the barrier): the
  Copper's take for the rest of that line — it fetches in **even open
  slots**, and in a ≤ 4-lores-plane line nearly every open slot is even,
  so up to **all** the open slots after the write's position.
- **T_latency** (per event): a CPU write to an audio register, `DSKLEN`
  or `DMACON`'s audio/disk bits is seen by Paula and the disk a barrier
  late — a shift of the affected channel's sample or word positions by up
  to one line, once per write; a CPU waiting on an estimated raise (`BLIT`
  at the plan's completion, an audio raise) inherits that raise's error.
- **T_fetch** (the D1 (5) mismatch of ADR-0063): a CPU `BPLCON0`/`DDF`
  write within a line moves fetch but not the slot budget — the CPU's
  opportunities in that line differ from the hardware's by the cells the
  change would have taken or freed, once per such line.

**The formula.** For a span of lines between two resynchronisation points,
**ε_span = Σ_lines (T_nasty + T_cop + T_fetch) + Σ_events (T_blitstart +
T_latency), over the CPU's opportunities in the span**, each term its
worst case above unless the Reference's trace shows the line or event
absent. **The lines and events that carry terms are read from the
Reference's golden per-slot trace of each title** — its nasty-off blits,
its `BLTSIZE` writes with their positions, its Copper-control writes, its
audio/disk writes, its `BPLCON0` writes — **frozen per title in
`golden/<title>/epsilon.txt` before any candidate run** (finding K8), so a
candidate cannot loosen its own tolerance. The Oracle's `ε·L` takes ε_span
per stage; the per-event bound of ADR-0063 D6 is `ceil(ε_span · lines since
the span's start)`, symmetric (`line−bound−1 .. line+bound`, R0513 amended
as a dependency). Measurement against the Reference's per-slot trace at
the first implementing release **confirms measured ≤ derived**; a
measurement above the bound is a defect, never a new tolerance.

**Resynchronisation points — decidable from the trace (finding K4).** A
span ends, and a new one begins with zero accumulated error, at: **(a)**
entry to an interrupt handler for `VERTB` or a CIA timer whose latch the
CPU did not set within the current span (exact lines / E clocks) — the
handler's context only; the interrupted context keeps its span; **(b)** a
Copper raise's handler entry (exact position); **(c)** exit from a loop of
at most four instructions containing a `VHPOSR`/`VPOSR` read whose result
is compared, directly or after a mask, with an **immediate** (a beam wait:
the loop exits when the exact line is reached) — recognised by the
exporter from the instruction stream. Not resync points: `WaitBlit`
(estimated), a CIA one-shot the CPU started in the span (inherits its
error), a `VHPOSR` read compared with a register. Each execution context
(main, each handler) carries its own span count.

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
- ε is a derived bound per title, frozen from the Reference's trace, with
  the measurement as confirmation; a release that changes the budget
  re-derives it.

## Residuals and decisions for Francesco

- **R-SK4** The CIAs' only in-line writer is the CPU (the chipset's TOD
  and the keyboard's `SP` arrive at the barrier) — confirmed at Gate 1
  against ADR-0022/0024.
- **Decision for Francesco:** ratify D1–D5; D5's ε is the derivation he is
  asked to read, because the Oracle's acceptance rests on it.
