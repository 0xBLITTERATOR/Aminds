# R0487 — Research Release C: the MC68000 as a temporal subject

**OPENED 2026-09-22**, the third release of the Deterministic Temporal
Parallelism research track, on R0486's freeze. **Research only. No `src/`
change**; one instrument (`run_cpucnt.c`) and two gprof captures preserved
in `tools/`. Owner: the research track.

## Objective (one, bounded)

Perform the brief's §6 analysis of the MC68000 in full — instruction-stream
decomposition, execute/commit separation, temporal windows, CPU/chipset
separation, CPU-internal parallelism, and the negative result with each
constraint classified historical / Aminds / execution — without assuming the
answer in either direction.

## Scope and exclusions

**In:** the model's 68000 as ratified (ADR-0013 A3, ADR-0014, ADR-0015,
ADR-0017 D4, ADR-0035), the step, the memory→bus path, the CPU's edges to the
chipset, and three host measurements: steps/STOP share/bus-cycle rate on the
demo and on the Kickstart screen, and the Kickstart screen's host profile.
**Out:** the chipset participants' own analyses (D); the HAL and any
cross-core cost measurement (E — this release states one such figure as an
estimate and hands it there); classification beyond naming the CPU's own
class (G); any code.

## Research questions

- **RQ1** (§6.A) Is any stage of instruction processing separable from
  architectural commit in the model, and would that be new?
- **RQ2** (§6.B) Can execution precede its observation point, given the
  68000's commit semantics and the model's placement of accesses?
- **RQ3** (§6.C) Where is the CPU unobservable, and what is already done
  with that window? Where is it idle?
- **RQ4** (§6.D) At what dependency distance and density are CPU and chipset
  coupled, and what would a separation cost in shape?
- **RQ5** (§6.E) Is there CPU-internal parallelism worth having, and what is
  the ceiling on any CPU-side lever?
- **RQ6** (§6.F) If the answer is negative, which constraints decide it, and
  of which class is each?

## Evidence sources

ADR-0011; ADR-0013 (D2, D3, D5 with its reopen trigger), ADR-0014 (D1, D2,
D5), ADR-0015 (D4, D5(iii), D12), ADR-0016, ADR-0017 (D4), ADR-0019
(WITHDRAWN — cited for its refutation), R0371's release document and its
`research_side_effect_commit_order.md`, ADR-0024, ADR-0035 (D1–D4);
`am_machine.c`, `am_memory.c`, `am_bus.c`, `am_bus.h`, `am_cpu.c`,
`am_timing.h` at `63c8e47f`; R0485 (§1, §3, §4, §6 and
`host_profile_after_r0484.md`, §7.1, E1, Consequence 1.6, 6.1, 6.2), R0486
(S2, §4); `CORRECTNESS_CAMPAIGN_STATE.md` DS-1, DS-2, DS-3;
`CUSTOM_CHIPSET_MILESTONE_STATE.md:13`; `PLATFORM_INPUT_MILESTONE_STATE.md`
R-PERF3, the benchmark row (`:208`) and the sitting row (`:215`);
`DETERMINISTIC_TEMPORAL_PARALLELISM_STATE.md` §8 (DTP-3, DTP-4);
`tools/run_cpucnt.c` (the bus-trace instrument) and the two gprof captures
in `tools/` (host, MEASURED).

## Acceptance criteria

- **A1** Each of the brief's §6.A–F has its own section with a stated
  finding.
- **A2** Every constraint that decides a finding is classified historical /
  Aminds architectural / execution, with its source.
- **A3** The CPU's §9 questions 1–14 are answered in one table.
- **A4** Every figure carries its environment, its run and its class
  (DTP-4); instruments preserved.
- **A5** A blind review finds no citation that fails to carry its claim
  (§6.4), after the session's own citation pass (DTP-3).

## Validation method

A1–A4 by reading; A5 by blind review (`docs/gate2_blind_review.md`), every
finding re-verified at the source before being applied.

## Result

`docs/mc68000_temporal_analysis.md`. In one line each:

- **C1 [D]** The model's 68000 has no stage whose separation from commit
  would be new: fetch placement is already an event, the internal timeline
  is already collapsed to the boundary (ADR-0013 A3), and the two things a
  front end would do early — read and decode the opcode — are what
  ADR-0035's record shows going stale.
- **C2 [D]** Execute/commit separation needs rollback of intermediate
  state the exception handler observes in the register file at entry (which
  side effects stand there is, per form, a convention this project holds over
  a MAME-derived corpus — ADR-0017 D4, ADR-0019 withdrawn, R0371) or
  prediction of memory values and grant clocks across chipset clocks not yet
  run.
