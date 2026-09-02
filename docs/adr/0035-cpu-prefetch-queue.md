# ADR-0035 — The MC68000 instruction prefetch queue

- **Status:** **PROPOSED — Accepted subject to Francesco's
  ratification.** Drafted at R0425 Gate 1 after a Gate 0 whose research
  record (`releases/R0425_CPU_Prefetch_Queue/docs/research_gate0.md`)
  is the ground-truth citation for everything below. To be reviewed
  blind at Gate 2 (Opus, `gate-architecture-review`) before ratification
  — this ADR introduces genuinely new CPU state and amends the core
  fetch path, so §6.3 forbids adopting it unilaterally.
- **Date:** 2026-09-02
- **Release:** R0425 (DS-1 prefetch), before the Blitter (Francesco's
  standing decision, 2026-08-26). Gate 3 on Opus (new mechanism).
- **Amends (declared):** the disclosed simplification **S-1** is
  RETIRED and replaced by this model; the deviations it spawned —
  **X-P8, X-P9, X-P10, X-P11, X-P16, X-C1** — move from `CONVENTION`
  toward `EXACT` (each verified per-cell at Gate 4). The state file's
  prefetch class **DS-3/DS-4** discharges here. No register-map or
  memory-decode change; this is CPU-internal state plus a change in
  WHEN the CPU issues fetch bus cycles.
- **Ground truth:** the MC68000 UM Section 8 timing tables and their
  note "the total number of clock periods (n) includes instruction
  fetch and all applicable operand fetches and stores" (primary, in
  hand); the IRC/IR/IRD register chain and "prefetch at an appropriate
  time during the execution of each instruction," confirmed by the
  decapped-silicon microcode reconstruction (secondary, the Visual68000
  lineage). See the Gate 0 record, F1/F5.

## Context

Every CPU timing cell in the model rests on **S-1**: the model does not
reproduce the 68000's prefetch fetch-ahead, so it performs opcode reads
INLINE, where the instruction executes. That is correct on total clocks
but wrong about *when* each bus access happens. The next component in
the order — the Blitter — arbitrates the chip bus against the CPU, and
its contention depends precisely on which slot each CPU fetch lands in
(`am_bus_cpu_cycle` places every CPU word by hpos on the R0395 grid,
charging `steal_wait` when Agnus/Copper took the slot). So the Blitter
cannot be modelled faithfully until the CPU issues its fetches where the
hardware does. This release supplies that — it is the "bus-trace
evidence" trigger every S-1-rooted deviation has been waiting on,
arriving as a model grounded in the timing tables, not as a physical
trace.

The 68000 keeps a **two-word prefetch queue**: IRD holds the opcode
being executed, IR the next word already fetched, IRC the incoming
word. During each instruction a prefetch microstep advances IR→IRD-side
and loads memory into IRC — so the processor has always fetched ahead.
The first word of every instruction was therefore fetched by its
PREDECESSOR, and each instruction fetches the next during its own
execution.

## Decisions

1. **Introduce the prefetch queue as CPU state.** The CPU gains a
   two-word prefetch queue (the IRC/IR/IRD chain, modelled at the word
   granularity our bus supports — not the transistor-level latches).
   Opcode and extension words are taken FROM the queue; they are no
   longer fetched inline at execute time.

2. **Fetch-ahead placement (the level-1 model).** The refill bus cycle
   that reloads the queue is issued during / at the tail of the current
   instruction's execution, through the existing `am_bus_cpu_cycle`
   path, so it lands in the current instruction's tail slot on the
   R0395 grid rather than the next instruction's start slot. This is
   the Smallest Correct Change (§6.5) that makes CPU fetches contend for
   the bus where the hardware puts them — what the Blitter needs. The
   EXACT intra-instruction cycle of each prefetch (which micro-cycle
   within a multi-cycle instruction) is NOT fixed here; it is the named
   residual (Decision 7).

3. **Reset fills the queue.** After RESET the 68000 reads the initial
   SSP (two words at $000000) and PC (two words at $000004), then
   prefetches two words at the PC before the first instruction executes.
   The model reproduces this fill so the first instruction already has
   its opcode in the queue — no inline first-fetch.

