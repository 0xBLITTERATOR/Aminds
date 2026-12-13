# ADR-0015: The Timed Bus Path — Memory's Bus Attachment, the Grant Loop, and the Executing Machine Step

**Status:** Accepted — **RATIFIED by Francesco in writing, 2026-08-24**
("Ratifica Francesco — Memory System + Configurazione Macchina", §1:
"ADR-0015 … ratificata"). History of the acceptance: adopted under his
live continuation instruction of 2026-08-23 («continua senza fermarti
con tutte le release della milestone "Machine Timing"»), given after
Gate 2 pass 1's PASS WITH CONDITIONS verdict was reported to him,
subject to ratification (the same pattern as the ADR renumbering
applied at R0326 under the standing autonomy grant) — that
ratification has now arrived. Gate 2: two independent Fable reviews, both PASS WITH
CONDITIONS (pass 1: 10 conditions; pass 2, run blind: 7); the merged,
de-duplicated union of **13 required items** (pass 2's Appendix A.5) is
applied in this text. Reviews verbatim in
`releases/R0352_Machine_Timing_Timed_Bus_Path/docs/`. Final authority
remains Francesco's — Manifest Sec 6.3, Preface.
**Release:** R0352_Machine_Timing_Timed_Bus_Path (design phase; the
implementation is proposed as two Releases, R0352 and R0353 — Decision 11)
**Date:** 2026-08-23
**Configured model for this design step (No Magic, Sec 7.2):** repository
pin `fable` (fallback `opus`); session on `claude-fable-5[1m]`, set by
Francesco at the CLI; `~/.claude/settings.json` `effortLevel: "xhigh"`
(the xhigh/"Max" naming discrepancy flagged at R0326 remains open).

## Context

ADR-0013 (Accepted) fixed the execution model (A3: atomic handlers, every
CPU bus cycle timed through the Memory access path, lazy chipset
catch-up), the meaning of `am_machine_step` (Decision 2's three clauses),
the design direction for where time attaches (Alternatives C, option C3:
an explicit bus attachment on `am_memory_t`), and four binding principles
(Decision 3). It deferred the *mechanisms* to this ADR, with an explicit
obligation list — (a) through (i) — plus the interrupt boundary poll, the
STOP state, and the structural confirmations its Decisions 5 and 6 owe.

Since then the precondition this ADR depends on has been completed: the
instruction-timing data rollout (R0327–R0351) attached documented costs
to **all 1,165 dispatch rows** (the union review corrected the campaign's
own running figure of 1,164, which missed the NOP row's literal-mask
entry — pass 2, Appendix A.4) — every successful execution now publishes
`last_instruction_timing` with `kind` ∈ {EXACT, MAXIMUM, CONVENTION} —
so the boundary charge this ADR defines is computable for every
decodable instruction, and instruction-originated exceptions already
publish centrally (X-C2 et al.). The campaign also registered facts this
ADR must honour: H-8's named consequence (a deep-EA Group-0-consumed
execution can out-spend its published cost), S-2 (TAS's indivisible
cycle is not modelled), and the five numbered conventions X-C1…X-C5.

The evidence base — obligation inventory, code-level findings (including
a design collision between wiring pointers and the skeleton suite's
cross-instance `memcmp`), and the primary-source transcriptions used
below — is `releases/R0352_Machine_Timing_Timed_Bus_Path/docs/
gate0_bus_path_design_record.md`. Constraints: Manifest Sec 17.2/17.3/
17.5 (CCK master reference; explicit event ordering), 18.1/18.3 (timing
and contention are memory behaviour; deterministic arbitration), 20.3/
20.4 (the CPU never advances independently of the machine clock and does
not own the bus), 15.6 (one owner per state element), 16.3 (explicit
relationships), 6.4, 6.5, 7.2, 7.3.

## Alternatives Considered

### A. Form of the timed/untimed distinction (obligation (a))

- **A1. Caller-supplied discriminator on the six accessors.** Rejected:
  it changes every one of the ~1,300 CPU call sites — exactly the C1
  campaign ADR-0013 already rejected.
- **A2. New timed names; existing accessors stay untimed.** Rejected for
  the same reason: the CPU's sites are the ones that must become timed.
- **A3. The six existing accessors ARE the timed path when a bus is
  attached; a parallel storage sextet is the untimed path.** Chosen.
  Zero CPU churn; the bench posture (no bus attached) is byte-identical
  to today through the same six names, so the ~48 existing suites that
  snapshot `am_memory_t` are untouched. The untimed storage path —
  `am_memory_storage_read8/16/32`, `am_memory_storage_write8/16/32` — is
  for DMA participants (whose slot the arbiter has already granted),
  composed-machine test seeding, and observation (Sec 15.7); it never
  consults the bus, which is also what breaks the call cycle (E3).

### B. The meaning of `const am_memory_t *` (obligation (b))

- **B1. Drop `const` from the read accessors.** Honest about machine
  time, but it edits the six most-cited signatures in the codebase plus
  the const-holding intermediates, and it surrenders the compiler's
  guarantee that reads do not touch `data[]` — the guarantee doing real
  work in 48 suites' snapshot comparisons.
- **B2. Keep `const`; the bus attachment is a pointer member, and C's
  const-qualification of a pointer member protects the pointer, not the
  pointee.** Chosen, with the contract stated in `am_memory.h` rather
  than left as an idiom: **`const am_memory_t *` promises the storage is
  not modified; it has never promised that machine time stands still.**
  Under A3 a CPU read *is* a machine event; the const contract is about
  the array, and remains fully enforced for it.

### C. Where the per-word transfer happens on a 32-bit access

- **C1. Two grants, then one 32-bit storage transfer.** Simpler, but it
  invents atomicity the hardware does not have: a future DMA write
  landing between the two word cycles must be visible to the second.
- **C2. Each granted word cycle performs its own 16-bit transfer at its
  grant.** Chosen. Observably identical to C1 until a second bus master
  exists (none does before the Custom Chipset milestone), and it
  forecloses a latent atomicity bug instead of bequeathing it.

### D. Reset (obligation (i))

- **D1. Keep the current order (cpu first) and exempt reset from
  timing.** Rejected: it needs a special-case untimed path through the
  timed accessors (magic), and — the operative defect — the CPU's timed
  reset fetches would charge onto a clock that is reset immediately
  after them. (`am_memory_reset` deliberately preserves storage
  contents, so "reading pre-reset storage" is NOT a defect of this
  order; the Gate 0 record's Sec 2.1 phrasing to that effect was wrong
  and is corrected — union item 5: the recorded reason must be the real
  one, Sec 7.2.)
- **D2. Reset order timing → chipset → memory → cpu; the CPU's
  reset-sequence fetches are timed naturally; the machine then charges
  Table 8-14's RESET remainder.** Chosen. Ends reset at
  cck = 20 — exactly the documented 40 clocks — with the arithmetic
  verified in the Gate 0 record (4 real word cycles at hpos 0/2/4/6,
  then a 12-CCK remainder).

### E. Breaking Memory → Bus → Chipset → Memory (obligation (h))

- **E1. A machine-level context parameter threaded through the
  accessors.** Rejected: C1's campaign again.
- **E2. Function-pointer indirection.** Rejected: the project has no
  function-pointer seams; hidden control flow (Sec 7.2).
- **E3. Forward declaration plus attach-time wiring, and a storage path
  that never re-enters the bus.** Chosen. `am_bus.h` includes nothing of
  Memory or Chipset at type level; `am_memory.h` forward-declares
  `struct am_bus` and holds only the pointer; `am_memory.c` includes
  `am_bus.h` (no cycle — `am_bus.h` does not include `am_memory.h`);
  chipset participants, when they exist, receive storage access by
  parameter and use the storage sextet, which cannot re-enter the bus.
  All wiring is performed by `am_machine_init` — the one component that
  already sees all four subsystems.

## Decision

1. **A new module, `am_bus` (`include/aminds/am_bus.h`,
   `src/machine/am_bus.c`) — the Machine Bus ADR-0004/0005 deferred.**
   `am_bus_t` owns exactly: the arbitration policy, the per-CCK catch-up
   loop, and the CPU's time-debt bookkeeping (obligation (g):
   `cpu_word_cycles`, the count of word bus cycles granted since the
   last instruction boundary — single owner, Sec 15.6). It holds wiring
   pointers to `am_timing_t` and `am_chipset_t`, set once by
   `am_machine_init`. Its one bus operation is
   `am_status_t am_bus_cpu_cycle(am_bus_t *bus, uint32_t address,
   int is_write, am_bus_width_t width)` — `width` ∈ {byte, word} — the
   single attachment point Sec 23.2's future trace hook was promised.
   `address`/`is_write`/`width` are carried for the trace hook, for
   ADR-0013 Decision 6's bus-cycle vocabulary (time, address, direction,
   size), and for the future region model (F-8); today's arbiter ignores
   all three (union item 2: byte-vs-word is not recoverable from the
   address, so dropping the width would have orphaned the vocabulary).
   Structural rules adopted from Alternative E3 as decision text (union
   item 7): `am_bus.h` includes nothing of Memory or Chipset — forward
   declarations only; the storage path never consults the bus; all
   wiring is performed by `am_machine_init` and by nothing else.

