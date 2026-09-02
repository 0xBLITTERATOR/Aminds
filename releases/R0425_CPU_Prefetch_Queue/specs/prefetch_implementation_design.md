# R0425 Gate 3 — prefetch queue implementation design

Design-before-code (§4.1) for the core fetch-path change ADR-0035
ratified. Records the insertion points found by reading the live code,
so the implementation is planned, not improvised, on a 53k-line
`am_cpu.c` that the whole timing model rests on.

## The architecture as it is today (verified)

- `am_cpu_execute_instruction` (`am_cpu.c:55809`) reads the opcode at the
  **top**, before dispatch, via `am_memory_read16(memory, cpu->pc, ...)`.
- `am_memory_read16` → `bus_cycle` (`am_memory.c:767`) → `am_bus_cpu_cycle`
  places that read on the R0395 slot grid at the **start-of-instruction**
  hpos. Extension words are read the same way inside each handler.
- **`am_memory_storage_read16` reads a word WITHOUT the bus** (the
  "untimed sextet"). So **value-read and slot-placement are separable** —
  this is the hinge the level-1 model turns on.

Net: today every fetch (opcode + extensions) is placed on the grid at
the moment the instruction consumes it — the S-1 inline placement.

## The level-1 model (ADR-0035 Decisions 1-4), implemented

Invariant: a two-word queue (IR, IRC) is kept full between instructions;
each instruction consumes its words from the queue, and the queue
refills to stay two-ahead. Read COUNT per instruction is preserved
(one refill per word consumed = "n includes instruction fetch", F1);
only PLACEMENT and cross-instruction ATTRIBUTION shift.

- **State (am_cpu.h):** `uint16_t prefetch[2]` (IR, IRC), a validity/
  count, and the address IRC was fetched from. Owned by the CPU (§15.6).
- **Consume:** the opcode (and each extension word) comes from the queue
  as a VALUE (no bus cycle at consume time). The existing
  `am_memory_read16` value is unchanged; what changes is that the slot
  placement no longer happens at consume.
- **Refill (the tail placement, Decision 2):** after the instruction has
  consumed W words, issue W refill bus cycles at the instruction TAIL
  (the placement the Blitter needs), each reading the next word at the
  advancing prefetch pointer via the bus path, storing it into the queue.
- **Reset fill (Decision 3):** after the SSP/PC reset reads, prefetch two
  words at PC so the first instruction consumes from a full queue.
- **Flush/refill (Decision 4):** on taken control flow, SR-change, and
  exception entry, discard the queue and refill two words at the new PC.

## The implementation choice that keeps this a Smallest-Correct-Change

Rather than rewrite every extension-word read in every handler (a
53k-line blast radius, and exactly the "level-2" rearchitecture the ADR
deferred), the level-1 change is centralized at the fetch boundary:

1. A fetch primitive the CPU already funnels opcode/extension reads
   through is the single place to (a) return the value from the queue
   and (b) schedule the tail refill. Gate 3's first task is to confirm
   whether one such funnel exists or whether a thin one must be
   introduced WITHOUT touching handler bodies (a mechanical, reviewable
   wrap, not a semantic edit — Smallest Correct Change §6.5).
2. Placement shift is achieved by moving the `bus_cycle` call from
   consume-time to the tail refill, using `am_memory_storage_read16` for
   the value at consume-time. No handler's logic changes.

## Acceptance (Gate 3 defines, Gate 4 verifies) — per-cell, nothing pre-EXACT

For each family member (Gate 0 sweep table): assert the model's post-
change (n,r,w) equals the printed Section-8 cell, and — the new content
— that the fetch-ahead lands in the tail slot, observed through the
R0396 bus trace. Specifically: X-C1 STOP 4(0/0); X-P1/8/9/11 target
pairs; X-P2/3/4 handler-fetch; X-P5 (3/7)+X-C2; X-P6 (3/7) partial;
X-P10 DBcc-expired specific; X-P13 SR-change+returns; X-P15 reset
40(6/0); X-P16 (4/3) partial. Re-derive the bus/timing suites that
asserted the old S-1 placement (declared churn, Decision 6).

## Risk & sequencing

Highest-risk change in the project (the core fetch path). Sequence:
(1) queue state + reset fill + a NO-OP-equivalent consume/refill that
reproduces today's counts; prove the existing suites still pass. (2)
shift placement to the tail; re-derive the placement-sensitive suites.
(3) discharge the family cell-by-cell. Each step its own verify run.

## Fetch-funnel finding (Gate 3 step-1 investigation, 2026-09-02)

There is **no common fetch helper**: handlers read extension words via
**601 direct `am_memory_read16(memory, cpu->pc, ...)` sites**. Rewriting
all 601 to consume from the queue IS the level-2 rearchitecture ADR-0035
deferred — out of scope for level-1 (§6.5).