- **C3 [D]** CPU and chipset are coupled at distance **0** (grant, value)
  and **1 colour clock** (every CPU write) — historical (one bus, slot
  arbitration, memory-mapped chips, DMA into the CPU's memory).
- **C4 [M, host]** On the demo the CPU is **granted the bus once per 6.11
  CCK** in the heaviest phase (579,000 grants per second of Amiga time) and
  **once per 4.07 CCK** in the four-plane phase (871,000/s) — counted from
  the bus trace, not the documented `r+w` — and **26.8 % of the heaviest
  phase's colour clocks are CPU-eligible slots taken by Agnus's DMA
  claimants** (bitplane, copper, blitter together; per-thief attribution is
  deferred in the instrument); one grant in seven there is a chipset register
  read. The coupling is exercised at its maximum by the workload that runs
  below real time.
- **C5 [D from M, host; I for the board]** The CPU side's host share is
  workload-bound: **≤ 10.5 % on the demo** (R0485; benchmark 1's workload,
  where no STOP steps run) and **16.7–20.2 % on the Kickstart idle screen**
  (13.5 % of host time the STOP-step machinery, instruction execution 1.1 %). By
  Amdahl no CPU-side lever can remove more than that share of the host cost
  on each workload (a 1.117× speedup on the demo), transferring to the board
  approximately through the ~5.2 proxy. On the demo that is above benchmark
  1's remaining **2 %** cost margin (the board read 98 on 2026-09-22) — and
  C1–C3 find nothing on the CPU side that could be moved to take it. RTF-3 (1.15×, closed at R0444 on the busy
  guest) is a different criterion and is not re-opened here.
- **C6 [M, host]** On the Kickstart screen **99.2 % of steps are STOP steps**
  of one colour clock, and the per-step machinery around them is **15.6 %
  (line-level) to 19.1 % (function-level)** of host time, against 1.1 %
  for instruction execution — an Aminds cost
  with no historical counterpart, same-core if ever addressed, and not on
  benchmark 1's path (the demo has 0.0 % STOP).
- **C7 [D]** **The 68000 is Class A — immediate causal — on historical
  constraints alone**: the negative result rests on the bus, the address
  map, DMA and the 68000's own commit semantics before any execution-platform
  cost is counted.

## Unresolved questions (handed on)

To D: the CPU side of every chipset participant's edges (C3) — a
participant is separable only if its edges to the CPU are the coarse ones.
To E: the grant cadence (C4) and the STOP-step cost (C6) as the two
CPU-side numbers the execution boundary meets; the cross-core hand-off cost,
stated here only as an order-of-magnitude estimate, to be measured there.
(The documented-vs-granted bus-cycle gap the first review found is the known
level-2 prefetch residual — DS-1's X-P1/8/9/11/16 (Bcc taken, BRA.B/BSR.B,
JMP/JSR, interrupt entry; X-P15, the reset gap, is discharged and outside
every window), Francesco's scope decision — plus DBcc's X-P10 and MOVEM's
DS-3, non-prefetch residuals; it opens nothing new.)
To G: Class A for the CPU, with the Amdahl ceiling.

## Architectural consequences

None yet. C6 names a same-core cost that a later release could address
(an event-shaped STOP that still ticks every clock but not the step
machinery); it is registered, not proposed.

## Status — FROZEN 2026-09-22

Citation pass by the session done before review (DTP-3): one correction made
before submission — an early draft cited ADR-0019 as ratified; it is
WITHDRAWN. Gate 2 blind review: attempt 1 FAIL (6 B / 4 measurement / 11 C —
the bus-cycle count taken from the documented `r+w`, an upper bound, instead
of the trace; R0371's corpus called hardware-derived; the per-form commit
split classified historical; R-PERF3 cited for the wrong window; the gprof
total understated), all verified and applied — revision 2, the instrument
rebuilt on the bus trace and every figure re-measured
(`docs/gate2_blind_review.md`); attempt 2 FAIL (3 B / 11 C — the −13 %
margin was RTF-3's, not benchmark 1's, which reverses one sentence of §6;
the steal share attributed to the blitter when the instrument counts all
Agnus claimants; the r+w gap handed on as new when it is DS-1's level-2
residual), all verified and applied — revision 3; attempt 3 FAIL (1 B / 2 M / 4 C — X-P12
added to DS-1's list by the previous repair when it is DS-3, "NOT prefetch")
— revision 4; attempt 4 FAIL (2 B / 1 M / 3 C — the Group 0 frame said to
expose register state when it carries SSW/address/IR/PC/SR and the handler
reads the registers; DS-1's list glossed with the wrong instructions) —
revision 5; attempt 5 FAIL (1 B / 3 M / 1 C — the line-level
instruction-execution row had absorbed the DMA accessors' inlined body:
1.1 %, not 1.4 %) — revision 6; attempt 6 FAIL (2 B / 5 M / 3 C — DBcc glossed into D4's
taken-control-flow bullet when it is X-P10's own; Finding E's ceiling
unscoped across workloads) — revision 7, the instrument given the access
class; attempt 7 FAIL (4 B / 4 M / 3 C — slow RAM called UNCONDITIONED when
it is ARBITRATED; gprof's counts called whole-run when `moncontrol(0)` windows
them too; "the window contains no clocks" false for the grant loop; this
document's residual list stale) — revision 8; **attempt 8 PASS WITH CONDITIONS (1 B / 4 M / 1 C — the
benchmark margin taken from the host projection when the board's 98 had
just been recorded)**, applied — revision 9. **A1–A5 hold; the artifact is
frozen.**

Twenty-one blocking findings across seven attempts, none surviving: a
withdrawn ADR cited as ratified (caught by the session), a MAME corpus
called hardware, an undecided cause classified historical, a documented
upper bound counted as performed cycles, a profile total understated, a
window misattributed, a benchmark margin from the wrong criterion, a steal
share given to one thief, a residual handed on as new, X-P12 added to a
list, the Group 0 frame said to carry registers, DS-1 glossed twice with
the wrong instructions, an inlined DMA accessor charged to the CPU, DBcc put
in the wrong bullet, a ceiling unscoped across workloads, slow RAM called
unconditioned, windowed counts called whole-run, run clocks called charged,
a stale paragraph, a projection used over a measurement. The instrument was
rebuilt once and extended once, and every figure it prints was reproduced
independently by eight reviewers.