2. **`am_memory_t` gains `struct am_bus *bus` (forward-declared) and
   `am_status_t am_memory_attach_bus(am_memory_t *, struct am_bus *)`.**
   `NULL` (zero-init) is the bench posture: all accessors behave exactly
   as today. With a bus attached, each of the six existing accessors
   consults `am_bus_cpu_cycle` per 16-bit bus cycle before the
   corresponding storage transfer: byte and word accesses are one cycle;
   **a 32-bit access is two cycles, low address (high-order word) first,
   each performing its own 16-bit transfer at its own grant** (Alt C2).
   The word order's evidence class, stated honestly (union item 6): the
   *layout* is transcription; the *access order* is settled by the
   manual's normative text read together — the ordinal "the second word"
   names the word at `n+2`, and Figure 2-6's declared purpose ("the
   numbers indicate the order of accessing") plus the big-endian
   organisation make the ascending-address order the only reading
   consistent with the text — a stated-reasoning inference from
   transcribed text, per the F-13 discipline, not a bare transcription.
   Figure 2-6's page image is recorded in the milestone state file's
   open-checks list as a cheap confirming check available to Francesco,
   explicitly non-quarantining (no published datum and no grant depends
   on it). Obligation (d) is thereby settled; the predecrement stacking
   order remains a trace-stream question (Future Implications).
   > **AMENDED by ADR-0031 D9 (2026-08-28, Francesco's option (A)):**
   > obligation (b)'s promise below is retired AS A TYPE PROPERTY.
   > R0416's disk read DMA is the model's first memory-writing
   > channel; the storage view threads non-const, and after R0416 a
   > timed read call CAN modify storage (a granted disk slot writes
   > chip RAM inside the cycle). The read-only property survives as
   > a stated DISCIPLINE, guarded mechanically
   > (`check_bus_discipline.sh` check (4): storage writes permitted
   > in `am_chipset.c` alone). The contract block in `am_memory.h`
   > is rewritten by the same release.

   **Obligation (b), adopted as decision text (union item 7):
   `const am_memory_t *` promises the storage is not modified; it has
   never promised that machine time stands still** — stated as an
   explicit contract in `am_memory.h`. Accessor atomicity: every
   accessor completes ALL validation before its first bus cycle, so a
   rejected access advances no machine time and a partial transfer is
   impossible by construction. Obligation (f): the composed machine has
   its bus attached from `am_machine_init` onward, **asserted by a
   test**; the no-bus posture exists only on the bench.

3. **The untimed storage path** (obligation (a), Alt A3):
   `am_memory_storage_read8/16/32` and `am_memory_storage_write8/16/32`,
   byte-identical to the bench behaviour of the six accessors, never
   consulting the bus. Users: DMA participants (their slot is already
   granted by the arbiter that scheduled them), composed-machine test
   seeding, and observation (Sec 15.7). The six existing accessors are
   from this ADR onward documented as **the CPU's bus-cycle path**.

   > **Annotation, 2026-09-11 — ADR-0024 A1 (R0451, ratified 2026-09-11).** The CPU's timed path gains
   > a **seventh entry**, `am_memory_iack_cycle`: the autovectored
   > interrupt acknowledge, timed (one granted ESYNC word cycle, counted
   > in `cpu_word_cycles`), with **no window and no data moved**. The six
   > accessors remain the CPU's path for every access that addresses
   > memory; the seventh is the one CPU-space cycle the A500 issues.
   > ADR-0015 D13's guarantee holds: the CPU still makes no storage-sextet
   > call.

4. **The grant loop and the per-CCK order list** (obligations (c), H-3):
   a pending CPU access is granted at the first CPU-eligible free slot
   at or after its start CCK. Per CCK, in this order and no other:
   **(1) Timing** (`am_timing_tick`: cck, hpos, vpos, frame);
   **(2) every clocked participant in the AHRM's historical priority
   order** — fixed DMA channels, Copper, blitter (F-6) — today the
   single placeholder hook `am_chipset_tick(am_chipset_t *,
   const am_timing_t *)`, a no-op, introduced now so the order is
   structural code, not a comment; **(3) the CPU's pending access is
   tested**: a slot is CPU-eligible iff `hpos` is **even** *[ADR-0036 A2
   (R0496, ratified 2026-09-23): ONE exception — an odd slot the blitter
   RELEASED under the nasty-off rule (`blt_released`, convention C-BL22) is
   CPU-eligible; every other odd slot remains the grid's]* — the parity
   read from Figure 6-9's structure, where every fixed channel sits on
   odd positions, not from the chapters' inconsistent labels (F-13); the
   parity is a property of `hpos`, not of `cck`, because line lengths
   are odd. **The boundary convention (union item 1):** the counters
   name the machine's current CCK. A pending access is tested first
   against the CCK the machine is already at — its start CCK — whose
   participants' state is current by construction: established by the
   tick that arrived there or, at the origin, by reset itself
   (Decision 9). The (1)-(2)-(3) order governs every CCK entered
   thereafter: each tick runs Timing, then the participants, before any
   test at the new CCK. A granted word cycle performs its transfer at
   the grant CCK and then elapses two CCK through the same order with
   no arbiter test (2 CCK = 4 CPU clocks, F-9); a denial consumes
   exactly one CCK. This satisfies ADR-0013 3(b) at the origin because
   reset leaves every participant's state current as of CCK 0.
   Back-to-back word cycles therefore run at full speed on alternate
   slots, exactly F-6's description; a mis-phased access waits exactly
   one CCK (H-3's convention, unchanged and still a hypothesis).
   **Decision 9's worked example — grants at hpos 0/2/4/6, fetches
   complete at cck 8, reset ends at cck == 20 — is normative**: any
   reading of this Decision that produces a different trace is the
   wrong reading.

   > **AMENDED IN PLACE by ADR-0036 Amendment A2 (R0495/R0496, RATIFIED
   > 2026-09-23) — clause (3)'s "CPU-eligible iff `hpos` is even" gains ONE
   > exception: an odd slot the blitter RELEASED under the nasty-off rule
   > (`blt_released`, convention C-BL22) is CPU-eligible for that colour
   > clock. The inline note at clause (3) says the same; the deviation from
   > F-6 and its trigger are recorded in ADR-0036 D10 (C-BL22).**

   > **AMENDED IN PLACE by R0506 (RATIFIED by Francesco 2026-09-30, *"Ok
   > T506"*, recorded in the release document
   > `releases/R0506_CPU_Slot_Parity/R0506_CPU_Slot_Parity.md` — no separate
   > ADR text, at his choice) — clause (3) is rewritten: **a slot is
   > CPU-eligible iff no other owner holds it in that colour clock** — not a
   > REFRESH slot, not a fixed channel's transfer (`dma_slot_taken`), not a
   > bitplane cell, not the Copper's, not the blitter's — **whatever its
   > parity**. The 68000 is granted the first open slot at or after its
   > request. F-6's "even-numbered cycles" and H-3's one-CCK mis-phase wait
   > are re-read as the allocation of the UNCONTENDED machine (node012B,
   > Figure 6-10: alternate slots because a word cycle spans two), not as a
   > lock on parity; when the even slot is taken and the odd one is open,
   > Agnus grants the odd one (cross-checks: WinUAE 975a167c
   > `custom.cpp:16079` `dma_cycle`; vAmiga 7ae95310 `Agnus.cpp:489`
   > `executeUntilBusIsFree`). ADR-0036 A2's released-cycle rule (C-BL22)
   > becomes a special case of this clause. Consequences recorded there: the
   > trace's `waits` counter is structurally 0 (every denial is theft); a
   > mis-phased access on an open bus now costs 2 CCK, not 3; ADR-0024
   > A1.2.3's "+ slot wait 1" is 0; the priority order and the boundary
   > convention above are unchanged. Trigger that would reopen it: a
   > primary-source statement that Agnus withholds an open odd slot from the
   > 68000, or a board measurement of *State of the Art*'s dragon-to-end
   > time nearer 3:55 than 3:35.**

   > **AMENDED IN PLACE by R0431 (ADR-0040 D3, RATIFIED WITH CONDITIONS
   > 2026-09-04) — the order gains a step (0), and this Decision's own
   > words "in this order and no other" are why the amendment is named
   > rather than performed quietly.** The amended order is:
   > **(0) the bus publishes BPLCON0's LACE to the master clock**, on a
   > change (R0431: the clock's first input from a participant — one
   > bit, consulted by the clock only at the field wrap, convention
   > C-IL1); **(1) Timing**; **(2) every clocked participant**;
   > **(3) the CPU's pending access is tested**. `include/aminds/am_bus.h`
   > transcribes the amended order.
   >
   > **Step (0) does not weaken the boundary convention above.** It is a
   > participant READ performed ahead of the tick, and nothing observes
   > the machine between (0) and (1): the register value it reads was
   > final at the end of the previous colour clock, because every writer
   > — the CPU's granted access, or a Copper MOVE inside the previous
   > `am_chipset_tick` — ran before this entry. Nothing about grants,
   > denials, cycle costs or the worked example changes, and with LACE =
   > 0 the comparison never publishes at all. Decision 1/E3's wiring is
   > untouched: the bus already holds both pointers non-const, which is
   > exactly what makes step (0) the bus's to perform and no one else's.

5. **`am_machine_step` clause (iii)** (executing case): at the step's
   start the machine polls for boundary exceptions (Decision 10; until
   R0353, no source exists and the poll is vacuous), then: zero
   `bus.cpu_word_cycles`; call `am_cpu_execute_instruction`; on `AM_OK`,
   read the published `last_instruction_timing.n` — the rollout
   guarantees every row publishes, and `MAXIMUM`/`CONVENTION` charge as
   published per ADR-0013 3(c) — and charge the boundary remainder
   `n/2 − 2·cpu_word_cycles` CCK through the same catch-up loop (idle
   CCKs tick Timing and participants; no arbiter test).
   **The charging engine's defensive contract (union item 3,
   discharging ADR-0014's named UNAVAILABLE obligation):** (i) if the
   published kind is `UNAVAILABLE` or `NONE` after an `AM_OK` execution
   — impossible while every row publishes, which the implementation
   asserts; possible again only if a future Release adds an ungated
   dispatch row — the step charges no remainder and returns a distinct
   error status: a disclosed refuse-to-charge posture, never a silent
   zero-cost instruction; already-granted cycles stay charged
   (Decision 6). (ii) Every published `n` is even: asserted exhaustively
   at R0352's Gate 4 by a constant scan, and the boundary charge returns
   an error status on an odd `n` — never a silent floor in `n/2`;
   asserted by a direct test on that branch. (iii) The invariant that
   gates X-C6: for every published cell `4·(r+w) ≤ n`, and the model's
   real word cycles never exceed the published `r + w` except for the
   pre-fault cycles of a Group-0-consumed execution — asserted at
   R0352's Gate 4 (constant scan plus the existing access-count
   harness), so the zero-remainder branch can never silently absorb a
   non-trapped divergence.

6. **Step contract on failure** (obligation (e)): if the handler returns
   non-`AM_OK`, the step returns that status, charges **no** remainder,
   and leaves every already-granted cycle charged — a grant that
   happened cannot be uncharged. The CPU is untouched (the handlers'
   existing contract); the machine is deterministic but **no longer on
   the historical timeline**, because real hardware has no such failure.
   No poisoned flag is added: a repeated step retries the same
   instruction and fails identically (deterministic), and adding state
   would need an owner and a reset story for a case the model defines
   as non-historical. Stated in `am_machine.h`.

7. **X-C6 — the negative-remainder convention (H-8's named consequence
   resolved).** If an execution's granted bus time already meets or
   exceeds its published cost (possible only for Group-0-consumed
   executions with deep effective addresses — worked example, corrected
   at Gate 3: `ADDI.L #imm,(xxx).L` trapped on its destination read,
   14 real word cycles = 28 CCK against X-C2's published 50(4/7) =
   25 CCK; H-8's original `MOVE.L (xxx).L,(xxx).L` illustration does
   not exist in this codebase's dispatch surface — no memory-to-memory
   MOVE row is decoded, verified at Gate 3), the boundary remainder is
   **zero** and the total charged is the time actually granted. This is
   a numbered, disclosed, test-asserted convention — the opposite of the
   silent clamp ADR-0013 3(c) forbids. H-8 itself stays open (bus-trace
   evidence would show the true pre-fault time).

8. **The determinism contract is refined: wiring is identity, not
   state.** The Gate 0 record shows the collision: stored wiring
   pointers differ between two machine instances at different
   addresses, so **no cross-instance whole-struct `memcmp` survives any
   attachment design** — and the union review located every affected
   site: the skeleton suite's two (init determinism, reset idempotence)
   AND `test_timing_master_clock.c`'s
   `test_machine_stepping_is_deterministic` (union item 4). The
   machine-level determinism property — two machines fed the same
   inputs evolve identically — is preserved and asserted as **equality
   of state**: a state-equality helper, applied in each affected suite,
   compares `cpu`, `memory.initialized` + `data`, `timing`, `chipset`,
   and the bus's non-pointer fields, excluding the wiring pointers,
   which are set once at init and never change. The exclusion rests on
   a checked fact, not an exemption: the revised suites also assert
   wiring topology and constancy per instance — pointers non-NULL after
   init, referencing the same machine's own subsystems
   (`m.memory.bus == &m.bus`; the bus's pointers point into the same
   machine), bit-identical across reset and step. This refines the
   milestone design document's determinism statement
   (`machine_timing_architecture.md` Sec 10); **no ADR-0013 Decision or
   Consequence is altered.** Same-instance snapshot comparisons (48
   suites) are unaffected.

   > **[Annotation to ADR-0015 D8 by ADR-0091 (R0570), RATIFIED by Francesco 2026-11-24 ("a: sì, ratifico (Recommended)").]** Wiring stays set once, at init: under AM_EXT_DRIVES the bus's `ext[3]` pointers to DF1-DF3 are made only by `am_bus_drive_attach_unit` inside `am_machine_init_with_profile`, and never written again; the merged word `drv_next` is state (hashed with the attached units, ADR-0069 A1), not wiring.

9. **Reset** (obligation (i), Alt D2): `am_machine_reset` order becomes
   **timing → chipset → memory → bus bookkeeping → cpu** — the bus's
   `cpu_word_cycles` is zeroed before `am_cpu_reset`'s fetches, since
   the remainder computation depends on it (union item 5); the CPU's two
   vector fetches are timed naturally through the bus path (4 word
   cycles); the machine then charges Table 8-14's RESET row
   (40(6/0) = 20 CCK) as remainder, ending reset at `cck == 20`.
   **Wiring survives reset**: `am_memory_reset` preserves the
   attachment and `am_machine_reset` never re-wires — asserted by
   test. The CPU's exposure stays `NONE` after
   reset (R0326's decision unchanged): the reset row is charged by the
   machine, which is the component that knows a reset happened. The
   documented-vs-real gap (6 reads documented, 4 performed — the
   handler-prefetch pair, S-1) is registered as exception-list entry
   **X-P15** with the same assertion discipline as X-P1…X-P14. The
   initial slot phase is `hpos == 0`, even, CPU-eligible (H-3).

10. **Clause (ii), the boundary poll, and STOP — decided here,
    implemented by R0353** (Decision 11): at each step's start the
    machine reads the interrupt level the chipset presents
    (`am_chipset_ipl`, a placeholder returning 0 until Paula) at the
    boundary CCK (H-7's convention, unchanged), keeps the previously
    presented level on the bus for level-7 edge detection (the sampler
    is the machine's, so the history is too — ADR-0012's open choice
    closed), and on a taken interrupt executes clause (ii): the entry's
    pushes and vector read are timed bus cycles; the entry cost is
    attached as numbered convention **X-C7 = Table 8-14's 44(5/3) as
    printed**, its four-clock-acknowledge footnote disclosed, published
    `CONVENTION` by the entry path. H-6 stays open: the on-hand UM text
    establishes that an autovectored acknowledge is a VPA/E-clock
    peripheral cycle but yields no duration formula without Appendix B's
    figures (Gate 0 record, Sec 3.2); the E-clock model is deferred to
    the milestone that must build one regardless — the CIAs are E-clock
    peripherals, so every CIA access needs it (Custom Chipset). The
    STOP state becomes real CPU execution state: `am_cpu_t` gains a
    `stopped` flag (owner: CPU, Sec 15.6), set by `handle_stop`, cleared
    by `am_cpu_request_autovector_interrupt` when it reports the entry
    taken — the CPU module remains the only writer of CPU state
    (Sec 15.6); the machine loop never writes `cpu->stopped` (union
    item 13); a stopped CPU is not offered an instruction and
    each step is clause (i)'s one CCK or clause (ii)'s exit — ADR-0012's
    "both halves together", both landing in R0353. Exception priority
    arbitration (Table 6-3) is R0353's, the first moment two exceptions
    can be simultaneously pending. Until R0353, R0352's step executes
    STOP without halting (today's behaviour), disclosed as interim.


    > *[R0565, ADR-0087 D4, RATIFIED 2026-11-22: a pending trace is taken as the step's FIRST clause, before the poll (immediately after clause (1)'s `cpu_word_cycles = 0`); `stopped` gains a third writer, `am_cpu_take_trace` (D6).]*

    > **Annotation, 2026-09-11 — ADR-0024 A1 (R0451, ratified 2026-09-11). X-C7 DISCHARGED:**
    > Table 8-14's cell is published EXACT, its footnote's condition now
    > modelled (40 + L) — the entry performs the autovectored acknowledge
    > as one E-synchronized cycle through ADR-0024's mechanism, and its
    > excess over four clocks composes on top of the printed cell (D4's
    > rule for every CIA access). **H-6 repaid.** The number X-C7 is not
    > reused.

    > **AMENDED IN PLACE by ADR-0023 Amendment A2 (R0563, RATIFIED 2026-11-18)** — "at the boundary CCK (H-7's convention, unchanged)" is replaced: the poll reads the level at the sample CCK of CC-41 (the request CCK of the CPU's last bus cycle, or the poll's own CCK if the CPU did no bus cycle since the last poll) for register-write changes, and at the boundary CCK for chipset-event changes. The bus gains two fields (`am_bus_t::cpu_req_cck`, `cpu_req_end`): the first is the last bus cycle's request CCK, written at step (3) of `am_bus_cpu_cycle` after `settle_debt`; the second is the CCK at which the step ended, written by `am_machine_step` after `am_bus_instruction_boundary`; the poll uses the request only if the clock still reads the second, tells the chipset its own CCK (`am_chipset_ipl_polled`), and `am_bus_reset` zeroes both. The level-7 edge history, `external_ipl`'s composition and "exactly once per boundary" are unchanged.

11. **The implementation is two Releases.** **R0352**: the bus module,
    Memory's attachment and storage path, the grant loop, clause (iii),
    the failure contract, X-C6, reset, X-P15, the determinism-helper
    revision, and the structural confirmations below. **R0353**: the
    boundary poll, clause (ii), X-C7, the STOP state, level-7 edge,
    priority arbitration. This follows ADR-0013's own instruction to
    weigh the split (one concept per Release, Roadmap Sec 10) and keeps
    ADR-0012's two halves together in one Release.

12. **S-2 stands: no locked-bus-cycle primitive for TAS.** With no DMA
    participant, a lock is unobservable; AHRM F-6 documents that TAS's
    read-modify-write cycle "will not fit into a DMA memory access slot"
    at all, so the eventual enforcement is an arbiter-side exclusion
    whose semantics are Custom Chipset research — adding a lock flag now
    would encode unverified behaviour (Sec 6.4). S-2's remedy trigger
    transfers to the Custom Chipset arbiter work.

13. **Structural confirmations owed by ADR-0013 are scheduled as Gate
    obligations.** R0352's Gates confirm, traced in code, that no
    participant reachable from the catch-up loop has any path to
    `am_cpu_t` (Decision 5) — trivially checkable today, asserted so it
    stays true — plus two further structural checks (union item 8):
    (i) `am_cpu.c` contains **zero calls to the storage sextet** — the
    timed-path guarantee's second half, mirror of the
    participants-cannot-reach-CPU trace [Amended by ADR-0035 A1 (R0586), RATIFIED 2026-12-12 ("a: ratifico (Recommended)"); placed 2026-12-12; FROZEN 2026-12-13 (R0586, his "a: congela e unisci (Recommended)"): the untimed value path also serves extension word 1 and the held-word snapshots; every operand access remains a timed accessor. Extended 2026-12-12 by his "a: permetto quella sola chiamata (Recommended)" (releases/R0586_CPU_Prefetch_Queue/docs/gate3/risposte_stop.txt): one untimed storage call is allowed in am_cpu.c, in both trees: pq_peek's class probe, am_memory_storage_read16, of which only the STATUS is used (its value never is), so no operand access becomes untimed; check (1) of tests/check_bus_discipline.sh allows that one line only inside pq_peek's pinned text and still fails on any other.]; (ii) obligation (f)'s explicit
    test — a composed machine's bus is attached from `am_machine_init`
    onward, demonstrated by a stepped instruction's fetch consuming
    grant slots — and R0353's Gates re-establish ADR-0012's composed
    interrupt entry against the implemented bus path, R0324-style
    (Decision 6): participants see bus cycles, never registers; the
    pushed SR remains the pre-exception copy with no call between the
    composed return and the mask update.

## Consequences

- New files: `am_bus.h/.c`. Modified by R0352: `am_memory.h/.c`
  (pointer member, attach, storage sextet, timed-path doc contract),
  `am_machine.h/.c` (bus member, wiring, reset order, real step),
  `am_chipset.h/.c` (`am_chipset_tick`, the no-op participant hook
  Decision 4 introduces — union item 10), `test_machine_skeleton.c` and
  `test_timing_master_clock.c` (the state-equality helper in both
  affected suites, caused by the Gate 0 collision finding and disclosed
  under Sec 11.2/24.2 *[R0455, 2026-09-11: the frozen-artifact rule is Manifest §36.2; §11.2 is the authority order after a freeze]* — NOT the revision R0325 forewarned, which was
  the exact-CCK one; and, distinctly disclosed with Decision 9 as its
  cause, `test_machine_reset_returns_time_to_the_origin`'s `cck == 0`
  assertion becomes `cck == 20` — a revision outside the per-step
  declaration's scope). R0353 additionally: `am_cpu.h/.c` (`stopped`
  flag, `handle_stop` edit, X-C7 publication in the entry path),
  `am_chipset.h/.c` (`am_chipset_ipl` placeholder), `am_bus.h/.c` (the
  previously-presented-level field for level-7 edge detection), and
  `am_machine.c` (the boundary poll).
- The six accessors' signatures do not change; `include/aminds/am_cpu.h`
  is untouched by R0352 — the campaign's zero-diff discipline extends
  one Release further.
- Bench posture is byte-identical to today: no bus attached, no timing,
  every existing suite green unchanged (except the skeleton comparison
  helper, which is a disclosed revision, and composed-machine suites
  whose exact-CCK assertions R0325 already declared transitional).
- The accuracy classification is unchanged from ADR-0013 Decision 3:
  totals and boundary-event placement cycle-accurate; intra-instruction
  placement, parity-wait counts and entry durations event-accurate
  (H-2, H-3, H-6, H-7).
  > **Annotation, 2026-09-11 — ADR-0024 A1 (R0451, ratified 2026-09-11).** Entry durations stay
  > event-accurate, on a changed ground: no longer H-6 (repaid — the
  > acknowledge is performed, E-synchronized), but C-IA1 (its placement),
  > HYP-VPA1 (VPA's timing) and CC-11 (the even-clock grid), with H-3 and
  > H-7 remaining from this list. See ADR-0013 D3's annotation: "H-6
  > DISCHARGED" is not a claim of cycle accuracy.
  >
  > **Annotation, 2026-11-18 — ADR-0023 A2 (R0563, ratified 2026-11-18).** On "(H-2, H-3, H-6, H-7)" and "H-7 remaining from this list": H-7 is restated by ADR-0023 A2 (R0563): register-write changes are sampled per CC-41; chipset-event changes per H-7. Both stay event-accurate.
- New registered items: X-C6, X-C7, X-P15; S-2's trigger transfer.
  The conventions ledger after R0353: X-C1…X-C7; exceptions X-P1…X-P15;
  simplifications S-1…S-4.
- What this forecloses: nothing beyond ADR-0013's own foreclosures. The
  trace hook (Sec 23.2), the region model (F-8, Memory System), real
  DMA participants and BLTPRI (Custom Chipset) all attach behind
  `am_bus_cpu_cycle` and the participant order without contract changes.

## Future Implications

- **Custom Chipset milestone**: fills `am_chipset_tick` with the real
  participants in F-6's priority order; replaces the trivial arbiter
  with the slot-class table (F-4/F-5/F-7) plus DMACON/BLTPRI state;
  builds the E-clock model (CIA VPA cycles) and refines X-C7 (H-6);
  owns the TAS arbiter exclusion (S-2, Decision 12).
- **Memory System milestone**: the region model (chip/slow arbitrated,
  ROM/fast unconditioned — F-8, H-4) attaches at the address decode the
  bus already receives.
- **Visual68000 validation track**: the bus-cycle trace hook attaches at
  `am_bus_cpu_cycle`; the predecrement stacking word order, a
  trace-stream question with no effect on totals or grants, is noted for
  that track (Gate 0 record, Sec 3.1) — as is the exception entry's
  internal cycle order (this model reads the vector before the frame
  pushes; hardware pushes first): placement within H-2's event-accuracy
  class, totals unaffected (pass 1, R2).

  > **Annotation, 2026-09-11 — ADR-0024 A1 (R0451, ratified 2026-09-11).** "Totals unaffected" is no
  > longer true of the interrupt entry. The entry now performs an
  > E-synchronized acknowledge, so its internal cycle order decides the
  > acknowledge's E phase, and with it the entry's total (convention
  > C-IA1: the acknowledge at the entry's start). The push order noted
  > here, C-IA1 and H-2 are parked together with the bus-trace/Visual68000
  > track: one trace of an autovectored entry under DMA load settles all
  > three.
- **Real-time pacing** remains platform-layer (ADR-0013), consuming
  `timing` and the Hz constants; nothing here touches the HAL boundary.
- **Interrupt sources**: when Paula exists, `am_chipset_ipl` becomes
  real; the poll, edge detection and priority arbitration are already in
  place from R0353.
