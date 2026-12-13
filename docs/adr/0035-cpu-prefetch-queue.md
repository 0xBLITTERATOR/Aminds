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
- **Amendment A1** (R0586: the value half of level 2, the two held words and the per-form order of refill and write, CC-51): **RATIFIED by Francesco 2026-12-12** ("a: ratifico (Recommended)"; the Reference's twelfth correction, "a: accetto, dodicesima patch (Recommended)"); placed by R0586 Gate 3, 2026-12-12; FROZEN 2026-12-13 (R0586); see the section "Amendment A1" at the end.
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
   [Annotated by ADR-0035 A1 (R0586), RATIFIED 2026-12-12 ("a: ratifico (Recommended)"); placed 2026-12-12; FROZEN 2026-12-13 (R0586, his "a: congela e unisci (Recommended)"): the MCL68 divergence was an accessor and harness artefact (the stored lookahead read the cold opcode through am_memory_storage_read16, which does not honour the overlay; MCL68 runs on a flat array where the overlay cannot change; R0457 found the PASSes vacuous). It is not evidence against held words; A1.5. From R0586 the opcode and extension word 1 are taken from the held words when the queue holds them (A1 D3); the placement above is unchanged (A1 D7).]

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
  [Amended by ADR-0035 A1 (R0586), RATIFIED 2026-12-12 ("a: ratifico (Recommended)"); placed 2026-12-12; FROZEN 2026-12-13 (R0586, his "a: congela e unisci (Recommended)"): the level-2 value half adds the state A1 D1 names (pq_pc, pq_w[2], pq_valid, appended to am_cpu_t in both trees); level-1's stateless realization is kept as the behaviour when pq_valid is 0 (A1 D10).]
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
  [Amended by ADR-0035 A1 (R0586), RATIFIED 2026-12-12 ("a: ratifico (Recommended)"); placed 2026-12-12; FROZEN 2026-12-13 (R0586, his "a: congela e unisci (Recommended)"): the untimed value path also serves extension word 1 and the held-word snapshots; every operand access remains a timed accessor. Extended 2026-12-12 at R0586 Gate 3 by his "a: permetto quella sola chiamata (Recommended)" (releases/R0586_CPU_Prefetch_Queue/docs/gate3/risposte_stop.txt): one untimed storage call is allowed in am_cpu.c, in both trees: pq_peek's class probe, am_memory_storage_read16, of which only the STATUS is used (its value never is), so no operand access becomes untimed; check (1) of tests/check_bus_discipline.sh allows that one line only inside pq_peek's pinned text and still fails on any other.]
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

## Amendment A1 (R0586, RATIFIED 2026-12-12) — the value half of level 2: the held words, and the per-form order of refill and write (CC-51)

**Status:** **RATIFIED by Francesco 2026-12-12** (ratification questions `releases/R0586_CPU_Prefetch_Queue/docs/gate1/risposte_ratifica.txt`: *"a: ratifico (Recommended)"* (the rule and the five annotations, a declared convention under his Section 6.4 waiver, Gate 0's *"b: parte con la deroga §6.4"*); *"a: nessun caso speciale (Recommended)"* (the overlay); *"a: come gli emulatori (Recommended)"* (TAS and MOVE); *"a: JSR vAmiga, SR WinUAE (Recommended)"*, then at Gate 3 *"a: passo a WinUAE (Recommended)"* (JSR as WinUAE, `docs/gate3/risposta_jsr.txt`); *"a: accetto, dodicesima patch (Recommended)"* (the Manifest 2.3.1 reading for the Reference patch); *"a: scarica le forme che scrivono (Recommended)"* (the vectors); *"a: approvo, R-AE-PREFETCH aperta (Recommended)"* (the register rows); *"a: confermo con l'aggiunta (Recommended)"* (the success criterion); and, for the D13(i) annotation, *"a: permetto quella sola chiamata (Recommended)"* (`docs/gate3/risposte_stop.txt`)); placed by R0586 Gate 3, 2026-12-12; IMPLEMENTED on the host at Gate 3; SITTING PASSED 2026-12-13 (second sitting, arm_boost=1: rule L 76 of 76 windows, none negative, worst +2,984 us at t=325; the board Oracle PASS over 14,279 fields on King's Quest I; the first sitting at 1.5 GHz had failed rule L and Gate 3 was reopened to cut the queue's cost); **FROZEN 2026-12-13 (R0586)**, his "a: congela e unisci (Recommended)" (releases/R0586_CPU_Prefetch_Queue/docs/gate5_freeze.txt); the Frozen Reference's twelfth correction, tag `frozen-reference-r0586`; the rule passes only on a board that runs at 1.8 GHz (R-ARM-BOOST-REV). Amends Decision 1's "Level-1 realization" annotation, the Consequences bullet "No new am_cpu_t state", and Decision 7's residual (the VALUE half only). Decision 7's placement half (cycle-exact placement) is NOT discharged. The text below is the ratified `docs/gate1/adr_amendments.txt`, Text 1, verbatim (its "PROPOSED" status line replaced by this one). Frozen text elsewhere in this file is only annotated, never rewritten.

```
A1.1 Context.
  Decision 7 deferred level 2 "until a source is in hand" and the Alternatives refused a cycle-exact pipe built "on community lore" (6.4). The games campaign (2026-12-09/10)
  found two titles that execute words a real 68000 already holds: King's Quest I (Sierra's decryptor rewrites a DBcc displacement with NOT.W (A0)+; the next instruction
  runs the OLD word; the model reads the new one and ends "Software error - task held") and RoboCop 3 (a chain of 16 self-mutating instructions each rewriting the opcode of
  the NEXT; the model ends Guru 0000000B). R0586's Gate 0 (docs/gate0/) re-measured the mechanism by a PC probe: KQ1 has exactly one value-changing write on the word after
  the next opcode ([B]) at pc0 $C07C8A; RoboCop 3 exactly one on the next opcode ([A]) at pc0 $8D6A.
  His decision, as received (Gate 0): "b: parte con la deroga §6.4" (a declared convention under his Manifest 6.4 waiver; if a golden changes the work stops), "b: tutte le
  forme come negli emulatori" (every writing form takes the emulators' order), "a: niente piu' errore (Recommended)", "a: Spooky + King's Quest I (Recommended)".

A1.2 What the sources establish, and what they do not.
  PRIMARY (the authorized sources, 4.3.1): the MC68000 UM and PRM say nothing of the plain 68000's queue (only the 68010's loop mode); the AHRM (node000C) says only that
  the 68000 prefetches and that "if your code modifies or decrypts itself just ahead of the program counter, the pre-fetched instructions may not match the modified
  instructions". node02E3 (ColdReboot) relies on a word held across a reset pulse. UM p.6-3: for MOVE to SR, ANDI to SR, EORI to SR "fetch the next instruction ... after the update"
  (the one primary statement of an order, for those forms only). No primary source gives the depth beyond "pre-fetched instructions", the order of a refill against an operand
  write, or the overlay case.
  SECONDARY (HYPOTHESIS GRADE: admitted by ADR-0027 A1.6 item 2 and GATE0_RESEARCH_PROTOCOL.md; cited, never copied, never code donors; the weighting is theirs): vAmiga (Moira) at
  7ae9531039c54669eb821e748220652a3854d34b and WinUAE (the generator gencpu.cpp, 5.0.0) at 975a167c7636d563db1c8b3292f690b6f30e71d2, read in full for every writing form in
  specs/order_table.md (file:line at both pins, section 1). **Independence (Family B, GATE0_RESEARCH_PROTOCOL; their independence is not presumed):** Moira quotes the community document pasti.fxatari.com/68kdocs/68kPrefetch.html at Move4 (E:2849-2857) and Move8 (E:3065-3075) and WinUAE's i_MOVE header (G:6426-6434) states the same three special classes: the MOVE special-case rows (W15-W17) are one lineage seen through two emulators. That document is not admitted as a source and was not read; the read-modify-write rows are coded independently in each emulator. The AHRM sweep (grep over the whole corpus: 'prefetch' in node000C and node02E3 only) is in citation_check.txt. They AGREE on every row except two groups (specs/order_table.md section 2): JSR (D1) and the status-register
  forms (D2); both groups are put to him as questions and neither is decided silently. [Gate 3, 2026-12-12: the third voice his Q7 admitted, the SingleStepTests/m68000 vectors (MAME's microcoded core; probably independent of the community document, not proven), agree with W01-W22, BSR, TRAP and the SR family, and gave WinUAE's order on JSR in 1341 of 1341 cases; his answer "a: passo a WinUAE (Recommended)" (docs/gate3/risposta_jsr.txt) made JSR WinUAE's.]

A1.3 The decision (the convention CC-51).
  D1. The 68000 holds two words ahead, as ADR-0035 D1 already names them (IR and IRC): CPU state, the triple (pq_pc, pq_w[2], pq_valid) appended to am_cpu_t.
  D2. A held word is a value read once, at the moment the chain reads it, through the untimed overlay-aware accessor; a later write to its address does not change it.
  D3. The values consumed come from the held words: the opcode (when the queue is valid for the pc) and extension word 1, at EVERY inline extension read of the 778 in am_cpu.c (515 read16 and 142 read32 at pc+2, 66+18 read16 and 20+6 read32 at pc+4/+6, 7 via ext_pc, 4 via a local base = pc+2 [Gate 3 correction: was 774]; the HIGH half of a read32 is the held word; STOP's immediate included), by a run-time address test. Extension words 2..n are read at consume as today. A held word is peeked only where the address is a storage class (chip, slow, ROM); elsewhere nothing is held. The queue is stored in full at every sequential tail (no 'only if it differs' form).
  D4. The order of refill against a write is per form, specs/order_table.md section 1 (np before: [A] and [B] held; np after, TAS, MOVEM, MOVEP, PEA abs, LINK, the plain MOVE
      forms: [A] held, [B] new; MOVE to -(An): both held; MOVE memory,(xxx).L and every flow change and exception entry: both new, except JSR, whose target's first word is read before its push and held; ADDX/SUBX.L: between the two writes).
      [A], the word right after the instruction, is held for every writing form: it was read when the last extension word was consumed, before any write. This refines the
      Gate 0 framing ("read-modify-write forms hold the next word"): it is every memory-writing form, with the two exceptions above.
  D5. A flow change (JSR excepted: D4), an exception entry (including interrupt entry and the Group 0 errors), a status-register change, and reset, discard the queue and read fresh; the RESET
      instruction does not; an overlay change does not (A1.5).
  D6. The queue changes only in the commit of a successful instruction; a failed instruction leaves it untouched (the CPU's "untouched on failure" contract).
  D7. NO bus cycle is added, moved or removed: the tail fetch-ahead of Decision 1's annotation stays, its value still discarded; every (n, r, w) row is unchanged.
  D8. Decision 7 is NOT discharged: the exact micro-cycle of each refill, the handler-prefetch pair after an interrupt entry (X-P16), the faulting-refill composition (X-P5, X-P6,
      R-AE-PREFETCH, R-AE-FETCHPC, R-AE-IR), the 68010's loop mode and DMA writes into the queue stay open and named (docs/gate1/register_row.txt).
  D9. The status: a DECLARED CONVENTION, CC-51, hypothesis-grade, under his explicit 6.4 waiver. Its trigger to revisit: a bus trace of a real 68000 (the Visual68000 track of D7)
      or a primary statement of the order.
  D10. "No new am_cpu_t state" (the Consequences bullet) is amended: the level-2 value half adds the state D1 names. Level-1's stateless realization is kept as the behaviour
      when pq_valid is 0 (every consume fresh).

A1.4 The Manifest 2.3.1 reading for the Reference patch (the twelfth correction, specs/reference_correction_plan.md).
  2.3.1 allows a Reference correction "only to correct a behaviour shown wrong against the Authorized Technical Ground Truth - never to follow the new machine". The ground truth is
  silent on the order; the Reference is NOT shown wrong against a primary source. The reading offered (ratification question Q6): the Reference executes words a real 68000 does not,
  in two titles that neither is shown to reach play (hypothesis grade; the same ground as R0458's CC-18' only: R0585's own check rejected citing R0584 as the same class), under the declared convention CC-51. It is a reading at the grade of the convention, not a
  finding; the Oracle at epsilon = 0 cannot test the rule (both trees carry it). If he refuses, no patch is cut and the machine's change does not land (a one-sided change fails the Oracle).

A1.5 The overlay case (decision proposed in spec section 7; ratification question Q2).
  Both emulators keep the held words across an overlay change (WinUAE map_overlay memory.cpp:2653-2722 ends with m68k_setpc_normal, which recomputes the host pointer and reads no word,
  newcpu.h:584-592, :397-401; vAmiga Memory.cpp:834-946 has no queue access). The AHRM's ColdReboot recipe needs it. Rule: no special case; the held words survive; the overlay window is
  $0-$7FFFF only. Alternative (b): invalidate on an OVL change (no source does it).
  The MCL68 history, resolved from the record (Gate 2 change 9): ADR-0035 D1's "MCL68 exposed a divergence across an overlay dismissal" was an accessor and harness artefact: R0425's stored
  lookahead (commit 950a892a) read the cold opcode through am_memory_storage_read16, which does not honour the overlay (R0357/U10); MCL68 runs on vecmem's flat array and am_memory_set_overlay is
  exempt from the wrap (check_vecmem_wraps.sh EXEMPT), so no overlay dismissal can occur inside it; R0457 found every MCL68 PASS from R0425 to R0457 vacuous. R0586's cold path is
  am_memory_prefetch_read16 (overlay-aware, wrapped since R0457). Kickstart 1.3's OVL-clear code executes at $FC0100 (AM_MEMORY_ROM_BASE = 0xFC0000), outside the window.

A1.6 Alternatives considered.
  (a) Do not start (his Gate 0 option a): KQ1 and RoboCop 3 stay KO in the register. Rejected by his answer.
  (b) S1a, the read-modify-write forms only: rejected by his "b: tutte le forme come negli emulatori".
  (c) S2, the full cycle-exact pipe: no source in hand, not needed by any title; a milestone, not a release.
  (d) A one-sided change (machine only): fails the Oracle on any firing title; not an option.
  (e) A stored queue read through the bus (a timed read value used): moves bus cycles; refused by D7.

A1.7 Consequences.
  - am_cpu_t grows by 8 bytes (the triple), the Reference's too; the same text in both trees; the twelfth Reference correction.
  - New expected flips (spec section 8, which binds; also check_hash_coverage.sh, the barrier pins and the per-case Q reset of the harnesses): test_cpu_instruction_cycle.c, test_cpu_dispatch_index.c, vecmem.c's guard re-read, the MCL68 suite if a program runs across an overlay
    dismissal, R0425's X-P/X-C1 cells and R0565's CC-47 rows - each amended only with the note "R0586: was <old>, CC-51".
  - Host cost: one predictable branch at dispatch and at the tail (the +3 % bench rule, measured at Gate 3). Board: check_cck_structure.sh is expected DIFFERS; Spooky Town rule L is
    in the sitting (spec section 9).
  - Goldens expected unchanged (specs/goldens_plan.md); a change STOPS the Gate.
  - The register: R-AE-PREFETCH, R-AE-FETCHPC, R-AE-IR, X-P16's remainder, X-P5/X-P6 remainders and ADR-0035 D7 stay open; CC-51 is a new convention row.
```
