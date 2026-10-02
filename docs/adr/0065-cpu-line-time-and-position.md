# ADR-0065 — The 68000's line: its time, its estimated position, its debt, its interrupts, and ε

- **Status:** **PROPOSED, revision 5 (2026-10-02)** — Scanline Skeleton
  milestone, R0516 Gate 0, decision 3 of 7. Revision 1 FAILED its blind
  Gate 2 (B1, B2, B8, C5); revision 2 FAILED attempt 2 (BL2, BL3, C-b, C-e, C-g, C-h); revision 3
  FAILED attempt 3 (X1, K4–K6, K8); revision 4 FAILED attempt 4 (Y2, Y3,
  L2, L5 — `gate2_blind_review_4.md`), all applied here. Awaiting a fifth
  blind Gate 2 and Francesco's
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
clocks, 0..453 (227 colour clocks × 2; PAL only). Each instruction's cycles are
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

### D5 — ε: one dimensionless bound per stage, derived from the mechanisms in lines of CPU progress, frozen per title from the Reference's trace, confirmed by measurement (findings B1, BL2, X1, K4, K6, K8, Y2, Y3)

**The unit.** Every term is expressed in **lines of CPU progress**: the
amount by which the CPU's progress in the new machine, converted to the
time the hardware would have needed for it, differs from the hardware's.
A CPU that is chip-bound in a line and gets a fraction f more (or fewer)
chip accesses than the Reference progresses f lines more (or fewer) in
that line; a CPU that runs free where the hardware's waited gains the
waited time; a CPU that waits on an event the hardware raised earlier or
later loses or gains that event's displacement. All terms add in this one
unit (finding Y2 (d)).

**The terms, each with the worst case in the line or event it occurs
(ADR-0064 D3's sweep where it is the source).**

- **T_nasty** — a nasty-off blit line whose CPU demand differs from the
  previous line's (a *transition line*): the CPU in that line is at most
  **+0.65** or **−0.87** lines off (ADR-0064 D3's 23 → 38 and 46 → 6);
  **zero** in a line whose demand repeats the previous line's. Carrier:
  each transition line inside a nasty-off blit.
- **T_blitlen** — a nasty-off blit's completion position: in each of its
  transition lines the Blitter's words are at most **+0.46** or **−0.33**
  of the hardware's for that line, so the completion moves by at most the
  sum over the blit's transition lines, and a CPU that waits on `BLIT` or
  polls `BBUSY` inherits that displacement (finding Y2 (e)). Carrier: each
  nasty-off blit the CPU waits on, with the blit's transition lines.
- **T_blitstart** — §17.3's provisional barrier start of a CPU-written
  blit: in the `BLTSIZE` line the hardware's CPU loses the slots the blit
  takes from the write's position p to the line's end while the new CPU
  runs free, at most **(227 − p)/227** lines gained; and the completion is
  seen up to **one line late**, at most **1** line lost per blit the CPU
  waits on, accumulating across a `WaitBlit` chain. (The measurable cost
  of the provisional choice Francesco decides with the 2-per-scanline
  number; with a mid-line start the term vanishes.)
- **T_cop** — a line in which the CPU writes `COPJMPx`, `COPxLC`, the
  Copper's `DMACON` bits, **or a word of the running Copper list** (§17.6
  names the last): the Copper's take for the rest of that line, which the
  Copper on the hardware would have fetched in even open slots — nearly
  every open slot of a ≤ 4-lores-plane line — so at most **(227 − p)/227**
  lines gained by the CPU per such line.
- **T_latency** — per event: a CPU write to an audio register, `DSKLEN`,
  `DMACON`'s audio or disk bits, or a sample buffer, is seen by Paula and
  the disk one barrier late; a CPU that then waits on an estimated raise
  (an `AUDxIR`, `BLIT` at the plan's completion, a disk or serial raise
  positioned at the line's end) inherits up to **1** line per wait.
- **T_fetch** — a line in which the CPU writes `BPLCON0`, `DDFSTRT/STOP`
  or a display enable (ADR-0063 D1 (5)): the CPU's opportunities differ
  from the hardware's by the cells the change took or freed, at most **1**
  line per such line.

**Accumulation and the one number.** Error accumulates within an
execution context and resets at a resynchronisation point, **to a
residual of one line, never to zero** (finding Y3). For the main context
at Reference line n, **B(n) = 1 + Σ terms since the main context's last
resynchronisation**, the handlers' lines the main context was suspended
through included (finding L5). For a stage of the Oracle's Progress (its
anchors), with L_stage its length in lines, **ε_stage = max_{n in stage}
B(n) / L_stage** — dimensionless; the Oracle's Frames per-event bound in
the stage is `ceil(ε_stage · L_stage)` = max B lines, and its Progress
drift bound is `ceil(ε_stage · (A_k − A_0))` fields, both as R0513/R0515
already compute them, with one ε per stage as R0515 requires. No term is
multiplied by a line count twice.

**Frozen from the Reference, before any candidate runs (finding K8).**
The carriers — the Reference's nasty-off blits with their lines and their
transition lines (the Reference's own CPU gap sequence per line, so the
candidate's assumption is judged against the hardware's demand), its
`BLTSIZE` writes with positions, the blits its CPU waited on, its
Copper-control writes and writes into the running list, its audio/disk
writes and the waits that follow, its display-control writes, and its
resynchronisation points — are read from **the Reference's per-slot bus
trace**, produced by the exporter `tools/refexport` through the
Reference's existing `am_bus_trace_attach` hook (no edit to `reference/`,
§2.3.1; finding L2), and written per title to
**`golden/<title>/epsilon.txt`**: one line per stage, `E <stage> <eps>
<maxB> <terms>`, where `<terms>` is the sum per kind. Under drift the
mapping is **per stage, not per line**: a carrier counts in the stage its
Reference line falls in, and every nasty-off blit's span is widened by a
third of its length plus one line before its transition lines are
counted, to cover a candidate blit that starts a line later and runs
slower (finding Y2 (e)). Measurement against the same trace at the first
implementing release **confirms measured ≤ derived**; a measurement above
the bound is a defect, never a new tolerance.