**Consequence — where level-1 actually intervenes (a bounded set, not
601 sites):**
1. **The opcode fetch** — one site, the top of `am_cpu_execute_instruction`.
   This is the fetch moved from start-placement to queue-consume +
   previous-instruction-tail refill. This single move is what shifts CPU
   fetch contention on the grid (the Blitter dependency).
2. **Control-flow handlers** (taken Bcc/BRA/BSR, JMP/JSR, RTS/RTR/RTE,
   DBcc-expired, exception entry) — flush + refill-2-at-target. Bounded.
3. **SR-change handlers** (MOVE to SR ×12, ANDI/ORI/EORI to SR ×3) —
   refill after the S/T change. Bounded.
4. **STOP** — consume from queue, issue no refill (halts): 4(0/0).
5. **Reset** — the 6-read fill.

The extension-word reads stay inline (their values and counts are already
right; their exact slot placement within a multi-word instruction is the
cycle-exact residual against Visual68000, Decision 7). Level-1 therefore
models the prefetch queue at the **opcode/control-flow granularity** —
enough to discharge every family cell's (n,r,w) and to place the
opcode fetch-ahead on the correct slot, without a 601-site rewrite.

Per-cell Gate-4 verification confirms the accounting for each member;
any cell whose printed count cannot be reproduced at this granularity is
reported (not forced), per the no-pre-declared-EXACT rule.

## The depth reconciliation (Gate 3 step-1, 2026-09-02) — why level-1 is a 1-word lookahead

Confirmed by reading the code: `handle_stop` reads its immediate word
inline at `cpu->pc+2`, like the 601 other extension sites. A LITERAL
two-word queue (IR+IRC) holding those words would **double-count** every
extension/immediate — once as a queue prefetch, once as the inline read
the handlers still perform. Since level-1 does not rewrite the 601 sites
(that is the deferred level-2), the queue is realized as a **one-word
opcode-lookahead** (IR = the next opcode). This is faithful to the
ADR's intent (opcode fetched by the predecessor; tail-placed refill;
cycle-exact and extension-from-queue deferred) and is annotated on
ADR-0035 Decision 1.

**STOP is the one special case.** It is a 2-word instruction whose
printed cell is 0 reads (X-C1). At opcode granularity its opcode is
free (from the lookahead) but its immediate is read inline — so STOP
must be special-cased: its immediate is not counted as a bus read, and
it issues no refill (it halts). Every other 2-word instruction prints
its non-opcode word as a real read (e.g. MOVE #imm 8(2/0)), so the
inline read is correct for them and no special case is needed.

## State fields (am_cpu.h) — laid dormant first (step-1 foundation)

`am_cpu_t` gains: `uint16_t prefetch_ir` (the next opcode word),
`uint32_t prefetch_pc` (the address `prefetch_ir` was fetched from), and
`uint8_t prefetch_valid`. Zero-initialised by `am_cpu_reset`; consumed
and refilled by the behaviour change that follows (opcode-from-lookahead
+ tail refill). Laid dormant first so the plumbing lands green before
the placement/count behaviour changes.

## FINAL model (Gate 3, 2026-09-02) — fresh-consume, superseding the stored lookahead

The one-word *stored* lookahead above was implemented, passed every
isolated suite, then **diverged on the MCL68 real-program suite**: the
lookahead goes STALE across a ROM-overlay dismissal (the tail fetch-ahead
reads with the overlay up → ROM; the next consume reads with it down →
chip RAM). The OLD model read the opcode fresh at execute (overlay-
current) and MCL68 relied on that. So the stored lookahead was the wrong
realization.

**Final level-1 model (stateless):**
- **Consume:** the opcode VALUE is read FRESH at execute time via
  `am_memory_prefetch_read16` — the timed resolver (overlay honoured) with
  NO bus cycle. Always current; robust to overlay/memory changes between
  instructions. No stored state.
- **Tail placement:** one `am_memory_read16` at the advanced pc, value
  DISCARDED — a pure bus/slot placement cycle (the Blitter's requirement).
- **STOP (X-C1):** opcode + immediate both fresh (no bus), no tail
  placement (halts) → zero bus reads → 4(0/0).

This keeps the opcode current (correctness) AND shifts the placement to
the tail (the Blitter goal), with no inter-instruction state. The queue's
depth and its stale-prefetch / self-modifying behaviour are the
Visual68000 level-2 residual. It amends ADR-0015 D13(i) for the opcode
consume (the value read is untimed; its bus cost is the tail fetch-ahead)
— recorded in ADR-0035 Consequences and `check_bus_discipline.sh`.

**Verification:** full `verify` green — 139/139 ctest suites, the MCL68
suite (1,082 assertions, 58 opcode families), and every structural check.
The 11 re-derived suites are the declared bus/timing churn (ADR Decision
6): X-C1 discharge (STOP), the write-then-execute setups that fresh-
consume now reads correctly, the placement-shifted contention/E-clock
numbers, and the deferred fetch-fault case.