4. **Control-flow flushes and refills.** On any change of flow — taken
   Bcc/BRA/BSR/DBcc, JMP/JSR, RTS/RTR/RTE, and exception entry — the
   queue is flushed and refilled from the new PC (two fetch-ahead
   words at the target). This is the source of the JMP/JSR/branch
   "target prefetch" reads that S-1 omitted (X-P8/9/10/11) and of the
   handler-prefetch pair at exception entry (X-P16, the fetch half;
   the acknowledge cycle stays ADR-0012's scope).

5. **S-1 retired; the deviation family discharged.** With opcode reads
   attributed to the queue across instruction boundaries, the printed
   Section-8 cells become reproducible: STOP's 4(0/0) (X-C1) is
   reproducible because both its words came from the queue and it
   prefetches nothing new; the "1 read short" cells (X-P8/9/10/11) gain
   their missing target/prefetch read; X-P16 gains the handler-fetch
   pair. Each cell moves from `CONVENTION` to `EXACT` and is verified
   individually at Gate 4 — this ADR proposes the mechanism; it does not
   pre-declare any cell EXACT before its test passes.

6. **The instruments are preserved.** `waits` (H-3 mis-phase),
   `steal_wait` (theft, R0410/R0411) and `e_wait` (E-clock, R0408) keep
   their meanings; prefetch changes which cycles are PRESENTED to the
   arbiter, not how the arbiter classifies a denial. The R0396 bus
   trace continues to record every access; prefetch simply changes the
   address/timing of the fetch records.

7. **Residual — cycle-exact placement (owner: the milestone flow /
   Visual68000 track).** The exact micro-cycle at which each
   instruction issues its prefetch is per-instruction microcode detail
   whose authoritative oracle is Visual68000 (the project's stated
   end-goal validation track), not any manual in hand. Level-1 places
   the fetch at the instruction tail — source-faithful per the Gate 0
   F5 finding, but not cycle-exact. Trigger to revisit: the Visual68000
   bus-trace track, or a primary cycle-by-cycle statement.

## Alternatives considered

- **Keep S-1, special-case the Blitter.** Rejected: it would push the
  prefetch error into the Blitter's contention model as a hidden
  compensation (No Magic §7.2), and every S-1 deviation would remain
  open with no path to closure.
- **Go straight to the cycle-exact pipe (level 2).** Rejected for now:
  it rests on a source not in hand (Decision 7); building it on
  community lore would violate No Fabricated Knowledge (§6.4). Level-1
  is faithful to the authorized tables and the confirmed mechanism, and
  leaves a clean seam for level-2 when Visual68000 arrives.
- **Model the queue but still fetch opcodes inline.** Rejected: it
  would carry the state without the behaviour — the fetches would still
  land in the wrong slots, defeating the Blitter dependency that
  motivates the release.

## Consequences

- `am_cpu_t` gains the prefetch-queue state (the IRC/IR/IRD words and
  their validity). The fetch path reads opcode/extension words from the
  queue and schedules refills.
- The order of CPU bus accesses on the slot grid changes for essentially
  every instruction (fetch-ahead moves one word earlier). This is the
  intended effect; existing bus/timing suites that asserted the OLD
  (S-1) placement must be re-derived against the new model — a declared,
  expected churn, not a regression, and the boundary-poll/steal_wait
  counters' MEANINGS are unchanged (Decision 6).
- The Blitter release inherits a CPU that fetches where the hardware
  does — its contention model can be built truthfully.
- The X-P/X-C1 cells' accuracy classification changes; the
  accuracy_classification.md and test messages that named them as
  conventions are updated as each cell is verified EXACT.

## Future implications

- Level-2 cycle-exact placement (Decision 7) plugs into the same seam
  when Visual68000 lands; no re-architecture needed.
- Loop mode is explicitly NOT introduced — it is an MC68010 feature the
  A500's 68000 does not have (Gate 0 F2); the queue here is the plain
  68000's, and this ADR must not be read as licensing 68010 behaviour.
