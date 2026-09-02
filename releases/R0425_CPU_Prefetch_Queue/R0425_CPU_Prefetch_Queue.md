# R0425 — CPU Prefetch Queue (DS-1)

**Status:** Gate 0 complete; **ADR-0035 drafted (Gate 1)**; Gate 2 review in flight. **Date opened:** 2026-09-02.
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

## What this release discharges

The prefetch model replaces S-1 and, with it, the family of deviations
S-1 spawned (each currently disclosed via `kind == CONVENTION` and a
numbered entry, all with trigger "bus-trace evidence" — this release IS
that trigger arriving as a model, not as a trace):

*(Corrected at Gate 2, Condition B1 — the first draft under-enumerated
this family; the authoritative list is the Gate 0 record's full sweep.)*

| Deviation | Where | Post-R0425 |
|-----------|-------|-----------|
| **S-1** | root (specs, `am_cpu.c`) | RETIRED — replaced by the queue model |
| **X-P1** | Bcc.B taken (not BRA) | → EXACT (taken-branch refill) |
| **X-P2/3/4** | TRAP / Priv-Violation / Div0 entry | → EXACT (exception-entry refill) |
| **X-P5** | Address Error entry, data access | read → EXACT; X-C2 pre-fault residual stays |
| **X-P6** | Address Error entry, odd-pc fetch | PARTIAL — fault composition (Decision 8) |
| **X-P8 / X-P9** | BRA.B / BSR.B | → EXACT |
| **X-P10** | DBcc counter-expired | → EXACT (instruction-specific, M2) |
| **X-P11** | JMP/JSR control forms | → EXACT (target refill) |
| **X-P13** | MOVE-to-SR ×12, ANDI/EORI/ORI-CCR&SR ×6, RTS/RTE/RTR ×3 | SR-change + returns → EXACT; CCR-form cause a Gate 3 item |
| **X-P15** | RESET sequence | → EXACT (reset fill, Decision 3) |
| **X-P16** | interrupt autovector | PARTIAL → (4/3); IACK read stays CONVENTION |
| **X-C1** | STOP 4(0/0) | → EXACT (queue-resident words) |

**RTR** carries a dual **X-C5 (convention) + X-P13 (prefetch)** status,
handled on both facets (ADR Decision 5). **Excluded** (non-prefetch
roots — each verified at its source): X-P7 (TAS/S-2, R0340 §7), X-P12
(MOVEM/S-3, R0347 §5), X-P14 (MOVE-from-SR/S-4, R0349 §7). **DS-3 and
DS-4 are NOT discharged here** (corrected at Gate 2 C1): DS-3 = X-P12
(non-prefetch, transfer loop) and DS-4 = X-P14 (non-prefetch, already
discharged at R0379) — the earlier "prefetch class; discharges with
DS-1" label in the state file / campaign register was wrong and is
corrected there. No cell is declared EXACT before its Gate 4 test
passes.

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

- **Gate 0 (in progress):** research record under the two-family source
  discipline (`docs/research_gate0.md`). The prefetch *bus* behaviour
  is NOT in the programmer-facing PRM; it must be sourced from the
  MC68000 User's Manual bus-operation chapters (Family B weighting) and
  cross-checked. Deviation inventory: complete (above, from our own
  artifacts). Prefetch *semantics*: to be sourced — the substantial
  research task, not yet written.
- **Gate 1 (2026-09-02):** ADR-0035 drafted (`docs/adr/0035-cpu-prefetch-queue.md`) — the level-1 model, reset fill, control-flow refill, S-1 retirement + deviation discharge, cycle-exact residual to Visual68000. Specs to follow at Gate 3.
- **Gate 2 (in flight):** independent Opus architecture review of ADR-0035 (blind), to be carried to Francesco for ratification.
- **Gate 3:** Opus implementation (new mechanism) after ratification.
- **Gate 4/5:** acceptance + freeze per the Gate Model Policy.

## Scope boundary

IN: the 68000 prefetch queue model and the discharge of S-1 and its
listed dependents. OUT: the Blitter itself (the next release);
MOVEM's register-count timing (its own pre-existing separate work);
anything requiring physical bus-trace evidence beyond what the model
and the authorized manuals establish.
