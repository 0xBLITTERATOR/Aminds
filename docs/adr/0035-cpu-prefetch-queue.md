# ADR-0035 — The MC68000 instruction prefetch queue

- **Status:** **RATIFIED by Francesco, 2026-09-02** ("Ratifico, vai al
  Gate 3"), after three independent blind Opus Gate 2 reviews each
  endorsed the architecture and all their conditions (B1–B3, C1–C5,
  M/m) were applied — the recurring finding was the blast-radius sweep
  (incomplete three times), closed with the exhaustive clean-sweep
  receipt in the Gate 0 record. Verdicts: `docs/gate2_review_attempt{1,
  2,3}.md`. Drafted at R0425 Gate 1 on the Gate 0 research record
  (`releases/R0425_CPU_Prefetch_Queue/docs/research_gate0.md`). This ADR
  introduces genuinely new CPU state and amends the core fetch path
  (§6.3); Gate 3 implementation follows on Opus.
- **Date:** 2026-09-02
- **Release:** R0425 (DS-1 prefetch), before the Blitter (Francesco's
  standing decision, 2026-08-26). Gate 3 on Opus (new mechanism).
- **Amends (declared, corrected at Gate 2 after a full-repo re-sweep —
  the first draft under-enumerated the family, Condition B1):** the
  disclosed simplification **S-1** is RETIRED and replaced by this
  model. The complete S-1-prefetch family it governs is **X-P1,
  X-P2–X-P6, X-P8–X-P11, X-P13, X-P15, X-P16, and X-C1** (dispositioned
  member-by-member in the Gate 0 record's full sweep and in Decision 5).
  Because R0425 changes the fetch path GLOBALLY, it touches every one of
  these whether or not it is named — so all are named. Most move from
  `CONVENTION` toward `EXACT` (each verified per-cell at Gate 4, none
  pre-declared); **X-P16 and X-P6 discharge only PARTIALLY** (see
  Decisions 4 and 8) and remain conventions for their non-prefetch half.
  Deviations with NON-prefetch roots are explicitly OUT — **including
  DS-3 and DS-4, corrected at Gate 2 (C1 re-review):** the state file's
  Blitter-inheritance line and the campaign register had labelled
  DS-3/DS-4 "prefetch class; discharges with DS-1," but that is wrong.
  **DS-3 = X-P12** (MOVEM transfer loop, S-3, R0347 §5) does NOT
  discharge with DS-1; **DS-4 = X-P14** (S-4, R0349 §7) is non-prefetch
  and was already discharged at R0379. The genuinely non-prefetch
  exclusions are therefore X-P7 (TAS, S-2), X-P12/DS-3 (MOVEM, S-3), and
  X-P14/DS-4 (MOVE-from-SR RMW, S-4). No register-map or memory-decode
  change; this is CPU-internal state plus a change in WHEN the CPU
  issues fetch bus cycles.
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

1. **Introduce the prefetch queue as CPU state.** The **two-word
   prefetch queue is IR + IRC** — the two words fetched ahead — and
   **IRD is the separate one-word decode register** holding the opcode
   being executed. *(Sourcing, corrected at Gate 2 C2: the IR/IRC/IRD
   names and the plain-68000 structure come from the secondary
   decapped-silicon reconstruction, per the Ground-truth note and Gate 0
   F5 — NOT from the manual, which per F2 does not describe the 68000
   pipe. `um.txt:757`'s "two-word prefetch queue in addition to the
   one-word instruction decode register" is an **MC68010 loop-mode**
   statement and is cited only as structural corroboration that the two
   are distinct — never as authority for the 68000, and consistent with
   Future Implications' 68010 quarantine.)* Modelled at the word
   granularity our bus supports, not the transistor-level latches.
   Opcode and extension words are taken FROM the queue; they are no
   longer fetched inline at execute time.

   **Level-1 realization (annotated 2026-09-02, Gate 3 — a clarification
   within this ADR's own level-1/level-2 deferral, not a new decision;
   see `specs/prefetch_implementation_design.md`).** Reading the live
   code found NO common fetch funnel: extension/immediate words are read
   inline at 601 sites. A LITERAL two-word queue holding those words
   would double-count them (queue-prefetched AND read inline). And a
   one-word *stored* lookahead (the first realization tried) goes STALE
   across an overlay dismissal — the tail fetch-ahead reads with the
   overlay up, the next consume with it down — which the MCL68 real-
   program suite exposed as a divergence. So level-1 realizes the model
   WITHOUT a stored queue: **the opcode VALUE is read fresh at consume
   time** with no bus cycle (`am_memory_prefetch_read16`, overlay-aware,
   always current), and the fetch-ahead is a **pure placement bus cycle
   at the tail** whose value is discarded (`am_memory_read16` at the next
   pc). Net bus reads per instruction are unchanged (the opcode read that
   sat at the START now sits at the TAIL); only its placement/address
   shift — the Blitter's requirement — while the opcode stays current.
   Extension words stay inline. **STOP, 4(0/0)** (X-C1) is the one
   special case: it reads its opcode and immediate fresh (both no-bus)
   and issues no tail placement (it halts), so it performs zero bus reads.
   The queue's DEPTH and its stale-prefetch/self-modifying behaviour are
   the Visual68000 level-2 residual; level-1 shifts PLACEMENT and keeps
   the opcode VALUE current.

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
   prefetches two words at the PC before the first instruction executes:
   6 reads total = **Table 8-14 RESET 40(6/0)**, exactly. This
   **discharges X-P15** (R0352's registered 6-vs-4 reset read gap — the
   handler-prefetch pair). The fill extends R0352's already-grid-timed
   reset vector reads (hpos 0/2/4/6) onto hpos 8/10; the reset-cost
   ownership stays ADR-0013 Decision C(i) / ADR-0015. The model
   reproduces the fill so the first instruction already has its opcode
   in the queue — no inline first-fetch.

4. **Flush/refill and refill triggers.** The queue is refilled from the
   new PC (two fetch-ahead words at the target) on:
   - **Taken control flow** — Bcc taken (X-P1), BRA.B/BSR.B (X-P8/X-P9,
     BRA via its own non-resolver-shared handler), JMP/JSR (X-P11),
     RTS/RTR/RTE, and exception entry (TRAP X-P2, Privilege Violation
     X-P3, Divide-by-Zero X-P4, Address Error X-P5, interrupt X-P16).

     > **Annotation, 2026-09-11 — ADR-0024 A1 (R0451, ratified 2026-09-11); a §28.3 correction approved
     > by Francesco in the same act (A1.6 item 5, set (b)).** "Interrupt
     > X-P16" does **not** belong in this list: the shipped model does
     > not refill the queue at an interrupt entry. The entry is not
     > reached through `am_cpu_execute_instruction`, where the tail
     > fetch-ahead lives, so the handler-prefetch pair is never performed
     > after it. The other exception entries listed are instruction-
     > originated and are unaffected by this correction.
   - **SR-changing instructions (added at Gate 2, Condition B2 — the
     first draft omitted this despite `am_cpu.c:1242` documenting it):**
     MOVE to SR (12 modes) and ANDI/ORI/EORI to SR (3) change the S/T
     bits and refill the queue afterward — the X-P13 non-return forms.
     MOVE to CCR does NOT refill (`am_cpu.c:1242`: it touches only the
     condition codes). The ANDI/ORI/EORI **to CCR** forms (3) are
     grouped with X-P13 by their −1 read shape (R0349 §5) but whether
     their deficit is a queue refill (CCR is the low byte of SR) or
     another cause is a **Gate 3 sourcing item**, not decided here.
   - **DBcc counter-expired (X-P10, M2):** its third read is NOT a
     generic target flush — it is the DBcc loop-termination prefetch
     quirk (loop-taken 10(2/0) vs cc-true 12(2/0) vs expired 14(3/0),
     read-count microcode-specific). Gate 3 handles it instruction-
     specifically against the Section 8 cells; the generic mechanism
     alone does not yield it.

   Exception entry supplies the handler-prefetch pair; for the
   **interrupt (X-P16) this is only a PARTIAL discharge** — it reaches
   (4/3), not the printed (5/3): the 5th read is the interrupt-
   acknowledge cycle, which stays CONVENTION under X-C7 / ADR-0012 /
   H-6 (the E-clock model), NOT this release. X-P16 therefore is not
   pre-declared EXACT.

   > **Annotation, 2026-09-11 — ADR-0024 A1 (R0451, ratified 2026-09-11); corrected under §28.3
   > (approved by Francesco, A1.6 item 5, set (b)) and extended under
   > §24.2.** "It reaches (4/3)" is **false of the shipped model**, and
   > has been since R0425: the interrupt entry is not reached through
   > `am_cpu_execute_instruction`, so it received no handler-prefetch
   > pair and performed **(2/3)** (the vector read's two reads and the
   > three pushes — measured, R0451 `blast_radius.md` §7). With A1 the
   > entry performs the acknowledge, one of the five documented reads, so
   > it performs **(3/3)**: X-P16's acknowledge half is discharged (the
   > cycle is performed and the cell published EXACT, X-C7 discharged),
   > and its remainder is the handler-prefetch pair (A1.2.7; owner the
   > CPU-validation track, A1.7). X-P16 stays PARTIAL.

5. **S-1 retired; per-member discharge mapping (completed at Gate 2,
   Condition M3).** With opcode reads attributed to the queue across
   instruction boundaries, the printed Section-8 cells become
   reproducible. The mapping, member by member (the authoritative table
   is the Gate 0 record's full sweep):
   - **→ EXACT (target at Gate 4):** X-C1 (STOP 4(0/0) — both words
     queue-resident, no new prefetch); X-P1 (Bcc.B taken); X-P8/X-P9
     (BRA.B/BSR.B); X-P11 (JMP/JSR target); X-P2/X-P3/X-P4 (TRAP/PV/
     DIV0 handler-fetch pair); X-P13 SR-change + return forms; X-P15
     (reset fill, Decision 3).
   - **→ EXACT but instruction-specific:** X-P10 (DBcc expired — the
     quirk of Decision 4, not a generic flush).
   - **→ PARTIAL (stay CONVENTION for their non-prefetch half):** X-P16
     (reaches (4/3); IACK read stays X-C7/ADR-0012/H-6); X-P6 (odd-pc
     address error — see Decision 8); X-P5 (read count discharges, but
     the X-C2 pre-fault-clocks convention stands).
     > **Annotation, 2026-09-11 — ADR-0024 A1 (R0451, ratified 2026-09-11); §28.3 correction
     > (A1.6 item 5, set (b)).** For X-P16 read: performed **(2/3)** at
     > R0425, not (4/3) — no handler-prefetch pair follows an interrupt
     > entry (see the annotation under Decision 4). With A1 it performs
     > **(3/3)**: the IACK read is performed (E-synchronized, X-C7
     > discharged), and the prefetch pair is what remains. PARTIAL
     > still, for the prefetch half rather than the acknowledge half.
   - **RTR — dual status, handled explicitly:** RTR is both **X-C5** (a
     numbered convention: real 20(4/0) exceeds the printed pop count)
     AND an **X-P13** prefetch member (the −1 shape). The prefetch model
     addresses the X-P13 facet (the return refill); the X-C5 facet is
     unchanged and remains its own convention. Gate 4 asserts RTR
     against BOTH, not one.
   - **Gate 3 sourcing items (not decided here):** the ANDI/ORI/EORI-to-
     CCR refill cause (Decision 4); the X-P6 fault composition
     (Decision 8).

   This ADR proposes the mechanism; **no cell is pre-declared EXACT
   before its Gate 4 test passes**, and every disclosure the mechanism
   touches (the `CONVENTION` fields, `accuracy_classification.md`, test
   messages) is updated in step so none is left silently stale.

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
   the fetch at the instruction TAIL — source-faithful per the Gate 0
   F5 finding, but not cycle-exact. **The known imprecision this leaves
   (sharpened at Gate 2, m1):** tail placement is systematically LATE
   for long instructions — a ~70-clock MULU really prefetches early and
   frees its later slots, whereas tail placement holds the fetch to the
   end. This matters to the Blitter that consumes this model (it will
   see contention slightly mis-placed for long CPU instructions). It is
   inside this residual, not a separate defect. Trigger to revisit: the
   Visual68000 bus-trace track, or a primary cycle-by-cycle statement.

8. **Prefetch-fault composition (added at Gate 2, Condition M1).** When
   a refill/prefetch bus cycle itself faults (a bus error, or the
   odd-`pc` address error that is X-P6), the fault must compose with the
   existing exception path, not be silently dropped. Decision: a
   faulting prefetch surfaces through the established ADR-0010 bus/
   address-error entry, attributed to the instruction whose refill it
   is. **X-P6's −2 has two components** (R0326 §8.4): the aborted odd-pc
   fetch (−1, never performed) AND the handler-prefetch (−1). The
   prefetch model recovers the handler-prefetch −1 (as for X-P5), so
   **X-P6 reaches (3/7)** — not the S-1 (2/7), and not the printed
   (4/7); the aborted-fetch −1 and the X-C2 pre-fault clocks remain.
   X-P6 is therefore a PARTIAL discharge: the handler-prefetch read is
   corrected, the aborted-fetch and the pre-fault-clocks convention
   (X-C2 / H-8) stand. This is
   a correctness matter (priority 1), stated here so Gate 3 does not
   invent a composition; if Gate 3 finds the ADR-0010 path cannot carry
   it cleanly, that becomes a named residual under H-8, not a guess.

9. **Orthogonal cases stated (m2 + completeness).** (a) The queue is
   orthogonal to TAS/RMW indivisibility — no special handling; that
   residue stays DS-2 / blitter scope (`state file` DS-2 row). (b) A
   STOPped CPU refills via Decision 4's exception-entry path on the
   waking interrupt; STOP itself performs no prefetch (that is why
   X-C1's 4(0/0) holds).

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

- **No new `am_cpu_t` state** (corrected 2026-09-02, Gate 3): the level-1
  realization is stateless between instructions — the opcode is read
  fresh at consume and the tail fetch-ahead's value is discarded (see the
  Decision 1 annotation). The first realization added a stored lookahead;
  it was removed when the fresh-consume model replaced it.
- **Amends ADR-0015 Decision 13(i)** (the timed-path guarantee) for the
  OPCODE fetch, and only for it: the opcode VALUE is read through the
  untimed-but-overlay-aware `am_memory_prefetch_read16`, with the opcode's
  own bus/slot cost placed separately as the timed tail fetch-ahead. So
  the opcode's bus time is still charged (at the tail), and every OPERAND
  access remains a timed accessor as D13(i) requires. `tests/check_bus_
  discipline.sh` is updated to encode this: `am_memory_storage_*` stays
  forbidden in `am_cpu.c`; `am_memory_prefetch_read16` is permitted as
  the sanctioned opcode-consume path. This amendment is an unavoidable
  consequence of the ratified prefetch model, not a separate decision.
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
