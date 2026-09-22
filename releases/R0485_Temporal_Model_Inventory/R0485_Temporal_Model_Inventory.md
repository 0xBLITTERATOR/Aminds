# R0485 — Research Release A: Temporal Model Inventory

**OPENED 2026-09-22** as the first release of the Deterministic Temporal
Parallelism research track (`DETERMINISTIC_TEMPORAL_PARALLELISM_STATE.md`),
on Francesco's instruction to start the brief preserved at
`docs/research/dtp/00_brief.md`. **Research only. No `src/` change.** Owner:
the research track.

## Objective (one, bounded)

Map the machine's causal structure **as it is today**: who advances time, the
ratified order inside one colour clock, what every participant consumes and
produces, where each result is first observable, and which temporal-decoupling
mechanisms already exist — so that Releases B–I reason from a recorded
structure and not from memory of it.

## Scope and exclusions

**In:** the machine model (`src/machine/`), its ratified ADRs, the three HAL
exits as *observation points* only, the host cost profile as *where the time
goes*.

**Out (explicitly):** any judgement of deferrability or parallelisability
(G, H); the MC68000's internal analysis (C); the chipset's slack analysis (D);
the HAL's execution-boundary analysis (E); any performance projection beyond
restating frozen measurements; any change to code, ADR or Roadmap.

## Research questions

- **RQ1** What is the master structure of time in the model, and who drives it?
- **RQ2** In what order do participants act inside one colour clock, and what
  does each read and write?
- **RQ3** Where does each participant's output first become observable, and by
  whom?
- **RQ4** Which temporal-decoupling mechanisms are already ratified and
  shipped, and of what kind is each?
- **RQ5** Where does the time go on the real workload that runs below real
  time?

## Evidence sources

ADR-0013 (master clock, step, execution model A3), ADR-0015 (timed bus path,
D4 deferred elapse, D6 failure contract), ADR-0034 (keyboard), ADR-0035
(prefetch), ADR-0056 (audio DMA delivery),
ADR-0016 (address map), ADR-0022/0024 (CIA, E-sync), ADR-0023 (interrupt
backbone), ADR-0026–0029, 0031, 0032, 0036–0039 (the engines), ADR-0040
(interlace), ADR-0041–0043 (quiescence gates), ADR-0045/0046 (audio output and
sink), ADR-0052 (governor), ADR-0053/0054 (Denise hoists and deferral),
ADR-0059 (storage stop points), ADR-0061 (drive); the code at `main`
`5f410a12` (`am_bus.c`, `am_bus.h`, `am_chipset.c`, `am_chipset.h`,
`am_timing.h`, `am_machine.c`, `am_memory.c`, `guest.c`, `main.c`); the R0484
Gate 0 profile run, aggregated in this release's `docs/host_profile_after_
r0484.md` (host, MEASURED); the board figures of R-PERF1 and R0481.

## Acceptance criteria

- **A1** Every stage of `enter_one_cck` and `am_chipset_tick` is listed in its
  executed order with a code citation that carries it.
- **A2** Every participant of the brief's §7 list has its §9 questions 1–5
  answered at inventory depth, with a worst-case observation deadline in
  colour clocks where the structure gives one.
- **A3** Every ratified temporal-decoupling mechanism is listed with its ADR,
  its status and its kind (skip / reorder / event / defer / decouple).
- **A4** Every important statement carries an evidence class, and no host
  figure is presented as a board figure.
- **A5** A blind review of the artifact finds no citation that fails to carry
  its claim (Manifest §6.4 — a fabricated or misattributed citation is
  BLOCKING).

## Validation method

A1–A4 by reading the artifact against the sources; A5 by an independent blind
review of the artifact's claims and citations (`docs/gate2_blind_review.md`),
every finding re-verified here against the source before being applied.

## Result

`docs/temporal_model_inventory.md`. Five established facts (E1–E5) and two
sharpened questions for Release B (Q-B1, Q-B2). In one sentence each:

- **E1** inside `src/`, time advances only through `enter_one_cck`, reached
  from four paths (the bus cycle, the instruction boundary, an explicit
  elapse, the failure-path settle); while an instruction executes the CPU's bus cycles pay the colour
  clocks — there is no chipset clock of its own;
- **E2** the thirteen-stage order inside a clock is ratified piecewise and
  load-bearing, and two couplings run through all of it: the write path and
  chip RAM;
- **E3** the three exits are coarse (line / 64 CCK / field); the shipped loop
  reads timing, the PC and CIA-A's LED pin per step and a status set
  periodically — plain reads, never a flush — and every other participant's
  state is observed per clock only by the CPU or another participant;
- **E4** thirteen in-machine mechanisms — three defer (two defer *time*, one,
  ADR-0054 D1, defers a participant's *work*), six skip, two reorder, two
  event — plus three decouplings outside the model (governor, storage stop
  points, console ring); all same-core;
- **E5** on the demo's heaviest phase the 68000 side is at most 10.5 % of
  the host time, the per-clock chipset bookkeeping 87 %, 2.2 % outside the
  model (host, measured).

## Unresolved questions (handed on)

Q-B1 (is Denise's slack a property of Denise or of "no in-machine observer"?)
and Q-B2 (which participants have a one-door input structure?) → Release B.

## Architectural consequences

None yet — an inventory decides nothing. It constrains what B–I may claim.

## Status — FROZEN 2026-09-22

Gate 2 blind review: attempts 1–5 FAIL (7 B / 13 C / 11 M; 2 B / 7 C / 6 M;
2 B / 4 C / 5 M; 2 B / 3 C / 4 M; 1 B / 3 C / 5 M), **attempt 6 PASS WITH
CONDITIONS (0 B / 2 C / 4 M)**, every finding verified against the source and
applied — revision 7 (`docs/gate2_blind_review.md`). **A1–A5 hold.** The
artifact is the frozen research record; its E1–E5 and Q-B1/Q-B2 are what
Release B starts from.

Fourteen blocking findings across five attempts, none surviving review, is
itself a result of this release: an inventory written from memory of the
architecture was wrong about the slot parity, the E period, the serial
interval, two citation lines, a profile table, an unratified amendment, the
placement of a CPU access against the clock's tick, and — three times — what
the shipped loop reads per step. The record says so because the track's later
releases must not repeat it.
