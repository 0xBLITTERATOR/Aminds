# R0425 (DS-1) — Gate 0 research record

**Status:** IN PROGRESS. **Protocol:** `docs/guides/GATE0_RESEARCH_PROTOCOL.md`
(Family A completeness; Family B source weighting).

## Dependency analysis (for the Gate Model Policy escalation decision)

**Genuinely new CPU state: YES.** The MC68000 prefetch queue (the
two-word instruction pipe and its refill discipline) is not currently
modelled — the CPU carries no prefetch registers; S-1 is precisely the
statement that it does not. Introducing the queue changes the core
fetch/execute path. **Escalation decided here, once:** Gate 2 →
`gate-architecture-review` (Opus); Gate 3, if approved → Opus.

## The deviation inventory this release must discharge (Family A — from our own artifacts, complete)

Swept `src/machine/am_cpu.c`, `specs/`, and prior release specs for
every S-1-rooted deviation. Each is currently disclosed via a numbered
convention with the standing trigger "bus-trace evidence"; this release
is that trigger arriving as a MODEL.

- **S-1** — root: no fetch-ahead; opcode reads performed inline instead
  of being charged to the previous instruction's prefetch. Correct on
  total clocks, wrong on *when* each access lands. (`am_cpu.c:1047`,
  `1386`, `1429`; `R0326 accuracy_classification.md`.)
- **X-P8** — BRA byte form 1 read short (`am_cpu.c:1059`).
- **X-P9** — BSR byte form 1 read short (`am_cpu.c:1060`).
- **X-P10** — DBcc counter-expired: the third read is prefetch the
  model omits (`am_cpu.c:1063`).
- **X-P11** — JMP (An), JMP (d8,An,Xn), JMP (d8,PC,Xn), JSR (An): each
  1 read short (`am_cpu.c:1078`, `1088`–`1095`).
- **X-P16** — interrupt autovector entry: the handler-prefetch pair
  (partly; the acknowledge half is ADR-0012's scope) (`am_cpu.c:1428`).
- **X-C1** — STOP printed 4(0/0), unreproducible without the prefetch
  stream; the model really performs 8(2/0) (`am_cpu.c:1381`;
  `R0326 accuracy_classification.md:29`).
- **DS-3 / DS-4** — the state file's "prefetch class," to discharge
  with DS-1.

## Source plan (Family B — weighting) — THE SUBSTANTIAL WORK, NOT YET WRITTEN

The prefetch *bus* behaviour (when the refill cycle happens, the
IRC/IR/IRD staging, the always-one-word-ahead invariant) is **not** in
the programmer-facing MC68000 Programmer's Reference Manual (§4.3.1) —
confirmed by sweep (`prmtext.txt`: "prefetch" appears only in a CPU32
stack-frame figure, not the 68000 bus model). It must be sourced from:

1. **MC68000 User's Manual** (`MC68000UM.pdf`, scratchpad) — bus
   operation and instruction-execution chapters. Primary for the bus
   placement.
2. The **instruction-timing tables** already in hand (Chapter 8, the
   source of every X-P cell) — the arithmetic of "1 read short"
   directly encodes where the missing prefetch read belongs.
3. Cross-check against the **Emu68 secondary reference** (approved
   secondary only, never primary or donor) and any bus-trace precedent.

**Open research questions to answer before the ADR:**
- The queue's reset/power-up state and the first-fetch sequence.
- Exactly where the refill access sits relative to execute, and how
  that maps onto the R0395 fixed DMA slot grid (H-2/H-3's first real
  CPU-side stress).
- The mapping from each discharged X-P/X-C1 cell to its now-EXACT
  placement — the acceptance evidence.

## Note on authorized sources

If the bus-level prefetch behaviour proves to rest on the User's Manual
rather than the PRM named in §4.3.1, that is a source-scope question
for the ADR to state explicitly (the manuals are a family, not a single
book), not a silent widening — recorded here so Gate 2 sees it.