**Resynchronisation points — decidable from the trace, each exact to the
one-line residual (findings K4, Y3).** A point resets B to 1 for its
context when: **(a)** a handler is entered for `VERTB`, or for a CIA
timer whose latch, `START` or `LOAD` the CPU did not write within the
current span, **and** the raise is the one that lifted the request level
above the SR mask at that moment, with no handler of equal or higher
level running (both read from the trace: SR and the exception stack at
the raise) — the handler's context only; **(b)** a Copper raise's handler
entry under the same mask condition; **(c)** exit from a loop of at most
four instructions containing a `VPOSR`/`VHPOSR` read compared, directly or
after a mask that keeps vertical bits, with an **immediate**, **only if
the loop was entered at a line whose B is below the distance to the
target line** (both machines reach it before the beam does); **(d)** exit
from a loop of at most four instructions that tests `INTREQR`'s `VERTB`
bit, under the same entry condition (exact in the CPU's view, ADR-0065
D4). The residual of one line covers the interrupted instruction's
remainder (up to 158 clocks), the acknowledge's E-clock phase and the
loop's last iteration. Not resynchronisation points: `WaitBlit` or a
`BBUSY` poll (estimated), a CIA timer the CPU started in the span, a
`VHPOSR` read compared with a register, a handler entered through a mask
or behind another handler. The exporter recognises (a)–(d) from the
instruction stream and the trace.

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
- ε is one dimensionless bound per stage and title, derived in lines of
  CPU progress and frozen from the Reference's trace, with the measurement
  as confirmation; a release that changes the budget re-derives it.
- The Oracle's symmetric per-event span (`line−bound−1 .. line+bound`) is
  an amendment to R0513's specification, opened as **its own release**
  (§28.3) before the first verdict on this machine (finding L7).

## Residuals and decisions for Francesco

- **R-SK4** The CIAs' only in-line writer is the CPU (the chipset's TOD
  and the keyboard's `SP` arrive at the barrier) — confirmed at Gate 1
  against ADR-0022/0024.
- **Decision for Francesco:** ratify D1–D5; D5's ε is the derivation he is
  asked to read, because the Oracle's acceptance rests on it.
