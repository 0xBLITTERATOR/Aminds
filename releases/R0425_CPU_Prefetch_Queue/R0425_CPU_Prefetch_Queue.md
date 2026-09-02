# R0425 — CPU Prefetch Queue (DS-1)

**Status:** **FROZEN (Gate 5), 2026-09-02.** Gates 0-5 complete. The MC68000 prefetch level-1 model is implemented, merged to main, and full verify is green (139/139 ctest + the MCL68 real-program suite, 1,082 assertions). Host-side only; no bare-metal step. **Date opened:** 2026-09-02.
**Milestone:** Custom Chipset (before the Blitter). **ADR:** a new ADR
is required (see §Architecture) — proposed at Gate 2, ratified by
Francesco before any implementation (Manifest §4.1, §6.3). **Model
policy:** Gate 0 dependency analysis is expected to flag genuinely new
CPU state (the prefetch queue registers), so Gate 2 escalates to Opus
(`gate-architecture-review`) and Gate 3, if approved, to Opus
(`gate-new-mechanism-implementation`) — decided once at Gate 0, per the
Gate Model Policy.

## Why this release, and why now

Francesco's standing decision (2026-08-26): **DS-1 prefetch is
implemented FIRST, before the Blitter.** The Blitter's bus-contention
model needs the CPU's memory accesses to land where the real hardware
puts them; today they do not, because the entire CPU timing model rests
on **S-1** — the disclosed simplification that the model does **not**
reproduce the MC68000's prefetch fetch-ahead. Instead of charging an
instruction's opcode-word reads to the *previous* instruction's
prefetch (as the hardware does), the model performs those reads inline.
S-1 is correct as a total-clocks approximation but wrong about *when*
each bus access happens — precisely the thing the Blitter must see.

## What this release discharges (level-1 scope — Francesco's decision)

R0425 ships the **level-1** model (opcode placement shift + X-C1), the
scope Francesco chose 2026-09-02 when the implementation showed the full
S-1 family cannot be discharged without the deferred level-2 (the 601-
site extension-from-queue rewrite; discharging the 2-word-prefetch reads
at level-1 would double-count the bus trace and defeat the Blitter goal).

| Deviation | Post-R0425 (what actually shipped) |
|-----------|-----------------------------------|
| **S-1** | placement half addressed (opcode fetch now placed at the tail on the R0395 grid); the read-attribution half is the level-2 concern |
| **X-C1** (STOP 4(0/0)) | **DISCHARGED → EXACT** — STOP performs zero bus reads |
| **X-P1, X-P8, X-P9, X-P11** (branch/jump target prefetch) | **level-2 residual** — need the 2-word target refill; NOT discharged |
| **X-P2/3/4/5** (exception handler-prefetch) | **level-2 residual** |
| **X-P6** (odd-pc address error) | **level-2 residual** (+ X-C2) |
| **X-P10** (DBcc expired) | **level-2 residual** |
| **X-P13** (SR-change/return refill) | **level-2 residual** |
| **X-P15** (RESET fill) | **level-2 residual** (the cold-post-reset opcode is free at level-1 — the reset-boundary imprecision) |
| **X-P16** (interrupt) | **level-2 residual** |

The 2-word-prefetch family (X-P1/8/9/11/15/16) is reclassified as an
explicit **level-2 residual** (a future extension-from-queue release, or
the Visual68000 cycle-exact track). **Excluded** entirely (non-prefetch
roots): X-P7 (TAS/S-2), X-P12/DS-3 (MOVEM/S-3), X-P14/DS-4 (MOVE-from-
SR/S-4, already discharged at R0379). No cell was declared EXACT except
X-C1, which its Gate-4 test verifies.

## Architecture (new — ADR required)

The MC68000 prefetch queue is genuinely new CPU state: the two-word
instruction pipe (the IRC/IR/IRD stages), the invariant that a word is
always prefetched ahead, and the rule that governs when the refill bus
cycle happens relative to execution. Introducing it changes the core
CPU fetch/execute path (§6.3, Architectural Authority — never modified
unilaterally). The ADR must decide: the queue's state and reset value;
where the refill access is placed on the bus timeline; how it composes
with the R0395 fixed DMA slot grid and the existing bus-trace
instrument (R0396); and how the discharged X-P/X-C1 cells move from
CONVENTION to EXACT.

## Gate plan

- **Gate 0 (2026-09-02, complete):** research record under the two-family source
  discipline (`docs/research_gate0.md`). The prefetch *bus* behaviour
  is NOT in the programmer-facing PRM; it must be sourced from the
  MC68000 User's Manual bus-operation chapters (Family B weighting) and
  cross-checked. Deviation inventory: complete (above, from our own
  artifacts). Prefetch *semantics*: to be sourced — the substantial
  research task, not yet written.
- **Gate 1 (2026-09-02):** ADR-0035 drafted (`docs/adr/0035-cpu-prefetch-queue.md`) — the level-1 model, reset fill, control-flow refill, S-1 retirement + deviation discharge, cycle-exact residual to Visual68000. Specs to follow at Gate 3.
- **Gate 2 (2026-09-02):** three independent blind Opus reviews, each endorsing the architecture; all conditions applied (see the state file). ADR-0035 **RATIFIED by Francesco 2026-09-02**.
- **Gate 3 (2026-09-02):** implemented on a branch, merged to main at green. The final level-1 model is **fresh-consume** (opcode read at execute via `am_memory_prefetch_read16`, overlay-aware, no bus cycle) + a **tail placement** bus cycle (value discarded). A first stored-lookahead realization was replaced after the MCL68 suite exposed an overlay-dismissal staleness. X-C1 (STOP) discharged to EXACT 4(0/0). Amends ADR-0015 D13(i) for the opcode consume (ADR-0035 Consequences). 11 bus/timing suites re-derived (the declared churn, Decision 6).
- **Gate 4 (2026-09-02):** acceptance — full `verify` green: 139/139 ctest suites, the **MCL68 integration suite** (1,082 assertions, 58 opcode families) as the real-program oracle, and every structural check including the updated `check_bus_discipline.sh`. X-C1 discharge verified; the 2-word-prefetch family (X-P1/8/9/11/15/16) correctly left as **level-2 residuals** (Francesco's scope choice), none pre-declared EXACT.
- **Gate 5 (2026-09-02):** FROZEN. The Blitter can now be modelled against a CPU that places its fetches where the hardware does.

## Scope boundary

IN: the 68000 prefetch queue model and the discharge of S-1 and its
listed dependents. OUT: the Blitter itself (the next release);
MOVEM's register-count timing (its own pre-existing separate work);
anything requiring physical bus-trace evidence beyond what the model
and the authorized manuals establish.
